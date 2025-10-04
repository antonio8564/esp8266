#include <Arduino.h>
#include <ESP8266WiFi.h>    
#include <ArduinoOTA.h>
#include <WiFiManager.h> // Biblioteca WiFiManager
#include <PubSubClient.h>  // MQTT
// Configurações do broker MQTT
const char* mqtt_server = "broker.hivemq.com"; // Publico livre para qualquer um
const int mqtt_port = 1883;
const char* mqtt_topic = "teste/led"; //topico de exemplo mas pode criar outros
//const char* mqtt_server = "192.168.1.100"; // IP do PC com Mosquitto
//const char* mqtt_user = "meuusuario";
//const char* mqtt_pass = "minhasenha";
#define LED 2
// Cliente WiFi e MQTT
WiFiClient espClient;
PubSubClient client(espClient);

// Função para configurar Wi-Fi e OTA
void setupWiFiOTA() {
  WiFiManager wm;

  // Tenta conectar ao Wi-Fi salvo, se não houver, abre portal
  if (!wm.autoConnect("ESP32CAM-Config")) {
    Serial.println("Falha ao conectar e configurar o Wi-Fi");
    ESP.restart();
  }

  Serial.println("Wi-Fi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Configura OTA
  ArduinoOTA.setHostname("ESP32CAM-OTA");
  ArduinoOTA.onStart([]() { Serial.println("Iniciando OTA..."); });
  ArduinoOTA.onEnd([]() { Serial.println("\nOTA Concluída!"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progresso: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Erro[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Erro de autenticação");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Erro ao iniciar");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Erro de conexão");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Erro de recepção");
    else if (error == OTA_END_ERROR) Serial.println("Erro ao finalizar");
  });

  ArduinoOTA.begin();
}
// Função de callback MQTT
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Mensagem recebida [");
  Serial.print(topic);
  Serial.print("]: ");
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  // Controla LED interno
  if (message == "ON") digitalWrite(LED, LOW);  // acende
  else if (message == "OFF") digitalWrite(LED, HIGH); // apaga
}
// Conecta ao MQTT
void reconnectMQTT() {
  static unsigned long lastAttempt = 0;

  if (client.connected()) return;

  if (millis() - lastAttempt > 5000) { // tenta reconectar a cada 5s
    lastAttempt = millis();
    String clientId = "ESP8266Client-" + String(ESP.getChipId());
    Serial.print("Conectando ao MQTT...");
    if (client.connect(clientId.c_str())) {//(clientId.c_str(),mqtt_user, mqtt_pass)) para adicionar senha
      Serial.println("conectado!");
      client.subscribe(mqtt_topic);
    } else {
      Serial.print("falhou, rc=");
      Serial.println(client.state());
    }
  }
}

void setup() {
  Serial.begin(115200);// inicializar serial monitor
  setupWiFiOTA();  // chama a função para Wi-Fi e OTA
  client.setServer(mqtt_server, mqtt_port); // Configura cliente MQTT
  client.setCallback(callback); // Configura cliente MQTT
  pinMode(LED,OUTPUT);
}

void loop() {
  ArduinoOTA.handle(); // mantém OTA ativa
  reconnectMQTT();// mqtt
  client.loop();//mqtt

  // Publica mensagem a cada 10 segundos
  static unsigned long lastPublish = 0;
  if (millis() - lastPublish > 10000) {
    lastPublish = millis();
    if (client.connected()) {
      client.publish(mqtt_topic, "Olá do ESP8266!");
    }
  }
}
