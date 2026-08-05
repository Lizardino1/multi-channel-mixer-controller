#include <SPIFFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define CHANNEL_1 27
#define CHANNEL_2 26
#define CHANNEL_3 25
#define CHANNEL_4 33
#define CHANNEL_5 21
#define CHANNEL_6 19

#define MAX_CHANNELS 6
//#define CHANNEL_INV ## Não conectado
//#define INV_PIN ## Não conectado e nome possivelmente incorreto, Pino do relay do inversor


unsigned long lastToggleTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0}; // Armazena o último tempo de alternância para cada canal
bool isOn[MAX_CHANNELS] = {false, false, false, false, false, false};     // Estado atual de cada canal para alternância
int dutyCycle[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};                 // Duty Cycle para cada canal
int onTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};                    // Tempo ligado para ALT_PWM
int offTime[MAX_CHANNELS] = {0, 0, 0, 0, 0, 0};                   // Tempo desligado para ALT_PWM
bool isAltMode[MAX_CHANNELS] = {false, false, false, false, false, false};// Flag para indicar se o canal está no modo ALT


bool motorTestRunning = false;
unsigned long lastUpdateTime = 0;
int intensity = 0;
int direction = 1; // 1 para aumentar, -1 para diminuir
int currentChannel = 0;


WebServer server(80);

struct TaskParams {
    int ledcChannel;
    unsigned long stopTime;
 };
//
//
void updatePWM() { //Atualiza PWM dos motores DC
    unsigned long currentTime = millis();

    for (int i = 0; i < MAX_CHANNELS; i++) {
        // Verifica se o canal está em ALT_PWM ou ALT
        if (onTime[i] > 0 || isAltMode[i]) 
           if (currentTime - lastToggleTime[i] >= (isOn[i] ? onTime[i] : offTime[i])) {
                isOn[i] = !isOn[i];  // Alterna o estado (liga/desliga)
                lastToggleTime[i] = currentTime;  // Atualiza o tempo do último toggle

                // Aplica o valor correspondente ao estado atual
                if (isAltMode[i]) {
                    ledcWriteChannel(i, isOn[i] ? 255 : 0);  // Duty fixo em 100% para ALT
                } else {
                    ledcWriteChannel(i, isOn[i] ? dutyCycle[i] : 0);  // Duty conforme especificado em ALT_PWM
                }
            }
        }
    }
//
//
void updateMotorTest() { //Atualiza o TESTE dos motores DC
    if (motorTestRunning) {
        unsigned long currentTime = millis();

        // Atualizar a cada 20ms
        if (currentTime - lastUpdateTime >= 20) {
            lastUpdateTime = currentTime;

            // Atualizar intensidade no canal atual
            ledcWriteChannel(currentChannel, intensity);

            // Alterar intensidade com base na direção
            intensity += direction;

            // Verificar limites de intensidade
            if (intensity > 255) {
                intensity = 255;
                direction = -1;
            } else if (intensity < 0) {
                intensity = 0;
                direction = 1;
                currentChannel++;

                // Verificar se passou por todos os canais ledcWriteChannel(ledcChannel, 0);
                if (currentChannel >= MAX_CHANNELS) {
                    motorTestRunning = false;
                    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Teste Finalizado\"}");
                }
            }
        }
    }
 }
//
//
void checaConfig(){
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

  // Verifica lastSent primeiro
  if (!configDoc["lastSent"].as<bool>()) {
    Serial.println("Status: lastSent inativo na configuração");
    return;
  }

  // Acessa o objeto formulation
  JsonObject formulation = configDoc["formulation"];
  if (formulation.isNull()) {
    Serial.println("Erro: Objeto 'formulation' não encontrado");
    return;
  }

  // Processa os canais
  JsonObject channels = formulation["channels"];
  Serial.println("Executando formulação:");
  serializeJsonPretty(formulation, Serial);
  Serial.println();

  for (int channelNumber = 1; channelNumber <= MAX_CHANNELS; channelNumber++) {
    String channelKey = String(channelNumber);
    if (!channels.containsKey(channelKey)) continue;

    JsonObject channel = channels[channelKey];
    int mode = channel["Mode"];
    int duty = channel["DutyCicle"].as<int>(); // Converte strings para int
    int cpm = channel["CPM"].as<int>();
    
    int ledcChannel = channelNumber - 1; 
    dutyCycle[channelNumber - 1] = map(duty, 0, 100, 0, 255);

    // Debug detalhado
    Serial.printf("Canal %d: Mode=%d, Duty=%d, CPM=%d\n", 
                 channelNumber, mode, duty, cpm);
    
    switch (mode) {
      case 1: // OFF
        ledcWriteChannel(ledcChannel, 0);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;
        
      case 2: // ON
        ledcWriteChannel(ledcChannel, 255);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;
        
      case 3: // PWM
        ledcWriteChannel(ledcChannel, dutyCycle[ledcChannel]);
        onTime[ledcChannel] = 0;
        offTime[ledcChannel] = 0;
        isAltMode[ledcChannel] = false;
        break;
        
      case 4: // ALT_PWM com CPM
        onTime[ledcChannel] = cpm * 100;
        offTime[ledcChannel] = 6000 - onTime[ledcChannel];
        isAltMode[ledcChannel] = false;
        break;
        
      case 5: // ALT com duty fixo de 100%
        onTime[ledcChannel] = (cpm * 100 >= 6000) ? 6000 : cpm * 100;
        offTime[ledcChannel] = (onTime[ledcChannel] >= 6000) ? 0 : 6000 - onTime[ledcChannel];
        isAltMode[ledcChannel] = true;
        break;
        
     /* case 6: //Potenciometro Digital para o inversor
        Serial.print("duty: ");
        Serial.println(dutyCycle[ledcChannel]);
        dacWrite(CHANNEL_INV, dutyCycle[ledcChannel]);
        digitalWrite(pinInv, HIGH);
        break;
       */ 
      default:
        Serial.printf("Modo inválido para o canal %d\n", channelNumber);
        break;
    }
  }
 }
//
//
void saveFormulationToConfig(const JsonObject& formulation) {
  // Lê o JSON completo já salvo em config.txt
  DynamicJsonDocument fullDoc(1024);
  File file = SPIFFS.open("/config.txt", FILE_READ);
  if (file) {
    DeserializationError err = deserializeJson(fullDoc, file);
    file.close();
    if (err) {
      Serial.println("Arquivo inválido, inicializando novo JSON.");
      fullDoc.to<JsonObject>();  // Cria objeto vazio
    }
  } else {
    Serial.println("Arquivo não encontrado, criando novo JSON.");
    fullDoc.to<JsonObject>();
  }
  
  // Atualiza ou adiciona a chave "formulation" com o objeto recebido
  fullDoc["formulation"] = formulation;
  
  // Reabre o arquivo para escrita e grava o JSON completo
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
  
  // Exibe o conteúdo atualizado de config.txt no monitor serial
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
//
//
void setup() {
  Serial.begin(115200);

  pinMode(CHANNEL_1,OUTPUT);
  pinMode(CHANNEL_2,OUTPUT);
  pinMode(CHANNEL_3,OUTPUT);
  pinMode(CHANNEL_4,OUTPUT);
  pinMode(CHANNEL_5,OUTPUT);
  pinMode(CHANNEL_6,OUTPUT);
  //pinMode(CHANNEL_INV,OUTPUT);
  //pinMode(pinInv,OUTPUT);
  
  ledcAttach(CHANNEL_6, 7000, 8);
  ledcAttach(CHANNEL_5, 7000, 8);
  ledcAttach(CHANNEL_4, 7000, 8);
  ledcAttach(CHANNEL_3, 7000, 8);
  ledcAttach(CHANNEL_2, 7000, 8);
  ledcAttach(CHANNEL_1, 7000, 8);
  //ledcAttach(CHANNEL_INV, 7000, 8);
  
  
  
   IPAddress local_IP(192, 168, 18, 173); // IP desejado
   IPAddress gateway(192, 168, 18, 1);    // Gateway (geralmente o IP do roteador)
  //IPAddress local_IP(192, 168, 1, 173); // IP desejado
  //IPAddress gateway(192, 168, 1, 254);    // Gateway (geralmente o IP do roteador)
  //IPAddress local_IP(192, 168, 0, 170); // IP desejado
  //IPAddress gateway(192, 168, 0, 1);    // Gateway (geralmente o IP do roteador)

  IPAddress subnet(255, 255, 255, 0);    // Máscara de sub-rede

    if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("Erro ao configurar IP estático!");
  }

  // Conecte ao WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Conectando ao WiFi...");
  }
  Serial.println("Conectado ao WiFi!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());


  // Inicialize o SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("Falha ao montar o SPIFFS");
    return;
    
  }
//
//
server.on("/configCreate", HTTP_POST, []() {
  if (server.hasArg("plain")) {
    String json = server.arg("plain");
    Serial.print("Recebido JSON: ");
    Serial.println(json);
    
    // Desserializa o JSON recebido (ex: {"lastSent": true})
    DynamicJsonDocument incomingDoc(256);
    DeserializationError error = deserializeJson(incomingDoc, json);
    if (error) {
      Serial.print("Erro ao desserializar JSON: ");
      Serial.println(error.c_str());
      server.send(400, "application/json", "{\"status\":\"invalid json\"}");
      return;
    }
    
    // Extrai o valor de "lastSent" recebido
    bool configActive = incomingDoc["lastSent"];
    Serial.print("Configuração recebida: ");
    Serial.println(configActive ? "Ativado" : "Desativado");
    
    // Lê o arquivo completo (se existir) ou cria um novo objeto JSON
    DynamicJsonDocument fullDoc(1024);
    File configFile = SPIFFS.open("/config.txt", FILE_READ);
    if (configFile) {
      DeserializationError err = deserializeJson(fullDoc, configFile);
      configFile.close();
      if (err) {
        Serial.println("Arquivo inválido, inicializando novo JSON.");
        fullDoc.to<JsonObject>();  // Cria objeto vazio
      }
    } else {
      Serial.println("Arquivo não encontrado, criando novo JSON.");
      fullDoc.to<JsonObject>();
    }
    
    // Atualiza a chave "lastSent"
    fullDoc["lastSent"] = configActive;
    
    // Reabre o arquivo para escrita e grava o JSON completo
    configFile = SPIFFS.open("/config.txt", FILE_WRITE);
    if (!configFile) {
      Serial.println("Falha ao abrir config.txt para escrita");
      server.send(500, "application/json", "{\"status\":\"error\",\"message\":\"Falha ao abrir config.txt para escrita\"}");
      return;
    }
    if (serializeJson(fullDoc, configFile) == 0) {
      Serial.println("Erro ao escrever no config.txt");
      server.send(500, "application/json", "{\"status\":\"error\",\"message\":\"Erro ao escrever config.txt\"}");
      configFile.close();
      return;
    }
    configFile.close();
    
    Serial.println("Configuração atualizada com sucesso");
    // Exibe o conteúdo atualizado no monitor serial
    configFile = SPIFFS.open("/config.txt", FILE_READ);
    if (configFile) {
      Serial.println("Conteúdo de config.txt:");
      while (configFile.available()) {
        Serial.write(configFile.read());
      }
      configFile.close();
    }
    
    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Configuração atualizada com sucesso\"}");
    
  } else {
    Serial.println("Nenhum dado fornecido");
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"No data provided\"}");
  }
 });
//
// Modificar a rota /getLists
server.on("/getLists", HTTP_GET, []() {
  DynamicJsonDocument doc(1024);
  JsonArray lists = doc.to<JsonArray>();

  std::vector<String> fileNames;
  File root = SPIFFS.open("/");
  File file = root.openNextFile();
  
  while(file) {
    String fileName = file.name();
    if(fileName.endsWith(".txt") && fileName != "config.txt") {
      fileName.replace("/", "");
      fileName.replace(".txt", "");
      fileNames.push_back(fileName);
    }
    file = root.openNextFile();
  }
  root.close();

  // Ordena da última para a primeira
  for(int i = fileNames.size()-1; i >= 0; i--) {
    lists.add(fileNames[i]);
  }

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
 });
//
// Rota para criar nova lista
server.on("/createList", HTTP_POST, []() {
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  if (error) {
    server.send(400, "text/plain", "JSON inválido");
    return;
  }

  String listName = doc["name"].as<String>();
  String fileName = "/" + listName + ".txt";
  
  if (SPIFFS.exists(fileName)) {
    server.send(409, "text/plain", "Lista já existe");
    return;
  }

  File file = SPIFFS.open(fileName, FILE_WRITE);
  if (file) {
    file.print("[]");
    file.close();
    server.send(200, "text/plain", "Lista criada: " + listName);
  } else {
    server.send(500, "text/plain", "Erro ao criar arquivo");
  }
 });
// Rota modificada para buscar formulações
//
server.on("/getFormulations", HTTP_GET, []() {
  String listName = server.arg("list");
  String fileName = "/" + listName + ".txt";
  
  File file = SPIFFS.open(fileName);
  if(!file){
    server.send(404, "text/plain", "Lista não encontrada");
    return;
  }
  
  server.streamFile(file, "application/json");
  file.close();
 });
//
//
server.on("/calibration", HTTP_POST, []() { 
    Serial.println("Rota /calibration acessada");

    if (!server.hasArg("plain")) {
        Serial.println("Erro: Corpo da requisição ausente.");
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing body\"}");
        return;
    }

    String json = server.arg("plain");
    Serial.print("JSON recebido: ");
    Serial.println(json);

    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, json);

    if (error) {
        Serial.print("Erro de JSON: ");
        Serial.println(error.c_str());
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
        return;
    }

    int channel = doc["channel"];
    int duty = doc["duty"];
    int CPM = doc["CPM"];
    int InversorState = doc["InversorState"];
    int RampaState = doc["RampaState"];

    Serial.printf("Dados recebidos: Canal=%d, Duty=%d, CPM=%d,InversorState=%d,RampaState=%d\n", channel, duty, CPM, InversorState, RampaState);

    // Validações
    if (channel < 1 || channel > MAX_CHANNELS) {
        Serial.println("Erro: Canal inválido.");
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Channel must be between 1 and 4\"}");
        return;
    }

    if (duty < 0 || duty > 100) {
        Serial.println("Erro: Duty cycle inválido.");
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Duty cycle must be between 0 and 100\"}");
        return;
    }

    if (CPM < 1 || CPM > 60) {
        Serial.println("Erro: CPM inválido.");
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"CPM must be between 1 and 60\"}");
        return;
    }

    int ledcChannel = channel - 1;
    

    dutyCycle[ledcChannel] = map(duty, 0, 100, 0, 255); // Converte Duty para valor PWM (0-255)

    // Configuração ALT_PWM com CPM
    onTime[ledcChannel] = CPM * 100; // Tempo ligado
    offTime[ledcChannel] = (onTime[ledcChannel] >= 6000) ? 0 : 6000 - onTime[ledcChannel]; // Tempo desligado
    isAltMode[ledcChannel] = false; // ALT_PWM não usa duty fixo de 100%

    Serial.printf("ALT_PWM configurado para Canal %d: Duty=%d, CPM=%d, onTime=%d ms, offTime=%d ms\n", 
                  channel, duty, CPM, onTime[ledcChannel], offTime[ledcChannel]);
                  
    
    // Criar uma task para parar o canal após 2 minutos
    unsigned long stopTime = millis() + 120000; // 2 minutos em milissegundos
    xTaskCreatePinnedToCore(
        [](void* param) {
            int ledcChannel = *(int*)param;
            unsigned long stopTime = millis() + 120000;

            Serial.printf("Iniciando temporizador de 2 minutos para o canal %d\n", ledcChannel);

            while (millis() < stopTime) {
                delay(100); // Verifica a cada 100ms
            }

            // Parar o canal após 2 minutos
            Serial.printf("Desligando o canal %d após 2 minutos\n", ledcChannel);
            ledcWriteChannel(ledcChannel, 0);
            onTime[ledcChannel] = 0;
            offTime[ledcChannel] = 0;

            vTaskDelete(nullptr); // Deletar a task
        },
        "StopChannelTask",     // Nome da task
        2048,                  // Tamanho da pilha
        new int(ledcChannel),  // Parâmetro passado para a task
        1,                     // Prioridade
        nullptr,               // Handle da task
        1                      // Executar no core 1
    );
  
    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Calibration applied\"}");
        });
//
//
server.on("/MotorStop", HTTP_GET, []() {// Rota para interromper o funcionamento dos motores
    // Desliga todos os canais
    for (int channel = 0; channel < MAX_CHANNELS; channel++) {
         ledcWriteChannel(channel, 0);
                    onTime[channel] = 0;
                    offTime[channel] = 0;
                    isAltMode[channel] = false;
    }
     // dacWrite(CHANNEL_INV, 0);
     //digitalWrite(pinInv, LOW);
    // Envia a resposta de sucesso ao cliente
    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Motores parados\"}");
    // Log no monitor serial
    Serial.println("Todos os motores foram parados.");
   });
//
//
 server.on("/", HTTP_GET, []() {// Servir o arquivo index.html na rota raiz "/"
    File file = SPIFFS.open("/index.html", "r");
    server.streamFile(file, "text/html");
    file.close();
   });
//
//
 server.onNotFound([]() {// Serve arquivos estáticos (CSS, JS, imagens)
    String path = server.uri();
    File file = SPIFFS.open(path, "r");
    if (!file) {
      server.send(404, "text/plain", "404: Not Found");
      return;
    }

    String contentType;
    if (path.endsWith(".html")) contentType = "text/html";
    else if (path.endsWith(".css")) contentType = "text/css";
    else if (path.endsWith(".js")) contentType = "application/javascript";
    else if (path.endsWith(".png")) contentType = "image/png";
    else if (path.endsWith(".jpg")) contentType = "image/jpeg";
    else if (path.endsWith(".ico")) contentType = "image/x-icon";
    else contentType = "text/plain";

    server.streamFile(file, contentType);
    file.close();
   });
//
//
 server.on("/MotorTest", HTTP_GET, []() {
 
        if (!motorTestRunning) {
        motorTestRunning = true;
        intensity = 0;
        direction = 1;
        currentChannel = 0;
        lastUpdateTime = millis();
        server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Teste Iniciado\"}");
    } else {
        server.send(200, "application/json", "{\"status\":\"error\",\"message\":\"Teste já em execução\"}");
    }
  

    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Teste Finalizado\"}");
   });
//
//
 server.on("/saveConfig", HTTP_POST, []() {//Rota que recebe e atualiza configurações do servidor
    if (server.hasArg("plain")) {
        String json = server.arg("plain");
        DynamicJsonDocument doc(512); // Documento JSON para armazenar as configurações recebidas
        DeserializationError error = deserializeJson(doc, json);

        if (error) {
            server.send(400, "application/json", "{\"status\":\"invalid json\"}");
            return;
        }

        // Serial print das configurações recebidas
        Serial.println("Configurações recebidas:");
        serializeJsonPretty(doc, Serial);
        Serial.println();

        // Extraindo informações do JSON recebido
        JsonArray channels = doc["channels"];
        JsonObject connectivity = doc["connectivity"];

        // Validação básica
        if (!connectivity.containsKey("SSID") || !connectivity.containsKey("senha") || !connectivity.containsKey("ip")) {
            server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Campos de conectividade ausentes\"}");
            return;
        }

        String ssid = connectivity["SSID"].as<String>();
        String senha = connectivity["senha"].as<String>();
        String ip = connectivity["ip"].as<String>();

        if (ssid.isEmpty() || senha.isEmpty() || ip.isEmpty()) {
            server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Dados de conectividade inválidos\"}");
            return;
        }

        // Criando o JSON de configuração a ser salvo
        DynamicJsonDocument config(1024);
        config["connectivity"]["SSID"] = ssid;
        config["connectivity"]["senha"] = senha;
        config["connectivity"]["ip"] = ip;

        JsonArray savedChannels = config.createNestedArray("channels");
        for (JsonObject channel : channels) {
            JsonObject savedChannel = savedChannels.createNestedObject();
            savedChannel["name"] = channel["name"].as<String>();
            savedChannel["pin"] = channel["pin"].as<int>();
        }

        // Salvando no SPIFFS
        File file = SPIFFS.open("/config.json", FILE_WRITE);
        if (!file) {
            server.send(500, "application/json", "{\"status\":\"error\",\"message\":\"Falha ao abrir arquivo para salvar\"}");
            return;
        }

        if (serializeJson(config, file) == 0) {
            server.send(500, "application/json", "{\"status\":\"error\",\"message\":\"Falha ao gravar JSON no arquivo\"}");
            file.close();
            return;
        }
        file.close();

        // Resposta de sucesso
        server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Configuração salva com sucesso\"}");
    } else {
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Nenhum corpo JSON encontrado\"}");
    }
   });
//
//
server.on("/enviaFormulation", HTTP_POST, []() { //Rota que recebe as formulações enviadas pelo front end, processa e envia aos motores
  DynamicJsonDocument doc(512);
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  String listName = doc["list"];
  int index = doc["index"];
  String fileName = "/" + listName + ".txt";

  File file = SPIFFS.open(fileName);
  DynamicJsonDocument formulations(2048);
  deserializeJson(formulations, file);
  file.close();

  if(index < 0 || index >= formulations.size()) {
    server.send(400, "text/plain", "Índice inválido");
    return;
  }

        JsonObject selectedFormulation = formulations[index];

        saveFormulationToConfig(selectedFormulation);

        server.send(200, "text/plain", "Formulação salva no config.txt");

        Serial.println("Formulação selecionada:");
        serializeJsonPretty(selectedFormulation, Serial);



        JsonObject channels = selectedFormulation["channels"];

        for (int channelNumber = 1; channelNumber <= MAX_CHANNELS; channelNumber++) {
            String channelKey = String(channelNumber);
            if (!channels.containsKey(channelKey)) continue;

            JsonObject channel = channels[channelKey];
            int mode = channel["Mode"];

            
            dutyCycle[channelNumber - 1] = map(channel["DutyCicle"].as<int>(), 0, 100, 0, 255);
            

            int cpm = channel["CPM"].as<int>();
            int ledcChannel = channelNumber - 1;

            switch (mode) {
                case 1: // OFF
                    ledcWriteChannel(ledcChannel, 0);
                    onTime[ledcChannel] = 0;
                    offTime[ledcChannel] = 0;
                    isAltMode[ledcChannel] = false;
                    break;

                case 2: // ON
                    ledcWriteChannel(ledcChannel, 255);
                    onTime[ledcChannel] = 0;
                    offTime[ledcChannel] = 0;
                    isAltMode[ledcChannel] = false;
                    break;

                case 3: // PWM
                    ledcWriteChannel(ledcChannel, dutyCycle[ledcChannel]);
                    onTime[ledcChannel] = 0;
                    offTime[ledcChannel] = 0;
                    isAltMode[ledcChannel] = false;
                    break;

                case 4: // ALT_PWM com CPM
                    onTime[ledcChannel] = cpm * 100;
                    offTime[ledcChannel] = 6000 - onTime[ledcChannel];
                    isAltMode[ledcChannel] = false;
                    break;

               case 5: // ALT com duty fixo de 100%
                     onTime[ledcChannel] = (cpm * 100 >= 6000) ? 6000 : cpm * 100;  // Se o tempo onTime for >= 6000, fica sempre ligado
                     offTime[ledcChannel] = (onTime[ledcChannel] >= 6000) ? 0 : 6000 - onTime[ledcChannel];
                    isAltMode[ledcChannel] = true;
                   break;
              /*  case 6: //Potenciometro Digital para o inversor
                      Serial.print("duty: ");
                      Serial.println(dutyCycle[ledcChannel]);
                      dacWrite(CHANNEL_INV, dutyCycle[ledcChannel]);
                      digitalWrite(pinInv, HIGH);
                      break;
                      */
                default:
                    Serial.printf("Modo inválido para o canal %d\n", channelNumber);
                    break;
            }
        }

        server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Formulação aplicada com sucesso\"}");
    

   });
//
//
server.on("/saveFormulation", HTTP_POST, []() {
  if (!server.hasArg("plain")) {
    server.send(400, "text/plain", "Dados não recebidos");
    return;
  }

  DynamicJsonDocument requestDoc(1024);
  DeserializationError error = deserializeJson(requestDoc, server.arg("plain"));
  
  if (error) {
    server.send(400, "text/plain", "Erro no JSON: " + String(error.c_str()));
    return;
  }

  String listName = requestDoc["list"];
  bool isNew = requestDoc["isNew"];
  int originalIndex = requestDoc["originalIndex"] | -1;
  JsonObject newFormulation = requestDoc["formulation"];
  
  String fileName = "/" + listName + ".txt";
  
  File file = SPIFFS.open(fileName, "r");
  DynamicJsonDocument doc(2048);
  JsonArray formulations = doc.to<JsonArray>();
  
  if (file) {
    deserializeJson(doc, file);
    file.close();
  }

  // Adiciona ou substitui a formulação
  if (!isNew && originalIndex >= 0 && originalIndex < formulations.size()) {
    formulations[originalIndex] = newFormulation;
  } else {
    formulations.add(newFormulation);
  }

  // Mantém máximo de 3 formulações (remove a mais antiga)
  while (formulations.size() > 3) {
    formulations.remove(0);
  }

  // Salva no arquivo
  file = SPIFFS.open(fileName, "w");
  if (!file) {
    server.send(500, "text/plain", "Erro ao abrir arquivo");
    return;
  }
  
  serializeJson(formulations, file);
  file.close();

  server.send(200, "text/plain", "Formulação salva com sucesso");
 });
//
//
server.on("/deleteFormulation", HTTP_DELETE, []() {
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  if (error) {
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Erro no formato dos dados\"}");
    return;
  }

  String listName = doc["list"];
  int index = doc["index"];
  String fileName = "/" + listName + ".txt";

  File file = SPIFFS.open(fileName, "r");
  DynamicJsonDocument formulations(2048);
  deserializeJson(formulations, file);
  file.close();

  if (index < 0 || index >= formulations.size()) {
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Índice inválido\"}");
    return;
  }

  formulations.remove(index);

  file = SPIFFS.open(fileName, "w");
  serializeJson(formulations, file);
  file.close();

  server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Formulação excluída\"}");
  });
//
//
server.on("/deleteList", HTTP_DELETE, []() {
  if (!server.hasArg("plain")) {
    server.send(400, "text/plain", "Dados não recebidos");
    return;
  }

  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  if (error) {
    server.send(400, "text/plain", "Erro no JSON: " + String(error.c_str()));
    return;
  }

  String listName = doc["listName"].as<String>();
  String fileName = "/" + listName + ".txt";

  if (!SPIFFS.exists(fileName)) {
    server.send(404, "text/plain", "Arquivo não encontrado: " + fileName);
    return;
  }

  if (SPIFFS.remove(fileName)) {
    server.send(200, "text/plain", "Lista '" + listName + "' excluída!");
  } else {
    server.send(500, "text/plain", "Falha ao excluir arquivo");
  }
 });
//
//

//Inicia o Servidor
server.begin();
checaConfig();
}
//
//
void loop() {
  updatePWM();
  updateMotorTest();
  server.handleClient();
}