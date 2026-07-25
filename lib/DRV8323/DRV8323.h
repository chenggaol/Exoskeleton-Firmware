#pragma once
#include <stdint.h>

class DRV8323 {
public:
    static constexpr uint8_t REG_FAULT_STATUS_1 = 0x00;
    static constexpr uint8_t REG_FAULT_STATUS_2 = 0x01;
    static constexpr uint8_t REG_DRIVER_CONTROL = 0x02;
    static constexpr uint8_t REG_GATE_DRIVE_HS  = 0x03;
    static constexpr uint8_t REG_GATE_DRIVE_LS  = 0x04;
    static constexpr uint8_t REG_OCP_CONTROL    = 0x05;
    static constexpr uint8_t REG_CSA_CONTROL    = 0x06;

    enum CsaGain : uint16_t {
        GAIN_5VV  = 0b00,
        GAIN_10VV = 0b01,
        GAIN_20VV = 0b10,
        GAIN_40VV = 0b11,
    };

    struct FaultStatus {
        uint16_t status1;
        uint16_t status2;
        bool hasFault() const { return status1 & (1 << 10); } // FAULT bit
    };

    void begin(uint8_t csPin);
    void writeRegister(uint8_t addr, uint16_t data11);
    uint16_t readRegister(uint8_t addr);

    void configure(CsaGain gain);   // call once in motorControl_init(), before driver.init()
    FaultStatus readFaults();
    void clearFaults();

private:
    uint16_t transfer16(uint16_t frame);
    uint8_t _csPin;
};
