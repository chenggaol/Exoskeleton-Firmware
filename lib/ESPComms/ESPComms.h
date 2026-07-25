#pragma once

void espComms_init();          // call once in setup() - starts the UART
void espComms_update();        // call every loop iteration - non-blocking, parses any bytes that arrived
bool espComms_getState();      // the current yes/no decision
bool espComms_isConnected();   // false if no valid frame has arrived recently - fail-safe check

//signal is 3 bits, first bit tells you to get ready to receive "state byte", third is inverse of state
//either intent is "yes" or "no", presented through the "state byte"