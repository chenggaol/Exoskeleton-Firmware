#pragma once

bool motorControl_init();
bool motorControl_isReady();
void control_loop(float target);
float motorControl_getIq();
float motorControl_getId();
float motorControl_getVelocity();
float motorControl_getAngle();