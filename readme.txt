# Lectores y escritores

Tarea 2 de Sistemas Operativos, Universidad de Concepción, 2026.

El programa simula hebras que leen y modifican un registro compartido.
El modo `cond` (monitor con mutex y variables de condición) admite tres
políticas: preferencia a lectoras, preferencia a escritoras y FIFO. El
modo `atomic` (solo operaciones atómicas y CAS) admite la política de
escritoras.

## Compilación

En Linux o WSL, con `g++` compatible con C++17 y `make`, ejecutar desde
la carpeta del repositorio:

```sh
make
```

## Uso

```text
./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
```

`modo` puede ser `cond` o `atomic`; `atomic` solo acepta `escritores`.
`politica` puede ser `lectores`, `escritores` o `fifo`. `L` y `E` indican
las cantidades de hebras lectoras y escritoras. Cada hebra realiza
`K` operaciones. Las duraciones se indican en microsegundos. Usar
`0` omite la pausa.

Por ejemplo, para ejecutar 100 operaciones por hebra con 6 lectoras,
2 escritoras y preferencia a escritoras:

```sh
./rw cond escritores 6 2 100 200 500
```

Agregar `notraza` al final desactiva el registro de eventos durante
las mediciones. El resumen informa el estado final del registro,
las inconsistencias y solapamientos detectados, el máximo de lectoras
simultáneas y los tiempos de pared, CPU y espera.

Con traza activa, el programa también ejecuta `verificar_traza` e informa
`politica_ok=SI/NO`, el número de violaciones (y la primera, con su número
de anotación) y el indicador de `evidencia` de R6:

- `lectores`: lectoras que entraron con escritoras pendientes.
- `escritores`: lectoras que pidieron con escritoras pendientes.
- `fifo`: lectoras que entraron con otra lectora activa.

Definir la variable de entorno `RW_FRAGMENTO=1` imprime las anotaciones
alrededor de la primera evidencia, para el anexo del informe.

## Pruebas

```sh
make test            # el verificador acepta trazas validas y detecta cada violacion
./experimentos.sh    # E1 y E2 con 5 repeticiones (o ./experimentos.sh N)
```

Si alguna ejecución de `./rw` falla (`correcto=NO`, `politica_ok=NO`,
error o señal), `experimentos.sh` se detiene con código 1 y muestra esa
salida. Si todo pasa, deja en `resultados/`:

- `e1.csv`: cada ejecución de E1 (tres políticas `cond` y `atomic escritores`).
- `e2.csv`: cada ejecución de E2 (`escritores`, `notraza`, `8 8 10000 0 0`).
- `resumen.md`: tablas con conteos de E1 y promedios de E2.
- `fragmentos.txt`: un fragmento de traza por política.

Para buscar carreras de datos con ThreadSanitizer (la ausencia de
alertas no prueba corrección):

```sh
g++ -std=c++17 -O1 -g -fsanitize=thread -pthread main.cpp monitor_rw.cpp control_atomico_rw.cpp verificador.cpp -o rw_tsan
./rw_tsan cond fifo 6 2 50 50 50
```

## Archivos

- `main.cpp` valida los argumentos, ejecuta las hebras y reúne las mediciones.
- `monitor_rw.cpp` y `monitor_rw.h` implementan el monitor y registran su traza.
- `control_atomico_rw.cpp` y `control_atomico_rw.h` implementan la variante atómica.
- `verificador.cpp` y `verificador.h` revisan la traza según la política (R6).
- `test_verificador.cpp` prueba el verificador con trazas sintéticas.
- `experimentos.sh` ejecuta E1 y E2 y resume los resultados.
- `control_rw.h` define la interfaz común para el monitor y la variante atómica.

## Modo atómico
El programa también incluye la implementación de la política de escritores
usando operaciones atómicas y CAS (sin mutex). Para ejecutarla, usa el modo
`atomic`:

```sh
./rw atomic escritores 6 2 100 200 500
```

Al finalizar, imprimirá las mismas métricas de invariantes que el modo `cond`,
además de la cantidad de intentos fallidos de admisión separados por causa:
`fallos_ocupado`, `fallos_escritoras_esperando` y `fallos_cas`.
