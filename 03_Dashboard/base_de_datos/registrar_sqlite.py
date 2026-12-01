#!/usr/bin/env python3
"""
SafeKitchen IoT - registrador MQTT -> SQLite

Escucha los datos que publica el ESP32 y los guarda en una base de datos SQLite
(archivo safekitchen.db, junto a este script). Funciona en cualquier computador con Python 3.

  Instalar (una vez):      pip install paho-mqtt
  Guardar datos:           python registrar_sqlite.py
  Ver un resumen:          python registrar_sqlite.py --resumen
  Exportar a CSV:          python registrar_sqlite.py --csv lecturas.csv
  Respaldo para el panel:  python registrar_sqlite.py --json respaldo.json   (se importa en Ajustes del dashboard)

Deja la ventana abierta mientras quieras registrar. Si la cierras, solo se pierde lo que pase mientras esta cerrada.
"""
import argparse, csv, json, sqlite3, sys, time
from datetime import datetime
from pathlib import Path

BROKER, PUERTO = "broker.hivemq.com", 1883
TOPIC_BASE = "safekitchen/brayan_maria"          # igual que en config.h
DB = Path(__file__).with_name("safekitchen.db")
UMBRAL = {"temp": 28.0, "gas": 1800, "inmovil": 30, "luz": 500}   # Tabla 45 del informe

ESQUEMA = """
CREATE TABLE IF NOT EXISTS lecturas(
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ts INTEGER NOT NULL,            -- milisegundos desde 1970 (UTC)
  fecha TEXT NOT NULL,            -- fecha y hora local legible
  temp REAL, hum REAL, luz INTEGER, gas INTEGER, dist REAL,
  alerta INTEGER, temp_alta INTEGER, gas_alerta INTEGER, inmovil INTEGER,
  silenciada INTEGER, luz_baja INTEGER, calentando INTEGER,
  uptime_s INTEGER, rssi INTEGER,
  fuente TEXT NOT NULL DEFAULT 'real');
CREATE INDEX IF NOT EXISTS idx_lecturas_ts ON lecturas(ts);
CREATE TABLE IF NOT EXISTS alertas(
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  tipo TEXT NOT NULL,             -- temp | gas | inmovil | luz
  inicio INTEGER NOT NULL, fin INTEGER,
  valor_max REAL, umbral REAL,
  fuente TEXT NOT NULL DEFAULT 'real');
CREATE TABLE IF NOT EXISTS estado(
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ts INTEGER NOT NULL, estado TEXT NOT NULL);   -- online | offline
"""

def abrir():
    con = sqlite3.connect(DB)
    con.executescript(ESQUEMA)
    return con

def num(v, tipo=float):
    try:
        return None if v is None else tipo(v)
    except (TypeError, ValueError):
        return None

class Registrador:
    """Guarda lecturas y detecta episodios de alerta (una fila por episodio)."""
    def __init__(self, con):
        self.con = con
        self.abiertas = {}          # tipo -> (id_alerta, valor_max)

    def lectura(self, m, ts=None):
        ts = ts or int(time.time() * 1000)
        dist = num(m.get("dist"))
        if dist is not None and dist < 0:
            dist = None                                  # -1 = sin eco
        f = lambda k: int(bool(m.get(k, 0)))
        fila = (ts, datetime.fromtimestamp(ts / 1000).strftime("%Y-%m-%d %H:%M:%S"),
                num(m.get("temp")), num(m.get("hum")), num(m.get("luz"), int), num(m.get("gas"), int), dist,
                f("alerta"), f("tempAlta"), f("gasAlerta"), f("inmovil"), f("silenciada"),
                f("luzBaja"), f("calent"), num(m.get("up"), int), num(m.get("rssi"), int),
                "inyectado" if m.get("fuente") == "inyectado" else "real")
        self.con.execute("""INSERT INTO lecturas(ts,fecha,temp,hum,luz,gas,dist,alerta,temp_alta,gas_alerta,
                            inmovil,silenciada,luz_baja,calentando,uptime_s,rssi,fuente) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)""", fila)
        fuente = "inyectado" if m.get("fuente") == "inyectado" else "real"
        activos = {"temp": (f("tempAlta"), num(m.get("temp"))),
                   "gas": (f("gasAlerta"), num(m.get("gas"))),
                   "inmovil": (f("inmovil"), num(m.get("inmovS"), int) or 0),
                   "luz": (f("luzBaja"), num(m.get("luz")))}
        for tipo, (activo, valor) in activos.items():
            if activo and tipo not in self.abiertas:
                cur = self.con.execute("INSERT INTO alertas(tipo,inicio,valor_max,umbral,fuente) VALUES(?,?,?,?,?)",
                                       (tipo, ts, valor, UMBRAL[tipo], fuente))
                self.abiertas[tipo] = (cur.lastrowid, valor)
            elif activo:
                ida, mx = self.abiertas[tipo]
                if valor is not None and (mx is None or (valor < mx if tipo == "luz" else valor > mx)):
                    mx = valor
                    self.con.execute("UPDATE alertas SET valor_max=? WHERE id=?", (mx, ida))
                self.abiertas[tipo] = (ida, mx)
            elif not activo and tipo in self.abiertas:
                self.con.execute("UPDATE alertas SET fin=? WHERE id=?", (ts, self.abiertas.pop(tipo)[0]))
        self.con.commit()

    def estado(self, texto, ts=None):
        self.con.execute("INSERT INTO estado(ts,estado) VALUES(?,?)", (ts or int(time.time() * 1000), texto))
        self.con.commit()

def escuchar():
    try:
        import paho.mqtt.client as mqtt
    except ImportError:
        sys.exit("Falta la libreria. Ejecuta:  pip install paho-mqtt")
    con = abrir(); reg = Registrador(con)
    try:
        cli = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)      # paho 2.x
        al_conectar = lambda c, u, fl, rc, pr=None: (c.subscribe(TOPIC_BASE + "/#"), print("Conectado. Guardando en", DB))
    except AttributeError:
        cli = mqtt.Client()                                      # paho 1.x
        al_conectar = lambda c, u, fl, rc: (c.subscribe(TOPIC_BASE + "/#"), print("Conectado. Guardando en", DB))
    cli.on_connect = al_conectar
    def al_mensaje(c, u, msg):
        try:
            texto = msg.payload.decode("utf-8", "replace")
            if msg.topic.endswith("/estado"):
                reg.estado(texto.strip().lower()); print(datetime.now().strftime("%H:%M:%S"), "estado:", texto)
            elif msg.topic.endswith("/datos"):
                reg.lectura(json.loads(texto))
                print(datetime.now().strftime("%H:%M:%S"), "lectura guardada", end="\r")
        except Exception as e:
            print("Mensaje ignorado:", e)
    cli.on_message = al_mensaje
    print("Conectando a", BROKER, "...")
    cli.connect(BROKER, PUERTO, 30)
    cli.loop_forever(retry_first_connection=True)

def resumen():
    con = abrir()
    n, a, b = con.execute("SELECT COUNT(*), MIN(fecha), MAX(fecha) FROM lecturas").fetchone()
    print(f"Lecturas: {n}   desde {a}   hasta {b}")
    for t, c in con.execute("SELECT tipo, COUNT(*) FROM alertas GROUP BY tipo"):
        print(f"Alertas {t}: {c}")
    print("Ultimas 5 lecturas:")
    for r in con.execute("SELECT fecha,temp,hum,luz,gas,dist FROM lecturas ORDER BY ts DESC LIMIT 5"):
        print("  ", r)

def a_csv(ruta):
    con = abrir(); cur = con.execute("SELECT * FROM lecturas ORDER BY ts")
    with open(ruta, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f); w.writerow([d[0] for d in cur.description]); w.writerows(cur)
    print("Guardado", ruta)

def a_json(ruta):
    """Respaldo en el formato del dashboard: un punto por minuto + episodios de alerta."""
    con = abrir(); minutos = []
    q = """SELECT ts/60000*60000 AS t, AVG(temp), MAX(temp), MIN(temp), AVG(hum), AVG(luz), AVG(gas), MAX(gas), AVG(dist)
           FROM lecturas WHERE fuente='real' GROUP BY ts/60000 ORDER BY t"""
    for t, tp, tx, tn, h, l, g, gx, d in con.execute(q):
        minutos.append({"t": t, "tp": tp, "tx": tx, "tn": tn, "h": h, "l": l, "g": g, "gx": gx, "d": d, "s": 0})
    alertas = [{"id": f"{ini}-{tipo}", "tipo": tipo, "ini": ini, "fin": fin, "val": val, "thr": thr, "src": "real", "notif": ""}
               for tipo, ini, fin, val, thr in con.execute(
                   "SELECT tipo,inicio,fin,valor_max,umbral FROM alertas WHERE fuente='real' ORDER BY inicio DESC")]
    json.dump({"app": "SafeKitchen", "v": 1, "modo": "live", "exportado": int(time.time() * 1000),
               "minutes": minutos, "alerts": alertas, "events": []}, open(ruta, "w"))
    print(f"Guardado {ruta}: {len(minutos)} minutos, {len(alertas)} alertas")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description="SafeKitchen: MQTT -> SQLite")
    p.add_argument("--resumen", action="store_true"); p.add_argument("--csv"); p.add_argument("--json")
    a = p.parse_args()
    if a.resumen: resumen()
    elif a.csv: a_csv(a.csv)
    elif a.json: a_json(a.json)
    else: escuchar()
