#include <Arduino.h>
#include <SPIFFS.h>

#include "formulation_store.h"
#include "motor_control.h"
#include "network.h"
#include "web_server.h"

void setup() {
  Serial.begin(115200);

  initializeMotorControl();
  connectToNetwork();

  if (!SPIFFS.begin(true)) {
    Serial.println("Falha ao montar o SPIFFS");
    return;
  }

  registerWebRoutes();
  startWebServer();
  checkStoredConfiguration();
}

void loop() {
  updatePWM();
  updateMotorTest();
  handleWebServer();
}
