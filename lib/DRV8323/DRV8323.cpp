#include <Arduino.h>
#include <SPI.h>
#include "DRV8323.h"

//Mode 1(CPOL=0 (idle low), CPHA=1(sample data on trailing/falling edge))
//most significant first, goes 15,14,...1,0
//[ R/W : 1 bit ][ ADDRESS : 4 bits ][ DATA : 11 bits ]

static SPISettings drvSpiSettings(5000000, MSBFIRST, SPI_MODE1); // 5MHz, under the 10MHz max; Mode 1 per datasheet

void DRV8323::begin(uint8_t csPin) {
    _csPin = csPin;
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH); // deselected (idle)
    //uses global spi object, setting to proper pins on our stm
    SPI.setMOSI(PB5);
    SPI.setMISO(PB4);
    SPI.setSCLK(PB3);
    SPI.begin();
}

//actually sending the message from stm32 to driver, only function that talks to chip
//one full spi transfaction: pull cs low, clock 16 bits out(and in same time since full duplex), pull cs high
uint16_t DRV8323::transfer16(uint16_t frame) {
    SPI.beginTransaction(drvSpiSettings);
    digitalWrite(_csPin, LOW);
    uint16_t result = SPI.transfer16(frame);
    digitalWrite(_csPin, HIGH);
    SPI.endTransaction();
    return result;
}

//builds the message, then calls the send function above
//the "<<" symbolizes bitwise shift
void DRV8323::writeRegister(uint8_t addr, uint16_t data11) {
    uint16_t frame = (0 << 15) | ((addr & 0x0F) << 11) | (data11 & 0x7FF); // W=0
    //shifts the R/W to the end, then shifts address then data is first 11
    //the "& 0x___" maps hex to binary
    //0x0f = 00001111, keep last 4 bits
    //7ff = 011111111111, keep last 11 bits matching data field, 
    transfer16(frame);
}

//builds read frame and sends it
//doesn't matter, because stm32 not using these readings
uint16_t DRV8323::readRegister(uint8_t addr) {
    uint16_t frame = (1 << 15) | ((addr & 0x0F) << 11); // W=1
    return transfer16(frame) & 0x7FF;
}

//startup up config, called once before driver init
void DRV8323::configure(CsaGain gain) {
    // Driver Control (0x02): force 6x PWM mode (bits 6:5 = 00b)
    uint16_t driverControl = readRegister(REG_DRIVER_CONTROL);
    driverControl &= ~(0b11 << 5);
    writeRegister(REG_DRIVER_CONTROL, driverControl);

    // CSA Control (0x06): set current-sense gain (bits 7:6)
    uint16_t csaControl = readRegister(REG_CSA_CONTROL);
    csaControl &= ~(0b11 << 6);
    csaControl |= (gain << 6);
    writeRegister(REG_CSA_CONTROL, csaControl);
}

DRV8323::FaultStatus DRV8323::readFaults() {
    return { readRegister(REG_FAULT_STATUS_1), readRegister(REG_FAULT_STATUS_2) };
}

void DRV8323::clearFaults() {
    uint16_t driverControl = readRegister(REG_DRIVER_CONTROL);
    writeRegister(REG_DRIVER_CONTROL, driverControl | (1 << 0)); // CLR_FLT, self-resets
}
