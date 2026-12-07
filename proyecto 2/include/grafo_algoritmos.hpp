#ifndef GRAFO_ALGORITMOS_HPP
#define GRAFO_ALGORITMOS_HPP

/**
 * @file grafo_algoritmos.hpp
 * @brief Algoritmos genéricos sobre grafos (recorridos, caminos más cortos,
 *        conectividad, detección de ciclos, orden topológico y árbol de expansión mínima).
 *
 * Funciona de manera uniforme tanto con GrafoLista<T> como con GrafoMatriz<T>.
 */

#include "grafo_comun.hpp"

namespace grafos {
namespace algoritmos {

namespace detalle {

struct NodoPrioridad {
    double distancia;
    std::size_t vertice;

    bool operator<(const NodoPrioridad& otro) const noexcept {
        return distancia < otro.distancia;
    }
};

struct AristaPrim {
    double peso;
    std::size_t origen;
    std::size_t destino;

    bool operator<(const AristaPrim& otro) const noexcept {
        return peso < otro.peso;
    }
};

template <typename T>
ArregloDinamico<T> invertirArreglo(const ArregloDinamico<T>& arr) {
    ArregloDinamico<T> res;
    res.reservar(arr.tamano());
    for (std::size_t i = arr.tamano(); i > 0; --i) {
        res.agregar(arr[i - 1]);
    }
    return res;
}

template <typename Grafo>
bool tienePesosNegativos(const Grafo& grafo) {
    std::size_t n = grafo.cantidadVertices();
    for (std::size_t u = 0; u < n; ++u) {
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            if (ady[i].peso < 0.0) return true;
        }
    }
    return false;
}

} // namespace detalle

// ============================================================================
// RECORRIDOS: BFS Y DFS
// ============================================================================

/**
 * @brief Recorrido en Anchura (BFS) a partir de un vértice inicial.
 * @throws GrafoVerticeNoEncontradoException si el vértice no existe.
 */
template <typename Grafo, typename T>
ArregloDinamico<T> bfs(const Grafo& grafo, const T& inicio) {
    std::size_t idxInicio = grafo.obtenerIndice(inicio);
    std::size_t n = grafo.cantidadVertices();

    ArregloDinamico<T> recorrido;
    ArregloDinamico<bool> visitado(n, false);
    ColaDinamica<std::size_t> cola;

    visitado[idxInicio] = true;
    cola.encolar(idxInicio);

    while (!cola.estaVacia()) {
        std::size_t u = cola.desencolar();
        recorrido.agregar(grafo.obtenerVertice(u));

        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            if (!visitado[v]) {
                visitado[v] = true;
                cola.encolar(v);
            }
        }
    }
    return recorrido;
}

/**
 * @brief Recorrido en Anchura (BFS) completo cubriendo todas las componentes del grafo.
 */
template <typename Grafo>
auto bfsCompleto(const Grafo& grafo) {
    using T = typename Grafo::TipoDato;
    std::size_t n = grafo.cantidadVertices();
    ArregloDinamico<T> recorrido;
    ArregloDinamico<bool> visitado(n, false);
    ColaDinamica<std::size_t> cola;

    for (std::size_t inicio = 0; inicio < n; ++inicio) {
        if (visitado[inicio]) continue;
        visitado[inicio] = true;
        cola.encolar(inicio);

        while (!cola.estaVacia()) {
            std::size_t u = cola.desencolar();
            recorrido.agregar(grafo.obtenerVertice(u));

            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = 0; i < ady.tamano(); ++i) {
                std::size_t v = ady[i].indiceDestino;
                if (!visitado[v]) {
                    visitado[v] = true;
                    cola.encolar(v);
                }
            }
        }
    }
    return recorrido;
}

/**
 * @brief Recorrido en Profundidad (DFS) iterativo a partir de un vértice inicial.
 *        Evita desbordamiento de pila (stack overflow) en grafos grandes.
 * @throws GrafoVerticeNoEncontradoException si el vértice no existe.
 */
template <typename Grafo, typename T>
ArregloDinamico<T> dfs(const Grafo& grafo, const T& inicio) {
    std::size_t idxInicio = grafo.obtenerIndice(inicio);
    std::size_t n = grafo.cantidadVertices();

    ArregloDinamico<T> recorrido;
    ArregloDinamico<bool> visitado(n, false);
    PilaDinamica<std::size_t> pila;

    pila.apilar(idxInicio);

    while (!pila.estaVacia()) {
        std::size_t u = pila.desapilar();
        if (visitado[u]) continue;

        visitado[u] = true;
        recorrido.agregar(grafo.obtenerVertice(u));

        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = ady.tamano(); i > 0; --i) {
            std::size_t v = ady[i - 1].indiceDestino;
            if (!visitado[v]) {
                pila.apilar(v);
            }
        }
    }
    return recorrido;
}

/**
 * @brief Recorrido en Profundidad (DFS) completo cubriendo todas las componentes.
 */
template <typename Grafo>
auto dfsCompleto(const Grafo& grafo) {
    using T = typename Grafo::TipoDato;
    std::size_t n = grafo.cantidadVertices();
    ArregloDinamico<T> recorrido;
    ArregloDinamico<bool> visitado(n, false);
    PilaDinamica<std::size_t> pila;

    for (std::size_t inicio = 0; inicio < n; ++inicio) {
        if (visitado[inicio]) continue;
        pila.apilar(inicio);

        while (!pila.estaVacia()) {
            std::size_t u = pila.desapilar();
            if (visitado[u]) continue;

            visitado[u] = true;
            recorrido.agregar(grafo.obtenerVertice(u));

            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = ady.tamano(); i > 0; --i) {
                std::size_t v = ady[i - 1].indiceDestino;
                if (!visitado[v]) {
                    pila.apilar(v);
                }
            }
        }
    }
    return recorrido;
}

// ============================================================================
// CAMINOS MÁS CORTOS: BFS, DIJKSTRA, BELLMAN-FORD Y FLOYD-WARSHALL
// ============================================================================

/**
 * @brief Camino más corto por número de saltos (BFS) para grafos no ponderados.
 */
template <typename Grafo, typename T>
ResultadoCamino<T> caminoMasCortoBFS(const Grafo& grafo, const T& origen, const T& destino) {
    std::size_t idxOrigen = grafo.obtenerIndice(origen);
    std::size_t idxDestino = grafo.obtenerIndice(destino);
    std::size_t n = grafo.cantidadVertices();

    ResultadoCamino<T> res;
    if (idxOrigen == idxDestino) {
        res.existe = true;
        res.costoTotal = 0.0;
        res.camino.agregar(grafo.obtenerVertice(idxOrigen));
        return res;
    }

    ArregloDinamico<bool> visitado(n, false);
    ArregloDinamico<std::size_t> padre(n, INDICE_INVALIDO);
    ColaDinamica<std::size_t> cola;

    visitado[idxOrigen] = true;
    cola.encolar(idxOrigen);

    bool encontrado = false;
    while (!cola.estaVacia() && !encontrado) {
        std::size_t u = cola.desencolar();
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            if (!visitado[v]) {
                visitado[v] = true;
                padre[v] = u;
                if (v == idxDestino) {
                    encontrado = true;
                    break;
                }
                cola.encolar(v);
            }
        }
    }

    if (!encontrado) return res;

    ArregloDinamico<T> inverso;
    std::size_t saltos = 0;
    for (std::size_t actual = idxDestino; actual != INDICE_INVALIDO; actual = padre[actual]) {
        inverso.agregar(grafo.obtenerVertice(actual));
        if (actual != idxOrigen) ++saltos;
    }
    res.existe = true;
    res.costoTotal = static_cast<double>(saltos);
    res.camino = detalle::invertirArreglo(inverso);
    return res;
}

/**
 * @brief Algoritmo de Dijkstra para el camino más corto en grafos con pesos no negativos.
 * @throws GrafoOperacionInvalidaException si el grafo contiene aristas con peso negativo.
 */
template <typename Grafo, typename T>
ResultadoCamino<T> dijkstra(const Grafo& grafo, const T& origen, const T& destino) {
    std::size_t idxOrigen = grafo.obtenerIndice(origen);
    std::size_t idxDestino = grafo.obtenerIndice(destino);

    if (detalle::tienePesosNegativos(grafo)) {
        throw GrafoOperacionInvalidaException(
            "Dijkstra no admite pesos negativos. Utilice bellmanFord() o caminoMasCorto()."
        );
    }

    std::size_t n = grafo.cantidadVertices();
    ArregloDinamico<double> dist(n, INFINITO);
    ArregloDinamico<std::size_t> padre(n, INDICE_INVALIDO);
    ArregloDinamico<bool> procesado(n, false);
    MonticuloMin<detalle::NodoPrioridad> pq;

    dist[idxOrigen] = 0.0;
    pq.insertar({0.0, idxOrigen});

    while (!pq.estaVacio()) {
        detalle::NodoPrioridad actual = pq.extraerMin();
        std::size_t u = actual.vertice;

        if (procesado[u]) continue;
        procesado[u] = true;

        if (u == idxDestino) break;

        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            double peso = ady[i].peso;
            double nuevaDist = sumarPesosSeguros(dist[u], peso);
            if (nuevaDist < dist[v]) {
                dist[v] = nuevaDist;
                padre[v] = u;
                pq.insertar({nuevaDist, v});
            }
        }
    }

    ResultadoCamino<T> res;
    if (std::isinf(dist[idxDestino])) {
        return res;
    }

    ArregloDinamico<T> inverso;
    for (std::size_t actual = idxDestino; actual != INDICE_INVALIDO; actual = padre[actual]) {
        inverso.agregar(grafo.obtenerVertice(actual));
    }

    res.existe = true;
    res.costoTotal = dist[idxDestino];
    res.camino = detalle::invertirArreglo(inverso);
    return res;
}

/**
 * @brief Algoritmo de Bellman-Ford para el camino más corto (soporta pesos negativos
 *        y detecta ciclos negativos alcanzables desde el origen).
 */
template <typename Grafo, typename T>
ResultadoCamino<T> bellmanFord(const Grafo& grafo, const T& origen, const T& destino) {
    std::size_t idxOrigen = grafo.obtenerIndice(origen);
    std::size_t idxDestino = grafo.obtenerIndice(destino);
    std::size_t n = grafo.cantidadVertices();

    ArregloDinamico<double> dist(n, INFINITO);
    ArregloDinamico<std::size_t> padre(n, INDICE_INVALIDO);
    dist[idxOrigen] = 0.0;

    // Relajación V - 1 veces
    for (std::size_t iter = 1; iter < n; ++iter) {
        bool huboCambio = false;
        for (std::size_t u = 0; u < n; ++u) {
            if (std::isinf(dist[u])) continue;
            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = 0; i < ady.tamano(); ++i) {
                std::size_t v = ady[i].indiceDestino;
                double nuevaDist = sumarPesosSeguros(dist[u], ady[i].peso);
                if (nuevaDist < dist[v]) {
                    dist[v] = nuevaDist;
                    padre[v] = u;
                    huboCambio = true;
                }
            }
        }
        if (!huboCambio) break;
    }

    ResultadoCamino<T> res;

    // Verificación de ciclo negativo
    for (std::size_t u = 0; u < n; ++u) {
        if (std::isinf(dist[u])) continue;
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            double nuevaDist = sumarPesosSeguros(dist[u], ady[i].peso);
            if (nuevaDist < dist[v]) {
                res.tieneCicloNegativo = true;
                return res;
            }
        }
    }

    if (std::isinf(dist[idxDestino])) {
        return res;
    }

    // Reconstrucción segura con límite de pasos contra cualquier anomalía
    ArregloDinamico<T> inverso;
    std::size_t pasos = 0;
    for (std::size_t actual = idxDestino; actual != INDICE_INVALIDO && pasos < n; actual = padre[actual]) {
        inverso.agregar(grafo.obtenerVertice(actual));
        ++pasos;
    }

    res.existe = true;
    res.costoTotal = dist[idxDestino];
    res.camino = detalle::invertirArreglo(inverso);
    return res;
}

/**
 * @brief Selector inteligente de camino más corto ("incluir y usar"):
 *        - No ponderado -> BFS
 *        - Ponderado con pesos >= 0 -> Dijkstra
 *        - Ponderado con pesos negativos -> Bellman-Ford
 */
template <typename Grafo, typename T>
ResultadoCamino<T> caminoMasCorto(const Grafo& grafo, const T& origen, const T& destino) {
    if (!grafo.esPonderado()) {
        return caminoMasCortoBFS(grafo, origen, destino);
    }
    if (detalle::tienePesosNegativos(grafo)) {
        return bellmanFord(grafo, origen, destino);
    }
    return dijkstra(grafo, origen, destino);
}

/**
 * @brief Algoritmo de Floyd-Warshall para caminos mínimos entre todos los pares de vértices.
 */
template <typename Grafo>
MatrizDistancias floydWarshall(const Grafo& grafo) {
    std::size_t n = grafo.cantidadVertices();
    MatrizDistancias res;
    res.cantidadVertices = n;
    res.distancias = ArregloDinamico<ArregloDinamico<double>>(n, ArregloDinamico<double>(n, INFINITO));
    res.siguiente = ArregloDinamico<ArregloDinamico<std::size_t>>(
        n, ArregloDinamico<std::size_t>(n, INDICE_INVALIDO)
    );

    for (std::size_t i = 0; i < n; ++i) {
        res.distancias[i][i] = 0.0;
        res.siguiente[i][i] = i;
        auto ady = grafo.obtenerAdyacentesPorIndice(i);
        for (std::size_t k = 0; k < ady.tamano(); ++k) {
            std::size_t j = ady[k].indiceDestino;
            double w = grafo.esPonderado() ? ady[k].peso : 1.0;
            if (w < res.distancias[i][j]) {
                res.distancias[i][j] = w;
                res.siguiente[i][j] = j;
            }
        }
    }

    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            if (std::isinf(res.distancias[i][k])) continue;
            for (std::size_t j = 0; j < n; ++j) {
                if (std::isinf(res.distancias[k][j])) continue;
                double nueva = sumarPesosSeguros(res.distancias[i][k], res.distancias[k][j]);
                if (nueva < res.distancias[i][j]) {
                    res.distancias[i][j] = nueva;
                    res.siguiente[i][j] = res.siguiente[i][k];
                }
            }
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        if (res.distancias[i][i] < 0.0) {
            res.tieneCicloNegativo = true;
            break;
        }
    }
    return res;
}

// ============================================================================
// CONECTIVIDAD, CICLOS, BIPARTITO, ORDEN TOPOLÓGICO Y MST
// ============================================================================

/**
 * @brief Obtiene las componentes conexas (o débilmente conexas si es dirigido).
 */
template <typename Grafo>
auto componentesConexas(const Grafo& grafo) {
    using T = typename Grafo::TipoDato;
    std::size_t n = grafo.cantidadVertices();
    ArregloDinamico<ArregloDinamico<T>> componentes;
    ArregloDinamico<bool> visitado(n, false);

    // Para grafos dirigidos construimos adyacencia no dirigida temporal
    ArregloDinamico<ArregloDinamico<std::size_t>> adyNoDir(n);
    for (std::size_t u = 0; u < n; ++u) {
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            adyNoDir[u].agregar(v);
            if (grafo.esDirigido()) {
                adyNoDir[v].agregar(u);
            }
        }
    }

    ColaDinamica<std::size_t> cola;
    for (std::size_t i = 0; i < n; ++i) {
        if (visitado[i]) continue;
        ArregloDinamico<T> comp;
        visitado[i] = true;
        cola.encolar(i);

        while (!cola.estaVacia()) {
            std::size_t u = cola.desencolar();
            comp.agregar(grafo.obtenerVertice(u));
            for (std::size_t k = 0; k < adyNoDir[u].tamano(); ++k) {
                std::size_t v = adyNoDir[u][k];
                if (!visitado[v]) {
                    visitado[v] = true;
                    cola.encolar(v);
                }
            }
        }
        componentes.agregar(std::move(comp));
    }
    return componentes;
}

/**
 * @brief Indica si el grafo es conexo (o débilmente conexo si es dirigido).
 *        Un grafo vacío se considera conexo por convención estándar.
 */
template <typename Grafo>
bool esConexo(const Grafo& grafo) {
    if (grafo.cantidadVertices() <= 1) return true;
    return componentesConexas(grafo).tamano() == 1;
}

/**
 * @brief Indica si un grafo dirigido es fuertemente conexo (todo par es mutuamente alcanzable).
 */
template <typename Grafo>
bool esFuertementeConexo(const Grafo& grafo) {
    std::size_t n = grafo.cantidadVertices();
    if (n <= 1) return true;
    if (!grafo.esDirigido()) return esConexo(grafo);

    for (std::size_t inicio = 0; inicio < n; ++inicio) {
        auto rec = bfs(grafo, grafo.obtenerVertice(inicio));
        if (rec.tamano() != n) return false;
    }
    return true;
}

/**
 * @brief Ordenamiento topológico (Algoritmo de Kahn) para Grafos Dirigidos Acíclicos (DAG).
 * @throws GrafoOperacionInvalidaException si el grafo no es dirigido o contiene un ciclo.
 */
template <typename Grafo>
auto ordenTopologico(const Grafo& grafo) {
    using T = typename Grafo::TipoDato;
    if (!grafo.esDirigido()) {
        throw GrafoOperacionInvalidaException(
            "El orden topológico solo aplica a grafos dirigidos (DAG)."
        );
    }

    std::size_t n = grafo.cantidadVertices();
    ArregloDinamico<std::size_t> gradoEntrada(n, 0);
    for (std::size_t u = 0; u < n; ++u) {
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            ++gradoEntrada[ady[i].indiceDestino];
        }
    }

    ColaDinamica<std::size_t> cola;
    for (std::size_t i = 0; i < n; ++i) {
        if (gradoEntrada[i] == 0) {
            cola.encolar(i);
        }
    }

    ArregloDinamico<T> orden;
    orden.reservar(n);
    while (!cola.estaVacia()) {
        std::size_t u = cola.desencolar();
        orden.agregar(grafo.obtenerVertice(u));

        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            if (--gradoEntrada[v] == 0) {
                cola.encolar(v);
            }
        }
    }

    if (orden.tamano() != n) {
        throw GrafoOperacionInvalidaException(
            "El grafo contiene al menos un ciclo; no existe orden topológico."
        );
    }
    return orden;
}

/**
 * @brief Detecta si el grafo contiene al menos un ciclo (soporta dirigidos y no dirigidos).
 */
template <typename Grafo>
bool tieneCiclo(const Grafo& grafo) {
    std::size_t n = grafo.cantidadVertices();
    if (n == 0) return false;

    if (grafo.esDirigido()) {
        // Algoritmo de Kahn: si no logra procesar todos los vértices, existe ciclo
        ArregloDinamico<std::size_t> gradoEntrada(n, 0);
        for (std::size_t u = 0; u < n; ++u) {
            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = 0; i < ady.tamano(); ++i) {
                ++gradoEntrada[ady[i].indiceDestino];
            }
        }
        ColaDinamica<std::size_t> cola;
        for (std::size_t i = 0; i < n; ++i) {
            if (gradoEntrada[i] == 0) cola.encolar(i);
        }
        std::size_t procesados = 0;
        while (!cola.estaVacia()) {
            std::size_t u = cola.desencolar();
            ++procesados;
            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = 0; i < ady.tamano(); ++i) {
                std::size_t v = ady[i].indiceDestino;
                if (--gradoEntrada[v] == 0) cola.encolar(v);
            }
        }
        return procesados != n;
    }

    // No dirigido: BFS con seguimiento de padre
    ArregloDinamico<bool> visitado(n, false);
    ArregloDinamico<std::size_t> padre(n, INDICE_INVALIDO);
    ColaDinamica<std::size_t> cola;

    for (std::size_t inicio = 0; inicio < n; ++inicio) {
        if (visitado[inicio]) continue;
        visitado[inicio] = true;
        cola.encolar(inicio);

        while (!cola.estaVacia()) {
            std::size_t u = cola.desencolar();
            auto ady = grafo.obtenerAdyacentesPorIndice(u);
            for (std::size_t i = 0; i < ady.tamano(); ++i) {
                std::size_t v = ady[i].indiceDestino;
                if (v == u) return true; // Auto-bucle
                if (!visitado[v]) {
                    visitado[v] = true;
                    padre[v] = u;
                    cola.encolar(v);
                } else if (v != padre[u]) {
                    return true;
                }
            }
        }
    }
    return false;
}

/**
 * @brief Determina si el grafo es bipartito (coloreable con 2 colores).
 */
template <typename Grafo>
bool esBipartito(const Grafo& grafo) {
    std::size_t n = grafo.cantidadVertices();
    if (n == 0) return true;

    ArregloDinamico<int> color(n, -1);
    ColaDinamica<std::size_t> cola;

    // Adyacencia simétrica para soportar también grafos dirigidos
    ArregloDinamico<ArregloDinamico<std::size_t>> adySim(n);
    for (std::size_t u = 0; u < n; ++u) {
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            if (u == v) return false; // Auto-bucle rompe bipartición
            adySim[u].agregar(v);
            if (grafo.esDirigido()) adySim[v].agregar(u);
        }
    }

    for (std::size_t inicio = 0; inicio < n; ++inicio) {
        if (color[inicio] != -1) continue;
        color[inicio] = 0;
        cola.encolar(inicio);

        while (!cola.estaVacia()) {
            std::size_t u = cola.desencolar();
            for (std::size_t i = 0; i < adySim[u].tamano(); ++i) {
                std::size_t v = adySim[u][i];
                if (color[v] == -1) {
                    color[v] = 1 - color[u];
                    cola.encolar(v);
                } else if (color[v] == color[u]) {
                    return false;
                }
            }
        }
    }
    return true;
}

/**
 * @brief Árbol de Expansión Mínima (MST) mediante el algoritmo de Prim.
 * @throws GrafoOperacionInvalidaException si el grafo es dirigido.
 * @throws GrafoVerticeNoEncontradoException si el vértice inicial no existe.
 */
template <typename Grafo, typename T>
ResultadoMST<T> prim(const Grafo& grafo, const T& inicio) {
    if (grafo.esDirigido()) {
        throw GrafoOperacionInvalidaException(
            "El algoritmo de Prim requiere un grafo no dirigido."
        );
    }

    std::size_t idxInicio = grafo.obtenerIndice(inicio);
    std::size_t n = grafo.cantidadVertices();
    ResultadoMST<T> res;

    ArregloDinamico<bool> enMST(n, false);
    MonticuloMin<detalle::AristaPrim> pq;

    enMST[idxInicio] = true;
    std::size_t visitados = 1;

    auto adyInicio = grafo.obtenerAdyacentesPorIndice(idxInicio);
    for (std::size_t i = 0; i < adyInicio.tamano(); ++i) {
        pq.insertar({adyInicio[i].peso, idxInicio, adyInicio[i].indiceDestino});
    }

    while (!pq.estaVacio() && visitados < n) {
        detalle::AristaPrim actual = pq.extraerMin();
        if (enMST[actual.destino]) continue;

        enMST[actual.destino] = true;
        ++visitados;

        AristaCompleta<T> arista;
        arista.indiceOrigen = actual.origen;
        arista.indiceDestino = actual.destino;
        arista.origen = grafo.obtenerVertice(actual.origen);
        arista.destino = grafo.obtenerVertice(actual.destino);
        arista.peso = actual.peso;
        res.aristas.agregar(arista);
        res.costoTotal = sumarPesosSeguros(res.costoTotal, actual.peso);

        auto ady = grafo.obtenerAdyacentesPorIndice(actual.destino);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            if (!enMST[ady[i].indiceDestino]) {
                pq.insertar({ady[i].peso, actual.destino, ady[i].indiceDestino});
            }
        }
    }

    res.esCompleto = (visitados == n);
    return res;
}

/**
 * @brief Árbol de Expansión Mínima (MST) mediante el algoritmo de Kruskal.
 * @throws GrafoOperacionInvalidaException si el grafo es dirigido.
 */
template <typename Grafo>
auto kruskal(const Grafo& grafo) {
    using T = typename Grafo::TipoDato;
    if (grafo.esDirigido()) {
        throw GrafoOperacionInvalidaException(
            "El algoritmo de Kruskal requiere un grafo no dirigido."
        );
    }

    std::size_t n = grafo.cantidadVertices();
    ResultadoMST<T> res;
    if (n == 0) {
        res.esCompleto = true;
        return res;
    }

    MonticuloMin<AristaCompleta<T>> aristasOrdenadas;
    for (std::size_t u = 0; u < n; ++u) {
        auto ady = grafo.obtenerAdyacentesPorIndice(u);
        for (std::size_t i = 0; i < ady.tamano(); ++i) {
            std::size_t v = ady[i].indiceDestino;
            if (u < v) {
                AristaCompleta<T> a;
                a.indiceOrigen = u;
                a.indiceDestino = v;
                a.origen = grafo.obtenerVertice(u);
                a.destino = grafo.obtenerVertice(v);
                a.peso = ady[i].peso;
                aristasOrdenadas.insertar(a);
            }
        }
    }

    ConjuntoDisjunto uf(n);
    while (!aristasOrdenadas.estaVacio() && res.aristas.tamano() + 1 < n) {
        AristaCompleta<T> a = aristasOrdenadas.extraerMin();
        if (uf.unir(a.indiceOrigen, a.indiceDestino)) {
            res.costoTotal = sumarPesosSeguros(res.costoTotal, a.peso);
            res.aristas.agregar(a);
        }
    }

    res.esCompleto = (res.aristas.tamano() + 1 == n);
    return res;
}

} // namespace algoritmos
} // namespace grafos

#endif // GRAFO_ALGORITMOS_HPP
