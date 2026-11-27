## E1: correccion y prioridades

| variante | L E K dl de | correcto | politica_ok | evidencia prom | fallos ocupado / esc. esperando / CAS (prom) |
|---|---|---|---|---|---|
| cond lectores | 1 1 20 500 500 | 5/5 | 5/5 | 19.0 | - |
| cond escritores | 1 1 20 500 500 | 5/5 | 5/5 | 1.2 | - |
| cond fifo | 1 1 20 500 500 | 5/5 | 5/5 | 0.0 | - |
| cond lectores | 6 2 100 200 500 | 5/5 | 5/5 | 587.4 | - |
| cond escritores | 6 2 100 200 500 | 5/5 | 5/5 | 22.4 | - |
| cond fifo | 6 2 100 200 500 | 5/5 | 5/5 | 400.2 | - |
| cond lectores | 2 6 100 500 200 | 5/5 | 5/5 | 198.0 | - |
| cond escritores | 2 6 100 500 200 | 5/5 | 5/5 | 3.0 | - |
| cond fifo | 2 6 100 500 200 | 5/5 | 5/5 | 20.8 | - |
| cond lectores | 8 8 100 0 0 | 5/5 | 5/5 | 0.0 | - |
| cond escritores | 8 8 100 0 0 | 5/5 | 5/5 | 0.0 | - |
| cond fifo | 8 8 100 0 0 | 5/5 | 5/5 | 4.4 | - |
| cond lectores | 8 1 200 1000 100 | 5/5 | 5/5 | 1590.8 | - |
| cond escritores | 8 1 200 1000 100 | 5/5 | 5/5 | 248.6 | - |
| cond fifo | 8 1 200 1000 100 | 5/5 | 5/5 | 1399.2 | - |

## E2: politica escritores, notraza (promedios)

| modo | L E K dl de | correcto | pared ms | cpu ms | espera L prom/max us | espera E prom/max us | max L simult | fallos ocupado / esc. esperando / CAS |
|---|---|---|---|---|---|---|---|---|
| cond | 1 1 20 500 500 | 5/5 | 28.6 | 4.2 | 726.9 / 14528.4 | 32.3 / 630.9 | 1.0 | - |
| cond | 6 2 100 200 500 | 5/5 | 241.7 | 181.9 | 1998.7 / 200581.0 | 976.0 / 11477.4 | 6.0 | - |
| cond | 2 6 100 500 200 | 5/5 | 436.0 | 437.6 | 3665.8 / 366871.8 | 2952.7 / 18652.5 | 2.0 | - |
| cond | 8 8 10000 0 0 | 5/5 | 521.6 | 1196.2 | 49.2 / 456865.2 | 38.0 / 39343.7 | 3.2 | - |
| cond | 8 1 200 1000 100 | 5/5 | 596.2 | 382.2 | 1724.6 / 56851.6 | 1430.1 / 3005.1 | 8.0 | - |
