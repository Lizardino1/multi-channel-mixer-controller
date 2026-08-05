#include "motor_control.h"

#include "web_server.h"

unsigned long lastToggleTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};
bool isOn[MAX_CHANNELS] = {false, false, false, false, false, false};
int dutyCycle[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};
int onTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};
int offTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};
bool isAltMode[MAX_CHANNELS] = {false, false, false, false, false, false};

bool motorTestRunning = false;
unsigned long lastUpdateTime = 0;
int intensity = 0;
int direction = 1;
int currentChannel = 0;

void initializeMotorControl() {
  pinMode(CHANNEL_1, OUTPUT);
  pinMode(CHANNEL_2, OUTPUT);
  pinMode(CHANNEL_3, OUTPUT);
  pinMode(CHANNEL_4, OUTPUT);
  pinMode(CHANNEL_5, OUTPUT);
  pinMode(CHANNEL_6, OUTPUT);

  // The attachment order is intentionally preserved from the baseline.
  ledcAttach(CHANNEL_6, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttach(CHANNEL_5, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttach(CHANNEL_4, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttach(CHANNEL_3, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttach(CHANNEL_2, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttach(CHANNEL_1, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
}

void updatePWM() {
  unsigned long currentTime = millis();

  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (onTime[i] > 0 || isAltMode[i])
      if (currentTime - lastToggleTime[i] >= (isOn[i] ? onTime[i] : offTime[i])) {
        isOn[i] = !isOn[i];
        lastToggleTime[i] = currentTime;

        if (isAltMode[i]) {
          ledcWriteChannel(i, isOn[i] ? 255 : 0);
        } else {
          ledcWriteChannel(i, isOn[i] ? dutyCycle[i] : 0);
        }
      }
  }
}

void updateMotorTest() {
  if (motorTestRunning) {
    unsigned long currentTime = millis();

    if (currentTime - lastUpdateTime >= 20) {
      lastUpdateTime = currentTime;
      ledcWriteChannel(currentChannel, intensity);
      intensity += direction;

      if (intensity > 255) {
        intensity = 255;
        direction = -1;
      } else if (intensity < 0) {
        intensity = 0;
        direction = 1;
        currentChannel++;

        if (currentChannel >= MAX_CHANNELS) {
          motorTestRunning = false;
          server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Teste Finalizado\"}");
        }
      }
    }
  }
}
