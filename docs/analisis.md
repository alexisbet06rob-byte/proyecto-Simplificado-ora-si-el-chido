# Interpretación de resultados (datos simulados)

Tablas completas en `docs/resultados/tablas.md` y gráfica en `docs/resultados/comparacion.svg`. Las cifras de abajo son las de
`npm run evaluar` con las semillas fijas del repositorio; si cambian los datos o los parámetros, hay que actualizar este texto.

| Método | Aciertos (TP) | Falsas alarmas (FP) | F1 | Latencia media |
|---|---|---|---|---|
| Umbrales | 10 de 15 | 0 | 0.80 | 59 s |
| MAD (ventana 120 s, z > 3) | 14 de 15 | 0 | 0.97 | 24 s |
| EWMA (λ = 0.1, L = 4) | 13 de 15 | 3 | 0.90 | 16 s |

## Qué se observa
- **Umbrales:** no vieron `desbalance` (0 de 5), porque la vibración llega a unos 0.07 g y el límite puesto a mano es 0.08 g. En `obstruccion` y `sin_agua` avisaron solo cuando la variable ya cruzó el límite (77 s y 41 s). No dieron falsas alarmas.
- **MAD:** no tuvo falsas alarmas y detectó `sin_agua` y `desbalance` en todos los ensayos; solo se perdió 1 de `obstruccion`, la condición más lenta y de menor cambio. Una explicación probable (no verificada) es que la ventana de 120 s se acostumbra a un cambio gradual.
- **EWMA:** fue el más rápido (16 s) y no se perdió ninguna condición, pero tuvo 3 falsas alarmas: una en una corrida normal y dos en corridas con condición, antes de que esta empezara (cuentan como falsas alarmas, por eso aparecen 13 aciertos de 15). En validación no hubo falsas alarmas, pero en prueba sí (3 de 20), señal de que 29 corridas no bastan para fijar bien ese límite. Los picos aislados que incluye la simulación también empujan el promedio.

## Qué se puede y qué no se puede concluir
- En **este simulador y con estas condiciones**, MAD fue el único método que cumplió el criterio de éxito propuesto (0 falsas alarmas, recall 0.93, latencia media 24 s). EWMA fue el más rápido pero con falsas alarmas; los umbrales fueron los más lentos y los que más condiciones se perdieron.
- **No** se puede concluir que un método sea mejor en general. Los resultados dependen de cómo definimos las condiciones, su tamaño y el ruido simulado, que son supuestos nuestros y no están calibrados con los sensores reales.
- Hay que repetir el experimento con datos reales del banco de pruebas antes de afirmar algo sobre la bomba real.
