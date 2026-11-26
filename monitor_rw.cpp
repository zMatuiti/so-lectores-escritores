#include "monitor_rw.h"

thread_local int id_hebra = -1;

MonitorRW::MonitorRW(Politica p, bool con_traza)
    : politica(p), con_traza(con_traza)
{
}

bool MonitorRW::puede_entrar(Tipo tipo, long turno) const
{
    const bool es_escritora = tipo == Tipo::Escritora;
    if (escritora_activa || (es_escritora && lectoras_activas > 0)) {
        return false;
    }
    switch (politica) {
    case Politica::Lectores:
        return !es_escritora || lectoras_pendientes == 0;
    case Politica::Escritores:
        return es_escritora || escritoras_pendientes == 0;
    case Politica::Fifo:
        return turno == turno_admisible;
    }
    return false;
}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno)
{
    if (con_traza) {
        traza.push_back({id_hebra, tipo, accion, turno});
    }
}

void MonitorRW::entrar(Tipo tipo)
{
    std::unique_lock<std::mutex> lock(m);
    const bool es_escritora = tipo == Tipo::Escritora;
    int& pendientes = es_escritora ? escritoras_pendientes : lectoras_pendientes;
    // el turno se toma bajo el mutex para fijar el orden de llegada
    const long turno = politica == Politica::Fifo ? siguiente_turno++ : -1;
    ++pendientes;
    anotar(tipo, Accion::Pide, turno);
    cambio.wait(lock, [this, tipo, turno] { return puede_entrar(tipo, turno); });

    --pendientes;
    if (es_escritora) {
        escritora_activa = true;
    } else {
        ++lectoras_activas;
    }
    if (politica == Politica::Fifo) {
        ++turno_admisible;
        if (con_traza) {
            turno_por_hebra.at(id_hebra) = turno;
        }
        // la siguiente lectora puede entrar sin esperar a que salga esta
        if (!es_escritora) {
            cambio.notify_all();
        }
    }
    anotar(tipo, Accion::Entra, turno);
}

void MonitorRW::salir(Tipo tipo)
{
    std::lock_guard<std::mutex> lock(m);
    const bool es_escritora = tipo == Tipo::Escritora;
    if (es_escritora) {
        escritora_activa = false;
    } else {
        --lectoras_activas;
    }
    const long turno = con_traza && politica == Politica::Fifo
        ? turno_por_hebra.at(id_hebra) : -1;
    anotar(tipo, Accion::Sale, turno);
    if (es_escritora || lectoras_activas == 0) {
        cambio.notify_all();
    }
}

void MonitorRW::entrar_lectura() { entrar(Tipo::Lectora); }
void MonitorRW::salir_lectura() { salir(Tipo::Lectora); }
void MonitorRW::entrar_escritura() { entrar(Tipo::Escritora); }
void MonitorRW::salir_escritura() { salir(Tipo::Escritora); }

std::vector<AnotacionTraza> MonitorRW::obtener_traza()
{
    std::lock_guard<std::mutex> lock(m);
    return traza;
}
