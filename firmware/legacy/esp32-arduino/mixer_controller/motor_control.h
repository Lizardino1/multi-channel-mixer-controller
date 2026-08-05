#pragma once

#include <Arduino.h>

#include "app_config.h"

extern unsigned long lastToggleTime[MAX_CHANNELS];
extern bool isOn[MAX_CHANNELS];
extern int dutyCycle[MAX_CHANNELS];
extern int onTime[MAX_CHANNELS];
extern int offTime[MAX_CHANNELS];
extern bool isAltMode[MAX_CHANNELS];

extern bool motorTestRunning;
extern unsigned long lastUpdateTime;
extern int intensity;
extern int direction;
extern int currentChannel;

void initializeMotorControl();
void updatePWM();
void updateMotorTest();
