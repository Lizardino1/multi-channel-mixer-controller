#include "formulation_store.h"

#include <Arduino.h>
#include <SPIFFS.h>

#include "app_config.h"
#include "motor_control.h"

void checkStoredConfiguration() {
  if (!SPIFFS.exists("/config.txt")) {
    Serial.println("Erro: Arquivo de configuração não encontrado");
    return;
  }

  File configFile = SPIFFS.open("/config.txt", FILE_READ);
  DynamicJsonDocument configDoc(2048);
  DeserializationError error = deserializeJson(configDoc, configFile);
  configFile.close();

  if (error) {
    Serial.println("Erro: JSON inválido em config.txt");
    return;
  }

  if (!configDoc["lastSent"].as<bool>()) {
    Serial.println("Status: lastSent inativo na configuração");
    return;
  }

  JsonObject formulation = configDoc["formulation"];
  if (formulation.isNull()) {
    Serial.println("Erro: Objeto 'formulation' não encontrado");
    return;
  }

  JsonObject channels = formulation["channels"];
  Serial.println("Executando formulação:");
  serializeJsonPretty(formulation, Serial);
  Serial.println();

  for (int channelNumber = 1; channelNumber <= MAX_CHANNELS; channelNumber++) {
    String channelKey = String(channelNumber);
    if (!channels.containsKey(channelKey)) continue;

    JsonObject channel = channels[channelKey];
    int mode = channel["Mode"];
    int duty = channel["DutyCicle"].as<int>();
    int cpm = channel["CPM"].as<int>();

    int ledcChannel = channelNumber - 1;
    dutyCycle[channelNumber - 1] = map(duty, 0, 100, 0, 255);

    Serial.printf("Canal %d: Mode=%d, Duty=%d, CPM=%d\n", channelNumber, mode, duty, cpm);

    switch (mode) {
      case 1:
        ledcWriteChannel(ledcChannel, 0);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;

      case 2:
        ledcWriteChannel(ledcChannel, 255);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;

      case 3:
        ledcWriteChannel(ledcChannel, dutyCycle[ledcChannel]);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;

      case 4:
        onTime[ledcChannel] = cpm * 100;
        offTime[ledcChannel] = 6000 - onTime[ledcChannel];
        isAltMode[ledcChannel] = false;
        break;

      case 5:
        onTime[ledcChannel] = (cpm * 100 >= 6000) ? 6000 : cpm * 100;
        offTime[ledcChannel] = (onTime[ledcChannel] >= 6000) ? 0 : 6000 - onTime[ledcChannel];
        isAltMode[ledcChannel] = true;
        break;

      default:
        Serial.printf("Modo inválido para o canal %d\n", channelNumber);
        break;
    }
  }
}

void saveFormulationToConfig(const JsonObject& formulation) {
  DynamicJsonDocument fullDoc(1024);
  File file = SPIFFS.open("/config.txt", FILE_READ);
  if (file) {
    DeserializationError err = deserializeJson(fullDoc, file);
    file.close();
    if (err) {
      Serial.println("Arquivo inválido, inicializando novo JSON.");
      fullDoc.to<JsonObject>();
    }
  } else {
    Serial.println("Arquivo não encontrado, criando novo JSON.");
    fullDoc.to<JsonObject>();
  }

  fullDoc["formulation"] = formulation;

  file = SPIFFS.open("/config.txt", FILE_WRITE);
  if (!file) {
    Serial.println("Erro ao abrir config.txt para escrita!");
    return;
  }
  if (serializeJson(fullDoc, file) == 0) {
    Serial.println("Erro ao escrever no config.txt");
    file.close();
    return;
  }
  file.close();
  Serial.println("Formulação salva em config.txt com sucesso.");

  file = SPIFFS.open("/config.txt", FILE_READ);
  if (file) {
    Serial.println("Conteúdo de config.txt:");
    while (file.available()) {
      Serial.write(file.read());
    }
    file.close();
  } else {
    Serial.println("Erro ao abrir config.txt para leitura!");
  }
}
