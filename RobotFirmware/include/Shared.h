#pragma once
#include <Arduino.h>
#include "SafetyState.h"
extern portMUX_TYPE commandMux;
extern SafetyState commands;
extern bool hardwareReady;
void startNetwork();
inline SafetyState snapshot(){ portENTER_CRITICAL(&commandMux); auto s=commands; portEXIT_CRITICAL(&commandMux); return s; }
inline void loseNetwork(){ portENTER_CRITICAL(&commandMux); commands.offline(); portEXIT_CRITICAL(&commandMux); }
