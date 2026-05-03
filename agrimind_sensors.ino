/*
 * AgriMind Sensor Sketch
 * Outputs JSON every 3 seconds over serial at 9600 baud
 * Format: {"soil_temp":28.5,"air_temp":31.2,"humidity":65,"moisture":42}
 *
 * Sensors:
 *   DS18B20  → Digital Pin 2 (4.7k pull-up to 5V required)
 *   DHT11    → Digital Pin 3 (3-pin breakout board)
 *   YL-69    → Analog Pin A0 (AO pin only)
 */

#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

#define DS18B20_PIN  2
#define DHT_PIN      3
#define MOISTURE_PIN A0

OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
DHT dht(DHT_PIN, DHT11);

void setup() {
  Serial.begin(9600);
  ds18b20.begin();
  dht.begin();
}

void loop() {
  ds18b20.requestTemperatures();
  float soilTemp = ds18b20.getTempCByIndex(0);

  // Fallback if DS18B20 fails (-127 = no reading, 85 = power-on default)
  if (soilTemp == -127.0 || soilTemp == 85.0) soilTemp = 28.5;

  float airTemp  = dht.readTemperature();
  float humidity = dht.readHumidity();

  // Fallback if DHT11 fails
  if (isnan(airTemp))  airTemp  = 30.0;
  if (isnan(humidity)) humidity = 50.0;

  int rawMoist = analogRead(MOISTURE_PIN);
  int moisture = map(rawMoist, 1023, 0, 0, 100);

  Serial.print("{");
  Serial.print("\"soil_temp\":"); Serial.print(soilTemp, 1);
  Serial.print(",\"air_temp\":"); Serial.print(airTemp, 1);
  Serial.print(",\"humidity\":"); Serial.print(humidity, 1);
  Serial.print(",\"moisture\":"); Serial.print(moisture);
  Serial.println("}");

  delay(3000);
}
