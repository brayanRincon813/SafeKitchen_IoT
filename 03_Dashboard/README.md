# Dashboard SafeKitchen IoT
Abre `SafeKitchen_Dashboard.html` con doble clic (un solo archivo, funciona sin instalar nada).

- **Demo**: datos simulados, con botones de escenarios (fuga de gas, calor, inmovilidad, poca luz, sin conexión, pulsador).
- **En vivo**: se conecta por WebSocket a `broker.hivemq.com` y escucha `safekitchen/brayan_maria/datos` y `/estado`. Requiere internet y el ESP32 publicando.
- **Ajustes**: tema, color, umbrales, secciones, broker/tópico, IFTTT.
Ver `Cumplimiento_Informe.md` y `LEEME_Datos_y_Avisos.md`.
