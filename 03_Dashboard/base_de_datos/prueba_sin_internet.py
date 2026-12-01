"""Prueba el registrador sin broker: inyecta lecturas falsas en una base temporal."""
import sqlite3, tempfile, os, registrar_sqlite as r
r.DB = os.path.join(tempfile.mkdtemp(), "prueba.db")
con = r.abrir(); reg = r.Registrador(con); t0 = 1_700_000_000_000
for i in range(40):
    reg.lectura({"temp": 27 + (i % 10) * .5, "hum": 60, "luz": 2000, "gas": 700, "dist": 230 if i < 20 else -1,
                 "alerta": int(15 <= i < 25), "tempAlta": int(15 <= i < 25), "gasAlerta": 0, "inmovil": 0,
                 "luzBaja": 0, "calent": 0, "up": i * 3, "rssi": -55}, t0 + i * 3000)
reg.estado("online", t0)
print("lecturas:", con.execute("select count(*) from lecturas").fetchone()[0],
      "| alertas:", con.execute("select tipo,inicio,fin,valor_max from alertas").fetchall())
r.a_json(os.path.join(os.path.dirname(r.DB), "r.json")); r.a_csv(os.path.join(os.path.dirname(r.DB), "r.csv"))
print(open(os.path.join(os.path.dirname(r.DB), "r.json")).read()[:300])
