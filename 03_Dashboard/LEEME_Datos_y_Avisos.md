# Cómo se guardan los datos y cómo llegan los avisos al celular

## 1. Dónde se guardan los datos
| Dónde | Qué guarda | Notas |
|---|---|---|
| **Navegador del dashboard** | 1 punto por minuto (temp prom/máx/mín, humedad, luz, gas, distancia), 7 días, alertas y bitácora | Se guarda solo, en ese navegador y computador. No se comparte con otros. |
| **SQLite (`base_de_datos/registrar_sqlite.py`)** | Cada lectura (cada 3 s) en la tabla `lecturas`, episodios en `alertas`, conexión en `estado` | Es la base de datos "de verdad". Corre en un computador con Python y la ventana abierta. |

Comandos (en la carpeta `base_de_datos`):
- `pip install paho-mqtt` (una vez)
- `python registrar_sqlite.py` → guarda todo lo que publique el ESP32
- `python registrar_sqlite.py --resumen` → cuántas lecturas y alertas hay
- `python registrar_sqlite.py --csv lecturas.csv` → exporta a Excel
- `python registrar_sqlite.py --json respaldo.json` → archivo que se importa en el dashboard (Ajustes → Importar respaldo)

Para llevar los datos a otro computador: **Ajustes → Exportar respaldo** en uno e **Importar respaldo** en el otro. Si guardas el archivo en OneDrive aparece en los dos.

## 2. Avisos al celular (gratis, sin cuenta): ntfy
1. Instala la app **ntfy** (Android o iPhone).
2. Toca "+" y suscríbete al tema que dejaste en `config.h` (`NTFY_TOPIC`). Cámbialo por uno tuyo.
3. El ESP32 envía el aviso él solo al iniciar cada alerta (gas, temperatura, inmovilidad, poca luz), aunque el dashboard esté cerrado.
4. En el portátil también puedes abrir `https://ntfy.sh/<tu-tema>` y dejar la pestaña abierta.

Límites: necesita que el ESP32 tenga WiFi con internet; cualquiera que conozca el tema puede leer los avisos; no avisa si el ESP32 se apaga.

## 3. Histórico típico (simulado) y acción remota
- `base_de_datos/cargar_historico_tipico.py` llena la base con 7 días típicos (fuente `simulado`) y genera `historico_tipico_7dias.json` para importar en el dashboard.
- Acción remota: el dashboard publica `silenciar` en `safekitchen/brayan_maria/cmd`; el ESP32 apaga el buzzer de la alerta en curso. Es el único comando que acepta.
- El broker HiveMQ es público: no guardes nada sensible en esos tópicos.
