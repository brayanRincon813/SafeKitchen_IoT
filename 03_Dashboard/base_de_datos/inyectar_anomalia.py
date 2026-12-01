#!/usr/bin/env python3
"""
SafeKitchen IoT - inyectar una anomalia por MQTT (como el script de la semana 15).

Publica ~25 lecturas con la temperatura subiendo de golpe. Cada mensaje lleva "fuente":"inyectado",
asi el dashboard y la base de datos lo marcan como inyectado (nunca como real).
El dashboard abierto en modo "En vivo" mostrara la alerta de temperatura y la de umbral dinamico.

  pip install paho-mqtt
  python inyectar_anomalia.py                 # pico de 31 C
  python inyectar_anomalia.py --pico 33 --base 25
"""
import argparse, json, random, time

BROKER, PUERTO, TOPIC = "broker.hivemq.com", 1883, "safekitchen/brayan_maria/datos"
LIMITE_C = 28.0

def mensaje(i, n, base, pico):
    f = i / 7 if i <= 7 else 1 if i <= 17 else max(0, (n - i) / (n - 17))
    t = base + (pico - base) * f + random.uniform(-.1, .1)
    alta = t > LIMITE_C
    return {"temp": round(t, 1), "hum": 60, "luz": 2300, "gas": 650, "dist": 235.0, "alerta": int(alta),
            "tempAlta": int(alta), "gasAlerta": 0, "inmovil": 0, "silenciada": 0, "luzBaja": 0, "pres": 0,
            "inmovS": 0, "calent": 0, "rssi": -55, "up": 1000 + i, "fuente": "inyectado"}

if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("--base", type=float, default=25.0)
    ap.add_argument("--pico", type=float, default=31.0); ap.add_argument("--n", type=int, default=26)
    a = ap.parse_args()
    try:
        import paho.mqtt.client as mqtt
    except ImportError:
        raise SystemExit("Falta la libreria. Ejecuta:  pip install paho-mqtt")
    try: cli = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    except AttributeError: cli = mqtt.Client()
    cli.connect(BROKER, PUERTO, 30); cli.loop_start()
    print(f"Inyectando anomalia: {a.base} C -> {a.pico} C ({a.n} lecturas, 1 por segundo)")
    for i in range(1, a.n + 1):
        m = mensaje(i, a.n, a.base, a.pico); cli.publish(TOPIC, json.dumps(m)); print(i, m["temp"], "C"); time.sleep(1)
    cli.loop_stop(); print("Listo.")
