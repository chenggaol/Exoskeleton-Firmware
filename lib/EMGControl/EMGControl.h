#pragma once

// call once at startup, muscles relaxed - captures resting baseline per channel
void emgControl_init();

void emgControl_update(); //call every loop iteration to read + filter
float emgControl_getTargetCurrent(); //accessor consumed by main.cpp to feed control_loop()

// TODO: joint stiffness - even at net zero torque, use signal amplitudes to calculate desired stall torque
// TODO: account for muscle asymmetry - add a constant (Tnet = Kbi * Abi - Ktri * Atri)