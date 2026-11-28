#include <array>
#include <condition_variable>
#include <mutex>
#include <vector>
#include <atomic>
#include <thread>

#include <monitor_rw.h>

enum class Politica {Lectores, Escritores, Fifo};

class MonitorRW : public ControlatomicoRW {
public:
    explicit MonitorRW(Politica p);
    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;
    std::vector<AnotacionTraza> obtener_traza();
private:
    Politica politica;
    std::mutex m; 
    std::vector<AnotacionTraza> traza;
   
};
