#include <cstdint>
#include <atomic>

#include <control_rw.h>

class ControlAtomicoRW : public ControlRW {
    public:
    ControlAtomicoRW();

    //static_assert(std::atomic<std::uint64_t>::is_always_lock_free, "El CAS debe ser lock-free a nivel de hardware");

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    //contadores de intentos fallidos por causa
    long obtener_fallos_recurso_ocupado() const;
    long obtener_fallos_escritores_esperando() const;
    long obtener_fallos_cas() const;
private:
    //estado empaquetado en una única palabra de 64 bits
    std::atomic<std::uint64_t> estado;
    
    // Contadores de diagnóstico
    std::atomic<long> fallos_recurso_ocupado{0};
    std::atomic<long> fallos_escritores_esperando{0};
    std::atomic<long> fallos_cas{0};
    
    //manipulacion bits
    static constexpr uint64_t MASK_LECTORAS = 0x3FF;      // Bits 0-9 (hasta 1023)
    static constexpr uint64_t BIT_ESCRITORA = 0x1 << 10;  // Bit 10
    static constexpr uint64_t MASK_ESPERANDO = 0x3FF << 11; // Bits 11-20
    
    static inline uint64_t get_lectoras(uint64_t val) { return val & MASK_LECTORAS; }
    static inline bool get_escritora_activa(uint64_t val) { return (val & BIT_ESCRITORA) != 0; }
    static inline uint64_t get_esperando(uint64_t val) { return (val & MASK_ESPERANDO) >> 11; }
};
