#include "network.h"

#include <Arduino.h>
#include <WiFi.h>

#include "secrets.h"

void connectToNetwork() {
  IPAddress local_IP(192, 168, 18, 173);
  IPAddress gateway(192, 168, 18, 1);
  IPAddress subnet(255, 255, 255, 0);

  if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("Erro ao configurar IP estático!");
  }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Conectando ao WiFi...");
  }

  Serial.println("Conectado ao WiFi!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}
