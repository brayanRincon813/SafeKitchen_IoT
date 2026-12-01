// ============================================================
//  SafeKitchen IoT - configuración (edita SOLO este archivo)
//  No subas este archivo a GitHub: contiene la clave del WiFi.
// ============================================================
#pragma once

// ---------- WiFi (solo 2,4 GHz) ----------
#define WIFI_SSID  "NOMBRE_DE_LA_RED"
#define WIFI_PASS  "CLAVE_DE_LA_RED"

// ---------- MQTT (broker público HiveMQ, como en tu informe) ----------
#define MQTT_SERVER  "broker.hivemq.com"
#define MQTT_PORT    1883
#define TOPIC_DATOS  "safekitchen/brayan_maria/datos"
#define TOPIC_ESTADO "safekitchen/brayan_maria/estado"
#define TOPIC_CMD    "safekitchen/brayan_maria/cmd"      // comandos remotos: "silenciar"

// ---------- Avisos al celular con ntfy.sh (gratis, sin cuenta) ----------
// 1) Instala la app "ntfy" (Android / iPhone)  2) Toca "+" y suscribete a este tema
// 3) Cambia el tema por uno solo tuyo (cualquiera que lo conozca puede leer los avisos)
// Deja "" para desactivar los avisos.
#define NTFY_TOPIC      "safekitchen-brayan-maria-x7k2"
#define NTFY_ESPERA_MS  20000UL   // minimo entre un aviso y otro
// Direccion de tu dashboard en la nube: al tocar el aviso en el celular se abre. Deja "" si no tienes.
#define DASHBOARD_URL   ""

// ---------- Umbrales de alerta (Tabla 45 del informe) ----------
#define TEMP_MAX_C        28.0   // temp > 28 °C            -> alerta
#define GAS_MAX           1800   // MQ-2 > 1800             -> alerta (tras calentamiento)
#define LUZ_MIN           500    // LDR < 500               -> aviso (no activa alarma)
#define DIST_PRESENCIA_CM 100    // distancia < 100 cm      -> hay persona frente a la estufa
#define DIST_VARIACION_CM 3      // variación <= 3 cm       -> se considera quieta
#define INMOVIL_MS        30000UL // quieta >= 30 s          -> posible inmovilidad/caída
#define CALENTAMIENTO_MS  30000UL // el MQ-2 se ignora durante los primeros 30 s

// ---------- Tiempos ----------
#define MUESTREO_MS   2000UL   // lee sensores cada 2 s
#define ENVIO_MS      3000UL   // publica cada 3 s
#define BUZZER_MS     200UL    // buzzer intermitente cada 200 ms durante la alerta
