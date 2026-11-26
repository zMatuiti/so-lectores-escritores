Tarea 2 de Sistemas Operativos
Lectores y escritores

Compilación

Se requiere Linux, g++ con soporte para C++17 y make. Desde la carpeta
del repositorio, ejecutar:

    make

Uso

    ./rw cond <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

Las políticas disponibles son lectores, escritores y fifo. L y E son
las cantidades de hebras lectoras y escritoras, y K es la cantidad de
operaciones que realiza cada hebra. Las duraciones están en
microsegundos. Una duración de cero omite la pausa.

Por ejemplo, para ejecutar 100 operaciones por hebra con 6 lectoras,
2 escritoras y prioridad para las escritoras:

    ./rw cond escritores 6 2 100 200 500

Para repetir esa ejecución con la traza desactivada:

    ./rw cond escritores 6 2 100 200 500 notraza

El resumen muestra los valores finales del registro, los errores
detectados, el máximo de lectoras simultáneas, el tiempo de pared y
el tiempo de CPU del proceso. La espera promedio y máxima se informa
por separado para lectoras y escritoras. Con traza habilitada también
se informa la cantidad de anotaciones.

En esta versión está disponible el modo cond. La integración del modo
atomic y la verificación automática de la traza están pendientes.
