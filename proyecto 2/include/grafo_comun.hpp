#ifndef GRAFO_COMUN_HPP
#define GRAFO_COMUN_HPP

/**
 * @file grafo_comun.hpp
 * @brief Estructuras dinámicas propias, excepciones seguras, utilidades anti-desbordamiento
 *        y tipos de resultado para la librería de grafos.
 *
 * Esta cabecera no utiliza contenedores de la STL (<vector>, <list>, <queue>, <stack>, etc.).
 * Todas las estructuras dinámicas están implementadas desde cero con memoria dinámica,
 * aplicando RAII y Regla de los Cinco (Rule of Five) para evitar fugas de memoria.
 */

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace grafos {

// ============================================================================
// 1. JERARQUÍA DE EXCEPCIONES SEGURAS
// ============================================================================

/**
 * @brief Excepción lanzada cuando se intenta acceder a un índice fuera de rango.
 */
class GrafoIndiceInvalidoException : public std::out_of_range {
public:
    explicit GrafoIndiceInvalidoException(const std::string& mensaje)
        : std::out_of_range("Error de índice en grafo: " + mensaje) {}
};

/**
 * @brief Excepción lanzada cuando ocurre un desbordamiento aritmético o de capacidad.
 */
class GrafoDesbordamientoException : public std::overflow_error {
public:
    explicit GrafoDesbordamientoException(const std::string& mensaje)
        : std::overflow_error("Error de desbordamiento en grafo: " + mensaje) {}
};

/**
 * @brief Excepción lanzada cuando un vértice solicitado no existe en el grafo.
 */
class GrafoVerticeNoEncontradoException : public std::invalid_argument {
public:
    explicit GrafoVerticeNoEncontradoException(const std::string& mensaje)
        : std::invalid_argument("Vértice no encontrado: " + mensaje) {}
};

/**
 * @brief Excepción lanzada ante operaciones inválidas (ej. pesos negativos en Dijkstra,
 *        orden topológico en grafo no dirigido o con ciclos, pesos NaN/Inf).
 */
class GrafoOperacionInvalidaException : public std::logic_error {
public:
    explicit GrafoOperacionInvalidaException(const std::string& mensaje)
        : std::logic_error("Operación inválida en grafo: " + mensaje) {}
};

/**
 * @brief Excepción lanzada cuando falla una asignación de memoria dinámica.
 */
class GrafoMemoriaException : public std::runtime_error {
public:
    explicit GrafoMemoriaException(const std::string& mensaje)
        : std::runtime_error("Error de memoria en grafo: " + mensaje) {}
};

// ============================================================================
// 2. UTILIDADES DE SEGURIDAD (DESBORDAMIENTO, VALIDACIÓN E IMPRESIÓN)
// ============================================================================

constexpr std::size_t INDICE_INVALIDO = std::numeric_limits<std::size_t>::max();
constexpr double INFINITO = std::numeric_limits<double>::infinity();

/**
 * @brief Multiplicación segura de size_t con detección de overflow.
 */
inline std::size_t multiplicacionSegura(std::size_t a, std::size_t b) {
    if (a == 0 || b == 0) return 0;
    if (a > std::numeric_limits<std::size_t>::max() / b) {
        throw GrafoDesbordamientoException("Multiplicación de tamaños excede el máximo de size_t.");
    }
    return a * b;
}

/**
 * @brief Suma segura de size_t con detección de overflow.
 */
inline std::size_t sumaSegura(std::size_t a, std::size_t b) {
    if (a > std::numeric_limits<std::size_t>::max() - b) {
        throw GrafoDesbordamientoException("Suma de tamaños excede el máximo de size_t.");
    }
    return a + b;
}

/**
 * @brief Calcula el crecimiento de capacidad de forma segura contra overflow.
 */
inline std::size_t duplicarCapacidadSegura(std::size_t capacidadActual) {
    if (capacidadActual == 0) return 4;
    constexpr std::size_t maxCap = std::numeric_limits<std::size_t>::max() / 2;
    if (capacidadActual > maxCap) {
        if (capacidadActual == std::numeric_limits<std::size_t>::max()) {
            throw GrafoDesbordamientoException("Capacidad máxima alcanzada; no es posible crecer más.");
        }
        return std::numeric_limits<std::size_t>::max();
    }
    return capacidadActual * 2;
}

/**
 * @brief Verifica que un peso sea un número real finito (no NaN ni infinito).
 */
inline void validarPeso(double peso) {
    if (std::isnan(peso) || std::isinf(peso)) {
        throw GrafoOperacionInvalidaException("El peso de una arista debe ser un número finito válido (no NaN ni infinito).");
    }
}

/**
 * @brief Suma segura de pesos de punto flotante detectando desbordamiento a infinito.
 */
inline double sumarPesosSeguros(double a, double b) {
    if (std::isinf(a) || std::isinf(b)) return INFINITO;
    double res = a + b;
    if (std::isinf(res) || std::isnan(res)) {
        throw GrafoDesbordamientoException("La suma acumulada de pesos desbordó el rango de double.");
    }
    return res;
}

/**
 * @brief Rasgo de tipo SFINAE para detectar si T soporta operador << con std::ostream.
 */
template <typename T, typename = void>
struct EsImprimible : std::false_type {};

template <typename T>
struct EsImprimible<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>>
    : std::true_type {};

/**
 * @brief Imprime cualquier dato T de manera segura (aunque T no defina operator<<).
 */
template <typename T>
inline void imprimirDatoSeguro(std::ostream& os, const T& dato) {
    if constexpr (EsImprimible<T>::value) {
        os << dato;
    } else {
        os << "[Objeto@" << static_cast<const void*>(&dato) << "]";
    }
}

// ============================================================================
// 3. ESTRUCTURAS DINÁMICAS PROPIAS (SIN STL)
// ============================================================================

/**
 * @brief Arreglo dinámico genérico con verificación estricta de límites,
 *        protección contra overflow y garantía fuerte de excepciones.
 *
 * Usa almacenamiento crudo + placement new, de modo que T no necesita
 * constructor por defecto: los elementos se construyen al agregarlos y se
 * destruyen al eliminarlos o al liberar el arreglo.
 */
template <typename T>
class ArregloDinamico {
private:
    T* datos_;
    std::size_t tamano_;
    std::size_t capacidad_;

#if defined(__STDCPP_DEFAULT_NEW_ALIGNMENT__)
    static constexpr std::size_t ALINEACION_POR_DEFECTO = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
#else
    static constexpr std::size_t ALINEACION_POR_DEFECTO = alignof(std::max_align_t);
#endif

    static T* asignarBloque(std::size_t capacidad) {
        const std::size_t bytes = multiplicacionSegura(capacidad, sizeof(T));
        void* bloque = nullptr;
        try {
            if constexpr (alignof(T) > ALINEACION_POR_DEFECTO) {
                bloque = ::operator new(bytes, std::align_val_t{alignof(T)});
            } else {
                bloque = ::operator new(bytes);
            }
        } catch (const std::bad_alloc&) {
            throw GrafoMemoriaException("No hay memoria suficiente para reservar el arreglo dinámico.");
        }
        return static_cast<T*>(bloque);
    }

    static void liberarBloque(T* bloque) noexcept {
        if (bloque == nullptr) return;
        if constexpr (alignof(T) > ALINEACION_POR_DEFECTO) {
            ::operator delete(static_cast<void*>(bloque), std::align_val_t{alignof(T)});
        } else {
            ::operator delete(static_cast<void*>(bloque));
        }
    }

    /// Destruye los elementos activos sin liberar el bloque de memoria.
    void destruirElementos() noexcept {
        for (std::size_t i = 0; i < tamano_; ++i) {
            datos_[i].~T();
        }
        tamano_ = 0;
    }

    /// Destruye los elementos activos y libera el bloque.
    void liberarTodo() noexcept {
        destruirElementos();
        liberarBloque(datos_);
        datos_ = nullptr;
        capacidad_ = 0;
    }

    void verificarIndice(std::size_t indice) const {
        if (indice >= tamano_) {
            throw GrafoIndiceInvalidoException(
                "Índice " + std::to_string(indice) + " fuera de rango [0, " +
                std::to_string(tamano_) + ")."
            );
        }
    }

public:
    ArregloDinamico() noexcept : datos_(nullptr), tamano_(0), capacidad_(0) {}

    /**
     * @brief Construye el arreglo con @p tamInicial copias de @p valorInicial.
     */
    explicit ArregloDinamico(std::size_t tamInicial, const T& valorInicial)
        : datos_(nullptr), tamano_(0), capacidad_(0) {
        if (tamInicial == 0) return;
        datos_ = asignarBloque(tamInicial);
        capacidad_ = tamInicial;
        try {
            for (std::size_t i = 0; i < tamInicial; ++i) {
                ::new (static_cast<void*>(datos_ + i)) T(valorInicial);
                ++tamano_;
            }
        } catch (...) {
            liberarTodo();
            throw;
        }
    }

    ~ArregloDinamico() noexcept {
        liberarTodo();
    }

    ArregloDinamico(const ArregloDinamico& otro)
        : datos_(nullptr), tamano_(0), capacidad_(0) {
        if (otro.tamano_ == 0) return;
        datos_ = asignarBloque(otro.tamano_);
        capacidad_ = otro.tamano_;
        try {
            for (std::size_t i = 0; i < otro.tamano_; ++i) {
                ::new (static_cast<void*>(datos_ + i)) T(otro.datos_[i]);
                ++tamano_;
            }
        } catch (...) {
            liberarTodo();
            throw;
        }
    }

    ArregloDinamico& operator=(const ArregloDinamico& otro) {
        if (this == &otro) return *this;
        ArregloDinamico copia(otro);
        intercambiar(copia);
        return *this;
    }

    ArregloDinamico(ArregloDinamico&& otro) noexcept
        : datos_(otro.datos_), tamano_(otro.tamano_), capacidad_(otro.capacidad_) {
        otro.datos_ = nullptr;
        otro.tamano_ = 0;
        otro.capacidad_ = 0;
    }

    ArregloDinamico& operator=(ArregloDinamico&& otro) noexcept {
        if (this == &otro) return *this;
        liberarTodo();
        datos_ = otro.datos_;
        tamano_ = otro.tamano_;
        capacidad_ = otro.capacidad_;
        otro.datos_ = nullptr;
        otro.tamano_ = 0;
        otro.capacidad_ = 0;
        return *this;
    }

    void intercambiar(ArregloDinamico& otro) noexcept {
        std::swap(datos_, otro.datos_);
        std::swap(tamano_, otro.tamano_);
        std::swap(capacidad_, otro.capacidad_);
    }

    void reservar(std::size_t nuevaCapacidad) {
        if (nuevaCapacidad <= capacidad_) return;
        T* nuevoBloque = asignarBloque(nuevaCapacidad);
        std::size_t construidos = 0;
        try {
            for (std::size_t i = 0; i < tamano_; ++i) {
                ::new (static_cast<void*>(nuevoBloque + i)) T(std::move_if_noexcept(datos_[i]));
                ++construidos;
            }
        } catch (...) {
            for (std::size_t i = 0; i < construidos; ++i) {
                nuevoBloque[i].~T();
            }
            liberarBloque(nuevoBloque);
            throw;
        }
        liberarTodo();
        datos_ = nuevoBloque;
        capacidad_ = nuevaCapacidad;
        tamano_ = construidos;
    }

    void agregar(const T& elemento) {
        if (tamano_ == capacidad_) {
            reservar(duplicarCapacidadSegura(capacidad_));
        }
        ::new (static_cast<void*>(datos_ + tamano_)) T(elemento);
        ++tamano_;
    }

    void agregar(T&& elemento) {
        if (tamano_ == capacidad_) {
            reservar(duplicarCapacidadSegura(capacidad_));
        }
        ::new (static_cast<void*>(datos_ + tamano_)) T(std::move(elemento));
        ++tamano_;
    }

    void eliminarUltimo() {
        if (tamano_ == 0) {
            throw GrafoIndiceInvalidoException("No se puede eliminar de un arreglo dinámico vacío.");
        }
        --tamano_;
        datos_[tamano_].~T();
    }

    void eliminarEn(std::size_t indice) {
        verificarIndice(indice);
        for (std::size_t i = indice; i + 1 < tamano_; ++i) {
            datos_[i] = std::move_if_noexcept(datos_[i + 1]);
        }
        --tamano_;
        datos_[tamano_].~T();
    }

    void limpiar() noexcept {
        destruirElementos();
    }

    void liberarMemoria() noexcept {
        liberarTodo();
    }

    T& operator[](std::size_t indice) {
        verificarIndice(indice);
        return datos_[indice];
    }

    const T& operator[](std::size_t indice) const {
        verificarIndice(indice);
        return datos_[indice];
    }

    T& en(std::size_t indice) {
        verificarIndice(indice);
        return datos_[indice];
    }

    const T& en(std::size_t indice) const {
        verificarIndice(indice);
        return datos_[indice];
    }

    std::size_t tamano() const noexcept { return tamano_; }
    std::size_t capacidad() const noexcept { return capacidad_; }
    bool estaVacio() const noexcept { return tamano_ == 0; }

    T* begin() noexcept { return datos_; }
    T* end() noexcept { return datos_ == nullptr ? nullptr : datos_ + tamano_; }
    const T* begin() const noexcept { return datos_; }
    const T* end() const noexcept { return datos_ == nullptr ? nullptr : datos_ + tamano_; }
};

/**
 * @brief Cola enlazada dinámica FIFO (sin STL) para recorridos BFS y Kahn.
 */
template <typename T>
class ColaDinamica {
private:
    struct Nodo {
        T dato;
        Nodo* siguiente;
        explicit Nodo(const T& d) : dato(d), siguiente(nullptr) {}
    };

    Nodo* frente_;
    Nodo* fondo_;
    std::size_t tamano_;

public:
    ColaDinamica() noexcept : frente_(nullptr), fondo_(nullptr), tamano_(0) {}

    ~ColaDinamica() noexcept {
        limpiar();
    }

    ColaDinamica(const ColaDinamica& otro) : frente_(nullptr), fondo_(nullptr), tamano_(0) {
        try {
            for (Nodo* actual = otro.frente_; actual != nullptr; actual = actual->siguiente) {
                encolar(actual->dato);
            }
        } catch (...) {
            limpiar();
            throw;
        }
    }

    ColaDinamica& operator=(const ColaDinamica& otro) {
        if (this == &otro) return *this;
        ColaDinamica copia(otro);
        std::swap(frente_, copia.frente_);
        std::swap(fondo_, copia.fondo_);
        std::swap(tamano_, copia.tamano_);
        return *this;
    }

    ColaDinamica(ColaDinamica&& otro) noexcept
        : frente_(otro.frente_), fondo_(otro.fondo_), tamano_(otro.tamano_) {
        otro.frente_ = nullptr;
        otro.fondo_ = nullptr;
        otro.tamano_ = 0;
    }

    ColaDinamica& operator=(ColaDinamica&& otro) noexcept {
        if (this == &otro) return *this;
        limpiar();
        frente_ = otro.frente_;
        fondo_ = otro.fondo_;
        tamano_ = otro.tamano_;
        otro.frente_ = nullptr;
        otro.fondo_ = nullptr;
        otro.tamano_ = 0;
        return *this;
    }

    void encolar(const T& dato) {
        Nodo* nuevo = nullptr;
        try {
            nuevo = new Nodo(dato);
        } catch (const std::bad_alloc&) {
            throw GrafoMemoriaException("No hay memoria suficiente para encolar elemento.");
        }
        if (fondo_ == nullptr) {
            frente_ = nuevo;
            fondo_ = nuevo;
        } else {
            fondo_->siguiente = nuevo;
            fondo_ = nuevo;
        }
        ++tamano_;
    }

    T desencolar() {
        if (frente_ == nullptr) {
            throw GrafoIndiceInvalidoException("No se puede desencolar de una cola vacía.");
        }
        Nodo* temp = frente_;
        T valor = std::move_if_noexcept(temp->dato);
        frente_ = frente_->siguiente;
        if (frente_ == nullptr) {
            fondo_ = nullptr;
        }
        delete temp;
        --tamano_;
        return valor;
    }

    const T& frente() const {
        if (frente_ == nullptr) {
            throw GrafoIndiceInvalidoException("La cola está vacía.");
        }
        return frente_->dato;
    }

    void limpiar() noexcept {
        while (frente_ != nullptr) {
            Nodo* temp = frente_;
            frente_ = frente_->siguiente;
            delete temp;
        }
        fondo_ = nullptr;
        tamano_ = 0;
    }

    bool estaVacia() const noexcept { return tamano_ == 0; }
    std::size_t tamano() const noexcept { return tamano_; }
};

/**
 * @brief Pila enlazada dinámica LIFO (sin STL) para DFS iterativo sin riesgo de stack overflow.
 */
template <typename T>
class PilaDinamica {
private:
    struct Nodo {
        T dato;
        Nodo* siguiente;
        explicit Nodo(const T& d, Nodo* sig) : dato(d), siguiente(sig) {}
    };

    Nodo* tope_;
    std::size_t tamano_;

public:
    PilaDinamica() noexcept : tope_(nullptr), tamano_(0) {}

    ~PilaDinamica() noexcept {
        limpiar();
    }

    PilaDinamica(const PilaDinamica& otro) : tope_(nullptr), tamano_(0) {
        if (otro.tamano_ == 0) return;
        try {
            ArregloDinamico<T> temp;
            temp.reservar(otro.tamano_);
            for (Nodo* actual = otro.tope_; actual != nullptr; actual = actual->siguiente) {
                temp.agregar(actual->dato);
            }
            for (std::size_t i = temp.tamano(); i > 0; --i) {
                apilar(temp[i - 1]);
            }
        } catch (...) {
            limpiar();
            throw;
        }
    }

    PilaDinamica& operator=(const PilaDinamica& otro) {
        if (this == &otro) return *this;
        PilaDinamica copia(otro);
        std::swap(tope_, copia.tope_);
        std::swap(tamano_, copia.tamano_);
        return *this;
    }

    PilaDinamica(PilaDinamica&& otro) noexcept
        : tope_(otro.tope_), tamano_(otro.tamano_) {
        otro.tope_ = nullptr;
        otro.tamano_ = 0;
    }

    PilaDinamica& operator=(PilaDinamica&& otro) noexcept {
        if (this == &otro) return *this;
        limpiar();
        tope_ = otro.tope_;
        tamano_ = otro.tamano_;
        otro.tope_ = nullptr;
        otro.tamano_ = 0;
        return *this;
    }

    void apilar(const T& dato) {
        Nodo* nuevo = nullptr;
        try {
            nuevo = new Nodo(dato, tope_);
        } catch (const std::bad_alloc&) {
            throw GrafoMemoriaException("No hay memoria suficiente para apilar elemento.");
        }
        tope_ = nuevo;
        ++tamano_;
    }

    T desapilar() {
        if (tope_ == nullptr) {
            throw GrafoIndiceInvalidoException("No se puede desapilar de una pila vacía.");
        }
        Nodo* temp = tope_;
        T valor = std::move_if_noexcept(temp->dato);
        tope_ = tope_->siguiente;
        delete temp;
        --tamano_;
        return valor;
    }

    const T& cima() const {
        if (tope_ == nullptr) {
            throw GrafoIndiceInvalidoException("La pila está vacía.");
        }
        return tope_->dato;
    }

    void limpiar() noexcept {
        while (tope_ != nullptr) {
            Nodo* temp = tope_;
            tope_ = tope_->siguiente;
            delete temp;
        }
        tamano_ = 0;
    }

    bool estaVacia() const noexcept { return tamano_ == 0; }
    std::size_t tamano() const noexcept { return tamano_; }
};

/**
 * @brief Montículo binario mínimo (Min-Heap) para Dijkstra y Prim sin STL.
 */
template <typename T>
class MonticuloMin {
private:
    ArregloDinamico<T> datos_;

    void flotar(std::size_t idx) {
        while (idx > 0) {
            std::size_t padre = (idx - 1) / 2;
            if (datos_[idx] < datos_[padre]) {
                std::swap(datos_[idx], datos_[padre]);
                idx = padre;
            } else {
                break;
            }
        }
    }

    void hundir(std::size_t idx) {
        std::size_t n = datos_.tamano();
        while (true) {
            std::size_t menor = idx;
            std::size_t izq = 2 * idx + 1;
            std::size_t der = 2 * idx + 2;

            if (izq < n && datos_[izq] < datos_[menor]) menor = izq;
            if (der < n && datos_[der] < datos_[menor]) menor = der;

            if (menor != idx) {
                std::swap(datos_[idx], datos_[menor]);
                idx = menor;
            } else {
                break;
            }
        }
    }

public:
    void insertar(const T& valor) {
        datos_.agregar(valor);
        flotar(datos_.tamano() - 1);
    }

    T extraerMin() {
        if (datos_.estaVacio()) {
            throw GrafoIndiceInvalidoException("No se puede extraer de un montículo vacío.");
        }
        T minVal = std::move_if_noexcept(datos_[0]);
        if (datos_.tamano() > 1) {
            datos_[0] = std::move_if_noexcept(datos_[datos_.tamano() - 1]);
            datos_.eliminarUltimo();
            hundir(0);
        } else {
            datos_.eliminarUltimo();
        }
        return minVal;
    }

    bool estaVacio() const noexcept { return datos_.estaVacio(); }
    std::size_t tamano() const noexcept { return datos_.tamano(); }
    void limpiar() noexcept { datos_.limpiar(); }
};

/**
 * @brief Estructura Union-Find (Conjuntos Disjuntos) con compresión de caminos
 *        y unión por rango para el algoritmo de Kruskal.
 */
class ConjuntoDisjunto {
private:
    ArregloDinamico<std::size_t> padre_;
    ArregloDinamico<std::size_t> rango_;

public:
    explicit ConjuntoDisjunto(std::size_t n) : padre_(n, 0), rango_(n, 0) {
        for (std::size_t i = 0; i < n; ++i) {
            padre_[i] = i;
        }
    }

    std::size_t encontrar(std::size_t x) {
        if (x >= padre_.tamano()) {
            throw GrafoIndiceInvalidoException("Elemento fuera de rango en ConjuntoDisjunto.");
        }
        if (padre_[x] != x) {
            padre_[x] = encontrar(padre_[x]);
        }
        return padre_[x];
    }

    bool unir(std::size_t a, std::size_t b) {
        std::size_t raizA = encontrar(a);
        std::size_t raizB = encontrar(b);
        if (raizA == raizB) return false;

        if (rango_[raizA] < rango_[raizB]) {
            padre_[raizA] = raizB;
        } else if (rango_[raizA] > rango_[raizB]) {
            padre_[raizB] = raizA;
        } else {
            padre_[raizB] = raizA;
            ++rango_[raizA];
        }
        return true;
    }
};

// ============================================================================
// 4. ESTRUCTURAS DE INFORMACIÓN Y RESULTADOS
// ============================================================================

/**
 * @brief Representa una arista saliente hacia un vértice adyacente.
 */
template <typename T>
struct AristaInfo {
    std::size_t indiceDestino;
    T destino;
    double peso;

    AristaInfo(std::size_t indice, const T& dato, double p)
        : indiceDestino(indice), destino(dato), peso(p) {}

    AristaInfo(std::size_t indice, T&& dato, double p)
        : indiceDestino(indice), destino(std::move(dato)), peso(p) {}
};

/**
 * @brief Representa una arista completa (origen, destino, peso) con sus índices.
 */
template <typename T>
struct AristaCompleta {
    std::size_t indiceOrigen;
    std::size_t indiceDestino;
    T origen;
    T destino;
    double peso;

    AristaCompleta(std::size_t idxOrigen, std::size_t idxDestino,
                   const T& datoOrigen, const T& datoDestino, double p)
        : indiceOrigen(idxOrigen), indiceDestino(idxDestino),
          origen(datoOrigen), destino(datoDestino), peso(p) {}

    AristaCompleta(std::size_t idxOrigen, std::size_t idxDestino,
                   T&& datoOrigen, T&& datoDestino, double p)
        : indiceOrigen(idxOrigen), indiceDestino(idxDestino),
          origen(std::move(datoOrigen)), destino(std::move(datoDestino)), peso(p) {}

    bool operator<(const AristaCompleta& otra) const noexcept {
        return peso < otra.peso;
    }
};

/**
 * @brief Resultado de una búsqueda de camino más corto entre dos vértices.
 */
template <typename T>
struct ResultadoCamino {
    bool existe = false;
    bool tieneCicloNegativo = false;
    double costoTotal = INFINITO;
    ArregloDinamico<T> camino;
};

/**
 * @brief Resultado de Árbol de Expansión Mínima (Prim / Kruskal).
 */
template <typename T>
struct ResultadoMST {
    bool esCompleto = false;
    double costoTotal = 0.0;
    ArregloDinamico<AristaCompleta<T>> aristas;
};

/**
 * @brief Matriz de distancias mínimas para todos los pares (Floyd-Warshall).
 */
struct MatrizDistancias {
    std::size_t cantidadVertices = 0;
    bool tieneCicloNegativo = false;
    ArregloDinamico<ArregloDinamico<double>> distancias;
    ArregloDinamico<ArregloDinamico<std::size_t>> siguiente;

    double distancia(std::size_t i, std::size_t j) const {
        if (i >= cantidadVertices || j >= cantidadVertices) {
            throw GrafoIndiceInvalidoException("Índices fuera de rango en MatrizDistancias.");
        }
        return distancias[i][j];
    }
};

} // namespace grafos

#endif // GRAFO_COMUN_HPP
