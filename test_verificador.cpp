// Comprueba que verificar_traza acepta trazas validas y detecta cada violacion.
#include "verificador.h"

#include <cassert>
#include <iostream>

thread_local int id_hebra = -1;  // monitor_rw.cpp no se enlaza aqui

namespace {
constexpr Tipo L = Tipo::Lectora, E = Tipo::Escritora;
constexpr Accion P = Accion::Pide, N = Accion::Entra, S = Accion::Sale;

bool ok(std::vector<AnotacionTraza> t, Politica p) { return verificar_traza(t, p).politica_ok; }
}

int main()
{
    // todas: escritora entra con lectora activa
    assert(!ok({{0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {1, E, N, -1},
                {0, L, S, -1}, {1, E, S, -1}}, Politica::Escritores));

    // escritores: lectora 2 pide con escritora 1 esperando y entra despues de ella
    const std::vector<AnotacionTraza> esc = {
        {0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {2, L, P, -1}, {0, L, S, -1},
        {1, E, N, -1}, {1, E, S, -1}, {2, L, N, -1}, {2, L, S, -1}};
    auto r = verificar_traza(esc, Politica::Escritores);
    assert(r.politica_ok && r.evidencia == 1 && r.indice_evidencia == 3);
    // misma traza pero la lectora se adelanta a la escritora pendiente
    assert(!ok({{0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {2, L, P, -1}, {2, L, N, -1},
                {0, L, S, -1}, {2, L, S, -1}, {1, E, N, -1}, {1, E, S, -1}},
               Politica::Escritores));

    // lectores: lectora entra pese a escritora pendiente (evidencia)
    const std::vector<AnotacionTraza> lec = {
        {0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {2, L, P, -1}, {2, L, N, -1},
        {0, L, S, -1}, {2, L, S, -1}, {1, E, N, -1}, {1, E, S, -1}};
    r = verificar_traza(lec, Politica::Lectores);
    assert(r.politica_ok && r.evidencia == 1);
    // lectores: escritora entra con lectora pendiente
    assert(!ok({{1, E, P, -1}, {1, E, N, -1}, {0, L, P, -1}, {2, E, P, -1}, {1, E, S, -1},
                {2, E, N, -1}, {2, E, S, -1}, {0, L, N, -1}, {0, L, S, -1}},
               Politica::Lectores));
    // lectores: lectora pide sin escritora activa y otra anotacion se intercala
    assert(!ok({{0, L, P, -1}, {1, E, P, -1}, {0, L, N, -1}, {0, L, S, -1},
                {1, E, N, -1}, {1, E, S, -1}}, Politica::Lectores));

    // fifo: dos lectoras concurrentes en orden de turno (evidencia)
    const std::vector<AnotacionTraza> fifo = {
        {0, L, P, 0}, {0, L, N, 0}, {1, L, P, 1}, {1, L, N, 1}, {2, E, P, 2},
        {0, L, S, 0}, {1, L, S, 1}, {2, E, N, 2}, {2, E, S, 2}};
    r = verificar_traza(fifo, Politica::Fifo);
    assert(r.politica_ok && r.evidencia == 1);
    // fifo: el turno 1 entra antes que el turno 0
    assert(!ok({{0, E, P, 0}, {1, L, P, 1}, {1, L, N, 1}, {1, L, S, 1},
                {0, E, N, 0}, {0, E, S, 0}}, Politica::Fifo));

    // fifo: la hebra 1 entra con el turno 0, que pidio la hebra 0
    r = verificar_traza({{0, L, P, 0}, {1, L, P, 1}, {1, L, N, 0}, {0, L, N, 1},
                         {1, L, S, 0}, {0, L, S, 1}}, Politica::Fifo);
    assert(!r.politica_ok && r.primera_violacion.rfind("anotacion 2:", 0) == 0);
    // fifo: sale con un turno distinto al que uso para entrar
    assert(!ok({{0, L, P, 0}, {0, L, N, 0}, {0, L, S, 7}}, Politica::Fifo));

    // los contadores cuadran pero entra una hebra que no pidio
    assert(!ok({{0, L, P, -1}, {1, L, N, -1}, {1, L, S, -1}}, Politica::Escritores));
    // sale una hebra distinta de la que entro
    assert(!ok({{0, L, P, -1}, {0, L, N, -1}, {1, L, S, -1}}, Politica::Escritores));
    // entra como escritora tras pedir como lectora
    assert(!ok({{0, L, P, -1}, {0, E, N, -1}, {0, E, S, -1}}, Politica::Escritores));
    // pide de nuevo sin haber salido
    assert(!ok({{0, L, P, -1}, {0, L, N, -1}, {0, L, P, -1}}, Politica::Escritores));

    // traza incompleta: hebra pendiente al final
    assert(!ok({{0, L, P, -1}}, Politica::Escritores));

    std::cout << "test_verificador: OK\n";
}
