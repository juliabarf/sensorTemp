#include "DHT.h"

#define DHTPIN 4       // Pino conectado ao pino de dados do DHT11
#define DHTTYPE DHT11  // Definindo o tipo do sensor

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();
  Serial.println("Teste do sensor DHT11 com ESP32");
}

void loop() {
  float temperatura = dht.readTemperature();

  // Verifica se a leitura falhou
  if (isnan(temperatura)) {
    Serial.println("Falha na leitura do sensor DHT11!");
    delay(2000);
    return;
  }

  Serial.print("Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" °C");


  delay(2000); // Espera 2 segundos entre as leituras
}
