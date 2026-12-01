/*
  SafeKitchen IoT - Firmware final
  ESP32 DevKit V1 (38 pines)

  Sensores : DHT11 (GPIO 27), LDR (GPIO 34), MQ-2 (GPIO 35), HC-SR04 (TRIG 14, ECHO 13)
  Salidas  : LED verde (25), LED rojo (26), buzzer activo (33)
  Entrada  : pulsador (32, INPUT_PULLUP) que silencia el buzzer sin apagar el LED rojo

  Cómo funciona (sin bloqueos, todo con millis()):
   - Cada 2 s mide los 4 sensores y evalúa las reglas de la Tabla 45.
   - La alarma local (LED + buzzer) depende solo de esa evaluación: funciona SIN internet.
   - Cada 3 s publica un JSON en safekitchen/brayan_maria/datos (broker HiveMQ).
   - Si cae el WiFi o MQTT, reintenta en segundo plano sin detener la alarma.

  Bibliotecas (Administrar bibliotecas):
   - "DHT sensor library" (Adafruit)  + "Adafruit Unified Sensor"
   - "PubSubClient" (Nick O'Leary)
  Placa: "ESP32 Dev Module". Monitor Serial: 115200 baudios.
  Edita WiFi y umbrales en config.h
*/
#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include "config.h"

// ---------------- Pines ----------------
#define DHT_PIN    27
#define DHT_TYPE   DHT11
#define LDR_PIN    34   // ADC1 (sirve con WiFi activo)
#define MQ2_PIN    35   // ADC1
#define TRIG_PIN   14
#define ECHO_PIN   13
#define LED_VERDE  25
#define LED_ROJO   26
#define BUZZER_PIN 33
#define BOTON_PIN  32

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient client(espClient);

// ---------------- Últimas lecturas ----------------
float ultTemp = NAN;
float ultHum  = NAN;
int   ultLuz  = 0;
int   ultGas  = 0;
float ultDist = -1;          // -1 = sin eco
bool  hayDatos = false;

// ---------------- Estado de alertas ----------------
bool tempAlta   = false;
bool gasAlerta  = false;
bool inmovil    = false;
bool luzBaja    = false;
bool presente   = false;
bool calentando = true;
bool alertaActiva    = false;
bool alarmaSilenciada = false;

float distAnterior = -1;
unsigned long inicioInmovil = 0;   // 0 = no hay inmovilidad en curso
unsigned long inmovilSeg = 0;

// ---------------- Temporizadores ----------------
unsigned long ultimoMuestreo = 0;
unsigned long ultimoEnvio = 0;
unsigned long ultimoIntentoWiFi = 0;
unsigned long ultimoIntentoMQTT = 0;
unsigned long ultimoBuzzer = 0;
bool buzzerEstado = false;
bool wifiAvisado = false;
bool primeraMedicion = true;

// ============================================================
//  Sensores
// ============================================================
int leerAnalogico(int pin) {           // promedio de 10 lecturas: menos ruido
  long suma = 0;
  for (int i = 0; i < 10; i++) {
    suma += analogRead(pin);
    delayMicroseconds(200);
  }
  return (int)(suma / 10);
}

float medirDistanciaCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);   // máx. 30 ms (~5 m)
  if (duracion == 0) return -1;                      // sin eco
  return duracion * 0.0343f / 2.0f;
}

// ============================================================
//  Lectura + reglas de alerta (Tabla 45)
// ============================================================
void medirYEvaluar(unsigned long ahora) {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int luz = leerAnalogico(LDR_PIN);
  int gas = leerAnalogico(MQ2_PIN);
  float dist = medirDistanciaCm();

  bool alerta = false;

  // --- Temperatura (RF-02) ---
  bool dhtOk = !(isnan(t) || isnan(h));
  if (dhtOk) {
    tempAlta = (t > TEMP_MAX_C);
    if (tempAlta) alerta = true;
  } else {
    tempAlta = false;
    Serial.println(F("[ERROR] DHT11 sin lectura valida (se publica null)"));
  }

  // --- Luz (RF-03): solo aviso ---
  luzBaja = (luz < LUZ_MIN);

  // --- Gas y humo (RF-01): se ignora durante el calentamiento ---
  calentando = (ahora < CALENTAMIENTO_MS);
  if (calentando) {
    gasAlerta = false;
  } else {
    gasAlerta = (gas > GAS_MAX);
    if (gasAlerta) alerta = true;
  }

  // --- Presencia e inmovilidad (RF-04) ---
  if (dist < 0) {                       // sin eco: reinicia el conteo
    presente = false;
    inmovil = false;
    inicioInmovil = 0;
    inmovilSeg = 0;
    distAnterior = -1;
  } else {
    presente = (dist < DIST_PRESENCIA_CM);
    bool quieto = (distAnterior >= 0) && (fabs(dist - distAnterior) <= DIST_VARIACION_CM);
    if (presente && quieto) {
      if (inicioInmovil == 0) inicioInmovil = ahora;
      inmovilSeg = (ahora - inicioInmovil) / 1000UL;
      inmovil = ((ahora - inicioInmovil) >= INMOVIL_MS);
      if (inmovil) alerta = true;
    } else {
      inicioInmovil = 0;
      inmovilSeg = 0;
      inmovil = false;
    }
    distAnterior = dist;
  }

  // Si ya no hay alerta, el silenciador se reinicia
  if (!alerta) alarmaSilenciada = false;
  alertaActiva = alerta;

  ultTemp = dhtOk ? t : NAN;
  ultHum  = dhtOk ? h : NAN;
  ultLuz = luz;
  ultGas = gas;
  ultDist = dist;
  hayDatos = true;

  // --- Monitor Serial ---
  Serial.println(F("------------------------------------------"));
  Serial.print(F("Temp: ")); if (dhtOk) { Serial.print(t, 1); Serial.print(F(" C")); } else Serial.print(F("--"));
  Serial.print(F(" | Hum: ")); if (dhtOk) { Serial.print(h, 0); Serial.print(F(" %")); } else Serial.print(F("--"));
  Serial.print(F(" | Luz: ")); Serial.print(luz);
  Serial.print(F(" | Gas: ")); Serial.print(gas); if (calentando) Serial.print(F(" (calentando)"));
  Serial.print(F(" | Dist: ")); if (dist < 0) Serial.println(F("sin eco")); else { Serial.print(dist, 1); Serial.println(F(" cm")); }
  if (alerta) {
    Serial.print(F("[ALERTA]"));
    if (tempAlta)  Serial.print(F(" temperatura alta"));
    if (gasAlerta) Serial.print(F(" gas/humo"));
    if (inmovil)   Serial.print(F(" posible inmovilidad"));
    if (alarmaSilenciada) Serial.print(F(" (buzzer silenciado)"));
    Serial.println();
  } else {
    Serial.println(F("[OK] Todo en rango normal"));
  }
  if (luzBaja) Serial.println(F("[AVISO] Poca luz en la cocina"));
}

// ============================================================
//  Salidas locales (no dependen de la red)
// ============================================================
void actualizarSalidas(unsigned long ahora) {
  if (alertaActiva) {
    digitalWrite(LED_ROJO, HIGH);
    digitalWrite(LED_VERDE, LOW);
    if (alarmaSilenciada) {
      buzzerEstado = false;
      digitalWrite(BUZZER_PIN, LOW);
    } else if (ahora - ultimoBuzzer >= BUZZER_MS) {
      ultimoBuzzer = ahora;
      buzzerEstado = !buzzerEstado;
      digitalWrite(BUZZER_PIN, buzzerEstado ? HIGH : LOW);
    }
  } else {
    digitalWrite(LED_VERDE, HIGH);
    digitalWrite(LED_ROJO, LOW);
    buzzerEstado = false;
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void manejarBoton() {
  // INPUT_PULLUP: presionado = LOW
  if (digitalRead(BOTON_PIN) == LOW && alertaActiva && !alarmaSilenciada) {
    alarmaSilenciada = true;
    Serial.println(F("-> PULSADOR: alarma sonora silenciada (el LED rojo sigue encendido)"));
  }
}

// Comando remoto desde el dashboard o el celular. Solo se acepta "silenciar":
// apaga el buzzer de la alerta en curso (el LED rojo sigue). No se puede apagar la alarma ni cambiar umbrales.
void alRecibirComando(char* topic, byte* payload, unsigned int len) {
  String cmd;
  for (unsigned int i = 0; i < len && i < 20; i++) cmd += (char)payload[i];
  cmd.trim(); cmd.toLowerCase();
  if (cmd == "silenciar" && alertaActiva && !alarmaSilenciada) {
    alarmaSilenciada = true;
    Serial.println(F("-> COMANDO REMOTO: alarma sonora silenciada (el LED rojo sigue encendido)"));
  }
}

// ============================================================
//  Red: WiFi + MQTT (con reintentos que no bloquean)
// ============================================================
void publicarDatos() {
  char t[12], h[12], d[12];
  if (isnan(ultTemp)) strcpy(t, "null"); else snprintf(t, sizeof(t), "%.1f", ultTemp);
  if (isnan(ultHum))  strcpy(h, "null"); else snprintf(h, sizeof(h), "%.1f", ultHum);
  if (ultDist < 0)    strcpy(d, "null"); else snprintf(d, sizeof(d), "%.1f", ultDist);

  char buf[420];
  snprintf(buf, sizeof(buf),
    "{\"temp\":%s,\"hum\":%s,\"luz\":%d,\"gas\":%d,\"dist\":%s,"
    "\"alerta\":%d,\"tempAlta\":%d,\"gasAlerta\":%d,\"inmovil\":%d,"
    "\"silenciada\":%d,\"luzBaja\":%d,\"pres\":%d,\"inmovS\":%lu,"
    "\"calent\":%d,\"rssi\":%d,\"up\":%lu}",
    t, h, ultLuz, ultGas, d,
    alertaActiva, tempAlta, gasAlerta, inmovil,
    alarmaSilenciada, luzBaja, presente, inmovilSeg,
    calentando, WiFi.RSSI(), millis() / 1000UL);

  if (client.publish(TOPIC_DATOS, buf)) {
    Serial.print(F("[MQTT] Publicado: ")); Serial.println(buf);
  } else {
    Serial.println(F("[MQTT] Fallo al publicar"));
  }
}

// ============================================================
//  Avisos al celular (ntfy.sh). Solo se envian al INICIAR cada episodio.
// ============================================================
bool pTemp = false, pGas = false, pInm = false, pLuz = false;   // ya avisado
unsigned long ultimoPush = 0;

bool enviarPush(const char* titulo, const String& msg, const char* prioridad, const char* tags) {
  WiFiClientSecure seguro;
  seguro.setInsecure();                      // solo publica un aviso; no hay datos privados
  seguro.setTimeout(3);
  HTTPClient http;
  http.setTimeout(3000);
  String url = String("https://ntfy.sh/") + NTFY_TOPIC;
  if (!http.begin(seguro, url)) return false;
  http.addHeader("Title", titulo);
  http.addHeader("Priority", prioridad);
  http.addHeader("Tags", tags);
  if (strlen(DASHBOARD_URL) > 0) http.addHeader("Click", DASHBOARD_URL);
  int codigo = http.POST(msg);
  http.end();
  Serial.print(F("[PUSH] ")); Serial.print(titulo);
  Serial.print(F(" -> HTTP ")); Serial.println(codigo);
  return codigo >= 200 && codigo < 300;
}

void avisosPush(unsigned long ahora) {
  if (strlen(NTFY_TOPIC) == 0) return;
  if (!tempAlta) pTemp = false;              // al normalizarse se re-arma
  if (!gasAlerta) pGas = false;
  if (!inmovil) pInm = false;
  if (!luzBaja) pLuz = false;
  if (ultimoPush != 0 && (ahora - ultimoPush < NTFY_ESPERA_MS)) return;

  bool ok = false;
  if (gasAlerta && !pGas) {
    ok = enviarPush("SafeKitchen: gas o humo", "Gas/humo detectado en la cocina (MQ-2: " + String(ultGas) + "). Ventila y cierra la llave del gas.", "urgent", "rotating_light,fire");
    if (ok) pGas = true;
  } else if (tempAlta && !pTemp) {
    ok = enviarPush("SafeKitchen: temperatura alta", "La cocina esta en " + String(ultTemp, 1) + " C (limite " + String(TEMP_MAX_C, 0) + " C).", "high", "warning");
    if (ok) pTemp = true;
  } else if (inmovil && !pInm) {
    ok = enviarPush("SafeKitchen: posible inmovilidad", "Hay una persona quieta frente a la estufa hace " + String(inmovilSeg) + " s. Revisa que este bien.", "high", "rotating_light");
    if (ok) pInm = true;
  } else if (luzBaja && !pLuz) {
    ok = enviarPush("SafeKitchen: poca luz", "La iluminacion de la cocina esta baja (LDR: " + String(ultLuz) + ").", "default", "bulb");
    if (ok) pLuz = true;
  }
  ultimoPush = ahora;                        // aunque falle, no reintenta hasta pasar la espera
}

void manejarRed(unsigned long ahora) {
  if (WiFi.status() != WL_CONNECTED) {
    wifiAvisado = false;
    if (ahora - ultimoIntentoWiFi >= 10000UL) {
      ultimoIntentoWiFi = ahora;
      Serial.println(F("[WiFi] Intentando conectar..."));
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
    return;                                  // sin WiFi: la alarma local sigue
  }

  if (!wifiAvisado) {
    wifiAvisado = true;
    Serial.print(F("[WiFi] Conectado. IP: ")); Serial.print(WiFi.localIP());
    Serial.print(F(" | RSSI: ")); Serial.print(WiFi.RSSI()); Serial.println(F(" dBm"));
  }

  avisosPush(ahora);                         // funciona aunque el broker MQTT falle

  if (!client.connected()) {
    if (ahora - ultimoIntentoMQTT >= 5000UL) {
      ultimoIntentoMQTT = ahora;
      String cid = "SafeKitchen_bm_" + String((uint32_t)ESP.getEfuseMac(), HEX);
      Serial.print(F("[MQTT] Conectando a ")); Serial.println(MQTT_SERVER);
      // Last Will: si el ESP32 se cae, el broker publica "offline"
      if (client.connect(cid.c_str(), NULL, NULL, TOPIC_ESTADO, 1, true, "offline")) {
        client.publish(TOPIC_ESTADO, "online", true);
        client.subscribe(TOPIC_CMD);
        Serial.println(F("[MQTT] Conectado"));
      } else {
        Serial.print(F("[MQTT] Fallo, codigo ")); Serial.println(client.state());
      }
    }
    return;
  }

  client.loop();
  if (hayDatos && (ahora - ultimoEnvio >= ENVIO_MS)) {
    ultimoEnvio = ahora;
    publicarDatos();
  }
}

// ============================================================
//  setup / loop
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BOTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  Serial.println();
  Serial.println(F("=== SafeKitchen IoT - firmware final ==="));
  Serial.println(F("El MQ-2 se ignora durante los primeros 30 s (calentamiento)."));

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);          // no espera: la alarma local arranca ya
  ultimoIntentoWiFi = millis();

  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(alRecibirComando);
  client.setBufferSize(512);
  client.setKeepAlive(30);
}

void loop() {
  unsigned long ahora = millis();

  manejarBoton();

  if (primeraMedicion || (ahora - ultimoMuestreo >= MUESTREO_MS)) {
    primeraMedicion = false;
    ultimoMuestreo = ahora;
    medirYEvaluar(ahora);
  }

  actualizarSalidas(ahora);
  manejarRed(ahora);
}
