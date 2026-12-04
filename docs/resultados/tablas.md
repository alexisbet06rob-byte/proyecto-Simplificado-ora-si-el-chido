# Resultados (datos SIMULADOS)

Prueba: 20 corridas de 300 s a 1 Hz (5 normales y 15 con condición inducida desde el s 150). Persistencia k = 3 para todos los métodos.

Parámetros: MAD ventana=120, zLim=3; EWMA λ=0.1, L=4. Elegidos con validación (29 corridas).

| Método | TP | FP (falsas alarmas) | FN | TN | Precisión | Recall | F1 | Latencia media (s) |
|---|---|---|---|---|---|---|---|---|
| umbral | 10 | 0 | 5 | 5 | 1.00 | 0.67 | 0.80 | 58.80 |
| mad | 14 | 0 | 1 | 5 | 1.00 | 0.93 | 0.97 | 23.50 |
| ewma | 13 | 3 | 0 | 4 | 0.81 | 1.00 | 0.90 | 15.62 |

## Por condición inducida (detectadas / ensayos · latencia media en s)

| Condición | umbral | mad | ewma |
|---|---|---|---|
| obstruccion | 5/5 · 76.60 | 4/5 · 31.00 | 4/5 · 18.00 |
| sin_agua | 5/5 · 41.00 | 5/5 · 13.60 | 5/5 · 13.00 |
| desbalance | 0/5 · — | 5/5 · 27.40 | 4/5 · 16.50 |
