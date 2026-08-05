# Multi-Channel Mixer Controller

Sistema embarcado para controle de um misturador/dosador de insumos com até seis canais e interface Web responsiva.

## Estado atual

Este repositório começa com o baseline funcional desenvolvido com:

- ESP32;
- Arduino Framework;
- servidor Web embarcado;
- armazenamento SPIFFS;
- frontend em Vue 3;
- controle de até seis canais PWM.

O projeto será progressivamente migrado para uma arquitetura composta por:

- ESP32 com ESP-IDF para conectividade e interface Web;
- STM32 para controle determinístico de processo;
- protocolo de comunicação versionado entre os controladores;
- testes automatizados e CI/CD.

## Estrutura

- `firmware/esp32-arduino/mixer_controller`: firmware Arduino atual;
- `firmware/esp32-arduino/mixer_controller/data`: frontend compilado para SPIFFS;
- `web`: código-fonte Vue 3.

## Configuração local do Wi-Fi

O firmware utiliza um arquivo local para armazenar as credenciais da rede.

1. Entre na pasta:

   firmware/esp32-arduino/mixer_controller

2. Copie o arquivo:

   secrets.example.h

3. Renomeie a cópia para:

   secrets.h

4. Informe o SSID e a senha da rede no arquivo criado.

O arquivo secrets.h é ignorado pelo Git e não deve ser enviado ao repositório.

## Compilação do baseline

O firmware atual é compilado pela Arduino IDE e utiliza:

- ESP32 Arduino Framework;
- SPIFFS;
- WiFi;
- WebServer;
- ArduinoJson.

A pasta data contém a versão compilada do frontend que deve ser gravada no SPIFFS do ESP32.

As versões exatas da placa, do pacote ESP32 e das bibliotecas serão documentadas após a validação completa do ambiente atual.

## Situação do projeto

Este primeiro estado representa o protótipo AS-IS sanitizado.

As próximas etapas serão registradas em commits separados, incluindo:

- correções dos handlers HTTP;
- remoção de alocações e tasks temporárias;
- validação das operações de arquivo e JSON;
- desacoplamento entre servidor Web e controle dos motores;
- migração progressiva para ESP-IDF;
- integração futura com o controlador STM32.

## Aviso

Este projeto está em processo de profissionalização e ainda não representa um produto industrial certificado ou adequado para aplicações de segurança.