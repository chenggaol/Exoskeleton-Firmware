#include <Arduino.h>
#include "EMGControl.h"
#include "MotorControl.h"
// put function declarations here:
int myFunction(int, int);

float iq_target;

void setup() {
  // stuff that runs once, all the inits
  int result = myFunction(2, 3);
  Serial.begin(115200);
  bool motorInitialized = motorControl_init();
  //calibrating muscle sensor to find baseline data, add sum message with this
  Serial.println("Startin calibration, hold still");
  emgControl_init();
  Serial.println("Done calibration! You can move and jerk off if you want!!!");

  //if setup returns false, restart? or just shutdown or smth
}

//motor control loop
void loop() {
  //emg sensor to get desired Iq
  emgControl_update();
  iq_target = emgControl_getTargetCurrent();

  //foc loop
  if(motorControl_isReady())
    control_loop(iq_target);

}


// put function definitions here:
int myFunction(int x, int y) {
  return x + y;
}