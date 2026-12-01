# SafeKitchen IoT · Guía de montaje paso a paso

Monitor de seguridad preventivo para cocinas (adultos mayores e instalaciones departamentales).
Esta guía arma el hardware **exactamente como lo describe tu informe** (Tabla 44, Figura 20), adaptado a los pines que tienes disponibles en tu ESP32.

![Diagrama de conexión](diagrama_conexion.png)

---

## 1. Qué pide el documento y qué vas a montar

| Requisito del informe | Componente | Pin del ESP32 |
|---|---|---|
| RF-01 Gas y humo | Sensor MQ-2 (módulo) | GPIO 35 (analógico) |
| RF-02 Temperatura y humedad | Sensor DHT11 | GPIO 27 |
| RF-03 Luces encendidas | Módulo LDR (fotorresistencia) | GPIO 34 (analógico) |
| RF-04 Presencia e inmovilidad | Sensor ultrasónico HC-SR04 | TRIG GPIO 14 · ECHO GPIO 13 |
| RF-06 Alarma local (visual) | LED verde (normal) y LED rojo (alerta) | GPIO 25 · GPIO 26 |
| RF-06 Alarma local (sonora) | Buzzer activo | GPIO 33 |
| Silenciar alarma sin apagar el LED rojo | Pulsador | GPIO 32 |
| RNF-01 Disponibilidad 24/7 | Alimentación USB + power bank de respaldo (opcional) | USB / 5V |

Todos los pines que exige el informe **están disponibles** en el lado de tu placa. No hace falta cambiar nada del código final del informe.

### Lista de materiales

| Cant. | Material | Nota |
|---|---|---|
| 1 | ESP32 DevKit V1 (38 pines) | La que ya tienes |
| 1 | Sensor MQ-2 en módulo (con pines VCC, GND, DO, AO) | Se usa solo AO |
| 1 | Sensor DHT11 en módulo de 3 pines | Si es de 4 pines sueltos, ver nota en el paso 5 |
| 1 | Módulo LDR (con AO) | Si es un LDR suelto: usa una resistencia de 10 kΩ (ver paso 4) |
| 1 | HC-SR04 | |
| 1 | LED verde y 1 LED rojo (5 mm) | |
| 2 | Resistencias de 220 Ω | Una por LED |
| 1 | Buzzer **activo** de 3.3 V – 5 V | Con transistor opcional (paso 8) |
| 1 | Pulsador de 4 patas | |
| 1 | Protoboard de 830 puntos + cables Dupont (macho-macho y macho-hembra) | |
| 1 | Cable USB de datos | Para programar y alimentar |
| Opcional | Power bank | Respaldo de energía (RNF-01) |

---

## 2. Mapa de pines (lo único que necesitas tener a mano)

Pines del lado izquierdo, de arriba hacia abajo: `3V3 · EN · VP · VN · 34 · 35 · 32 · 33 · 25 · 26 · 27 · 14 · 12 · GND · 13 · D2 · D3 · CMD · 5V`

| Pin | Uso en el proyecto |
|---|---|
| **3V3** | Alimenta DHT11 y LDR |
| **EN** | ✕ Es el reset. No conectar |
| **VP (36)** y **VN (39)** | Libres (solo entrada). Reservados para ampliar el sistema (RNF-05) |
| **34** | LDR (AO) |
| **35** | MQ-2 (AO) |
| **32** | Pulsador |
| **33** | Buzzer |
| **25** | LED verde |
| **26** | LED rojo |
| **27** | DHT11 (DATA) |
| **14** | HC-SR04 TRIG |
| **12** | ✕ Evitar: pin de arranque (strapping), puede impedir que la placa inicie |
| **GND** | Tierra común |
| **13** | HC-SR04 ECHO |
| **D2, D3, CMD** | ✕ Conectados a la memoria flash. No usar |
| **5V** | Alimenta MQ-2 y HC-SR04 |

> **Por qué el MQ-2 y el LDR van en 34 y 35:** son del ADC1, el único convertidor que sigue funcionando cuando el WiFi está encendido. Es lo que explica tu informe en las semanas 9 y 10.

---

## 3. Reglas de oro antes de conectar

1. **Todo con el ESP32 desconectado del USB.** Solo lo energizas al final.
2. **Solo hay un pin GND en este lado y necesitas 8 conexiones a tierra.** Por eso usarás los bloques de alimentación de la protoboard (paso 2) unidos con puentes de GND.
3. **Igual que en tu semana 11: MQ-2 y HC-SR04 van directo a los GPIO, sin divisores.** Funciona bien en pruebas; si quieres blindar el sistema para uso continuo, mira la nota opcional del paso 7.
4. **Mantén el cableado corto y ordenado.** Con tantos cables, un jumper flojo es la causa nº 1 de lecturas raras.
5. **Los LED siempre con resistencia de 220 Ω.** La pata larga (ánodo) va hacia el GPIO.
6. El MQ-2 se calienta y consume ~150 mA: es normal que se sienta tibio.

---

## 4. Paso a paso

### Paso 1 · Ubicar el ESP32 y los módulos
- Pon el ESP32 en la protoboard dejando libres las filas de los lados (o déjalo fuera y usa cables Dupont hembra-macho hacia los pines).
- Distribuye los módulos según los bloques de la protoboard (paso 2 y sección **4B**): MQ-2 y HC-SR04 junto al bloque de 5V, LDR y DHT11 junto al bloque de 3V3, y LED, buzzer y pulsador junto al bloque del medio y ahorras cable.

### Paso 2 · Armar los bloques de alimentación (tu protoboard tiene el riel dividido en bloques de 5)

En tu protoboard cada riel está dividido en **bloques de 5 columnas**, y cada bloque es independiente de los demás. Por eso se trabaja **por bloques**, no por rieles largos. Cada bloque tiene dos filas: una para el voltaje y la otra para GND.

**2.1 Asignación de bloques (de izquierda a derecha, según tu foto):**

| Bloque | Fila de arriba | Fila de abajo | Lo usan |
|---|---|---|---|
| **Izquierdo** | **5V** | **GND** | MQ-2, HC-SR04 |
| **Del medio** | **GND** | **GND** | LED verde, LED rojo, buzzer, pulsador |
| **Derecho** | **3V3** | **GND** | LDR, DHT11 |

La fila de GND de cada bloque debe ser la contraria a la de su voltaje, para no cruzarlos.

**2.2 Cables de alimentación desde el ESP32 (3):**

| Del ESP32 | Va a | Color sugerido |
|---|---|---|
| Pin **5V** | Fila de 5V del bloque izquierdo | Rojo |
| Pin **3V3** | Fila de 3V3 del bloque derecho | Naranja |
| Pin **GND** | Fila de GND del bloque **del medio** | Negro |

**2.3 Puentes cortos de GND (3, con patas sobrantes de resistencia o jumpers pequeños):**
1. **Bloque del medio:** une sus dos filas para que los 10 huecos sean GND.
2. **Medio → izquierdo:** GND del bloque del medio al GND del bloque de 5V.
3. **Medio → derecho:** GND del bloque del medio al GND del bloque de 3V3.

El bloque del medio sirve como zona de GND y es donde van los LED, el buzzer y el pulsador. Así no te quedas sin espacio.

**2.4 Prueba antes de dar corriente (1 minuto):** con el multímetro en continuidad verifica que
- hay continuidad entre todas las filas de GND (los tres bloques),
- **no** hay continuidad entre 5V y GND, ni entre 3V3 y GND, ni entre 5V y 3V3.

*Si te quedas sin huecos de GND:* lleva un cable de GND a una columna libre de la zona central. Los 5 huecos de esa columna (a-e) son un mismo punto y te dan 4 huecos más.

> Márcalos con cinta o un marcador: **5V**, **3V3**, **GND**. Confundirlos puede dañar el DHT11 o el LDR (5 V donde van 3.3 V).

### Paso 3 · Pulsador (GPIO 32)
1. Ubica el pulsador atravesando la división central de la protoboard.
2. Una pata (esquina) → **GPIO 32**.
3. La pata del lado opuesto (diagonal) → **fila GND del bloque del medio**.
4. Sin resistencia: el código usa `INPUT_PULLUP`. En reposo lee HIGH; presionado, LOW.

> En un pulsador de 4 patas, dos patas del mismo lado ya están unidas por dentro. Conecta en diagonal para que solo se unan al presionar.

### Paso 4 · LDR (GPIO 34)
| Módulo LDR | Conexión |
|---|---|
| VCC | Fila **3V3** (bloque derecho) |
| GND | Fila **GND** de su bloque |
| AO | **GPIO 34** |

*Si tu LDR es suelto (sin módulo):* una pata a **3V3**, la otra pata a **GPIO 34** y desde esa misma fila una resistencia de **10 kΩ** a **GND** (divisor de voltaje, como en la Semana 7).

### Paso 5 · DHT11 (GPIO 27)
| DHT11 | Conexión |
|---|---|
| VCC (+) | Fila **3V3** (bloque derecho) |
| DATA (OUT) | **GPIO 27** |
| GND (–) | Fila **GND** de su bloque |

*Si tu DHT11 es de 4 patas sueltas:* de izquierda a derecha (mirando la rejilla): 1 = VCC, 2 = DATA, 3 = sin conexión, 4 = GND, y agrega una resistencia de **10 kΩ** entre DATA y 3V3.

### Paso 6 · MQ-2 (GPIO 35)
| MQ-2 | Conexión |
|---|---|
| VCC | Fila **5V** (bloque izquierdo) |
| GND | Fila **GND** de su bloque |
| AO | **GPIO 35** (directo) |
| DO | Sin conexión (el informe usa solo la salida analógica) |

Así queda igual que en la semana 11, y el umbral de gas del informe (1800) sigue valiendo sin recalibrar.

### Paso 7 · HC-SR04 (GPIO 14 y 13)
| HC-SR04 | Conexión |
|---|---|
| VCC | Fila **5V** (bloque izquierdo) |
| GND | Fila **GND** de su bloque |
| TRIG | **GPIO 14** |
| ECHO | **GPIO 13** (directo) |

> **Nota opcional (no necesaria para tu montaje actual):** el ECHO entrega 5 V y el ESP32 es de 3.3 V. Si algún día lo dejas encendido por meses, un divisor (ECHO → 1 kΩ → GPIO 13, y del GPIO 13 → 2 kΩ → GND) protege el pin. El MQ-2 solo superaría 3.3 V con concentraciones de gas muy altas.

### Paso 8 · Buzzer activo (GPIO 33)
| Buzzer | Conexión |
|---|---|
| Positivo (+, pata larga o marca "+") | **GPIO 33** |
| Negativo (–) | Fila **GND** del bloque del medio (directo si la pata alcanza, si no, con un jumper corto) |

- Debe ser **activo** (suena al darle voltaje, sin necesidad de generar tonos). Uno pasivo no sonará con `digitalWrite`.
- Si es un módulo de 3 pines con la etiqueta "low level trigger", suena al revés (con LOW). Consigue uno de "high level" o uno suelto de dos patas.
- **Variante con transistor (opcional, más segura):** GPIO 33 → resistencia 1 kΩ → base de un 2N2222 o BC547; emisor → GND; colector → buzzer (–); buzzer (+) → riel 5V.

### Paso 9 · LED verde y LED rojo (GPIO 25 y 26)
Repite para cada LED:

| | LED verde | LED rojo |
|---|---|---|
| GPIO | **25** | **26** |
| Cadena | GPIO → resistencia **220 Ω** → ánodo (pata larga) | GPIO → resistencia **220 Ω** → ánodo (pata larga) |
| Cátodo (pata corta) | Directo a un hueco **GND** del bloque del medio | Directo a un hueco **GND** del bloque del medio |

### Paso 10 · Revisión SIN energía (2 minutos que te ahorran un dolor de cabeza)
Marca cada punto antes de conectar el USB:

- [ ] Probaste la **continuidad de los bloques**: GND en los tres bloques conectado entre sí, y sin continuidad entre 5V, 3V3 y GND.
- [ ] Solo hay **3 cables saliendo de pines de energía** del ESP32: 3V3, 5V y GND, y van a bloques distintos (5V izquierdo, 3V3 derecho, GND medio).
- [ ] **DHT11 y LDR** van a 3V3. **MQ-2 y HC-SR04** van a 5V.
- [ ] **ECHO** en GPIO 13 y **AO del MQ-2** en GPIO 35, ambos directos como en la semana 11.
- [ ] Los **dos LED** tienen su 220 Ω y la pata larga mira al GPIO.
- [ ] El **buzzer** tiene el (+) hacia GPIO 33.
- [ ] No usaste los pines EN, 12, D2, D3 ni CMD.
- [ ] Ningún cable une 5V con 3V3 ni con GND (si tienes multímetro, prueba continuidad entre las filas de 5V, 3V3 y GND: no debe sonar).

### Paso 11 · Energizar y probar
1. Instala en el Arduino IDE la librería **DHT sensor library** (Adafruit) y la placa **ESP32 Dev Module**.
2. Abre `test_hardware/test_hardware.ino`, selecciona la placa y el puerto, y súbelo.
3. Abre el Monitor Serial a **115200 baudios**.

Qué debes observar:

| Prueba | Resultado esperado |
|---|---|
| Al iniciar | LED verde → LED rojo → pitido corto del buzzer |
| DHT11 | Temperatura ambiente (20–35 °C) y humedad plausible. Si dice ERROR, revisa DATA/VCC/GND |
| LDR | Valor alto con luz y bajo al taparlo con la mano |
| MQ-2 | Valor estable tras unos minutos de calentamiento. Acércale un encendedor sin encender (gas) y debe subir |
| HC-SR04 | Distancia en cm que cambia al acercar la mano. "sin eco" indica error de cableado |
| Pulsador | Al presionarlo se enciende el LED rojo y suena el buzzer |

---

## 4B. Cómo ahorrar cable (distribución recomendada)

**Orden de los elementos en la protoboard, de izquierda a derecha:**

Sigue el orden de los bloques de tu protoboard (paso 2): `MQ-2 + HC-SR04` (bloque 5V) · `LED verde, LED rojo, buzzer, pulsador` (bloque del medio, GND) · `LDR + DHT11` (bloque 3V3)

Así cada grupo usa su propio bloque y los cables de señal salen cortos.

**Trucos que quitan cables:**

| Truco | Cables que ahorras |
|---|---|
| **LED:** clava la pata corta (cátodo) directo en un hueco GND del bloque del medio. La resistencia de 220 Ω va entre el cable del GPIO y la pata larga | 2 |
| **Buzzer:** si sus patas alcanzan, clava el (–) directo en un hueco GND del bloque del medio y el (+) en la fila donde llega el cable del GPIO 33 | 1 |
| **Resistencias y patas de LED como puentes:** usa los sobrantes de patas cortadas para saltos de 1 o 2 huecos | varios Dupont |
| **Cables cortos:** usa jumpers de 10 cm para los tramos cercanos y deja los largos solo para ESP32 → bloques | menos enredo, menos fallas |
| **Una columna = un punto:** varios elementos del mismo voltaje pueden compartir la columna donde llega un cable | algunos cables |

**Conteo aproximado de cables Dupont:**

| Concepto | Sin optimizar | Optimizado |
|---|---|---|
| ESP32 → bloques (5V, 3V3, GND) | 3 | 3 |
| Puentes de GND entre bloques | 3 | 3 (cortos, de pata de resistencia) |
| Señales (9 GPIO) | 9 | 9 |
| VCC y GND de los 4 módulos | 8 | 8 |
| Cátodos de LED al GND | 2 | 0 |
| Buzzer al GND | 1 | 0 |
| Pulsador al GND | 1 | 1 |
| **Total (Dupont)** | **≈ 27** | **≈ 21 + 3 puentes cortos** |

Son cifras aproximadas, pero muestran el ahorro: menos cables largos y mucho menos enredo, que es lo que más dificulta encontrar un fallo.

---

## 5. Si algo no funciona

| Síntoma | Causa probable | Solución |
|---|---|---|
| La placa no sube el código o se reinicia | Algo conectado a pines 12, EN, D2, D3 o CMD, o el cable USB es solo de carga | Desconecta esos pines; usa cable de datos |
| DHT11 siempre da ERROR | DATA mal ubicado o falta pull-up (módulo de 4 patas) | Verifica GPIO 27 y la resistencia de 10 kΩ |
| MQ-2 siempre en 0 | VCC en 3V3 o AO mal ubicado | VCC a 5V; AO en GPIO 35 |
| MQ-2 siempre saturado | Sin calentar o ambiente con gas | Espera unos minutos de calentamiento y ventila |
| HC-SR04 "sin eco" | TRIG/ECHO invertidos o sin 5V | Revisa 14 = TRIG, 13 = ECHO y el VCC a 5V |
| LED no enciende | Invertido o sin resistencia | Pata larga al GPIO por la resistencia |
| Buzzer no suena o no se apaga | Pasivo, o módulo "low level trigger" | Usa activo "high level" o transistor |
| Lecturas ruidosas del LDR/MQ-2 | GND flojo o cables largos | Reasegura GND y acorta los cables |

---

## 6. Alimentación 24/7 (RNF-01)

- Conecta el ESP32 a un cargador de 5 V / 2 A por el puerto USB.
- Como respaldo, usa un **power bank con carga pasante (pass-through)**: el cargador alimenta al power bank y este al ESP32, así el sistema sigue encendido si se va la luz. El ESP32 con los sensores consume ~200–300 mA; algunos power banks se apagan con consumos bajos, así que pruébalo unos minutos antes de dejarlo.
- Nunca alimentes a la vez por USB y por el pin 5V con otra fuente.

---

## 7. Siguientes etapas

Cuando confirmes que el montaje pasa las pruebas, seguimos con:

1. **Firmware final** (WiFi, MQTT/Adafruit IO, reglas de alerta de la Tabla 45, calibración).
2. **Backend y base de datos** de series de tiempo.
3. **Dashboard** con alertas, estadísticas y comparaciones.
