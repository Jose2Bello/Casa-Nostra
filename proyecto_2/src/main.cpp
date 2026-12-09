#include "grafo.hpp"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace grafos;

struct Ciudad {
    std::string nombre;
    int poblacionMiles;

    bool operator==(const Ciudad& otra) const {
        return nombre == otra.nombre;
    }
};

std::ostream& operator<<(std::ostream& os, const Ciudad& c) {
    return os << c.nombre << " (" << c.poblacionMiles << "k hab.)";
}

template <typename T>
void imprimirArreglo(const std::string& titulo, const ArregloDinamico<T>& arr) {
    std::cout << titulo << ": [";
    for (std::size_t i = 0; i < arr.tamano(); ++i) {
        imprimirDatoSeguro(std::cout, arr[i]);
        if (i + 1 < arr.tamano()) std::cout << " -> ";
    }
    std::cout << "]\n";
}

void ejecutarDemostracionAutomatica() {
    std::cout << "\n============================================================\n";
    std::cout << "  DEMOSTRACIÓN AUTOMÁTICA - LIBRERÍA DE GRAFOS GENÉRICA\n";
    std::cout << "============================================================\n\n";

    // 1. GrafoLista con tipo de dato personalizado (struct Ciudad)
    std::cout << "[1] GrafoLista<Ciudad> (No Dirigido, Ponderado):\n";
    GrafoLista<Ciudad> mapa(false, true);
    Ciudad ccs{"Caracas", 3000};
    Ciudad mar{"Maracay", 1200};
    Ciudad val{"Valencia", 1600};
    Ciudad bqt{"Barquisimeto", 1100};
    Ciudad pto{"Puerto La Cruz", 450};

    mapa.agregarVertice(ccs);
    mapa.agregarVertice(mar);
    mapa.agregarVertice(val);
    mapa.agregarVertice(bqt);
    mapa.agregarVertice(pto);

    mapa.agregarArista(ccs, mar, 110.0);
    mapa.agregarArista(mar, val, 52.0);
    mapa.agregarArista(val, bqt, 185.0);
    mapa.agregarArista(ccs, pto, 320.0);
    mapa.agregarArista(mar, bqt, 240.0);

    mapa.imprimir();
    imprimirArreglo("  BFS desde Caracas", mapa.bfs(ccs));
    imprimirArreglo("  DFS desde Caracas", mapa.dfs(ccs));

    auto ruta = mapa.caminoMasCorto(ccs, bqt);
    if (ruta.existe) {
        imprimirArreglo("  Camino más corto Caracas -> Barquisimeto", ruta.camino);
        std::cout << "  Costo total: " << ruta.costoTotal << " km\n";
    }

    auto mst = mapa.kruskal();
    std::cout << "  MST (Kruskal) costo total: " << mst.costoTotal << " km\n\n";

    // 2. GrafoMatriz con std::string (Dirigido, No Ponderado - DAG)
    std::cout << "[2] GrafoMatriz<std::string> (Dirigido, No Ponderado - DAG):\n";
    GrafoMatriz<std::string> materias(true, false);
    materias.agregarVertice("EDD I");
    materias.agregarVertice("EDD II");
    materias.agregarVertice("Algoritmos");
    materias.agregarVertice("Grafos");

    materias.agregarArista("EDD I", "EDD II");
    materias.agregarArista("EDD II", "Algoritmos");
    materias.agregarArista("EDD II", "Grafos");
    materias.agregarArista("Algoritmos", "Grafos");

    materias.imprimir();
    imprimirArreglo("  Orden Topológico", materias.ordenTopologico());
    std::cout << "  ¿Tiene ciclo?: " << (materias.tieneCiclo() ? "Sí" : "No") << "\n";
    std::cout << "  ¿Es bipartito?: " << (materias.esBipartito() ? "Sí" : "No") << "\n";
}

int leerEntero(const std::string& prompt) {
    int valor;
    while (true) {
        std::cout << prompt;
        if (std::cin >> valor) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return valor;
        }
        if (std::cin.eof()) {
            std::cout << "\nFin de la entrada.\n";
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  [!] Entrada inválida. Ingrese un número entero.\n";
    }
}

double leerDouble(const std::string& prompt) {
    double valor;
    while (true) {
        std::cout << prompt;
        if (std::cin >> valor) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return valor;
        }
        if (std::cin.eof()) {
            std::cout << "\nFin de la entrada.\n";
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  [!] Entrada inválida. Ingrese un número válido.\n";
    }
}

std::string leerTexto(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}

template <typename Grafo>
void menuInteractivo(Grafo& g) {
    int opcion = -1;
    while (opcion != 0) {
        std::cout << "\n--- Menú de Grafo (Vértices: " << g.cantidadVertices()
                  << " | Aristas: " << g.cantidadAristas() << ") ---\n"
                  << "  1. Agregar vértice\n"
                  << "  2. Eliminar vértice\n"
                  << "  3. Agregar arista\n"
                  << "  4. Eliminar arista\n"
                  << "  5. Imprimir grafo\n"
                  << "  6. Recorrido BFS\n"
                  << "  7. Recorrido DFS\n"
                  << "  8. Camino más corto entre dos vértices\n"
                  << "  9. Propiedades (Conexo, Ciclos, Bipartito, Densidad)\n"
                  << " 10. Árbol de Expansión Mínima (Kruskal) / Orden Topológico\n"
                  << "  0. Salir\n";
        opcion = leerEntero("Seleccione una opción: ");

        try {
            if (opcion == 1) {
                std::string v = leerTexto("Nombre del vértice: ");
                std::cout << (g.agregarVertice(v) ? "  [OK] Vértice agregado.\n" : "  [!] Ya existe.\n");
            } else if (opcion == 2) {
                std::string v = leerTexto("Vértice a eliminar: ");
                std::cout << (g.eliminarVertice(v) ? "  [OK] Vértice eliminado.\n" : "  [!] No encontrado.\n");
            } else if (opcion == 3) {
                std::string u = leerTexto("Origen: ");
                std::string v = leerTexto("Destino: ");
                double w = g.esPonderado() ? leerDouble("Peso: ") : 1.0;
                std::cout << (g.agregarArista(u, v, w) ? "  [OK] Arista agregada.\n" : "  [!] La arista ya existe.\n");
            } else if (opcion == 4) {
                std::string u = leerTexto("Origen: ");
                std::string v = leerTexto("Destino: ");
                std::cout << (g.eliminarArista(u, v) ? "  [OK] Arista eliminada.\n" : "  [!] No existía.\n");
            } else if (opcion == 5) {
                g.imprimir();
            } else if (opcion == 6) {
                std::string u = leerTexto("Vértice inicial: ");
                imprimirArreglo("  BFS", g.bfs(u));
            } else if (opcion == 7) {
                std::string u = leerTexto("Vértice inicial: ");
                imprimirArreglo("  DFS", g.dfs(u));
            } else if (opcion == 8) {
                std::string u = leerTexto("Origen: ");
                std::string v = leerTexto("Destino: ");
                auto res = g.caminoMasCorto(u, v);
                if (res.tieneCicloNegativo) {
                    std::cout << "  [!] Se detectó un ciclo negativo alcanzable.\n";
                } else if (!res.existe) {
                    std::cout << "  [!] No existe camino entre ambos vértices.\n";
                } else {
                    imprimirArreglo("  Camino más corto", res.camino);
                    std::cout << "  Costo total: " << res.costoTotal << "\n";
                }
            } else if (opcion == 9) {
                std::cout << "  Conexo: " << (g.esConexo() ? "Sí" : "No") << "\n"
                          << "  Tiene ciclo: " << (g.tieneCiclo() ? "Sí" : "No") << "\n"
                          << "  Es bipartito: " << (g.esBipartito() ? "Sí" : "No") << "\n"
                          << "  Densidad: " << g.densidad() << "\n";
            } else if (opcion == 10) {
                if (g.esDirigido()) {
                    imprimirArreglo("  Orden Topológico", g.ordenTopologico());
                } else {
                    auto mst = g.kruskal();
                    std::cout << "  MST completo: " << (mst.esCompleto ? "Sí" : "No")
                              << " | Costo total: " << mst.costoTotal << "\n";
                    for (std::size_t i = 0; i < mst.aristas.tamano(); ++i) {
                        std::cout << "    " << mst.aristas[i].origen << " - "
                                  << mst.aristas[i].destino << " (" << mst.aristas[i].peso << ")\n";
                    }
                }
            }
        } catch (const std::exception& ex) {
            std::cout << "  [Error controlado] " << ex.what() << "\n";
        }
    }
}

int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    int modo = -1;
    while (modo != 0) {
        std::cout << "\n==============================================\n";
        std::cout << "  PROYECTO 2: LIBRERÍA GENÉRICA DE GRAFOS\n";
        std::cout << "==============================================\n";
        std::cout << "1. Ver demostración automática\n";
        std::cout << "2. Modo interactivo (Lista de Adyacencia)\n";
        std::cout << "3. Modo interactivo (Matriz de Adyacencia)\n";
        std::cout << "0. Salir\n";

        modo = leerEntero("Seleccione modo: ");
        if (modo == 1) {
            ejecutarDemostracionAutomatica();
        } else if (modo == 2) {
            bool dir = leerEntero("¿Dirigido? (1=Sí, 0=No): ") != 0;
            bool pond = leerEntero("¿Ponderado? (1=Sí, 0=No): ") != 0;
            GrafoLista<std::string> g(dir, pond);
            menuInteractivo(g);
        } else if (modo == 3) {
            bool dir = leerEntero("¿Dirigido? (1=Sí, 0=No): ") != 0;
            bool pond = leerEntero("¿Ponderado? (1=Sí, 0=No): ") != 0;
            GrafoMatriz<std::string> g(dir, pond);
            menuInteractivo(g);
        } else if (modo != 0) {
            std::cout << "  [!] Opción inválida.\n";
        }
    }

    std::cout << "Hasta luego.\n";
    return 0;
}
