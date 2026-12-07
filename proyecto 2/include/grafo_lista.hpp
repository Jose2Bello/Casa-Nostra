#ifndef GRAFO_LISTA_HPP
#define GRAFO_LISTA_HPP

/**
 * @file grafo_lista.hpp
 * @brief Implementación genérica de Grafo mediante Listas de Adyacencia
 *        con memoria dinámica (nodos enlazados), protección contra fallos
 *        y API completa de algoritmos.
 */

#include "grafo_comun.hpp"
#include "grafo_algoritmos.hpp"

namespace grafos {

/**
 * @brief Grafo genérico implementado con Lista de Adyacencia.
 * @tparam T Tipo de dato almacenado en cada vértice. Debe ser copiable/movible
 *           y soportar el operador de igualdad (==).
 */
template <typename T>
class GrafoLista {
public:
    using TipoDato = T;

private:
    struct NodoArista {
        std::size_t destino;
        double peso;
        NodoArista* siguiente;

        NodoArista(std::size_t dest, double p, NodoArista* sig = nullptr)
            : destino(dest), peso(p), siguiente(sig) {}
    };

    ArregloDinamico<T> vertices_;
    ArregloDinamico<NodoArista*> listas_;
    bool dirigido_;
    bool ponderado_;
    std::size_t numAristas_;

    void validarIndice(std::size_t indice) const {
        if (indice >= vertices_.tamano()) {
            throw GrafoIndiceInvalidoException(
                "Índice de vértice " + std::to_string(indice) +
                " fuera de rango [0, " + std::to_string(vertices_.tamano()) + ")."
            );
        }
    }

    bool agregarNodoAristaUnico(std::size_t u, std::size_t v, double peso) {
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            if (act->destino == v) {
                return false; // Arista ya existente
            }
        }
        NodoArista* nuevo = nullptr;
        try {
            nuevo = new NodoArista(v, peso, nullptr);
        } catch (const std::bad_alloc&) {
            throw GrafoMemoriaException("No hay memoria suficiente para crear la arista.");
        }
        // Insertar al final para preservar orden de inserción en recorridos
        if (listas_[u] == nullptr) {
            listas_[u] = nuevo;
        } else {
            NodoArista* cola = listas_[u];
            while (cola->siguiente != nullptr) {
                cola = cola->siguiente;
            }
            cola->siguiente = nuevo;
        }
        return true;
    }

    bool eliminarNodoArista(std::size_t u, std::size_t v) {
        NodoArista* prev = nullptr;
        NodoArista* act = listas_[u];
        while (act != nullptr) {
            if (act->destino == v) {
                if (prev == nullptr) {
                    listas_[u] = act->siguiente;
                } else {
                    prev->siguiente = act->siguiente;
                }
                delete act;
                return true;
            }
            prev = act;
            act = act->siguiente;
        }
        return false;
    }

    void liberarListas() noexcept {
        for (std::size_t i = 0; i < listas_.tamano(); ++i) {
            NodoArista* act = listas_[i];
            while (act != nullptr) {
                NodoArista* sig = act->siguiente;
                delete act;
                act = sig;
            }
            listas_[i] = nullptr;
        }
    }

public:
    /**
     * @brief Construye un grafo vacío con lista de adyacencia.
     * @param dirigido true para grafo dirigido, false para no dirigido.
     * @param ponderado true para grafo con pesos en las aristas.
     */
    explicit GrafoLista(bool dirigido = false, bool ponderado = false) noexcept
        : dirigido_(dirigido), ponderado_(ponderado), numAristas_(0) {}

    ~GrafoLista() noexcept {
        liberarListas();
    }

    GrafoLista(const GrafoLista& otro)
        : vertices_(otro.vertices_),
          listas_(otro.listas_.tamano(), nullptr),
          dirigido_(otro.dirigido_),
          ponderado_(otro.ponderado_),
          numAristas_(otro.numAristas_) {
        try {
            for (std::size_t i = 0; i < otro.listas_.tamano(); ++i) {
                NodoArista* cola = nullptr;
                for (NodoArista* act = otro.listas_[i]; act != nullptr; act = act->siguiente) {
                    NodoArista* copia = new NodoArista(act->destino, act->peso, nullptr);
                    if (listas_[i] == nullptr) {
                        listas_[i] = copia;
                    } else {
                        cola->siguiente = copia;
                    }
                    cola = copia;
                }
            }
        } catch (...) {
            liberarListas();
            throw;
        }
    }

    GrafoLista& operator=(const GrafoLista& otro) {
        if (this == &otro) return *this;
        GrafoLista copia(otro);
        intercambiar(copia);
        return *this;
    }

    GrafoLista(GrafoLista&& otro) noexcept
        : vertices_(std::move(otro.vertices_)),
          listas_(std::move(otro.listas_)),
          dirigido_(otro.dirigido_),
          ponderado_(otro.ponderado_),
          numAristas_(otro.numAristas_) {
        otro.numAristas_ = 0;
    }

    GrafoLista& operator=(GrafoLista&& otro) noexcept {
        if (this == &otro) return *this;
        liberarListas();
        vertices_ = std::move(otro.vertices_);
        listas_ = std::move(otro.listas_);
        dirigido_ = otro.dirigido_;
        ponderado_ = otro.ponderado_;
        numAristas_ = otro.numAristas_;
        otro.numAristas_ = 0;
        return *this;
    }

    void intercambiar(GrafoLista& otro) noexcept {
        vertices_.intercambiar(otro.vertices_);
        listas_.intercambiar(otro.listas_);
        std::swap(dirigido_, otro.dirigido_);
        std::swap(ponderado_, otro.ponderado_);
        std::swap(numAristas_, otro.numAristas_);
    }

    // ========================================================================
    // PROPIEDADES GENERALES
    // ========================================================================

    bool esDirigido() const noexcept { return dirigido_; }
    bool esPonderado() const noexcept { return ponderado_; }
    bool estaVacio() const noexcept { return vertices_.estaVacio(); }
    std::size_t cantidadVertices() const noexcept { return vertices_.tamano(); }
    std::size_t cantidadAristas() const noexcept { return numAristas_; }

    void limpiar() noexcept {
        liberarListas();
        listas_.limpiar();
        vertices_.limpiar();
        numAristas_ = 0;
    }

    // ========================================================================
    // GESTIÓN DE VÉRTICES
    // ========================================================================

    bool existeVertice(const T& dato) const {
        for (std::size_t i = 0; i < vertices_.tamano(); ++i) {
            if (vertices_[i] == dato) return true;
        }
        return false;
    }

    std::size_t obtenerIndice(const T& dato) const {
        for (std::size_t i = 0; i < vertices_.tamano(); ++i) {
            if (vertices_[i] == dato) return i;
        }
        throw GrafoVerticeNoEncontradoException("El vértice especificado no existe en el grafo.");
    }

    const T& obtenerVertice(std::size_t indice) const {
        validarIndice(indice);
        return vertices_[indice];
    }

    ArregloDinamico<T> obtenerVertices() const {
        return vertices_;
    }

    /**
     * @brief Agrega un vértice si no existe previamente.
     * @return true si fue agregado, false si ya existía.
     */
    bool agregarVertice(const T& dato) {
        if (existeVertice(dato)) return false;
        vertices_.agregar(dato);
        try {
            listas_.agregar(nullptr);
        } catch (...) {
            vertices_.eliminarUltimo();
            throw;
        }
        return true;
    }

    bool eliminarVerticePorIndice(std::size_t idx) {
        validarIndice(idx);

        // 1. Liberar lista del vértice eliminado
        NodoArista* act = listas_[idx];
        while (act != nullptr) {
            NodoArista* sig = act->siguiente;
            delete act;
            act = sig;
        }
        listas_[idx] = nullptr;

        // 2. Eliminar de arreglos
        listas_.eliminarEn(idx);
        vertices_.eliminarEn(idx);

        // 3. Ajustar referencias en las demás listas y recalcular aristas
        std::size_t conteoDirigido = 0;
        std::size_t autoBucles = 0;
        for (std::size_t i = 0; i < listas_.tamano(); ++i) {
            NodoArista* prev = nullptr;
            NodoArista* nodo = listas_[i];
            while (nodo != nullptr) {
                if (nodo->destino == idx) {
                    NodoArista* borrar = nodo;
                    nodo = nodo->siguiente;
                    if (prev == nullptr) {
                        listas_[i] = nodo;
                    } else {
                        prev->siguiente = nodo;
                    }
                    delete borrar;
                    continue;
                }
                if (nodo->destino > idx) {
                    --nodo->destino;
                }
                ++conteoDirigido;
                if (nodo->destino == i) ++autoBucles;
                prev = nodo;
                nodo = nodo->siguiente;
            }
        }

        if (dirigido_) {
            numAristas_ = conteoDirigido;
        } else {
            numAristas_ = (conteoDirigido - autoBucles) / 2 + autoBucles;
        }
        return true;
    }

    bool eliminarVertice(const T& dato) {
        if (!existeVertice(dato)) return false;
        return eliminarVerticePorIndice(obtenerIndice(dato));
    }

    // ========================================================================
    // GESTIÓN DE ARISTAS
    // ========================================================================

    bool agregarAristaPorIndice(std::size_t u, std::size_t v, double peso = 1.0) {
        validarIndice(u);
        validarIndice(v);
        double pesoFinal = ponderado_ ? peso : 1.0;
        validarPeso(pesoFinal);

        if (!agregarNodoAristaUnico(u, v, pesoFinal)) {
            return false;
        }
        if (!dirigido_ && u != v) {
            try {
                agregarNodoAristaUnico(v, u, pesoFinal);
            } catch (...) {
                eliminarNodoArista(u, v);
                throw;
            }
        }
        numAristas_ = sumaSegura(numAristas_, 1);
        return true;
    }

    bool agregarArista(const T& origen, const T& destino, double peso = 1.0) {
        std::size_t u = obtenerIndice(origen);
        std::size_t v = obtenerIndice(destino);
        return agregarAristaPorIndice(u, v, peso);
    }

    bool eliminarAristaPorIndice(std::size_t u, std::size_t v) {
        validarIndice(u);
        validarIndice(v);
        if (!eliminarNodoArista(u, v)) return false;
        if (!dirigido_ && u != v) {
            eliminarNodoArista(v, u);
        }
        --numAristas_;
        return true;
    }

    bool eliminarArista(const T& origen, const T& destino) {
        std::size_t u = obtenerIndice(origen);
        std::size_t v = obtenerIndice(destino);
        return eliminarAristaPorIndice(u, v);
    }

    bool existeAristaPorIndice(std::size_t u, std::size_t v) const {
        validarIndice(u);
        validarIndice(v);
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            if (act->destino == v) return true;
        }
        return false;
    }

    bool existeArista(const T& origen, const T& destino) const {
        if (!existeVertice(origen) || !existeVertice(destino)) return false;
        return existeAristaPorIndice(obtenerIndice(origen), obtenerIndice(destino));
    }

    double obtenerPesoPorIndice(std::size_t u, std::size_t v) const {
        validarIndice(u);
        validarIndice(v);
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            if (act->destino == v) return act->peso;
        }
        throw GrafoOperacionInvalidaException("La arista solicitada no existe.");
    }

    double obtenerPeso(const T& origen, const T& destino) const {
        return obtenerPesoPorIndice(obtenerIndice(origen), obtenerIndice(destino));
    }

    bool actualizarPeso(const T& origen, const T& destino, double nuevoPeso) {
        std::size_t u = obtenerIndice(origen);
        std::size_t v = obtenerIndice(destino);
        double pesoFinal = ponderado_ ? nuevoPeso : 1.0;
        validarPeso(pesoFinal);

        bool encontrado = false;
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            if (act->destino == v) {
                act->peso = pesoFinal;
                encontrado = true;
                break;
            }
        }
        if (!encontrado) return false;

        if (!dirigido_ && u != v) {
            for (NodoArista* act = listas_[v]; act != nullptr; act = act->siguiente) {
                if (act->destino == u) {
                    act->peso = pesoFinal;
                    break;
                }
            }
        }
        return true;
    }

    ArregloDinamico<AristaInfo<T>> obtenerAdyacentesPorIndice(std::size_t u) const {
        validarIndice(u);
        ArregloDinamico<AristaInfo<T>> res;
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            AristaInfo<T> info;
            info.indiceDestino = act->destino;
            info.destino = vertices_[act->destino];
            info.peso = act->peso;
            res.agregar(info);
        }
        return res;
    }

    ArregloDinamico<AristaInfo<T>> obtenerAdyacentes(const T& dato) const {
        return obtenerAdyacentesPorIndice(obtenerIndice(dato));
    }

    // ========================================================================
    // MÉTRICAS E IMPRESIÓN
    // ========================================================================

    std::size_t gradoSalidaPorIndice(std::size_t u) const {
        validarIndice(u);
        std::size_t grado = 0;
        for (NodoArista* act = listas_[u]; act != nullptr; act = act->siguiente) {
            ++grado;
        }
        return grado;
    }

    std::size_t gradoSalida(const T& dato) const {
        return gradoSalidaPorIndice(obtenerIndice(dato));
    }

    std::size_t gradoEntradaPorIndice(std::size_t u) const {
        validarIndice(u);
        if (!dirigido_) return gradoSalidaPorIndice(u);
        std::size_t grado = 0;
        for (std::size_t i = 0; i < listas_.tamano(); ++i) {
            for (NodoArista* act = listas_[i]; act != nullptr; act = act->siguiente) {
                if (act->destino == u) ++grado;
            }
        }
        return grado;
    }

    std::size_t gradoEntrada(const T& dato) const {
        return gradoEntradaPorIndice(obtenerIndice(dato));
    }

    std::size_t grado(const T& dato) const {
        std::size_t idx = obtenerIndice(dato);
        return dirigido_ ? sumaSegura(gradoEntradaPorIndice(idx), gradoSalidaPorIndice(idx))
                         : gradoSalidaPorIndice(idx);
    }

    double densidad() const noexcept {
        std::size_t n = vertices_.tamano();
        if (n <= 1) return 0.0;
        double maxAristas = static_cast<double>(n) * static_cast<double>(n - 1);
        if (!dirigido_) maxAristas /= 2.0;
        return static_cast<double>(numAristas_) / maxAristas;
    }

    void imprimir(std::ostream& os = std::cout) const {
        os << "=== Grafo (Lista de Adyacencia | "
           << (dirigido_ ? "Dirigido" : "No Dirigido") << " | "
           << (ponderado_ ? "Ponderado" : "No Ponderado") << ") ===\n";
        if (vertices_.estaVacio()) {
            os << "  [Grafo vacío]\n";
            return;
        }
        for (std::size_t i = 0; i < vertices_.tamano(); ++i) {
            os << "  [" << i << "] ";
            imprimirDatoSeguro(os, vertices_[i]);
            os << " -> ";
            NodoArista* act = listas_[i];
            if (act == nullptr) {
                os << "(sin aristas)";
            }
            while (act != nullptr) {
                imprimirDatoSeguro(os, vertices_[act->destino]);
                if (ponderado_) {
                    os << " (" << act->peso << ")";
                }
                if (act->siguiente != nullptr) os << ", ";
                act = act->siguiente;
            }
            os << "\n";
        }
    }

    // ========================================================================
    // ALGORITMOS INTEGRADOS ("INCLUIR Y USAR")
    // ========================================================================

    ArregloDinamico<T> bfs(const T& inicio) const {
        return algoritmos::bfs(*this, inicio);
    }

    ArregloDinamico<T> bfsCompleto() const {
        return algoritmos::bfsCompleto(*this);
    }

    ArregloDinamico<T> dfs(const T& inicio) const {
        return algoritmos::dfs(*this, inicio);
    }

    ArregloDinamico<T> dfsCompleto() const {
        return algoritmos::dfsCompleto(*this);
    }

    ResultadoCamino<T> caminoMasCortoBFS(const T& origen, const T& destino) const {
        return algoritmos::caminoMasCortoBFS(*this, origen, destino);
    }

    ResultadoCamino<T> dijkstra(const T& origen, const T& destino) const {
        return algoritmos::dijkstra(*this, origen, destino);
    }

    ResultadoCamino<T> bellmanFord(const T& origen, const T& destino) const {
        return algoritmos::bellmanFord(*this, origen, destino);
    }

    ResultadoCamino<T> caminoMasCorto(const T& origen, const T& destino) const {
        return algoritmos::caminoMasCorto(*this, origen, destino);
    }

    MatrizDistancias floydWarshall() const {
        return algoritmos::floydWarshall(*this);
    }

    ArregloDinamico<ArregloDinamico<T>> componentesConexas() const {
        return algoritmos::componentesConexas(*this);
    }

    bool esConexo() const {
        return algoritmos::esConexo(*this);
    }

    bool esFuertementeConexo() const {
        return algoritmos::esFuertementeConexo(*this);
    }

    bool tieneCiclo() const {
        return algoritmos::tieneCiclo(*this);
    }

    bool esBipartito() const {
        return algoritmos::esBipartito(*this);
    }

    ArregloDinamico<T> ordenTopologico() const {
        return algoritmos::ordenTopologico(*this);
    }

    ResultadoMST<T> prim(const T& inicio) const {
        return algoritmos::prim(*this, inicio);
    }

    ResultadoMST<T> kruskal() const {
        return algoritmos::kruskal(*this);
    }
};

} // namespace grafos

#endif // GRAFO_LISTA_HPP
