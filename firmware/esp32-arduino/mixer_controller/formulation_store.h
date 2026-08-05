#pragma once

#include <ArduinoJson.h>

void checkStoredConfiguration();
void saveFormulationToConfig(const JsonObject& formulation);
