#include <SimpleFOC.h>
#include "Config.h"
#include "MotorControl.h"
#include "DRV8323.h"

BLDCMotor motor(MOTOR_POLE_PAIRS);
BLDCDriver6PWM driver = BLDCDriver6PWM( 
  PA8, PB13,   // INHA, INLA  (TIM1_CH1, CH1N)
  PA9, PB14,   // INHB, INLB  (TIM1_CH2, CH2N)
  PA10, PB15,  // INHC, INLC  (TIM1_CH3, CH3N)
  DRV_EN//ENABLE_Pin is tied high(i think?)
);

InlineCurrentSense current_sense = InlineCurrentSense(
  SHUNT_RESISTANCE, //shunt resistance(2m ohm)
  CSA_GAIN, // amp gain(V/V),matches DRV SPI CSA_GAIN setting
  PA5, PA6, PA7 // stm ADC pins
);

//encoder
MagneticSensorI2C sensor = MagneticSensorI2C::AS5600();



bool motorControl_init()
{

    //init encoder, not sure how to verify proper bringup
    sensor.init();
    motor.linkSensor(&sensor);

    DRV8323 drv;
    drv.begin(DRV8323_CS);
    drv.configure(DRV8323::GAIN_40VV);
    //init driver
    driver.voltage_power_supply = VOLTAGE_POWER_SUPPLY;
    if(!driver.init())
    {
        Serial.println("Driver init failed, aborting");
        return false;
    }
    else
    {
        Serial.println("Driver init success");
    }
    
    motor.linkDriver(&driver);

    //set control mode to torque
    motor.controller = MotionControlType::torque;
    motor.torque_controller = TorqueControlType::foc_current;

    //modulation
    motor.foc_modulation = FOCModulationType::SpaceVectorPWM;

    //current loop PI gains(need to be tuned)
    motor.PID_current_q.P = 3;//q=quadrature =>Iq, d=rotor axis =>0
    motor.PID_current_q.I = 300;
    motor.PID_current_d.P = 3;
    motor.PID_current_d.I = 300;

    //current sensing
    current_sense.linkDriver(&driver);
    if(!current_sense.init())
    {
        Serial.println("Current Sense init failed, aborting");
        return false;
    }
    else
    {
        Serial.println("Current Sense init success");
    }
    motor.linkCurrentSense(&current_sense);

    //safety
    motor.current_limit = IQ_MAX; //start low for testing
    

    //start up motor + calibration
    if(!motor.init())
    {
        Serial.println("Motor init failed, aborting");
        return false;
    }
    else
    {
        Serial.println("Motor init success");
    }
    if(!motor.initFOC())//calibration, finds encoder offset and direction
    {
        Serial.println("Motor calibration failed, aborting");
        return false;
    }
    else
    {
        Serial.println("Motor calibration success");
    }

    return true;
}

void control_loop(float target)
{
    motor.loopFOC();
    motor.move(target);
}


bool motorControl_isReady()
{
    return motor.motor_status == FOCMotorStatus::motor_ready;
}

//these accessors are used to check that emg target current is similar to actual
float motorControl_getIq()
{
    return motor.current.q;
}

//should be around 0
float motorControl_getId()
{
    return motor.current.d;
}

float motorControl_getVelocity()
{
    return motor.shaft_velocity;
}

float motorControl_getAngle()
{
    return motor.shaft_angle;
}


