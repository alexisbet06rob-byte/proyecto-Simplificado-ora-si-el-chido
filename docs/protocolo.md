# Diseño experimental, instrumentación y protocolo de pruebas

## 1. Problema y pregunta de investigación
Una bomba de agua pequeña puede empezar a funcionar mal (se obstruye, gira sin agua o vibra de más) sin que nadie lo note.
**Pregunta:** ¿qué método de detección —umbrales fijos, MAD en ventana móvil o EWMA— identifica mejor las condiciones
anómalas ensayadas, con menos falsas alarmas y un tiempo de detección razonable?

El objetivo es **académico**: construir un prototipo reproducible y comparar métodos. No es una solución industrial ni
diagnostica fallas mecánicas con certeza.

## 2. Banco de pruebas
Bomba de agua pequeña de corriente directa (5–12 V) con un depósito, manguera y un ESP32. Todo a **bajo voltaje**
(nunca conectar la bomba ni el sensor a la red eléctrica de 127 V). Las pruebas se hacen con **supervisión** de una persona
y se detienen de inmediato si algo se ve inseguro (agua cerca de conexiones, calentamiento anormal, olor a quemado).

## 3. Variables medidas
| Variable | Unidad | Sensor | Método | Qué información aporta |
|---|---|---|---|---|
| `caudal_Lmin` | L/min | Sensor de flujo tipo YF-S201 en la manguera | Conteo de pulsos: frecuencia (Hz) = 7.5 × caudal | Obstrucciones o falta de agua |
| `vibracion_g` | g | Acelerómetro MPU6050 pegado a la carcasa | Desviación estándar de la magnitud de la aceleración en 0.5 s | Desbalance o desgaste mecánico |
| `temperatura_C` | °C | Sensor de temperatura interno del MPU6050, pegado a la carcasa | T = lectura/340 + 36.53 | Calentamiento de la bomba (marcha en seco, esfuerzo) |

- **Frecuencia de muestreo:** 1 Hz (una lectura por segundo).
- **Calibración:** **ninguna realizada todavía.** Los valores son lecturas de los sensores, no mediciones calibradas. Pendiente:
  comparar el caudal con una probeta y un cronómetro (1 L de agua y contar pulsos), y la temperatura con un termómetro.
- **Limitaciones:** la temperatura es la del **chip** del MPU6050, no la del motor: es aproximada, se calienta un poco por sí sola y sirve para ver
  cambios, no valores absolutos; el YF-S201 pierde exactitud con caudales muy bajos; la vibración depende de dónde y cómo se pega el acelerómetro.
- Si el equipo cambia de sensores, se actualiza esta tabla.

## 4. Condiciones de operación
| Condición | Efecto simulado | Cómo se induciría en el banco real (siempre supervisado, ≤ 30 s) |
|---|---|---|
| Normal | Valores estables con ruido | Bomba funcionando con depósito lleno |
| `obstruccion` | Caudal baja 0.5 L/min y la temperatura sube 1 °C en 90 s | Pellizcar parcialmente la manguera unos segundos |
| `sin_agua` | Caudal baja 1.0 L/min, vibración sube 0.015 g y temperatura sube 2.5 °C en 90 s | Sacar la entrada de la bomba del agua pocos segundos (no más de 10 s) |
| `desbalance` | Vibración sube 0.04 g y temperatura 1 °C en 90 s | Pegar con cinta una moneda a un lado de la carcasa de la bomba |

**Tres cosas distintas que no se deben confundir:** una *anomalía observada* es lo que el detector marca; una *condición
inducida* es la que el equipo provoca a propósito para el experimento; una *falla real* es un daño del equipo. Aquí solo
hay condiciones inducidas (y, por ahora, simuladas). No se generalizan a motores industriales.

## 5. Conjuntos de datos
Cada corrida dura 300 s a 1 Hz (300 observaciones por variable). Si hay condición, empieza en el segundo 150.
Los datos simulados usan una **semilla**: la misma semilla genera siempre los mismos datos.

| Conjunto | Para qué | Corridas |
|---|---|---|
| Entrenamiento | Aprender la línea base de operación normal (media y desviación) para EWMA | 5 normales (semillas 1–5) |
| Validación | Elegir los parámetros de MAD y EWMA | 20 normales (semillas 11–30) y 9 con condición (3 de cada una, semillas 51+) |
| Prueba | Medir el resultado final; **no se ajusta nada con él** | 5 normales (101–105) y 15 con condición (5 de cada una, semillas 201+) |

Los tres conjuntos usan semillas distintas, así que no se ajusta y evalúa con las mismas observaciones.
Los datos simulados incluyen un pico aislado ocasional (probabilidad 0.4 % por lectura) para representar ruido real.

## 6. Detectores y parámetros
- **Umbrales fijos (referencia):** límites puestos a mano (caudal 0.8–1.6 L/min, vibración 0.01–0.08 g, temperatura 25–36 °C). Son supuestos, no se ajustan con datos.
- **MAD:** z-score robusto con mediana y MAD sobre una ventana móvil. Se probaron ventanas de 30, 60 y 120 s y límites z de 3, 3.5, 4 y 5.
- **EWMA:** promedio con peso exponencial, banda ±L·σ·√(λ/(2−λ)) con σ de la línea base. Se probó λ de 0.1, 0.2 y 0.3 y L de 2.5 a 4.5.
- **Persistencia:** todos los métodos exigen **k = 3** lecturas anómalas seguidas, para no alertar por un pico aislado y comparar con criterios equivalentes.
- **Criterio de elección en validación:** 1) cero falsas alarmas (en corridas normales o antes de que empiece la condición), 2) mayor F1, 3) menor latencia. Los parámetros elegidos quedan en `backend/params.json`.

## 7. Métricas y criterio de éxito
Por corrida, con *a* = segundo de la primera alerta:
- normal con alerta → **falsa alarma (FP)**; normal sin alerta → TN;
- con condición y alerta **antes** del inicio → falsa alarma (FP); sin alerta → FN;
- con condición y alerta **después** del inicio → acierto (TP), con latencia = *a* − 150 s.

Se reportan matriz de confusión, precisión, recall, F1, falsas alarmas y latencia media (en segundos, porque hay 1 muestra por segundo).
**Criterio de éxito propuesto:** ninguna falsa alarma en las corridas normales de prueba, recall ≥ 0.8 y latencia media ≤ 30 s.

## 8. Limitaciones
- Los resultados incluidos son de **señales simuladas**. Describen cómo se comparan los métodos en ese simulador, no en un motor real.
- Las condiciones inducidas y su forma (rampa de 90 s) las definimos nosotros; otros comportamientos podrían dar otros resultados.
- 20 corridas de prueba dan una idea, no una garantía estadística.
- Los sensores no están calibrados. Con datos reales hay que repetir la línea base y el ajuste (`npm run evaluar` leyendo los CSV de `datos/`).
