#include "monitor_rw.h"
#include "control_atomico_rw.h"
#include "verificador.h"
#include <memory>
#include <atomic>
#include <cstdlib>
#include <charconv>
#include <chrono>
#include <ctime>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>
#include <iostream>
#include <algorithm>

// g++ -std=c++17 -O2 -Wall -Wextra -pthread main.cpp monitor_rw.cpp control_atomico_rw.cpp -o rw

namespace {
using Reloj = std::chrono::steady_clock;
using Microsegundos = std::chrono::microseconds;
};

struct Config {
    Politica politica;
    std::string_view nombre_politica;
    std::string_view modo;
    int lectoras;
    int escritoras;
    long operaciones;
    Microsegundos pausa_lectura;
    Microsegundos pausa_escritura;
    bool con_traza;
};

struct Registro {
    long version = 0;
    long doble_version = 0;
};

struct Esperas {
    long cantidad = 0;
    long double suma_us = 0;
    long double maximo_us = 0;

    void agregar(long double espera)
    {
        ++cantidad;
        suma_us += espera;
        if (espera > maximo_us) {
            maximo_us = espera;
        }
    }
};

struct Diagnostico {
    // los bits bajos cuentan lectoras y los altos cuentan escritoras
    static constexpr unsigned unidad_escritora = 1024;
    std::atomic<unsigned> ocupacion{0};
    std::atomic<unsigned> maximo_lectoras{0};
    std::atomic<long> solapamientos{0};

    bool entrar(bool escritora)
    {
        const unsigned unidad = escritora ? unidad_escritora : 1;
        const unsigned anterior = ocupacion.fetch_add(unidad);
        const bool compatible = escritora ? anterior == 0 : anterior < unidad_escritora;
        if (!compatible) {
            ++solapamientos;
        }
        if (!escritora) {
            const unsigned lectoras = anterior % unidad_escritora + 1;
            unsigned maximo = maximo_lectoras.load();
            while (maximo < lectoras &&
                   !maximo_lectoras.compare_exchange_weak(maximo, lectoras)) {
            }
        }
        return compatible;
    }

    void salir(bool escritora)
    {
        ocupacion.fetch_sub(escritora ? unidad_escritora : 1);
    }
};

long leer_numero(std::string_view texto, long minimo)
{
    long valor = 0;
    const char* fin = texto.data() + texto.size();
    const auto resultado = std::from_chars(texto.data(), fin, valor);
    if (resultado.ec != std::errc{} || resultado.ptr != fin || valor < minimo) {
        throw std::invalid_argument("parámetro numérico inválido");
    }
    return valor;
}

Config leer_config(int argc, char** argv)
{
    if (argc != 8 && argc != 9) {
        throw std::invalid_argument(
            "uso: ./rw <modo> <politica> <l> <e> <k> <dur_lec_us> <dur_esc_us> [notraza]");
    }
    const std::string_view modo = argv[1];
    const std::string_view nombre = argv[2];
    if (modo == "atomic" && nombre != "escritores") {
        throw std::invalid_argument("modo atomic implementa solo política de escritores");
    }
    if (modo != "cond" && modo != "atomic") {
        throw std::invalid_argument("modo invalido (use cond o atomic)");
    }

    Politica politica;
    if (nombre == "lectores") {
        politica = Politica::Lectores;
    } else if (nombre == "escritores") {
        politica = Politica::Escritores;
    } else if (nombre == "fifo") {
        politica = Politica::Fifo;
    } else {
        throw std::invalid_argument("politica invalida");
    }
    if (argc == 9 && std::string_view(argv[8]) != "notraza") {
        throw std::invalid_argument("opcion invalida");
    }

    const long lectoras = leer_numero(argv[3], 1);
    const long escritoras = leer_numero(argv[4], 1);
    const long operaciones = leer_numero(argv[5], 1);
    if (lectoras > 1000 || escritoras > 1000 - lectoras) {
        throw std::invalid_argument("se permiten hasta 1000 hebras");
    }
    const long maximo = std::numeric_limits<long>::max();
    if (operaciones > maximo / (lectoras + escritoras) ||
        operaciones > maximo / (2 * escritoras)) {
        throw std::invalid_argument("los totales exceden el rango de long");
    }
    return {politica, nombre, modo, static_cast<int>(lectoras), static_cast<int>(escritoras),
            operaciones, Microsegundos(leer_numero(argv[6], 0)),
            Microsegundos(leer_numero(argv[7], 0)), argc == 8};
}

long double cpu_segundos()
{
    timespec tiempo{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &tiempo) != 0) {
        throw std::runtime_error("no se pudo medir el tiempo de cpu");
    }
    return tiempo.tv_sec + tiempo.tv_nsec / 1e9L;
}

struct ResultadoHebra {
    Esperas esperas;
    long inconsistencias = 0;
};

void trabajar(int id, const Config& config, ControlRW& control, Registro& registro,
              Diagnostico& diagnostico, ResultadoHebra& resultado)
{
    id_hebra = id;
    const bool escritora = id >= config.lectoras;
    const auto pausa = escritora ? config.pausa_escritura : config.pausa_lectura;
    for (long i = 0; i < config.operaciones; ++i) {
        const auto pide = Reloj::now();
        if (escritora) {
            control.entrar_escritura();
        } else {
            control.entrar_lectura();
        }
        const auto entra = Reloj::now();
        // si falla la exclusion esta solicitud evita tocar el registro
        if (diagnostico.entrar(escritora)) {
            if (escritora) {
                ++registro.version;
                registro.doble_version = 2 * registro.version;
            } else if (registro.doble_version != 2 * registro.version) {
                ++resultado.inconsistencias;
            }
        }
        if (pausa.count() > 0) {
            std::this_thread::sleep_for(pausa);
        }
        diagnostico.salir(escritora);
        if (escritora) {
            control.salir_escritura();
        } else {
            control.salir_lectura();
        }
        resultado.esperas.agregar(
            std::chrono::duration<long double, std::micro>(entra - pide).count());
    }
}

void mostrar_esperas(std::string_view tipo, const Esperas& esperas)
{
    std::cout << "espera_" << tipo << "_promedio_us="
              << esperas.suma_us / esperas.cantidad << '\n'
              << "espera_" << tipo << "_maxima_us=" << esperas.maximo_us << '\n';
}

int ejecutar(const Config& config, ControlRW& control)
{
    const int cantidad = config.lectoras + config.escritoras;
    Registro registro;
    Diagnostico diagnostico;
    std::vector<ResultadoHebra> resultados(cantidad);
    std::vector<std::thread> hebras;
    hebras.reserve(cantidad);

    const auto inicio = Reloj::now();
    const auto cpu_inicio = cpu_segundos();
    try {
        for (int id = 0; id < cantidad; ++id) {
            hebras.emplace_back([&, id] {
                trabajar(id, config, control, registro, diagnostico, resultados[id]);
            });
        }
    } catch (const std::system_error& error) {
        // las hebras que alcanzaron a partir pueden terminar por su cuenta
        for (auto& hebra : hebras) {
            hebra.join();
        }
        throw std::runtime_error(std::string("error al crear hebras: ") + error.what());
    }
    for (auto& hebra : hebras) {
        hebra.join();
    }
    const auto fin = Reloj::now();
    const auto cpu_total = cpu_segundos() - cpu_inicio;

    Esperas esperas[2];
    long inconsistencias = 0;
    for (int id = 0; id < cantidad; ++id) {
        const auto& resultado = resultados[id];
        auto& total = esperas[id >= config.lectoras];
        total.cantidad += resultado.esperas.cantidad;
        total.suma_us += resultado.esperas.suma_us;
        if (resultado.esperas.maximo_us > total.maximo_us) {
            total.maximo_us = resultado.esperas.maximo_us;
        }
        inconsistencias += resultado.inconsistencias;
    }

    const long esperado = config.escritoras * config.operaciones;
    const long solapamientos = diagnostico.solapamientos.load();
    const bool correcto = registro.version == esperado &&
        registro.doble_version == 2 * esperado && inconsistencias == 0 &&
        solapamientos == 0 && diagnostico.ocupacion.load() == 0;
    std::cout << "modo=" << config.modo << " politica=" << config.nombre_politica << '\n'
              << "operaciones=" << cantidad * config.operaciones << '\n'
              << "version_final=" << registro.version << '\n'
              << "doble_version_final=" << registro.doble_version << '\n'
              << "inconsistencias=" << inconsistencias << '\n'
              << "solapamientos=" << solapamientos << '\n'
              << "max_lectoras_simultaneas=" << diagnostico.maximo_lectoras.load() << '\n'
              << "pared_ms=" << std::chrono::duration<double, std::milli>(fin - inicio).count() << '\n'
              << "cpu_ms=" << cpu_total * 1000 << '\n';
    mostrar_esperas("lectoras", esperas[0]);
    mostrar_esperas("escritoras", esperas[1]);
    std::cout << "correcto=" << (correcto ? "SI" : "NO") << '\n';
    return correcto ? 0 : 1;
}

// imprime las anotaciones alrededor de la primera evidencia, para el anexo del informe
void mostrar_fragmento(const std::vector<AnotacionTraza>& traza, long centro)
{
    if (centro < 0) {
        std::cout << "fragmento: sin evidencia en esta ejecucion\n";
        return;
    }
    static const char* acciones[] = {"Pide", "Entra", "Sale"};
    const long desde = std::max(0L, centro - 6);
    const long hasta = std::min(static_cast<long>(traza.size()), centro + 16);
    for (long i = desde; i < hasta; ++i) {
        const auto& a = traza[i];
        std::cout << (i == centro ? "  >> " : "     ") << '#' << i << " hebra " << a.hebra
                  << ' ' << (a.tipo == Tipo::Lectora ? "L" : "E") << ' '
                  << acciones[static_cast<int>(a.accion)];
        if (a.turno >= 0) {
            std::cout << " turno " << a.turno;
        }
        std::cout << '\n';
    }
}

int main(int argc, char** argv)
{
    try {
        const Config config = leer_config(argc, argv);
        // Usamos un puntero a la clase base para manejar ambas implementaciones.
        std::unique_ptr<ControlRW> control;
        MonitorRW* monitor = nullptr;
        ControlAtomicoRW* atomico = nullptr;

        if (config.modo == "cond") {
            monitor = new MonitorRW(config.politica, config.con_traza);
            control.reset(monitor);
        } else {
            atomico = new ControlAtomicoRW();
            control.reset(atomico);
        }

        int estado = ejecutar(config,*control);

        // Impresion de metricas adicionales segun el modo.
        if (atomico != nullptr) {
            std::cout << "fallos_ocupado=" << atomico->obtener_fallos_recurso_ocupado() << '\n'
                      << "fallos_escritoras_esperando=" << atomico->obtener_fallos_escritores_esperando() << '\n'
                      << "fallos_cas=" << atomico->obtener_fallos_cas() << '\n';
        } else if (monitor != nullptr && config.con_traza) {
            const auto traza = monitor->obtener_traza();
            const auto v = verificar_traza(traza, config.politica);
            std::cout << "anotaciones_traza=" << traza.size() << '\n'
                      << "politica_ok=" << (v.politica_ok ? "SI" : "NO") << '\n'
                      << "violaciones=" << v.violaciones << '\n'
                      << "evidencia=" << v.evidencia << '\n';
            if (!v.politica_ok) {
                std::cout << "primera_violacion: " << v.primera_violacion << '\n';
                estado = 1;
            }
            if (std::getenv("RW_FRAGMENTO")) {
                mostrar_fragmento(traza, v.indice_evidencia);
            }
        }
        return estado;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
