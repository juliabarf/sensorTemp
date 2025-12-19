/*
 * Placa instalada ESP8266 BY ESP8266 COMMUNITY VERSÃO 3.1.2
 * ESP-MAIL-CLIENT BY Mobizt VERSÃO 3.1.10
 * Integrado com sensor DHT11 para alerta de temperatura > 24°C
 * Revisado para corrigir erro de Session_Config não atribuído
 */

#include <Arduino.h>
#if defined(ESP32) || defined(ARDUINO_RASPBERRY_PI_PICO_W)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

#include <ESP_Mail_Client.h>
#include "DHT.h"

#define WIFI_SSID "PRESAL"
#define WIFI_PASSWORD "lagesed2009"

/** Configurações SMTP */
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT esp_mail_smtp_port_587
#define AUTHOR_EMAIL "juliabarbosa068@gmail.com"
#define AUTHOR_PASSWORD "ibtq iyca icba hsla"
#define RECIPIENT_EMAIL "luiz.migueldovalle@gmail.com"

/** Configurações DHT */
#define DHTPIN 27
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
SMTPSession smtp;

/* Declarar Session_Config globalmente para acessá-la no loop() */
Session_Config config;

/* Callback para status do e-mail */
void smtpCallback(SMTP_Status status);

/* Variável para controlar envio de e-mail (evita spam) */
bool emailEnviado = false;

void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("Iniciando leitura do sensor DHT11 e configuração de e-mail...");

  // Conectar WiFi
#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  WiFiMulti multi;
  multi.addAP(WIFI_SSID, WIFI_PASSWORD);
  multi.run();
#else
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#endif

  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Conectado com IP: ");
  Serial.println(WiFi.localIP());

  /* Configurar reconexão de rede */
  MailClient.networkReconnect(true);

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  MailClient.clearAP();
  MailClient.addAP(WIFI_SSID, WIFI_PASSWORD);
#endif

  /* Debug e callback */
  smtp.debug(1);
  smtp.callback(smtpCallback);

  /* Configurar sessão SMTP (agora global) */
  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;
  config.login.email = AUTHOR_EMAIL;
  config.login.password = AUTHOR_PASSWORD;
  config.login.user_domain = F("mydomain.net");

  /* NTP para timestamp */
  config.time.ntp_server = F("pool.ntp.org,time.nist.gov");
  config.time.gmt_offset = 3;
  config.time.day_light_offset = 0;

  /* Conectar ao servidor SMTP */
  if (!smtp.connect(&config)) {
    ESP_MAIL_PRINTF("Erro de conexão, Código: %d, Erro: %d, Razão: %s", smtp.statusCode(), smtp.errorCode(), smtp.errorReason().c_str());
    return;
  }

  if (!smtp.isLoggedIn()) {
    Serial.println("Não logado ainda.");
  } else {
    Serial.println("Logado com sucesso.");
  }
}

void loop() {
  // Ler sensor
  float umidade = dht.readHumidity();
  float temperatura = dht.readTemperature();

  if (isnan(umidade) || isnan(temperatura)) {
    Serial.println("Erro ao ler o sensor DHT11!");
    delay(2000);
    return;
  }

  Serial.print("Umidade: ");
  Serial.print(umidade);
  Serial.print("%  |  Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" °C");

  // Verificar se temperatura > 24
  if (temperatura > 24) {
    if (!emailEnviado) {
      // Verificar se a sessão SMTP está conectada; se não, reconectar
      if (!smtp.connected()) {
        Serial.println("Sessão SMTP desconectada. Reconectando...");
        if (!smtp.connect(&config)) {
          ESP_MAIL_PRINTF("Erro ao reconectar, Código: %d, Erro: %d, Razão: %s", smtp.statusCode(), smtp.errorCode(), smtp.errorReason().c_str());
          delay(2000);
          return;
        }
      }

      // Preparar e enviar e-mail
      SMTP_Message message;
      message.sender.name = F("Monitoramento de Temperatura");
      message.sender.email = AUTHOR_EMAIL;
      message.subject = F("Alerta de Temperatura");
      message.addRecipient(F("Destinatário"), RECIPIENT_EMAIL);

      // Corpo do e-mail com temperatura atual
      String textMsg = "A temperatura ultrapassou 24°C. Valor atual: " + String(temperatura, 1) + "°C.";
      message.text.content = textMsg;
      message.text.charSet = F("us-ascii");
      message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;
      message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_high; // Prioridade alta para alerta

      // Enviar e-mail
      if (!MailClient.sendMail(&smtp, &message)) {
        ESP_MAIL_PRINTF("Erro ao enviar e-mail, Código: %d, Erro: %d, Razão: %s", smtp.statusCode(), smtp.errorCode(), smtp.errorReason().c_str());
      } else {
        Serial.println("E-mail de alerta enviado!");
        emailEnviado = true; // Marcar como enviado
      }
    }
  } else {
    // Resetar flag se temperatura voltar ao normal
    if (emailEnviado) {
      emailEnviado = false;
      Serial.println("Temperatura voltou ao normal. Flag de e-mail resetada.");
    }
  }

  delay(2000); // Aguardar 2 segundos antes da próxima leitura
}

/* Callback para status do e-mail */
void smtpCallback(SMTP_Status status) {
  Serial.println(status.info());
  if (status.success()) {
    Serial.println("----------------");
    ESP_MAIL_PRINTF("Mensagens enviadas com sucesso: %d\n", status.completedCount());
    ESP_MAIL_PRINTF("Mensagens falhadas: %d\n", status.failedCount());
    Serial.println("----------------\n");
    smtp.sendingResult.clear();
  }
}
