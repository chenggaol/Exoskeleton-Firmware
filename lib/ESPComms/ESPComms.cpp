#include <Arduino.h>
#include "Config.h"
#include "ESPComms.h"

#define ESP_BAUD 115200
#define FRAME_SYNC 0xAA
#define LINK_TIMEOUT_MS 300 //no valid frame withint this window = disconnected

static HardwareSerial espSerial(RX, TX);

enum States {WAIT_SYNC,WAIT_STATE,WAIT_CHECK};
//wait_sync = waiting for a message to arrive(sync byte = 0XAA hex literal)
//wait_state = saw sync byte, next byte received is state byte()
//wait_check = have state byte, next should be bitwise inverse
static States state = WAIT_SYNC;

static uint8_t pendingState = 0; //the actual state byte

static bool currentState = false;
static unsigned long lastValidFrameMs = 0;

void espComms_init()
{
    espSerial.begin(ESP_BAUD);
}

//non blocking, doesn't stall foc
void espComms_update()
{
    //reads input from esp32 heading in through Rx
    while (espSerial.available()) {
        uint8_t b = espSerial.read();
        
        switch(state){
            case WAIT_SYNC:
                if(b==FRAME_SYNC)
                    state = WAIT_STATE;
                break;
            case WAIT_STATE:
                pendingState = b;
                state = WAIT_CHECK;
                break;
            case WAIT_CHECK:
                if(b==(uint8_t)~pendingState){ //if this byte is bitwise inverse of pending state
                    currentState = (pendingState!=0); //0xFE == ~0x01, then currentState = true
                    lastValidFrameMs = millis();
                }
                state =WAIT_SYNC;
                break;
        }
    }
}

bool espComms_getState()
{
    return currentState;
}

bool espComms_isConnected()//if something goes wrong and esp stops updating, this becomes false
{
    return (millis()-lastValidFrameMs) < LINK_TIMEOUT_MS;
}