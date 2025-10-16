#include "DHT.h"
#include <string>

#define DHTPIN 14
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() 
  Serial.begin(115200);
  dht.begin();
  Serial.println("Iniciando leitura do sensor DHT11...");
}

String leSensor() {
  float umidade = dht.readHumidity();
  float temperatura = dht.readTemperature();

  // Verifica se houve erro de leitura
  if (isnan(umidade) || isnan(temperatura)) {
    return "Erro ao ler o sensor DHT11!";
  }

  Serial.print("Umidade: ");
  Serial.print(umidade);
  Serial.print("%  |  Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" °C");

  // Retorna mensagem apenas se temperatura > 24
  if (temperatura > 24) {
    return "passou de 24";
  }

  // Caso contrário, retorna vazio
  return "";
}

void loop() {
  String mensagem = leSensor();

  // Só imprime se houver mensagem
  if (mensagem != "") {
    Serial.println(mensagem);
  }

  delay(2000);
}
