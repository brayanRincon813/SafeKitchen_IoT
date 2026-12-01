/*
  SafeKitchen IoT - Prueba de hardware (montaje)
  ESP32 DevKit V1 (38 pines)

  Sirve para comprobar el cableado ANTES de cargar el programa final:
    1) Al iniciar: enciende LED verde, LED rojo y suena el buzzer (prueba de actuadores).
    2) Cada 2 s imprime en el Monitor Serial (115200 baudios):
       temperatura, humedad, luz (LDR), gas (MQ-2) y distancia (HC-SR04).
    3) Pulsador: mientras lo mantienes presionado suena el buzzer y se enciende el LED rojo.

  Libreria necesaria (Administrar bibliotecas): "DHT sensor library" de Adafruit
  (acepta instalar tambien "Adafruit Unified Sensor").
*/
#include <DHT.h>

#define DHT_PIN    27
#define LDR_PIN    34   // ADC1, solo entrada
#define MQ2_PIN    35   // ADC1, solo entrada
#define TRIG_PIN   14
#define ECHO_PIN   13
#define LED_VERDE  25
#define LED_ROJO   26
#define BUZZER     33
#define BOTON      32   // INPUT_PULLUP: presionado = LOW

DHT dht(DHT_PIN, DHT11);
unsigned long ultimoMuestreo = 0;

float medirDistanciaCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);  // maximo 30 ms
  if (duracion == 0) return -1;                    // sin eco
  return duracion * 0.0343 / 2.0;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BOTON, INPUT_PULLUP);
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(BUZZER, LOW);
  dht.begin();

  Serial.println();
  Serial.println(F("=== SafeKitchen IoT: prueba de hardware ==="));
  Serial.println(F("Probando actuadores..."));
  digitalWrite(LED_VERDE, HIGH); Serial.println(F(" LED verde ON"));  delay(700); digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_ROJO, HIGH);  Serial.println(F(" LED rojo ON"));   delay(700); digitalWrite(LED_ROJO, LOW);
  digitalWrite(BUZZER, HIGH);    Serial.println(F(" Buzzer ON"));    delay(300); digitalWrite(BUZZER, LOW);
  Serial.println(F("Actuadores listos. Leyendo sensores cada 2 s..."));
  Serial.println(F("(El MQ-2 necesita unos minutos de calentamiento para estabilizar)"));
}

void loop() {
  // Pulsador: prueba de entrada
  if (digitalRead(BOTON) == LOW) {
    digitalWrite(LED_ROJO, HIGH);
    digitalWrite(BUZZER, HIGH);
  } else {
    digitalWrite(LED_ROJO, LOW);
    digitalWrite(BUZZER, LOW);
  }

  if (millis() - ultimoMuestreo >= 2000) {
    ultimoMuestreo = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();
    int luz = analogRead(LDR_PIN);   // 0..4095
    int gas = analogRead(MQ2_PIN);   // 0..4095
    float d = medirDistanciaCm();

    Serial.println(F("------------------------------"));
    if (isnan(t) || isnan(h)) {
      Serial.println(F("DHT11 : ERROR (revisa DATA en GPIO 27, VCC 3V3 y GND)"));
    } else {
      Serial.print(F("DHT11 : ")); Serial.print(t, 1); Serial.print(F(" C  |  "));
      Serial.print(h, 0); Serial.println(F(" %"));
    }
    Serial.print(F("LDR   : ")); Serial.println(luz);
    Serial.print(F("MQ-2  : ")); Serial.println(gas);
    if (d < 0) {
      Serial.println(F("HC-SR04: sin eco (revisa TRIG 14, ECHO 13, divisor y 5V)"));
    } else {
      Serial.print(F("HC-SR04: ")); Serial.print(d, 1); Serial.println(F(" cm"));
    }
  }
  delay(20);
}
