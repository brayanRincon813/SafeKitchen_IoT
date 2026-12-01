# Cumplimiento del informe final – SafeKitchen IoT (Dashboard propio)

| Requisito del informe | Dónde está en el dashboard |
|---|---|
| RF-01 Gas/humo (MQ-2, umbral 1800, calentamiento 30 s) | Tarjeta "Gas y humo", gráfica con límite, alerta "Gas o humo", salud del sensor |
| RF-02 Temperatura/humedad (DHT11, límite 28 °C) | Tarjetas, gráficas, alerta "Temperatura alta" |
| RF-03 Iluminación (LDR, aviso <500) | Tarjeta "Iluminación", aviso "Poca luz" (solo aviso, no crítica) |
| RF-04 Presencia/inmovilidad (HC-SR04, <100 cm, ≥30 s) | Tarjeta "Presencia", contador "Tiempo quieto", alerta "Posible inmovilidad" |
| RF-05 Alarma local (LED verde/rojo, buzzer, pulsador) | Tarjeta "Alarma local" con LEDs, buzzer y estado del pulsador/silencio |
| RF-06 Alerta remota al cuidador | Banner, sonido, aviso del navegador, IFTTT opcional (solo datos reales) |
| Histórico de lecturas (SQLite/InfluxDB) | Tendencias 5 min–7 días, tabla de datos, export CSV, guardado en el navegador |
| Alertas e historial (una por episodio) | Sección Alertas: KPIs, filtros, tabla, gráficas por tipo y día, CSV |
| Umbral dinámico μ+2σ (7 días) | Sección Estadística: gauge, media, σ, umbral, alerta "anómala" |
| Estadística descriptiva y correlaciones | Tabla (N, media, mediana, σ, mín, máx, P95), histograma, Pearson |
| Comparaciones (aula_1 real vs aula_2 simulado, hoy vs ayer, franjas, diario) | Sección Comparaciones + hallazgos automáticos |
| RNF (disponibilidad, estado de conexión, validación de sensores) | Indicadores superiores, "Sistema y cumplimiento", ESP32 sin conexión |
| Seis objetivos del proyecto | Sección Sistema: objetivos con estado en vivo |
| Datos simulados identificados | Modo demo con franja visible; etiquetas "simulado"/"inyectado" |

## Lo que NO reemplaza
- Grafana "Monitoreo Aulas", InfluxDB, Adafruit IO e IFTTT de las semanas 12–15 siguen siendo entregables aparte.
- No pude probar contra el ESP32 real ni la rúbrica del profesor: eso queda por verificar.
- El POST a IFTTT desde el navegador no está probado.
