#include <control_atomico_rw.h>
#include <thread>

ControlAtomicoRW::ControlAtomicoRW() : estado(0) {
    
}

void ControlAtomicoRW::entrar_lectura() {
    uint64_t actual = estado.load();//
    while (true) {
        bool esc_activa = get_escritora_activa(actual);
        uint64_t esc_esperando = get_esperando(actual);

        // R4: Si hay escritora activa O escritoras esperando, la lectora no entra
        if (esc_activa || esc_esperando > 0) {
            fallos_escritores_esperando.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::yield(); // Espera activa
            actual = estado.load();
            continue;
        }
        uint64_t nuevo = actual + 1; // suma 1 a lectores activos
        
        if (estado.compare_exchange_weak(actual, nuevo, std::memory_order_acq_rel)) {
            return; // Éxito
        }
        
        // Si el CAS falla, el valor de 'actual' se actualiza solo
        fallos_cas.fetch_add(1, std::memory_order_relaxed);
    }
}

void entrar_escritura() {
    //
}

void ControlAtomicoRW::salir_lectura() {
    estado.fetch_sub(1, std::memory_order_acq_rel); // se resta 1 a lectores
}

void ControlAtomicoRW::entrar_escritura() {
    //Registrarse como esperando (fetch_add en el campo de espera)
    //Sumamos 1 en el bit 11 en adelante (1024 = 1 << 10... espera, es 1<<11 = 2048)
    estado.fetch_add(1ULL << 11, std::memory_order_acq_rel);

    uint64_t actual = estado.load();
    while (true) {
        bool esc_activa = get_escritora_activa(actual);
        uint64_t lectoras = get_lectoras(actual);

        if (esc_activa || lectoras > 0) {
            fallos_recurso_ocupado.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::yield(); // Espera activa
            actual = estado.load();
            continue;
        }

        // Intentar CAS: marcar escritora activa (bit 10) y restar 1 a esperando (restar 1<<11)
        uint64_t nuevo = (actual | BIT_ESCRITORA) - (1ULL << 11);

        if (estado.compare_exchange_weak(actual, nuevo, std::memory_order_acq_rel)) {
            return; // Éxito
        }
        
        fallos_cas.fetch_add(1, std::memory_order_relaxed);
    }
}

void ControlAtomicoRW::salir_escritura() {
    // Limpiar el bit de escritora activa
    estado.fetch_and(~BIT_ESCRITORA, std::memory_order_acq_rel); 
}

long ControlAtomicoRW::obtener_fallos_recurso_ocupado() const { return fallos_recurso_ocupado.load(); }
long ControlAtomicoRW::obtener_fallos_escritores_esperando() const { return fallos_escritores_esperando.load(); }
long ControlAtomicoRW::obtener_fallos_cas() const { return fallos_cas.load(); }