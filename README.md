# Lectores y escritores

Tarea 2 de Sistemas Operativos, Universidad de Concepción, 2026.

El programa simula hebras que leen y modifican un registro compartido.
El monitor admite tres políticas: preferencia a lectoras, preferencia a
escritoras y FIFO.

## Compilación

En Linux o WSL, con `g++` compatible con C++17 y `make`, ejecutar desde
la carpeta del repositorio:

```sh
make
```

## Uso

```text
./rw cond <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
```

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

## Archivos

- `main.cpp` valida los argumentos, ejecuta las hebras y reúne las mediciones.
- `monitor_rw.cpp` y `monitor_rw.h` implementan el monitor y registran su traza.
- `control_rw.h` define la interfaz común para el monitor y la variante atómica.

El modo `cond` está disponible. Queda pendiente integrar el modo
`atomic` y el verificador de trazas.

## Modo atómico
El programa también incluye la implementación de la política de escritores
usando operaciones atómicas y CAS (sin mutex). Para ejecutarla, usa el modo
`atomic`:

./rw atomic escritores <L> <E> <K> <dur_lec_us> <dur_esc_us>

Al finalizar, imprimirá las mismas métricas de invariantes que el modo `cond`,
además de la cantidad de intentos fallidos de admisión separados por causa:
`fallos_ocupado`, `fallos_escritoras_esperando` y `fallos_cas`.