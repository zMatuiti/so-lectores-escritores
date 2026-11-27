#pragma once

#include "monitor_rw.h"

#include <string>
#include <vector>

struct ResultadoVerificacion {
    bool politica_ok = true;
    long violaciones = 0;
    std::string primera_violacion;  // "anotacion N: regla"
    // cuantas veces la regla de la politica llego a ponerse a prueba (R6)
    long evidencia = 0;
    long indice_evidencia = -1;     // primera anotacion que aporta evidencia
};

ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica);
