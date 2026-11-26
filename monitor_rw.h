#pragma once

#include "control_rw.h"

#include <array>
#include <condition_variable>
#include <mutex>
#include <vector>

enum class Politica { Lectores, Escritores, Fifo };
enum class Tipo { Lectora, Escritora };
enum class Accion { Pide, Entra, Sale };

struct AnotacionTraza {
    int hebra;
    Tipo tipo;
    Accion accion;
    long turno;
};

// cada hebra asigna su identificador antes de pedir acceso
extern thread_local int id_hebra;

class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p, bool con_traza = true);
    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;
    std::vector<AnotacionTraza> obtener_traza();

private:
    void entrar(Tipo tipo);
    void salir(Tipo tipo);
    bool puede_entrar(Tipo tipo, long turno) const;
    void anotar(Tipo tipo, Accion accion, long turno);

    const Politica politica;
    const bool con_traza;
    std::mutex m;
    std::condition_variable cambio;
    std::vector<AnotacionTraza> traza;
    int lectoras_activas = 0;
    bool escritora_activa = false;
    int lectoras_pendientes = 0;
    int escritoras_pendientes = 0;
    long siguiente_turno = 0;
    long turno_admisible = 0;
    std::array<long, 1000> turno_por_hebra{};
};
