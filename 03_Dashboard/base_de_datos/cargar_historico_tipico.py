#!/usr/bin/env python3
"""
SafeKitchen IoT - carga un historico TIPICO de N dias (por defecto 7) en la base SQLite.

Todo queda marcado fuente='simulado' (igual que los datos simulados/inyectados del informe).
Sirve para tener comparaciones (hoy vs ayer, franjas, umbral dinamico) sin esperar una semana.
Tambien genera historico_tipico_7dias.json, que se importa en el dashboard (Ajustes -> Importar respaldo).

  python cargar_historico_tipico.py            # 7 dias terminando ahora
  python cargar_historico_tipico.py --dias 14
  python cargar_historico_tipico.py --borrar   # quita solo lo simulado
"""
import argparse, json, math, random, time
from datetime import datetime
from pathlib import Path
import registrar_sqlite as r

UMB = r.UMBRAL

def generar(dias, fin_ms):
    R = random.Random(2026)
    ini = (fin_ms // 60000) * 60000 - dias * 86400000
    # eventos "tipicos": dia -> (tipo, hora_inicio, minutos)
    eventos = {}
    for d in range(dias):
        if d % 3 == 1: eventos[(d, "temp")] = (12.4, 38)         # calor de mediodia
    eventos[(2, "gas")] = (19.5, 4); eventos[(max(dias - 3, 0), "gas")] = (8.0, 3)
    eventos[(4, "inmovil")] = (13.1, 2); eventos[(3, "luz")] = (21.0, 25)
    filas, ep = [], []
    abiertos = {}
    t = ini
    while t < fin_ms:
        d = int((t - ini) // 86400000)
        h = ((t // 60000) % 1440) / 60 + (-5)          # hora local aprox. (UTC-5)
        h %= 24
        pico = lambda c, a: a * math.exp(-((h - c) ** 2) / (2 * 0.8 ** 2))
        temp = 24.4 + 1.4 * math.sin((h - 9) / 24 * 2 * math.pi) + pico(7.5, 1.2) + pico(12.5, 1.6) + pico(19.2, 1.8) + R.gauss(0, .25)
        hum = 62 - (temp - 25) * 1.1 + R.gauss(0, .8)
        luz = (2400 if 6 <= h < 22 else 900) + R.gauss(0, 120)
        gas = 640 + pico(12.5, 90) + pico(19.2, 110) + R.gauss(0, 30)
        dist = 235 + R.gauss(0, 12)
        if 11.5 < h < 13 or 18.5 < h < 20.5 or 6.8 < h < 8.2:
            if R.random() < .12: dist = R.uniform(60, 95)           # alguien cocinando
        act = {"temp": False, "gas": False, "inmovil": False, "luz": False}
        for (dd, tipo), (hi, mins) in eventos.items():
            if dd == d and hi <= h < hi + mins / 60:
                act[tipo] = True
                if tipo == "temp": temp = 28.4 + 1.8 * math.sin((h - hi) / (mins / 60) * math.pi) + R.gauss(0, .15)
                if tipo == "gas": gas = 1900 + R.uniform(0, 700)
                if tipo == "inmovil": dist = 70 + R.gauss(0, 1)
                if tipo == "luz": luz = 380 + R.gauss(0, 40)
        act["temp"] = act["temp"] or temp > UMB["temp"]
        for tipo, on in act.items():
            val = {"temp": temp, "gas": gas, "inmovil": 45, "luz": luz}[tipo]
            if on and tipo not in abiertos:
                abiertos[tipo] = {"tipo": tipo, "ini": t, "fin": None, "val": val, "thr": UMB[tipo]}
            elif on:
                a = abiertos[tipo]
                a["val"] = min(a["val"], val) if tipo == "luz" else max(a["val"], val)
            elif tipo in abiertos:
                a = abiertos.pop(tipo); a["fin"] = t; ep.append(a)
        filas.append((t, round(temp, 2), round(hum, 1), int(luz), int(gas), round(dist, 1), act))
        t += 60000
    return filas, ep

def main():
    p = argparse.ArgumentParser(); p.add_argument("--dias", type=int, default=7); p.add_argument("--borrar", action="store_true")
    a = p.parse_args()
    con = r.abrir()
    con.execute("DELETE FROM lecturas WHERE fuente='simulado'"); con.execute("DELETE FROM alertas WHERE fuente='simulado'")
    if a.borrar:
        con.commit(); print("Se borro lo simulado."); return
    ahora = int(time.time() * 1000)
    filas, ep = generar(a.dias, ahora)
    con.executemany("""INSERT INTO lecturas(ts,fecha,temp,hum,luz,gas,dist,alerta,temp_alta,gas_alerta,inmovil,silenciada,luz_baja,calentando,fuente)
                       VALUES(?,?,?,?,?,?,?,?,?,?,?,0,?,0,'simulado')""",
        [(t, datetime.fromtimestamp(t / 1000).strftime("%Y-%m-%d %H:%M:%S"), tp, h, l, g, d,
          int(x["temp"] or x["gas"] or x["inmovil"]), int(x["temp"]), int(x["gas"]), int(x["inmovil"]), int(x["luz"]))
         for t, tp, h, l, g, d, x in filas])
    con.executemany("INSERT INTO alertas(tipo,inicio,fin,valor_max,umbral,fuente) VALUES(?,?,?,?,?,'simulado')",
                    [(e["tipo"], e["ini"], e["fin"], round(e["val"], 1), e["thr"]) for e in ep])
    con.commit()
    minutos = [{"t": t, "tp": tp, "tx": tp + .15, "tn": tp - .15, "h": h, "l": l, "g": g, "gx": g, "d": d, "s": 1}
               for t, tp, h, l, g, d, _ in filas]
    alertas = [{"id": f'{e["ini"]}-{e["tipo"]}', "tipo": e["tipo"], "ini": e["ini"], "fin": e["fin"], "val": round(e["val"], 1),
                "thr": e["thr"], "src": "simulado", "notif": ""} for e in ep]
    alertas.sort(key=lambda x: -x["ini"])
    destino = Path(__file__).with_name("historico_tipico_7dias.json")
    json.dump({"app": "SafeKitchen", "v": 1, "modo": "live", "exportado": ahora, "minutes": minutos, "alerts": alertas, "events": []},
              open(destino, "w"))
    print(f"Base: {len(filas)} lecturas simuladas y {len(ep)} alertas simuladas en {r.DB}")
    print("Archivo para el dashboard:", destino)

if __name__ == "__main__":
    main()
