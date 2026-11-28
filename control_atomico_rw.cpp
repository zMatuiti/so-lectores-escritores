#include <control_atomico_rw.h>
#include <thread>

extern thread_local int id_hebra;

ControlAtomicoRW::ControlAtomicoRW() : estado(0) {
    
}

ControlAtomicoRW::Contadores& ControlAtomicoRW::mis_contadores(Contadores& descarte)
{
    const int id = id_hebra;
    if (id >= 0 && id < MAX_HEBRAS) {
        return contadores[id];
    }
    return descarte; // id inválido: no se comparte nada, solo se pierde el conteo
}

void ControlAtomicoRW::entrar_lectura() {
    Contadores descarte;
    Contadores& mis = mis_contadores(descarte);
    uint64_t actual = estado.load();//
    for (;;) {
        // Causa "ocupado" tiene prioridad si se cumplen ambas (R10).
        if (get_escritora_activa(actual)) {
            ++mis.ocupado;
            std::this_thread::yield();  // espera activa
            actual = estado.load();
            continue;
        }
        // R4: con escritoras esperando, la lectora no entra.
        if (get_esperando(actual) > 0) {
            ++mis.esperando;
            std::this_thread::yield();
            actual = estado.load();
            continue;
        }
        // Punto de decisión atómico: la condición se evaluó sobre `actual` y el
        // CAS solo tiene éxito si la palabra sigue siendo exactamente `actual`.
        // Si falla, `actual` queda con el valor vigente y se reevalúa todo.
        if (estado.compare_exchange_weak(actual, actual + 1)) {
            return;
        }
        ++mis.cas;
    }
}

void ControlAtomicoRW::salir_lectura() {
    estado.fetch_sub(1); // se resta 1 a lectores
}

void ControlAtomicoRW::entrar_escritura() {
    Contadores descarte;
    Contadores& mis = mis_contadores(descarte);
    //Primero me registro como esperando para que las hebras lectoras que lleguen 
    // despues de esto sepan que voy en camino y no pasen. 
    estado.fetch_add(UNIDAD_ESPERANDO);

    uint64_t actual = estado.load();
    for (;;) {
        if (get_escritora_activa(actual) || get_lectoras(actual) > 0) {
            ++mis.ocupado;
            std::this_thread::yield();  // espera activa
            actual = estado.load();
            continue;
        }
        // Admisión en el mismo CAS: marca activa y se descuenta de esperando.
        // (esperando >= 1 porque esta misma escritora está registrada.)
        const std::uint64_t nuevo = (actual | BIT_ESCRITORA) - UNIDAD_ESPERANDO;
        if (estado.compare_exchange_weak(actual, nuevo)) {
            return;
        }
        ++mis.cas;
    }
}

void ControlAtomicoRW::salir_escritura() {
    // Limpiar el bit de escritora activa
    estado.fetch_and(~BIT_ESCRITORA); 
}

long ControlAtomicoRW::obtener_fallos_recurso_ocupado() const { 
    long total = 0;
    for (const auto& c : contadores) total += c.ocupado;
    return total;
}
long ControlAtomicoRW::obtener_fallos_escritores_esperando() const { 
    long total = 0;
    for (const auto& c : contadores) total += c.esperando;
    return total;
 }
long ControlAtomicoRW::obtener_fallos_cas() const { 
    long total = 0;
    for (const auto& c : contadores) total += c.cas;
    return total;
}