#include "../include/grafo.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace grafos;

// Tipo personalizado CON operator<<
struct Ciudad {
    int id = 0;
    std::string nombre;

    bool operator==(const Ciudad& otra) const {
        return id == otra.id && nombre == otra.nombre;
    }
};

inline std::ostream& operator<<(std::ostream& os, const Ciudad& c) {
    return os << c.nombre << "(#" << c.id << ")";
}

// Tipo personalizado SIN operator<< (para probar soporte de CUALQUIER tipo de dato)
struct DatoOpaco {
    int codigo = 0;
    double valor = 0.0;

    bool operator==(const DatoOpaco& otro) const {
        return codigo == otro.codigo;
    }
};

// Tipo SIN constructor por defecto y SIN operator<<: la libreria debe
// construir sus elementos sin exigir T().
struct SinDefault {
    int clave;
    explicit SinDefault(int c) : clave(c) {}

    bool operator==(const SinDefault& otro) const {
        return clave == otro.clave;
    }
};

// Tipo que cuenta instancias vivas y puede fallar al copiarse, para verificar
// que no queden fugas de memoria si una copia lanza una excepcion.
struct DatoContado {
    static int vivos;
    static int copiasPermitidas;

    int valor;
    explicit DatoContado(int v) : valor(v) { ++vivos; }

    DatoContado(const DatoContado& otro) : valor(otro.valor) {
        if (copiasPermitidas <= 0) {
            throw std::runtime_error("copia no permitida");
        }
        --copiasPermitidas;
        ++vivos;
    }

    DatoContado& operator=(const DatoContado& otro) {
        valor = otro.valor;
        return *this;
    }

    ~DatoContado() { --vivos; }

    bool operator==(const DatoContado& otro) const { return valor == otro.valor; }
};

int DatoContado::vivos = 0;
int DatoContado::copiasPermitidas = 0;

static int pruebasPasadas = 0;

#define VERIFICAR(cond)                                                     \
    do {                                                                    \
        if (!(cond)) {                                                      \
            std::cerr << "[FALLO] " << __FILE__ << ":" << __LINE__          \
                      << " -> " << #cond << "\n";                           \
            return 1;                                                       \
        }                                                                   \
        ++pruebasPasadas;                                                   \
    } while (0)

#define VERIFICAR_EXCEPCION(expr, TipoEx)                                   \
    do {                                                                    \
        bool lanzada = false;                                               \
        try {                                                               \
            expr;                                                           \
        } catch (const TipoEx&) {                                           \
            lanzada = true;                                                 \
        }                                                                   \
        if (!lanzada) {                                                     \
            std::cerr << "[FALLO EXCEPCI├ôN] " << __FILE__ << ":" << __LINE__\
                      << " -> Se esperaba " << #TipoEx << "\n";             \
            return 1;                                                       \
        }                                                                   \
        ++pruebasPasadas;                                                   \
    } while (0)

template <typename GrafoStr>
int probarOperacionesBasicasYAlgoritmos() {
    // 1. Grafo no dirigido ponderado con std::string
    GrafoStr g(false, true);
    VERIFICAR(g.estaVacio());
    VERIFICAR(g.agregarVertice("A"));
    VERIFICAR(!g.agregarVertice("A")); // Duplicado retorna false sin fallar
    VERIFICAR(g.agregarVertice("B"));
    VERIFICAR(g.agregarVertice("C"));
    VERIFICAR(g.agregarVertice("D"));
    VERIFICAR(g.agregarVertice("E"));
    VERIFICAR(g.cantidadVertices() == 5);

    VERIFICAR(g.agregarArista("A", "B", 4.0));
    VERIFICAR(g.agregarArista("A", "C", 2.0));
    VERIFICAR(g.agregarArista("B", "C", 1.0));
    VERIFICAR(g.agregarArista("B", "D", 5.0));
    VERIFICAR(g.agregarArista("C", "D", 8.0));
    VERIFICAR(g.agregarArista("C", "E", 10.0));
    VERIFICAR(g.agregarArista("D", "E", 2.0));
    VERIFICAR(!g.agregarArista("A", "B", 99.0)); // Arista duplicada
    VERIFICAR(g.cantidadAristas() == 7);
    VERIFICAR(g.existeArista("B", "A"));
    VERIFICAR(std::fabs(g.obtenerPeso("A", "C") - 2.0) < 1e-9);

    // Recorridos
    auto bfsRes = g.bfs("A");
    VERIFICAR(bfsRes.tamano() == 5);
    VERIFICAR(bfsRes[0] == "A");

    auto dfsRes = g.dfs("A");
    VERIFICAR(dfsRes.tamano() == 5);
    VERIFICAR(dfsRes[0] == "A");

    // Camino m├ís corto Dijkstra: A -> C (2) -> B (1) -> D (5) -> E (2) = 10
    auto camino = g.caminoMasCorto("A", "E");
    VERIFICAR(camino.existe);
    VERIFICAR(!camino.tieneCicloNegativo);
    VERIFICAR(std::fabs(camino.costoTotal - 10.0) < 1e-9);
    VERIFICAR(camino.camino.tamano() == 5);
    VERIFICAR(camino.camino[0] == "A" && camino.camino[4] == "E");

    // Floyd-Warshall
    auto fw = g.floydWarshall();
    VERIFICAR(!fw.tieneCicloNegativo);
    VERIFICAR(std::fabs(fw.distancia(g.obtenerIndice("A"), g.obtenerIndice("E")) - 10.0) < 1e-9);

    // MST: Prim y Kruskal deben dar el mismo costo total:
    // B-C(1) + A-C(2) + D-E(2) + B-D(5) = 10
    auto mstPrim = g.prim("A");
    auto mstKruskal = g.kruskal();
    VERIFICAR(mstPrim.esCompleto);
    VERIFICAR(mstKruskal.esCompleto);
    VERIFICAR(std::fabs(mstPrim.costoTotal - 10.0) < 1e-9);
    VERIFICAR(std::fabs(mstKruskal.costoTotal - 10.0) < 1e-9);
    VERIFICAR(mstKruskal.aristas.tamano() == 4);

    // Conectividad y ciclos
    VERIFICAR(g.esConexo());
    VERIFICAR(g.tieneCiclo());
    VERIFICAR(!g.esBipartito()); // Tri├íngulo A-B-C

    // Eliminar v├®rtice C y verificar reindexaci├│n e integridad
    VERIFICAR(g.eliminarVertice("C"));
    VERIFICAR(g.cantidadVertices() == 4);
    VERIFICAR(!g.existeVertice("C"));
    VERIFICAR(g.existeArista("D", "E"));
    VERIFICAR(g.cantidadAristas() == 3); // A-B, B-D, D-E
    VERIFICAR(!g.tieneCiclo());
    VERIFICAR(g.esBipartito());

    // Copia profunda e independencia
    GrafoStr copia(g);
    VERIFICAR(copia.eliminarVertice("E"));
    VERIFICAR(copia.cantidadVertices() == 3);
    VERIFICAR(g.cantidadVertices() == 4);

    // Movimiento
    GrafoStr movido(std::move(copia));
    VERIFICAR(movido.cantidadVertices() == 3);
    VERIFICAR(copia.estaVacio());

    return 0;
}

template <typename GrafoDir>
int probarDirigidoDAGYBellmanFord() {
    // DAG para orden topol├│gico
    GrafoDir dag(true, false);
    for (int i = 1; i <= 4; ++i) dag.agregarVertice(i);
    dag.agregarArista(1, 2);
    dag.agregarArista(1, 3);
    dag.agregarArista(2, 4);
    dag.agregarArista(3, 4);

    VERIFICAR(!dag.tieneCiclo());
    auto topo = dag.ordenTopologico();
    VERIFICAR(topo.tamano() == 4);
    VERIFICAR(topo[0] == 1 && topo[3] == 4);

    // Camino BFS no ponderado
    auto cBfs = dag.caminoMasCorto(1, 4);
    VERIFICAR(cBfs.existe);
    VERIFICAR(std::fabs(cBfs.costoTotal - 2.0) < 1e-9);

    // Agregar ciclo 4 -> 1
    dag.agregarArista(4, 1);
    VERIFICAR(dag.tieneCiclo());
    VERIFICAR(dag.esFuertementeConexo());
    VERIFICAR_EXCEPCION(dag.ordenTopologico(), GrafoOperacionInvalidaException);

    // Grafo dirigido con pesos negativos (Bellman-Ford)
    GrafoDir bf(true, true);
    bf.agregarVertice(0);
    bf.agregarVertice(1);
    bf.agregarVertice(2);
    bf.agregarArista(0, 1, 5.0);
    bf.agregarArista(0, 2, 10.0);
    bf.agregarArista(2, 1, -8.0);

    // Dijkstra debe rechazar pesos negativos
    VERIFICAR_EXCEPCION(bf.dijkstra(0, 1), GrafoOperacionInvalidaException);

    // caminoMasCorto selecciona Bellman-Ford autom├íticamente: 0 -> 2 -> 1 = 2.0
    auto resBF = bf.caminoMasCorto(0, 1);
    VERIFICAR(resBF.existe);
    VERIFICAR(!resBF.tieneCicloNegativo);
    VERIFICAR(std::fabs(resBF.costoTotal - 2.0) < 1e-9);

    // Ciclo negativo
    bf.agregarArista(1, 2, 1.0); // 2 -> 1 (-8) -> 2 (+1) = -7
    auto resCicloNeg = bf.bellmanFord(0, 1);
    VERIFICAR(resCicloNeg.tieneCicloNegativo);
    VERIFICAR(!resCicloNeg.existe);

    return 0;
}

template <template <typename> class GrafoTpl>
int probarTiposPersonalizados() {
    // 1. Struct con operator<<
    GrafoTpl<Ciudad> mapa(false, true);
    Ciudad c1{1, "Caracas"};
    Ciudad c2{2, "Maracay"};
    Ciudad c3{3, "Valencia"};
    mapa.agregarVertice(c1);
    mapa.agregarVertice(c2);
    mapa.agregarVertice(c3);
    mapa.agregarArista(c1, c2, 110.5);
    mapa.agregarArista(c2, c3, 52.5);

    auto ruta = mapa.caminoMasCorto(c1, c3);
    VERIFICAR(ruta.existe);
    VERIFICAR(std::fabs(ruta.costoTotal - 163.0) < 1e-9);

    std::ostringstream oss1;
    mapa.imprimir(oss1);
    VERIFICAR(oss1.str().find("Caracas") != std::string::npos);

    // 2. Struct SIN operator<< (DatoOpaco)
    GrafoTpl<DatoOpaco> opaco(false, false);
    DatoOpaco d1{10, 1.5};
    DatoOpaco d2{20, 2.5};
    opaco.agregarVertice(d1);
    opaco.agregarVertice(d2);
    opaco.agregarArista(d1, d2);
    VERIFICAR(opaco.bfs(d1).tamano() == 2);

    std::ostringstream oss2;
    opaco.imprimir(oss2);
    VERIFICAR(oss2.str().find("Objeto@") != std::string::npos);

    return 0;
}

int probarResilienciaAFallos() {
    GrafoLista<int> gl(false, true);
    GrafoMatriz<int> gm(false, true);
    gl.agregarVertice(10);
    gm.agregarVertice(10);

    // Out of index
    VERIFICAR_EXCEPCION(gl.obtenerVertice(1), GrafoIndiceInvalidoException);
    VERIFICAR_EXCEPCION(gm.obtenerVertice(5), GrafoIndiceInvalidoException);
    VERIFICAR_EXCEPCION(gl.agregarAristaPorIndice(0, 99, 1.0), GrafoIndiceInvalidoException);
    VERIFICAR_EXCEPCION(gm.existeAristaPorIndice(99, 0), GrafoIndiceInvalidoException);

    ArregloDinamico<int> arr;
    VERIFICAR_EXCEPCION(arr[0], GrafoIndiceInvalidoException);
    VERIFICAR_EXCEPCION(arr.eliminarUltimo(), GrafoIndiceInvalidoException);

    ColaDinamica<int> cola;
    VERIFICAR_EXCEPCION(cola.desencolar(), GrafoIndiceInvalidoException);

    PilaDinamica<int> pila;
    VERIFICAR_EXCEPCION(pila.desapilar(), GrafoIndiceInvalidoException);

    // V├®rtice no encontrado
    VERIFICAR_EXCEPCION(gl.obtenerIndice(999), GrafoVerticeNoEncontradoException);
    VERIFICAR_EXCEPCION(gm.bfs(999), GrafoVerticeNoEncontradoException);

    // Overflow aritm├®tico y de capacidad
    constexpr std::size_t MAX_SZ = std::numeric_limits<std::size_t>::max();
    VERIFICAR_EXCEPCION(multiplicacionSegura(MAX_SZ, 2), GrafoDesbordamientoException);
    VERIFICAR_EXCEPCION(sumaSegura(MAX_SZ, 1), GrafoDesbordamientoException);
    VERIFICAR_EXCEPCION(duplicarCapacidadSegura(MAX_SZ), GrafoDesbordamientoException);
    VERIFICAR_EXCEPCION(
        sumarPesosSeguros(std::numeric_limits<double>::max(), std::numeric_limits<double>::max()),
        GrafoDesbordamientoException
    );

    // Pesos inv├ílidos (NaN / Inf)
    gl.agregarVertice(20);
    gm.agregarVertice(20);
    VERIFICAR_EXCEPCION(gl.agregarArista(10, 20, INFINITO), GrafoOperacionInvalidaException);
    VERIFICAR_EXCEPCION(
        gm.agregarArista(10, 20, std::numeric_limits<double>::quiet_NaN()),
        GrafoOperacionInvalidaException
    );

    // Operaciones inv├ílidas por tipo de grafo
    VERIFICAR_EXCEPCION(gl.ordenTopologico(), GrafoOperacionInvalidaException);
    GrafoLista<int> dir(true, true);
    dir.agregarVertice(1);
    VERIFICAR_EXCEPCION(dir.prim(1), GrafoOperacionInvalidaException);
    VERIFICAR_EXCEPCION(dir.kruskal(), GrafoOperacionInvalidaException);

    // MatrizDistancias out of index
    auto fw = gl.floydWarshall();
    VERIFICAR_EXCEPCION(fw.distancia(10, 0), GrafoIndiceInvalidoException);

    return 0;
}

template <template <typename> class GrafoTpl>
int probarTiposSinConstructorPorDefecto() {
    GrafoTpl<SinDefault> g(true, true);
    SinDefault a(1);
    SinDefault b(2);
    SinDefault c(3);

    VERIFICAR(g.agregarVertice(a));
    VERIFICAR(g.agregarVertice(b));
    VERIFICAR(g.agregarVertice(c));
    VERIFICAR(g.agregarArista(a, b, 2.0));
    VERIFICAR(g.agregarArista(b, c, 3.0));
    VERIFICAR(g.agregarArista(a, c, 10.0));

    auto ruta = g.dijkstra(a, c);
    VERIFICAR(ruta.existe);
    VERIFICAR(std::fabs(ruta.costoTotal - 5.0) < 1e-9);
    VERIFICAR(ruta.camino.tamano() == 3);

    auto adyacentes = g.obtenerAdyacentes(a);
    VERIFICAR(adyacentes.tamano() == 2);
    VERIFICAR(adyacentes[0].indiceDestino == 1);

    auto fw = g.floydWarshall();
    VERIFICAR(std::fabs(fw.distancia(0, 2) - 5.0) < 1e-9);

    GrafoTpl<SinDefault> noDirigido(false, false);
    noDirigido.agregarVertice(a);
    noDirigido.agregarVertice(b);
    noDirigido.agregarVertice(c);
    noDirigido.agregarArista(a, b);
    noDirigido.agregarArista(b, c);

    auto mst = noDirigido.kruskal();
    VERIFICAR(mst.esCompleto);
    VERIFICAR(mst.aristas.tamano() == 2);
    VERIFICAR(noDirigido.bfs(a).tamano() == 3);
    VERIFICAR(noDirigido.dfs(a).tamano() == 3);

    // Copia profunda y movimiento sin depender de T()
    GrafoTpl<SinDefault> copia(g);
    VERIFICAR(copia.cantidadVertices() == 3);
    VERIFICAR(copia.eliminarVertice(c));
    VERIFICAR(copia.cantidadVertices() == 2);
    VERIFICAR(g.cantidadVertices() == 3);

    GrafoTpl<SinDefault> movido(std::move(copia));
    VERIFICAR(movido.cantidadVertices() == 2);
    VERIFICAR(copia.estaVacio());

    return 0;
}

template <template <typename> class GrafoTpl>
int probarOperacionesComplementarias() {
    GrafoTpl<int> g(false, true);
    for (int i = 1; i <= 5; ++i) {
        VERIFICAR(g.agregarVertice(i));
    }

    VERIFICAR(g.agregarArista(1, 2, 1.0));
    VERIFICAR(g.agregarArista(1, 3, 2.0));
    VERIFICAR(g.agregarArista(2, 3, 3.0));
    VERIFICAR(g.agregarArista(3, 4, 4.0));

    // Grado y densidad
    VERIFICAR(g.grado(3) == 3);
    VERIFICAR(g.grado(5) == 0);
    VERIFICAR(std::fabs(g.densidad() - 0.4) < 1e-9);

    // Actualizacion de pesos en ambos sentidos
    VERIFICAR(g.actualizarPeso(1, 2, 7.5));
    VERIFICAR(std::fabs(g.obtenerPeso(2, 1) - 7.5) < 1e-9);
    VERIFICAR(!g.actualizarPeso(1, 5, 9.0));

    // Adyacencia y componentes
    auto adyacentes = g.obtenerAdyacentes(3);
    VERIFICAR(adyacentes.tamano() == 3);

    auto componentes = g.componentesConexas();
    VERIFICAR(componentes.tamano() == 2);
    VERIFICAR(!g.esConexo());

    // Eliminacion de aristas (existente e inexistente)
    VERIFICAR(g.eliminarArista(4, 3));
    VERIFICAR(!g.existeArista(3, 4));
    VERIFICAR(g.cantidadAristas() == 3);
    VERIFICAR(!g.eliminarArista(3, 4));
    VERIFICAR(!g.eliminarArista(1, 5));

    g.limpiar();
    VERIFICAR(g.estaVacio());
    VERIFICAR(g.cantidadAristas() == 0);

    // Grado en grafo dirigido: entrada + salida
    GrafoTpl<int> dirigido(true, false);
    for (int i = 1; i <= 3; ++i) {
        dirigido.agregarVertice(i);
    }
    dirigido.agregarArista(1, 2);
    dirigido.agregarArista(2, 3);
    dirigido.agregarArista(3, 1);

    VERIFICAR(dirigido.gradoEntrada(1) == 1);
    VERIFICAR(dirigido.gradoSalida(1) == 1);
    VERIFICAR(dirigido.grado(1) == 2);
    VERIFICAR(std::fabs(dirigido.densidad() - 0.5) < 1e-9);

    return 0;
}

int probarSeguridadDeMemoria() {
    DatoContado::vivos = 0;
    DatoContado::copiasPermitidas = 1000;

    // Arreglo: una copia que falla a mitad no debe fugar ni corromper el original
    {
        ArregloDinamico<DatoContado> arr;
        for (int i = 0; i < 4; ++i) {
            arr.agregar(DatoContado(i));
        }
        VERIFICAR(DatoContado::vivos == 4);

        DatoContado::copiasPermitidas = 2;
        bool lanzo = false;
        try {
            ArregloDinamico<DatoContado> copia(arr);
        } catch (const std::runtime_error&) {
            lanzo = true;
        }
        VERIFICAR(lanzo);
        VERIFICAR(DatoContado::vivos == 4);
        VERIFICAR(arr.tamano() == 4);

        // limpiar() debe destruir los elementos activos, no solo olvidarlos
        arr.limpiar();
        VERIFICAR(DatoContado::vivos == 0);

        DatoContado::copiasPermitidas = 1000;
        arr.agregar(DatoContado(9));
        arr.agregar(DatoContado(10));
        VERIFICAR(arr.tamano() == 2);
        arr.eliminarUltimo();
        VERIFICAR(DatoContado::vivos == 1);
        arr.limpiar();
        VERIFICAR(DatoContado::vivos == 0);
    }
    VERIFICAR(DatoContado::vivos == 0);

    // Cola: copia interrumpida libera los nodos ya copiados
    DatoContado::copiasPermitidas = 1000;
    {
        ColaDinamica<DatoContado> cola;
        for (int i = 0; i < 3; ++i) {
            cola.encolar(DatoContado(i));
        }
        VERIFICAR(DatoContado::vivos == 3);

        DatoContado::copiasPermitidas = 1;
        bool lanzo = false;
        try {
            ColaDinamica<DatoContado> copia(cola);
        } catch (const std::runtime_error&) {
            lanzo = true;
        }
        VERIFICAR(lanzo);
        VERIFICAR(DatoContado::vivos == 3);
    }
    VERIFICAR(DatoContado::vivos == 0);

    // Pila: misma garantia durante la copia
    DatoContado::copiasPermitidas = 1000;
    {
        PilaDinamica<DatoContado> pila;
        for (int i = 0; i < 3; ++i) {
            pila.apilar(DatoContado(i));
        }
        VERIFICAR(DatoContado::vivos == 3);

        DatoContado::copiasPermitidas = 4;
        bool lanzo = false;
        try {
            PilaDinamica<DatoContado> copia(pila);
        } catch (const std::runtime_error&) {
            lanzo = true;
        }
        VERIFICAR(lanzo);
        VERIFICAR(DatoContado::vivos == 3);
    }
    VERIFICAR(DatoContado::vivos == 0);

    return 0;
}

int main() {
    if (probarOperacionesBasicasYAlgoritmos<GrafoLista<std::string>>() != 0) return 1;
    if (probarOperacionesBasicasYAlgoritmos<GrafoMatriz<std::string>>() != 0) return 1;
    if (probarDirigidoDAGYBellmanFord<GrafoLista<int>>() != 0) return 1;
    if (probarDirigidoDAGYBellmanFord<GrafoMatriz<int>>() != 0) return 1;
    if (probarTiposPersonalizados<GrafoLista>() != 0) return 1;
    if (probarTiposPersonalizados<GrafoMatriz>() != 0) return 1;
    if (probarTiposSinConstructorPorDefecto<GrafoLista>() != 0) return 1;
    if (probarTiposSinConstructorPorDefecto<GrafoMatriz>() != 0) return 1;
    if (probarOperacionesComplementarias<GrafoLista>() != 0) return 1;
    if (probarOperacionesComplementarias<GrafoMatriz>() != 0) return 1;
    if (probarSeguridadDeMemoria() != 0) return 1;
    if (probarResilienciaAFallos() != 0) return 1;

    std::cout << "[OK] Todas las pruebas pasaron exitosamente ("
              << pruebasPasadas << " verificaciones).\n";
    return 0;
}
