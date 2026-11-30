#include "verificador.h"

#include <cstddef>
#include <unordered_map>

namespace {
void violar(ResultadoVerificacion& r, std::size_t i, const char* regla)
{
    if (r.violaciones++ == 0) {
        r.primera_violacion = "anotacion " + std::to_string(i) + ": " + regla;
    }
    r.politica_ok = false;
}

void evidenciar(ResultadoVerificacion& r, std::size_t i)
{
    if (r.evidencia++ == 0) {
        r.indice_evidencia = static_cast<long>(i);
    }
}

// solicitud en curso de una hebra: Pide la deja pendiente, Entra activa, Sale libre
struct Solicitud {
    enum Fase { Libre, Pendiente, Activa } fase = Libre;
    Tipo tipo = Tipo::Lectora;
    long turno = -1;
};
}

// recorre la traza reconstruyendo lectoras/escritoras activas y pendientes
ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica)
{
    ResultadoVerificacion r;
    long lec_activas = 0, esc_activas = 0, lec_pendientes = 0, esc_pendientes = 0;
    long entradas = 0, pedidos = 0;
    // cada anotacion debe continuar la solicitud de su propia hebra
    std::unordered_map<int, Solicitud> solicitudes;

    for (std::size_t i = 0; i < traza.size(); ++i) {
        const AnotacionTraza& a = traza[i];
        const bool lectora = a.tipo == Tipo::Lectora;
        long& activas = lectora ? lec_activas : esc_activas;
        long& pendientes = lectora ? lec_pendientes : esc_pendientes;
        Solicitud& s = solicitudes[a.hebra];

        switch (a.accion) {
        case Accion::Pide:
            if (s.fase != Solicitud::Libre) {
                violar(r, i, "la hebra pide con una solicitud en curso");
                continue;
            }
            if (politica == Politica::Fifo && a.turno != pedidos) {
                violar(r, i, "fifo: los turnos no son consecutivos desde 0");
            }
            ++pedidos;
            if (lectora && politica == Politica::Escritores && esc_pendientes > 0) {
                evidenciar(r, i);
            }
            if (lectora && politica == Politica::Lectores && esc_activas == 0) {
                const bool siguiente_es_su_entra = i + 1 < traza.size() &&
                    traza[i + 1].accion == Accion::Entra &&
                    traza[i + 1].tipo == Tipo::Lectora &&
                    traza[i + 1].hebra == a.hebra;
                if (!siguiente_es_su_entra) {
                    violar(r, i, "lectores: lectora pide sin escritora activa y no entra de inmediato");
                }
            }
            s = {Solicitud::Pendiente, a.tipo, a.turno};
            ++pendientes;
            break;

        case Accion::Entra:
            if (s.fase != Solicitud::Pendiente || s.tipo != a.tipo) {
                violar(r, i, "la hebra entra sin una solicitud pendiente propia de ese tipo");
                continue;
            }
            if (lectora ? esc_activas > 0 : (lec_activas > 0 || esc_activas > 0)) {
                violar(r, i, lectora ? "todas: lectora entra con escritora activa"
                                     : "todas: escritora entra con hebras activas");
            }
            switch (politica) {
            case Politica::Lectores:
                if (!lectora && lec_pendientes > 0) {
                    violar(r, i, "lectores: escritora entra con lectoras pendientes");
                }
                if (lectora && esc_pendientes > 0) {
                    evidenciar(r, i);
                }
                break;
            case Politica::Escritores:
                if (lectora && esc_pendientes > 0) {
                    violar(r, i, "escritores: lectora entra con escritoras pendientes");
                }
                break;
            case Politica::Fifo:
                if (a.turno != s.turno) {
                    violar(r, i, "fifo: la hebra entra con un turno que no es el suyo");
                } else if (a.turno != entradas) {
                    violar(r, i, "fifo: el k-esimo Entra no corresponde al turno k");
                }
                if (lectora && lec_activas > 0) {
                    evidenciar(r, i);
                }
                break;
            }
            s.fase = Solicitud::Activa;
            ++entradas;
            --pendientes;
            ++activas;
            break;

        case Accion::Sale:
            if (s.fase != Solicitud::Activa || s.tipo != a.tipo) {
                violar(r, i, "la hebra sale sin estar activa con ese tipo");
                continue;
            }
            if (politica == Politica::Fifo && a.turno != s.turno) {
                violar(r, i, "fifo: la hebra sale con un turno que no es el suyo");
            }
            s.fase = Solicitud::Libre;
            --activas;
            break;
        }
    }
    if (lec_activas || esc_activas || lec_pendientes || esc_pendientes) {
        violar(r, traza.size(), "la traza termina con hebras activas o pendientes");
    }
    return r;
}
