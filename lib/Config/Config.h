#pragma once

// --- Pin assignments (from your CubeMX .ioc) ---
//pwm
#define TIM1_CH3 PA10
#define TIM1_CH2 PA9
#define TIM_CH1 PA8
#define TIM1_CH3N PB15
#define TIM1_CH2N PB14
#define TIM_CH1N PB13

//motor phase current ADC
#define ADC2_IN13 PA5
#define ADC2_IN3 PA6
#define ADC2_IN4 PA7

//driver enable pin
#define CAL_DRV PB1
#define DRV_EN PB2

//uart
#define TX PA2
#define RX PA3

#define ADC1_IN1 PA0
#define ADC1_IN2 PA1

//clock pins(auto config)
//#define RCC_OSC_IN PF0 OSC_IN
//#define RCC_OSC_OUT PF1 OSC_OUT

//SPI Comm
#define SPI1_MOSI PB5
#define SPI1_MISO PB4
#define SPI_SCK PB3
#define DRV8323_CS PB6 //the GPIO_Output

//I2C Comm
#define I2C1_SDA PB7
#define I2C1_SCL PA15

//GPIO
#define nFAULT PC13


//serial debug wires(also needs to connect to ground and power)
#define SWCLK PA14
#define SWDIO PA13

//power monitor
#define ADC_PWR PB12


// --- Motor parameters ---
#define MOTOR_POLE_PAIRS  14
#define SHUNT_RESISTANCE  0.005f
#define CSA_GAIN          40.0f
#define kT 0.47f //torque constant from motor datasheet
#define VOLTAGE_POWER_SUPPLY 24
// --- Safety limits ---
#define IQ_MAX            3.0f
#define EMG_DEADBAND      0.1f  // envelope volts below which a channel is treated as zero

// --- EMG signal processing ---
#define ADC_VREF          3.3f
#define EMG_ENVELOPE_TF   0.05f  // envelope low-pass filter time constant [s] - tune for smoothness vs latency
#define EMG_MAX_VOLTAGE   1.5f   // envelope volts at max voluntary contraction - TUNE per sensor/electrode placement
#define IQ_SLEW_RATE      20.0f  // max change in Iq target [A/s] - limits sudden torque jumps from artifacts

