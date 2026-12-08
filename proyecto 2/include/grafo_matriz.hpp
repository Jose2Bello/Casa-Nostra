#ifndef GRAFO_MATRIZ_HPP
#define GRAFO_MATRIZ_HPP

/**
 * @file grafo_matriz.hpp
 * @brief Implementación genérica de Grafo mediante Matriz de Adyacencia dinámica,
 *        con redimensionamiento automático, protección contra desbordamiento/índices
 *        inválidos y la misma API completa que GrafoLista<T>.
 */

#include "grafo_comun.hpp"
#include "grafo_algoritmos.hpp"

namespace grafos {

/**
 * @brief Grafo genérico implementado con Matriz de Adyacencia dinámica.
 * @tparam T Tipo de dato almacenado en cada vértice. Debe ser copiable/movible
 *           y soportar el operador de igualdad (==).
 */
template <typename T>
class GrafoMatriz {
public:
    using TipoDato = T;

private:
    ArregloDinamico<T> vertices_;
    bool* existe_;
    double* pesos_;
    std::size_t capacidad_;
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

    std::size_t pos(std::size_t i, std::size_t j) const noexcept {
        return i * capacidad_ + j;
    }

    void liberarMatriz() noexcept {
        delete[] existe_;
        delete[] pesos_;
        existe_ = nullptr;
        pesos_ = nullptr;
        capacidad_ = 0;
    }

    void asignarMatriz(std::size_t cap, bool*& outExiste, double*& outPesos) {
        std::size_t total = multiplicacionSegura(cap, cap);
        outExiste = nullptr;
        outPesos = nullptr;
        try {
            outExiste = new bool[total];
            outPesos = new double[total];
        } catch (const std::bad_alloc&) {
            delete[] outExiste;
            delete[] outPesos;
            outExiste = nullptr;
            outPesos = nullptr;
            throw GrafoMemoriaException(
                "No hay memoria suficiente para asignar la matriz de adyacencia (" +
                std::to_string(cap) + "x" + std::to_string(cap) + ")."
            );
        }
        for (std::size_t k = 0; k < total; ++k) {
            outExiste[k] = false;
            outPesos[k] = 0.0;
        }
    }

    void redimensionarMatriz(std::size_t nuevaCap) {
        if (nuevaCap <= capacidad_) return;
        bool* nuevaExiste = nullptr;
        double* nuevosPesos = nullptr;
        asignarMatriz(nuevaCap, nuevaExiste, nuevosPesos);

        std::size_t n = vertices_.tamano();
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                std::size_t viejoIdx = i * capacidad_ + j;
                std::size_t nuevoIdx = i * nuevaCap + j;
                nuevaExiste[nuevoIdx] = existe_[viejoIdx];
                nuevosPesos[nuevoIdx] = pesos_[viejoIdx];
            }
        }

        delete[] existe_;
        delete[] pesos_;
        existe_ = nuevaExiste;
        pesos_ = nuevosPesos;
        capacidad_ = nuevaCap;
    }

public:
    /**
     * @brief Construye un grafo vacío con matriz de adyacencia dinámica.
     * @param dirigido true para grafo dirigido, false para no dirigido.
     * @param ponderado true para grafo con pesos en las aristas.
     * @param capacidadInicial capacidad inicial de la matriz (por defecto 4).
     */
    explicit GrafoMatriz(bool dirigido = false, bool ponderado = false, std::size_t capacidadInicial = 4)
        : existe_(nullptr),
          pesos_(nullptr),
          capacidad_(0),
          dirigido_(dirigido),
          ponderado_(ponderado),
          numAristas_(0) {
        if (capacidadInicial > 0) {
            asignarMatriz(capacidadInicial, existe_, pesos_);
            capacidad_ = capacidadInicial;
        }
    }

    ~GrafoMatriz() noexcept {
        liberarMatriz();
    }

    GrafoMatriz(const GrafoMatriz& otro)
        : vertices_(otro.vertices_),
          existe_(nullptr),
          pesos_(nullptr),
          capacidad_(0),
          dirigido_(otro.dirigido_),
          ponderado_(otro.ponderado_),
          numAristas_(otro.numAristas_) {
        if (otro.capacidad_ > 0) {
            asignarMatriz(otro.capacidad_, existe_, pesos_);
            capacidad_ = otro.capacidad_;
            std::size_t total = multiplicacionSegura(capacidad_, capacidad_);
            for (std::size_t k = 0; k < total; ++k) {
                existe_[k] = otro.existe_[k];
                pesos_[k] = otro.pesos_[k];
            }
        }
    }

    GrafoMatriz& operator=(const GrafoMatriz& otro) {
        if (this == &otro) return *this;
        GrafoMatriz copia(otro);
        intercambiar(copia);
        return *this;
    }

    GrafoMatriz(GrafoMatriz&& otro) noexcept
        : vertices_(std::move(otro.vertices_)),
          existe_(otro.existe_),
          pesos_(otro.pesos_),
          capacidad_(otro.capacidad_),
          dirigido_(otro.dirigido_),
          ponderado_(otro.ponderado_),
          numAristas_(otro.numAristas_) {
        otro.existe_ = nullptr;
        otro.pesos_ = nullptr;
        otro.capacidad_ = 0;
        otro.numAristas_ = 0;
    }

    GrafoMatriz& operator=(GrafoMatriz&& otro) noexcept {
        if (this == &otro) return *this;
        liberarMatriz();
        vertices_ = std::move(otro.vertices_);
        existe_ = otro.existe_;
        pesos_ = otro.pesos_;
        capacidad_ = otro.capacidad_;
        dirigido_ = otro.dirigido_;
        ponderado_ = otro.ponderado_;
        numAristas_ = otro.numAristas_;
        otro.existe_ = nullptr;
        otro.pesos_ = nullptr;
        otro.capacidad_ = 0;
        otro.numAristas_ = 0;
        return *this;
    }

    void intercambiar(GrafoMatriz& otro) noexcept {
        vertices_.intercambiar(otro.vertices_);
        std::swap(existe_, otro.existe_);
        std::swap(pesos_, otro.pesos_);
        std::swap(capacidad_, otro.capacidad_);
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
    std::size_t capacidadMatriz() const noexcept { return capacidad_; }

    void limpiar() noexcept {
        std::size_t total = capacidad_ * capacidad_;
        for (std::size_t k = 0; k < total; ++k) {
            existe_[k] = false;
            pesos_[k] = 0.0;
        }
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
     * @brief Agrega un vértice si no existe previamente. Redimensiona la matriz de forma segura.
     * @return true si fue agregado, false si ya existía.
     */
    bool agregarVertice(const T& dato) {
        if (existeVertice(dato)) return false;
        if (vertices_.tamano() == capacidad_) {
            redimensionarMatriz(duplicarCapacidadSegura(capacidad_));
        }
        vertices_.agregar(dato);
        return true;
    }

    bool eliminarVerticePorIndice(std::size_t idx) {
        validarIndice(idx);
        std::size_t n = vertices_.tamano();

        // Desplazar filas hacia arriba
        for (std::size_t i = idx; i + 1 < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                existe_[pos(i, j)] = existe_[pos(i + 1, j)];
                pesos_[pos(i, j)] = pesos_[pos(i + 1, j)];
            }
        }

        // Desplazar columnas hacia la izquierda
        for (std::size_t i = 0; i + 1 < n; ++i) {
            for (std::size_t j = idx; j + 1 < n; ++j) {
                existe_[pos(i, j)] = existe_[pos(i, j + 1)];
                pesos_[pos(i, j)] = pesos_[pos(i, j + 1)];
            }
        }

        // Limpiar última fila y columna usada
        for (std::size_t k = 0; k < n; ++k) {
            existe_[pos(n - 1, k)] = false;
            pesos_[pos(n - 1, k)] = 0.0;
            existe_[pos(k, n - 1)] = false;
            pesos_[pos(k, n - 1)] = 0.0;
        }

        vertices_.eliminarEn(idx);

        // Recalcular cantidad de aristas con exactitud
        std::size_t nuevoN = vertices_.tamano();
        std::size_t conteoDirigido = 0;
        std::size_t autoBucles = 0;
        for (std::size_t i = 0; i < nuevoN; ++i) {
            for (std::size_t j = 0; j < nuevoN; ++j) {
                if (existe_[pos(i, j)]) {
                    ++conteoDirigido;
                    if (i == j) ++autoBucles;
                }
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

        if (existe_[pos(u, v)]) return false;

        existe_[pos(u, v)] = true;
        pesos_[pos(u, v)] = pesoFinal;
        if (!dirigido_ && u != v) {
            existe_[pos(v, u)] = true;
            pesos_[pos(v, u)] = pesoFinal;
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
        if (!existe_[pos(u, v)]) return false;

        existe_[pos(u, v)] = false;
        pesos_[pos(u, v)] = 0.0;
        if (!dirigido_ && u != v) {
            existe_[pos(v, u)] = false;
            pesos_[pos(v, u)] = 0.0;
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
        return existe_[pos(u, v)];
    }

    bool existeArista(const T& origen, const T& destino) const {
        if (!existeVertice(origen) || !existeVertice(destino)) return false;
        return existeAristaPorIndice(obtenerIndice(origen), obtenerIndice(destino));
    }

    double obtenerPesoPorIndice(std::size_t u, std::size_t v) const {
        validarIndice(u);
        validarIndice(v);
        if (!existe_[pos(u, v)]) {
            throw GrafoOperacionInvalidaException("La arista solicitada no existe.");
        }
        return pesos_[pos(u, v)];
    }

    double obtenerPeso(const T& origen, const T& destino) const {
        return obtenerPesoPorIndice(obtenerIndice(origen), obtenerIndice(destino));
    }

    bool actualizarPeso(const T& origen, const T& destino, double nuevoPeso) {
        std::size_t u = obtenerIndice(origen);
        std::size_t v = obtenerIndice(destino);
        double pesoFinal = ponderado_ ? nuevoPeso : 1.0;
        validarPeso(pesoFinal);

        if (!existe_[pos(u, v)]) return false;
        pesos_[pos(u, v)] = pesoFinal;
        if (!dirigido_ && u != v) {
            pesos_[pos(v, u)] = pesoFinal;
        }
        return true;
    }

    ArregloDinamico<AristaInfo<T>> obtenerAdyacentesPorIndice(std::size_t u) const {
        validarIndice(u);
        ArregloDinamico<AristaInfo<T>> res;
        std::size_t n = vertices_.tamano();
        for (std::size_t v = 0; v < n; ++v) {
            if (existe_[pos(u, v)]) {
                AristaInfo<T> info;
                info.indiceDestino = v;
                info.destino = vertices_[v];
                info.peso = pesos_[pos(u, v)];
                res.agregar(info);
            }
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
        std::size_t n = vertices_.tamano();
        for (std::size_t v = 0; v < n; ++v) {
            if (existe_[pos(u, v)]) ++grado;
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
        std::size_t n = vertices_.tamano();
        for (std::size_t i = 0; i < n; ++i) {
            if (existe_[pos(i, u)]) ++grado;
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
        os << "=== Grafo (Matriz de Adyacencia | "
           << (dirigido_ ? "Dirigido" : "No Dirigido") << " | "
           << (ponderado_ ? "Ponderado" : "No Ponderado") << ") ===\n";
        std::size_t n = vertices_.tamano();
        if (n == 0) {
            os << "  [Grafo vacío]\n";
            return;
        }

        os << "  Vértices: ";
        for (std::size_t i = 0; i < n; ++i) {
            os << "[" << i << "] ";
            imprimirDatoSeguro(os, vertices_[i]);
            if (i + 1 < n) os << " | ";
        }
        os << "\n\n    ";
        for (std::size_t j = 0; j < n; ++j) {
            os << std::setw(6) << ("[" + std::to_string(j) + "]");
        }
        os << "\n";

        for (std::size_t i = 0; i < n; ++i) {
            os << std::setw(4) << ("[" + std::to_string(i) + "]");
            for (std::size_t j = 0; j < n; ++j) {
                if (!existe_[pos(i, j)]) {
                    os << std::setw(6) << (ponderado_ ? "INF" : "0");
                } else if (ponderado_) {
                    os << std::setw(6) << pesos_[pos(i, j)];
                } else {
                    os << std::setw(6) << "1";
                }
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

#endif // GRAFO_MATRIZ_HPP
