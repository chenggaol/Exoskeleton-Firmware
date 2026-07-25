#include <Arduino.h>
#include <SimpleFOC.h>
#include "Config.h"
#include "EMGControl.h"

static LowPassFilter lpf_agonist{EMG_ENVELOPE_TF};
static LowPassFilter lpf_antagonist{EMG_ENVELOPE_TF};

static float baseline_agonist = 0.0f;
static float baseline_antagonist = 0.0f;

static float iq_target = 0.0f;
static unsigned long last_update_us = 0;

static float readVolts(int pin)
{
    return analogRead(pin) * (ADC_VREF / 4095.0f); 
    //eg with ref voltage at 3.3v, would return 2048 for 1.65V(3.3/4095=1.65/2048)
}

// averages the resting signal on a channel to find its noise-floor offset
static float calibrateBaseline(int pin)
{
    const int samples = 500;
    float sum = 0.0f;
    for (int i = 0; i < samples; i++)
    {
        sum += readVolts(pin);
        delay(1);
    }
    return sum / samples;
}

void emgControl_init()
{
    // muscles must be relaxed while this runs
    baseline_agonist = calibrateBaseline(ADC1_IN1);
    baseline_antagonist = calibrateBaseline(ADC1_IN2);
    last_update_us = micros();
    analogReadResolution(12);
}

void emgControl_update()
{
    unsigned long now_us = micros();
    float dt = (now_us - last_update_us) * 1e-6f;
    last_update_us = now_us;

    // rectify against resting baseline, then smooth into an activation envelope
    //agonist = bicep, antagonist = tricep
    float raw_agonist = fabsf(readVolts(ADC1_IN1) - baseline_agonist);
    float raw_antagonist = fabsf(readVolts(ADC1_IN2) - baseline_antagonist);

    //software low pass filters
    float env_agonist = lpf_agonist(raw_agonist);
    float env_antagonist = lpf_antagonist(raw_antagonist);

    if (env_agonist < EMG_DEADBAND) env_agonist = 0.0f;
    if (env_antagonist < EMG_DEADBAND) env_antagonist = 0.0f;

    // agonist drives positive torque, antagonist negative
    float net = env_agonist - env_antagonist;

    float desired_iq = (net / EMG_MAX_VOLTAGE) * IQ_MAX;
    desired_iq = constrain(desired_iq, -IQ_MAX, IQ_MAX);

    // slew-limit so a motion artifact/spike can't jump torque instantly
    float max_step = IQ_SLEW_RATE * dt;
    float delta = constrain(desired_iq - iq_target, -max_step, max_step);
    iq_target += delta;
}

float emgControl_getTargetCurrent()
{
    return iq_target;
}
