#pragma once
#include <cstdint>
#include <atomic>
#include <array>

#include <control_rw.h>

class ControlAtomicoRW : public ControlRW {
    public:
    ControlAtomicoRW();

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    //contadores de intentos fallidos por causa
    // Causas (si en un intento se cumplen varias, cuenta como "ocupado"):
    //   ocupado : escritora activa o, para una escritora, lectoras activas
    //   escritoras esperando: solo lectoras, sin escritora activa pero con escritoras esperando
    //   cas : CAS fallido (otra hebra cambió la palabra, o fallo espurio de weak)
    long obtener_fallos_recurso_ocupado() const;
    long obtener_fallos_escritores_esperando() const;
    long obtener_fallos_cas() const;

private:
    static constexpr int MAX_HEBRAS = 1000; // L+E <= 1000
    //Contadores locales de una hebra. alignas(64): una línea de caché por
    //hebra, así contar no genera false sharing ni contención.
    struct alignas(64) Contadores {
        long ocupado = 0;
        long esperando = 0;
        long cas = 0;
    };

    //estado empaquetado en una única palabra de 64 bits
    std::atomic<std::uint64_t> estado;
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free, "El CAS debe ser lock-free a nivel de hardware");
    
    // Indexado por id_hebra: cada hebra escribe solo su casilla.
    std::array<Contadores, MAX_HEBRAS> contadores{};

    // Casilla de la hebra actual (o una local descartable si id_hebra no es válido).
    Contadores& mis_contadores(Contadores& descarte);
    // // Contadores de diagnóstico
    std::atomic<long> fallos_recurso_ocupado{0};
    std::atomic<long> fallos_escritores_esperando{0};
    std::atomic<long> fallos_cas{0};
    
    //manipulacion bits
    static constexpr uint64_t MASK_LECTORAS = 0x3FF; // Bits 0-9 (hasta 1023)
    static constexpr uint64_t BIT_ESCRITORA = 0x1 << 10;  // Bit 10
    static constexpr uint64_t MASK_ESPERANDO = 0x3FF << 11; // Bits 11-20
    static constexpr std::uint64_t UNIDAD_ESPERANDO = 1ULL << SHIFT_ESPERANDO;
    static constexpr std::uint64_t MASK_ESPERANDO = 0x3FFULL << SHIFT_ESPERANDO;  // bits 11-20

    static inline uint64_t get_lectoras(uint64_t val) { return val & MASK_LECTORAS; }
    static inline bool get_escritora_activa(uint64_t val) { return (val & BIT_ESCRITORA) != 0; }
    static inline std::uint64_t get_esperando(std::uint64_t v) {return (v & MASK_ESPERANDO) >> SHIFT_ESPERANDO;
    }
};
