# SafeKitchen IoT · Firmware final del ESP32

Carpeta del sketch: `SafeKitchen_Final/` (ábrela en Arduino IDE con `SafeKitchen_Final.ino`; `config.h` se abre sola como pestaña).

## 1. Preparar Arduino IDE (una sola vez)
1. Placa: **ESP32 Dev Module** (Herramientas → Placa → esp32).
2. Bibliotecas (Herramientas → Administrar bibliotecas):
   - **DHT sensor library** (Adafruit) y, si lo pide, **Adafruit Unified Sensor**
   - **PubSubClient** (Nick O'Leary)
3. Abre `config.h` y cambia `WIFI_SSID` y `WIFI_PASS` por los de tu red (**solo 2,4 GHz**, el ESP32 no se conecta a 5 GHz).
4. Sube el sketch y abre el **Monitor Serial a 115200 baudios**.

## 2. Qué debes ver
| Momento | Resultado |
|---|---|
| Al encender | LED verde encendido (estado normal). Mensaje `=== SafeKitchen IoT - firmware final ===` |
| A los pocos segundos | `[WiFi] Conectado. IP: ...` y `[MQTT] Conectado` |
| Cada 2 s | Línea con Temp, Hum, Luz, Gas, Dist y `[OK] Todo en rango normal` |
| Cada 3 s | `[MQTT] Publicado: {"temp":...}` |
| Primeros 30 s | El gas aparece como `(calentando)` y no dispara alerta |

## 3. Pruebas rápidas de cada regla (Tabla 45)
| Para probar | Qué hacer | Resultado esperado |
|---|---|---|
| Temperatura alta (> 28 °C) | Acerca un encendedor apagado o tu mano tibia al DHT11 (sin quemarlo) | `[ALERTA] temperatura alta`, LED rojo + buzzer intermitente |
| Gas / humo (> 1800) | Pasados los 30 s, acerca el gas de un encendedor SIN encender (ventilado) | `[ALERTA] gas/humo` |
| Poca luz (< 500) | Tapa el LDR con la mano | `[AVISO] Poca luz` (solo aviso, no suena) |
| Inmovilidad | Quédate quieto a menos de 100 cm del HC-SR04 por 30 s | `[ALERTA] posible inmovilidad` |
| Silenciar | Durante una alerta, presiona el pulsador | Buzzer se calla, LED rojo sigue encendido |
| Sin internet | Apaga el router o cambia la clave de WiFi | La alarma local sigue funcionando; reintenta la conexión cada 10 s |

## 4. Ver los datos publicados (opcional, sin dashboard)
1. Entra a **hivemq.com/demos/websocket-client** (HiveMQ Web Client) y conecta al broker público (`broker.hivemq.com`).
2. Suscríbete a `safekitchen/brayan_maria/#`.
3. Verás el JSON de `.../datos` cada 3 s y `online`/`offline` en `.../estado`.

## 5. Mensaje JSON (campos)
Los de la Tabla 43 del informe (`temp, hum, luz, gas, dist, alerta, tempAlta, gasAlerta, inmovil, silenciada, up`) y cuatro extras para el dashboard:

| Campo extra | Significado |
|---|---|
| `luzBaja` | 1 si la luz está bajo el umbral (aviso) |
| `pres` | 1 si hay alguien a menos de 100 cm |
| `inmovS` | segundos que lleva quieta la persona |
| `calent` | 1 mientras el MQ-2 está calentando |
| `rssi` | intensidad de señal WiFi en dBm |

## 6. Ajustes sin tocar el código
Todos los umbrales y tiempos están en `config.h` (temperatura, gas, luz, distancias, 30 s de inmovilidad, etc.).
Si el MQ-2 alerta en aire limpio o nunca alerta, ajusta `GAS_MAX` mirando el valor que imprime el Monitor Serial (recomendación del informe: RNF-04, calibración por software).

> Nota: el broker HiveMQ es público. Cualquiera que conozca el tópico puede leer los datos. Para la sustentación está bien; para una versión real usa autenticación.
