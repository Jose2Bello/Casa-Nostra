# Proyecto 2 — Librería Genérica de Grafos ("Incluir y Usar")

Librería en C++17 *header-only* para trabajar con **grafos genéricos de cualquier tipo de dato** (`template <typename T>`), implementada **sin contenedores de la STL** (`vector`, `list`, `map`, `queue`, `stack`, etc.). Todas las estructuras dinámicas están construidas desde cero con memoria dinámica y RAII; `std::string` se usa únicamente para mensajes y texto de la demostración, no como contenedor de la librería.

Soporta de forma uniforme **Listas de Adyacencia** (`GrafoLista<T>`) y **Matrices de Adyacencia** (`GrafoMatriz<T>`), con protección estricta contra fallos de índice fuera de rango (*out of index*), desbordamientos aritméticos/de capacidad (*overflow*) y errores de memoria.

**Características principales**

- Una sola cabecera de uso: `#include "grafo.hpp"`.
- Dos representaciones con **exactamente la misma API**.
- Recorridos BFS/DFS, caminos mínimos, MST, ciclos, conectividad, bipartitud y orden topológico.
- Genérica para tipos propios, incluso **sin constructor por defecto** y **sin `operator<<`**.
- Excepciones propias, Regla de los Cinco y garantía fuerte ante fallos de asignación.
- Pruebas automatizadas con **277 verificaciones**.

> Para revisar un aspecto concreto: **estructura** en §1, **API y funciones** en §5, **seguridad** en §6 y **pruebas** en §8.

---

## 1. Estructura del proyecto

### 1.1 Árbol de archivos

```
proyecto_2/
├── README.md                  <- Documentación (este archivo)
├── Makefile                   <- Compilación en Linux/macOS y objetivo `test`
├── compilar.bat               <- Compilación de la demo en Windows
├── compilar_tests.bat         <- Compilación y ejecución de pruebas en Windows
├── ejecutar.bat               <- Compila y abre la demo en Windows
├── src/
│   ├── grafo.hpp              <- Cabecera única "incluir y usar"
│   ├── grafo_comun.hpp        <- Excepciones, utilidades y estructuras dinámicas propias
│   ├── grafo_algoritmos.hpp   <- Algoritmos genéricos sobre cualquier representación
│   ├── grafo_lista.hpp        <- Grafo con Lista de Adyacencia
│   ├── grafo_matriz.hpp       <- Grafo con Matriz de Adyacencia
│   └── main.cpp               <- Demostración y menú interactivo (no es parte de la librería)
├── tests/
│   └── test_grafo.cpp         <- Pruebas automatizadas de la librería
└── bin/
    └── .gitkeep               <- Carpeta de salida para los ejecutables
```

### 1.2 Responsabilidad de cada archivo

| Archivo | Responsabilidad | Contenido principal |
|---|---|---|
| `src/grafo.hpp` | Punto de entrada de la librería | Incluye `grafo_lista.hpp` y `grafo_matriz.hpp` |
| `src/grafo_comun.hpp` | Base compartida | Excepciones, utilidades anti-overflow, `ArregloDinamico`, `ColaDinamica`, `PilaDinamica`, `MonticuloMin`, `ConjuntoDisjunto`, estructuras de resultado |
| `src/grafo_algoritmos.hpp` | Algoritmos independientes de la representación | BFS, DFS, Dijkstra, Bellman-Ford, Floyd-Warshall, Prim, Kruskal, ciclos, bipartito, topológico, conectividad |
| `src/grafo_lista.hpp` | Implementación con lista de adyacencia | `GrafoLista<T>` y su API completa |
| `src/grafo_matriz.hpp` | Implementación con matriz de adyacencia | `GrafoMatriz<T>` y su API completa |
| `src/main.cpp` | Demostración | Menú con modo automático y modos interactivos |
| `tests/test_grafo.cpp` | Verificación | Pruebas de ambas representaciones y de los casos de error |
| `Makefile` / `*.bat` | Compilación | `all`, `run`, `test`, `clean` y equivalentes en Windows |

### 1.3 Dependencias entre cabeceras

```
                         ┌──────────────────┐
                         │    grafo.hpp     │
                         └────────┬─────────┘
                    ┌─────────────┴─────────────┐
                    ▼                           ▼
           ┌─────────────────┐         ┌─────────────────┐
           │ grafo_lista.hpp │         │ grafo_matriz.hpp │
           └────────┬────────┘         └────────┬─────────┘
                    │                           │
                    └─────────────┬─────────────┘
                                  ▼
                       ┌─────────────────────┐
                       │ grafo_algoritmos.hpp │
                       └──────────┬──────────┘
                                  ▼
                       ┌─────────────────────┐
                       │   grafo_comun.hpp   │
                       └─────────────────────┘
```

- `grafo_comun.hpp` no depende de ninguna otra cabecera del proyecto.
- `grafo_algoritmos.hpp` solo depende de `grafo_comun.hpp`; por eso puede trabajar con **cualquier** clase que exponga la API de grafo.
- `grafo_lista.hpp` y `grafo_matriz.hpp` incluyen la base común y los algoritmos, y añaden sus métodos envolventes.
- No hay dependencias circulares: los algoritmos no conocen las clases concretas, solo su interfaz.

### 1.4 Por qué esta estructura

1. **Separación por responsabilidad:** cada cabecera tiene una única tarea (base, algoritmos, lista, matriz, fachada).
2. **Header-only real:** las cabeceras contienen las definiciones; `main.cpp` es solo la demo y no se necesita para usar la librería.
3. **`src/` + `bin/`:** el código fuente y los ejecutables quedan separados; `bin/` se genera al compilar y no se versiona.
4. **`tests/` independiente:** las pruebas no forman parte de la librería y se compilan aparte.
5. **Nombres sin espacios ni símbolos especiales:** `proyecto_2`, `grafo_comun.hpp`, `test_grafo.cpp`, etc.
6. **Scripts de compilación:** un comando para la demo y otro para las pruebas, tanto en Linux/macOS como en Windows.

---

## 2. Primeros pasos

### 2.1 Compilar y ejecutar la demo

**Linux / macOS**

```bash
make          # Compila la demo en bin/grafos_demo
make run      # Compila y ejecuta la demo
```

**Windows**

```bat
compilar.bat  :: Genera bin\grafos_demo.exe
ejecutar.bat  :: Compila y abre la demo
```

**Compilación directa (Windows/MinGW)**

```bash
g++ -std=c++17 -Wall -Wextra -O2 -static -Isrc src/main.cpp -o bin/grafos_demo
```

### 2.2 Usar la librería en otro proyecto

Solo necesitas las cabeceras de `src/`:

```bash
g++ -std=c++17 -Isrc mi_programa.cpp -o mi_programa
```

```cpp
#include "grafo.hpp"
```

No hay que enlazar ningún `.cpp` de la librería: todo está en las cabeceras.

### 2.3 Ejemplo con lista de adyacencia

```cpp
#include "grafo.hpp"
#include <iostream>
#include <string>

int main() {
    // No dirigido y ponderado
    grafos::GrafoLista<std::string> grafo(false, true);

    grafo.agregarVertice("A");
    grafo.agregarVertice("B");
    grafo.agregarVertice("C");
    grafo.agregarVertice("D");

    grafo.agregarArista("A", "B", 1.0);
    grafo.agregarArista("B", "C", 2.0);
    grafo.agregarArista("A", "C", 10.0);
    grafo.agregarArista("C", "D", 3.0);

    auto bfs = grafo.bfs("A");                 // recorrido en anchura
    auto dfs = grafo.dfs("A");                 // recorrido en profundidad
    auto ruta = grafo.caminoMasCorto("A", "D"); // BFS, Dijkstra o Bellman-Ford

    if (ruta.existe) {
        std::cout << "Costo mínimo: " << ruta.costoTotal << "\n";
        for (std::size_t i = 0; i < ruta.camino.tamano(); ++i) {
            std::cout << ruta.camino[i] << (i + 1 < ruta.camino.tamano() ? " -> " : "\n");
        }
    }
}
```

### 2.4 Ejemplo con matriz de adyacencia

La API es idéntica; solo cambia el tipo:

```cpp
grafos::GrafoMatriz<std::string> grafo(false, true);
```

`GrafoMatriz` acepta además una capacidad inicial:

```cpp
grafos::GrafoMatriz<std::string> grafo(false, true, 16);
```

### 2.5 Ejemplo con un tipo propio

`T` no necesita constructor por defecto ni `operator<<`:

```cpp
#include "grafo.hpp"

struct Codigo {
    int valor;
    explicit Codigo(int v) : valor(v) {}
    bool operator==(const Codigo& otro) const { return valor == otro.valor; }
};

int main() {
    grafos::GrafoLista<Codigo> g(true, true);
    g.agregarVertice(Codigo(1));
    g.agregarVertice(Codigo(2));
    g.agregarArista(Codigo(1), Codigo(2), 4.5);

    auto ruta = g.dijkstra(Codigo(1), Codigo(2));
    return ruta.existe ? 0 : 1;
}
```

### 2.6 Modos de la demo

| Opción | Modo |
|---|---|
| `1` | Demostración automática con `GrafoLista<Ciudad>` y `GrafoMatriz<std::string>` |
| `2` | Menú interactivo con `GrafoLista<std::string>` |
| `3` | Menú interactivo con `GrafoMatriz<std::string>` |
| `0` | Salir |

El programa vuelve al menú principal después de la demo y solo termina cuando el usuario elige `0` o se acaba la entrada.

---

## 3. Requisitos del tipo `T`

| Requisito | ¿Obligatorio? | Motivo |
|---|---|---|
| Copiable y movible | Sí | La librería almacena y devuelve vértices por valor |
| `operator==` | Sí | Búsqueda de vértices por dato (`existeVertice`, `obtenerIndice`) |
| Constructor por defecto | **No** | El arreglo dinámico usa almacenamiento crudo y *placement new* |
| `operator<<` | No | `imprimir()` detecta en tiempo de compilación si es imprimible (`EsImprimible<T>`) |
| Constructor desde texto / serialización | No | La librería no lee archivos ni serializa |

> La asignación de `T` se usa al eliminar elementos intermedios. Se recomienda que copia, movimiento y asignación de `T` no lancen excepciones; si la asignación lanza durante una compactación, el contenedor puede quedar en estado parcial (sin fugas de memoria).

---

## 4. Arquitectura interna

### 4.1 Las dos representaciones

| Aspecto | `GrafoLista<T>` | `GrafoMatriz<T>` |
|---|---|---|
| Almacenamiento | Arreglo de vértices + listas enlazadas de aristas | Arreglo de vértices + matriz `bool`/`double` dinámica |
| Memoria | `O(V + E)` | `O(V²)` |
| Aristas de un vértice | `O(grado)` | `O(V)` |
| Consultar si existe arista | `O(grado)` | `O(1)` |
| Grafos dispersos | Recomendada | Costosa |
| Grafos densos | Costosa | Recomendada |
| Redimensionamiento | Natural | Duplica la capacidad de la matriz |

Ambas clases exponen la misma API, por lo que los algoritmos y las pruebas se compilan con las dos sin cambios.

### 4.2 Estructuras dinámicas propias

| Estructura | Operaciones públicas | Uso en la librería |
|---|---|---|
| `ArregloDinamico<T>` | `reservar`, `agregar`, `eliminarUltimo`, `eliminarEn`, `limpiar`, `liberarMemoria`, `operator[]`, `en`, `tamano`, `capacidad`, `estaVacio`, `begin`, `end`, `intercambiar` | Vértices, listas auxiliares, resultados y montículo |
| `ColaDinamica<T>` | `encolar`, `desencolar`, `frente`, `limpiar`, `estaVacia`, `tamano` | BFS, Kahn y caminos BFS |
| `PilaDinamica<T>` | `apilar`, `desapilar`, `cima`, `limpiar`, `estaVacia`, `tamano` | DFS iterativo sin *stack overflow* |
| `MonticuloMin<T>` | `insertar`, `extraerMin`, `estaVacio`, `tamano`, `limpiar` | Dijkstra, Prim y Kruskal |
| `ConjuntoDisjunto` | `encontrar`, `unir` | Kruskal (Union-Find con compresión de caminos) |

Todas aplican RAII y la **Regla de los Cinco** (destructor, copia, asignación copia, movimiento, asignación movimiento).

### 4.3 Utilidades de seguridad

| Función | Propósito |
|---|---|
| `sumaSegura(a, b)` | Suma `size_t` detectando desbordamiento |
| `multiplicacionSegura(a, b)` | Multiplicación `size_t` detectando desbordamiento |
| `duplicarCapacidadSegura(cap)` | Calcula el crecimiento de capacidad sin desbordar |
| `validarPeso(peso)` | Rechaza `NaN` e infinitos |
| `sumarPesosSeguros(a, b)` | Suma acumulada de pesos detectando desbordamiento |
| `imprimirDatoSeguro(os, dato)` | Imprime cualquier `T`, aunque no tenga `operator<<` |

### 4.4 Sin contenedores de la STL

La librería **no usa** `std::vector`, `std::list`, `std::map`, `std::set`, `std::queue`, `std::stack`, `std::deque` ni contenedores equivalentes. Las estructuras necesarias están implementadas en `grafo_comun.hpp` con memoria dinámica propia.

`std::string` aparece solo en los mensajes de las excepciones y en la demo interactiva; no se usa como contenedor de la librería.

---

## 5. API completa de funciones

Convenciones:

- `T` es el tipo del vértice.
- `u`, `v` son índices válidos en `[0, cantidadVertices())`.
- `peso` es un `double` finito (no `NaN`, no `∞`); en grafos no ponderados se fuerza a `1.0`.
- Los métodos marcados `const` no modifican el grafo.
- `GrafoLista<T>` y `GrafoMatriz<T>` comparten toda la API salvo `capacidadMatriz()`, que es exclusiva de la matriz.

### 5.1 Construcción y propiedades

| Método | Descripción | Retorno |
|---|---|---|
| `GrafoLista(bool dirigido = false, bool ponderado = false)` | Crea un grafo vacío con lista de adyacencia | — |
| `GrafoMatriz(bool dirigido = false, bool ponderado = false, std::size_t capacidadInicial = 4)` | Crea un grafo vacío con matriz dinámica | — |
| `bool esDirigido() const noexcept` | Indica si las aristas son dirigidas | `bool` |
| `bool esPonderado() const noexcept` | Indica si se usan pesos | `bool` |
| `bool estaVacio() const noexcept` | Indica si no hay vértices | `bool` |
| `std::size_t cantidadVertices() const noexcept` | Número de vértices | `size_t` |
| `std::size_t cantidadAristas() const noexcept` | Número de aristas lógicas | `size_t` |
| `std::size_t capacidadMatriz() const noexcept` | Capacidad reservada (solo `GrafoMatriz`) | `size_t` |
| `void limpiar() noexcept` | Elimina vértices y aristas; conserva la capacidad | — |

### 5.2 Gestión de vértices

| Método | Descripción | Retorno / errores |
|---|---|---|
| `bool existeVertice(const T& dato) const` | Busca un vértice por dato | `true` si existe |
| `std::size_t obtenerIndice(const T& dato) const` | Devuelve el índice del vértice | `GrafoVerticeNoEncontradoException` si no existe |
| `const T& obtenerVertice(std::size_t indice) const` | Accede al vértice por índice | `GrafoIndiceInvalidoException` si el índice es inválido |
| `ArregloDinamico<T> obtenerVertices() const` | Devuelve una copia de todos los vértices | Arreglo dinámico |
| `bool agregarVertice(const T& dato)` | Agrega si no existe | `false` si ya existía |
| `bool eliminarVertice(const T& dato)` | Elimina por dato | `false` si no existe |
| `bool eliminarVerticePorIndice(std::size_t idx)` | Elimina por índice y reindexa | `GrafoIndiceInvalidoException` si el índice es inválido |

### 5.3 Gestión de aristas

| Método | Descripción | Retorno / errores |
|---|---|---|
| `bool agregarArista(const T& origen, const T& destino, double peso = 1.0)` | Agrega una arista entre dos vértices | `false` si ya existía; `GrafoVerticeNoEncontradoException` si falta un vértice |
| `bool agregarAristaPorIndice(std::size_t u, std::size_t v, double peso = 1.0)` | Agrega una arista por índices | `false` si ya existía; `GrafoIndiceInvalidoException` si un índice es inválido |
| `bool eliminarArista(const T& origen, const T& destino)` | Elimina una arista | `false` si no existía |
| `bool eliminarAristaPorIndice(std::size_t u, std::size_t v)` | Elimina una arista por índices | `false` si no existía |
| `bool existeArista(const T& origen, const T& destino) const` | Comprueba una arista | `false` si falta un vértice o la arista |
| `bool existeAristaPorIndice(std::size_t u, std::size_t v) const` | Comprueba una arista por índices | `GrafoIndiceInvalidoException` si un índice es inválido |
| `double obtenerPeso(const T& origen, const T& destino) const` | Devuelve el peso | `GrafoOperacionInvalidaException` si la arista no existe |
| `double obtenerPesoPorIndice(std::size_t u, std::size_t v) const` | Devuelve el peso por índices | Igual que la anterior |
| `bool actualizarPeso(const T& origen, const T& destino, double nuevoPeso)` | Cambia el peso de una arista existente | `false` si no existe |
| `ArregloDinamico<AristaInfo<T>> obtenerAdyacentes(const T& dato) const` | Lista de adyacentes de un vértice | `GrafoVerticeNoEncontradoException` si no existe |
| `ArregloDinamico<AristaInfo<T>> obtenerAdyacentesPorIndice(std::size_t u) const` | Lista de adyacentes por índice | `GrafoIndiceInvalidoException` si el índice es inválido |

Notas:

- En un grafo **no dirigido**, agregar o eliminar una arista afecta a ambos sentidos.
- En un grafo **no ponderado**, el peso siempre es `1.0`, aunque se pase otro valor.
- Se permiten auto-bucles (`u == v`).
- Los pesos negativos son válidos en la representación; solo Dijkstra los rechaza.

### 5.4 Consultas y métricas

| Método | Descripción | Retorno |
|---|---|---|
| `std::size_t gradoSalida(const T& dato) const` | Aristas que salen del vértice | `size_t` |
| `std::size_t gradoSalidaPorIndice(std::size_t u) const` | Igual, por índice | `size_t` |
| `std::size_t gradoEntrada(const T& dato) const` | Aristas que llegan al vértice (en no dirigidos coincide con la salida) | `size_t` |
| `std::size_t gradoEntradaPorIndice(std::size_t u) const` | Igual, por índice | `size_t` |
| `std::size_t grado(const T& dato) const` | En dirigidos: entrada + salida; en no dirigidos: grado | `size_t` |
| `double densidad() const noexcept` | Aristas reales / aristas máximas posibles | `double` en `[0, 1]` |
| `void imprimir(std::ostream& os = std::cout) const` | Imprime vértices y adyacencias | — |

### 5.5 Recorridos

| Método | Descripción | Retorno |
|---|---|---|
| `ArregloDinamico<T> bfs(const T& inicio) const` | Recorrido en anchura desde un vértice (solo alcanzables) | Orden de visita |
| `ArregloDinamico<T> bfsCompleto() const` | BFS cubriendo todos los componentes | Orden de visita |
| `ArregloDinamico<T> dfs(const T& inicio) const` | Recorrido en profundidad iterativo | Orden de visita |
| `ArregloDinamico<T> dfsCompleto() const` | DFS cubriendo todos los componentes | Orden de visita |

### 5.6 Caminos mínimos

| Método | Descripción | Observaciones |
|---|---|---|
| `ResultadoCamino<T> caminoMasCortoBFS(const T& origen, const T& destino) const` | Camino con menos aristas | Ignora pesos; costo = número de aristas |
| `ResultadoCamino<T> dijkstra(const T& origen, const T& destino) const` | Camino de costo mínimo con pesos no negativos | Lanza `GrafoOperacionInvalidaException` si hay pesos negativos |
| `ResultadoCamino<T> bellmanFord(const T& origen, const T& destino) const` | Camino mínimo con pesos negativos | Detecta ciclos negativos |
| `ResultadoCamino<T> caminoMasCorto(const T& origen, const T& destino) const` | Selector automático | No ponderado → BFS; ponderado sin negativos → Dijkstra; con negativos → Bellman-Ford |
| `MatrizDistancias floydWarshall() const` | Distancias mínimas entre todos los pares | `O(V³)`; marca ciclos negativos |

`ResultadoCamino<T>` contiene:

| Campo | Significado |
|---|---|
| `bool existe` | Hay camino entre origen y destino |
| `bool tieneCicloNegativo` | Se detectó un ciclo negativo alcanzable |
| `double costoTotal` | Costo acumulado (`INFINITO` si no existe) |
| `ArregloDinamico<T> camino` | Secuencia de vértices, incluidos origen y destino |

### 5.7 Análisis estructural

| Método | Descripción | Errores |
|---|---|---|
| `bool esConexo() const` | ¿Todos los vértices están conectados? (en dirigidos, conectividad débil) | — |
| `bool esFuertementeConexo() const` | En dirigidos, ¿cada vértice alcanza a todos los demás? | — |
| `ArregloDinamico<ArregloDinamico<T>> componentesConexas() const` | Componentes conexas del grafo | — |
| `bool tieneCiclo() const` | ¿Contiene al menos un ciclo? | — |
| `bool esBipartito() const` | ¿Se puede colorear con dos colores? | — |
| `ArregloDinamico<T> ordenTopologico() const` | Orden topológico (Kahn) | `GrafoOperacionInvalidaException` si no es dirigido o tiene ciclo |

### 5.8 Árbol de expansión mínima (MST)

| Método | Descripción | Errores |
|---|---|---|
| `ResultadoMST<T> prim(const T& inicio) const` | MST con Prim desde un vértice | `GrafoOperacionInvalidaException` si el grafo es dirigido |
| `ResultadoMST<T> kruskal() const` | MST con Kruskal y Union-Find | `GrafoOperacionInvalidaException` si el grafo es dirigido |

`ResultadoMST<T>` contiene:

| Campo | Significado |
|---|---|
| `bool esCompleto` | El árbol cubre todos los vértices |
| `double costoTotal` | Suma de los pesos del árbol |
| `ArregloDinamico<AristaCompleta<T>> aristas` | Aristas seleccionadas |

### 5.9 Estructuras de resultado

| Estructura | Campos |
|---|---|
| `AristaInfo<T>` | `indiceDestino`, `destino`, `peso` |
| `AristaCompleta<T>` | `indiceOrigen`, `indiceDestino`, `origen`, `destino`, `peso`; ordena por `peso` |
| `ResultadoCamino<T>` | `existe`, `tieneCicloNegativo`, `costoTotal`, `camino` |
| `ResultadoMST<T>` | `esCompleto`, `costoTotal`, `aristas` |
| `MatrizDistancias` | `cantidadVertices`, `tieneCicloNegativo`, `distancias`, `siguiente`, `distancia(i, j)` |

### 5.10 Llamada directa a los algoritmos

Los algoritmos también están disponibles como funciones libres en `grafos::algoritmos`, lo que permite usarlos con cualquier clase que implemente la API:

```cpp
auto orden = grafos::algoritmos::bfs(grafo, "A");
auto ruta  = grafos::algoritmos::dijkstra(grafo, "A", "D");
bool ciclo = grafos::algoritmos::tieneCiclo(grafo);
auto mst   = grafos::algoritmos::kruskal(grafo);
```

Funciones disponibles: `bfs`, `bfsCompleto`, `dfs`, `dfsCompleto`, `caminoMasCortoBFS`, `dijkstra`, `bellmanFord`, `caminoMasCorto`, `floydWarshall`, `componentesConexas`, `esConexo`, `esFuertementeConexo`, `ordenTopologico`, `tieneCiclo`, `esBipartito`, `prim`, `kruskal`.

### 5.11 Complejidades

`V` = vértices, `E` = aristas. Las cotas son las habituales para cada representación.

| Operación | `GrafoLista` | `GrafoMatriz` |
|---|---|---|
| Agregar vértice | `O(V)` por búsqueda de duplicados | `O(V)` + `O(V²)` si redimensiona |
| Eliminar vértice | `O(V + E)` | `O(V²)` |
| Agregar arista | `O(grado(u))` por búsqueda de duplicados | `O(1)` |
| Eliminar arista | `O(grado(u))` | `O(1)` |
| Existe arista | `O(grado(u))` | `O(1)` |
| Obtener adyacentes | `O(grado(u))` | `O(V)` |
| Grado de salida | `O(grado(u))` | `O(V)` |
| Grado de entrada | `O(V + E)` | `O(V)` |
| BFS / DFS | `O(V + E)` | `O(V²)` |
| Dijkstra | `O((V + E) log V)` | `O(V² log V)` |
| Bellman-Ford | `O(V · E)` | `O(V³)` |
| Floyd-Warshall | `O(V³)` | `O(V³)` |
| Prim | `O((V + E) log V)` | `O(V² log V)` |
| Kruskal | `O(E log E)` | `O(E log E)` |
| Orden topológico | `O(V + E)` | `O(V²)` |
| Ciclos / bipartito / componentes | `O(V + E)` | `O(V²)` |
| Densidad | `O(1)` | `O(1)` |
| Imprimir | `O(V + E)` | `O(V²)` |

---

## 6. Seguridad y manejo de errores

### 6.1 Jerarquía de excepciones

| Excepción | Hereda de | Se lanza cuando… |
|---|---|---|
| `GrafoIndiceInvalidoException` | `std::out_of_range` | Un índice no pertenece a `[0, tamaño)` |
| `GrafoDesbordamientoException` | `std::overflow_error` | Una suma/multiplicación/capacidad desborda `size_t` o los pesos desbordan `double` |
| `GrafoVerticeNoEncontradoException` | `std::invalid_argument` | Se busca un vértice que no existe |
| `GrafoOperacionInvalidaException` | `std::logic_error` | Pesos `NaN`/`∞`, Dijkstra con negativos, topológico inválido, Prim/Kruskal en dirigidos, arista inexistente |
| `GrafoMemoriaException` | `std::runtime_error` | Falla una reserva de memoria (`std::bad_alloc`) |

### 6.2 Garantías

- **Índices:** todo acceso por índice se valida antes de tocar memoria.
- **Overflow:** las multiplicaciones de capacidad y las sumas de pesos se comprueban antes de operar.
- **Memoria:** constructor copia, asignación, movimiento y destructor siguen la Regla de los Cinco; una copia interrumpida libera lo ya construido.
- **Excepciones fuertes:** si falla una reserva, el estado anterior del grafo se conserva.
- **DFS iterativo:** no usa recursión, por lo que no provoca *stack overflow* en grafos profundos.
- **`std::bad_alloc`:** se traduce a `GrafoMemoriaException` en las estructuras propias.

### 6.3 Ejemplo de captura

```cpp
try {
    auto ruta = grafo.dijkstra("A", "D");
    // ...
} catch (const grafos::GrafoIndiceInvalidoException& e) {
    std::cerr << "Índice inválido: " << e.what() << "\n";
} catch (const grafos::GrafoOperacionInvalidaException& e) {
    std::cerr << "Operación no permitida: " << e.what() << "\n";
} catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
}
```

---

## 7. Compilación y ejecución

### 7.1 Demo

| Plataforma | Comando |
|---|---|
| Linux / macOS | `make` y `make run` |
| Windows | `compilar.bat` y `ejecutar.bat` |
| Directo (MinGW) | `g++ -std=c++17 -Wall -Wextra -O2 -static -Isrc src/main.cpp -o bin/grafos_demo` |

### 7.2 Pruebas

| Plataforma | Comando |
|---|---|
| Linux / macOS | `make test` |
| Windows | `compilar_tests.bat` |
| Directo (MinGW) | `g++ -std=c++17 -Wall -Wextra -O2 -static -Isrc tests/test_grafo.cpp -o bin/test_grafo` y `./bin/test_grafo` |

### 7.3 Requisitos del entorno

- Compilador con C++17 (`g++`, MinGW-w64 o similar).
- No se requieren librerías externas.
- En Windows se recomienda `-static` para que el `.exe` no dependa de DLLs de MinGW.

---

## 8. Pruebas automatizadas

`tests/test_grafo.cpp` contiene **277 verificaciones** y se ejecuta con `make test` o `compilar_tests.bat`. Cubre:

| Bloque | Qué verifica |
|---|---|
| `probarOperacionesBasicasYAlgoritmos` | Vértices, aristas, BFS, DFS, Dijkstra, Floyd, Prim, Kruskal, conectividad, ciclos, copia y movimiento, en lista y matriz |
| `probarDirigidoDAGYBellmanFord` | DAG, orden topológico, caminos BFS, ciclos, fuertemente conexo, pesos negativos y ciclos negativos |
| `probarTiposPersonalizados` | `struct` con y sin `operator<<`, impresión segura |
| `probarTiposSinConstructorPorDefecto` | Tipo sin `T()`, en lista y matriz, con copia, movimiento y algoritmos |
| `probarOperacionesComplementarias` | `actualizarPeso`, `grado`, `densidad`, `eliminarArista`, `obtenerAdyacentes`, `componentesConexas` y grafos dirigidos |
| `probarSeguridadDeMemoria` | Copias interrumpidas sin fugas, `limpiar()` que destruye elementos, cola y pila |
| `probarResilienciaAFallos` | Índices fuera de rango, overflow, pesos `NaN`/`∞`, vértices inexistentes y operaciones inválidas |

Salida esperada:

```text
[OK] Todas las pruebas pasaron exitosamente (277 verificaciones).
```

---

## 9. Cumplimiento de requisitos

| Requisito | Cómo se cumple |
|---|---|
| Librería "incluir y usar" | `src/grafo.hpp` es la única cabecera necesaria; todo es *header-only* |
| Lista y matriz de adyacencia | `GrafoLista<T>` y `GrafoMatriz<T>` con la misma API |
| Recorridos | `bfs`, `dfs`, `bfsCompleto`, `dfsCompleto` |
| Camino más corto entre dos nodos | `caminoMasCorto`, `caminoMasCortoBFS`, `dijkstra`, `bellmanFord` |
| Funciones relevantes adicionales | Floyd-Warshall, Prim, Kruskal, ciclos, bipartito, topológico, componentes, grados, densidad |
| Cualquier tipo de dato | `template <typename T>`; probado con tipos sin constructor por defecto y sin `operator<<` |
| Resistencia a *out of index* | Validación en todos los accesos por índice y excepción propia |
| Resistencia a *overflow* | `sumaSegura`, `multiplicacionSegura`, `duplicarCapacidadSegura`, `sumarPesosSeguros` |
| Resistencia a errores de memoria | RAII, Regla de los Cinco, garantía fuerte y pruebas con copias que fallan |
| Estructura `src` / `bin` | `src/` para código y cabeceras, `tests/` para pruebas, `bin/` para ejecutables |
| Sin contenedores de la STL | Estructuras propias en `grafo_comun.hpp` |
| Nombres sin espacios | `proyecto_2`, `grafo_comun.hpp`, `test_grafo.cpp`, etc. |
| Programa hasta que el usuario salga | Menú principal en bucle; `0` o fin de entrada para terminar |
| Datos de prueba | Grafos de la demo y casos de `tests/test_grafo.cpp` |
| Historial con *Conventional Commits* | `feat:`, `fix:`, `test:`, `docs:`, `refactor:`, `build:`, `chore:` |

---

## 10. Decisiones de diseño y limitaciones

- **Índices vs. datos:** las operaciones "por índice" evitan búsquedas repetidas; las operaciones por dato buscan con `operator==` y lanzan excepción si el vértice no existe.
- **Aristas duplicadas:** no se permiten; `agregarArista*` devuelve `false`.
- **Aristas inexistentes:** eliminarlas devuelve `false`; consultar su peso lanza `GrafoOperacionInvalidaException`.
- **Grafos no ponderados:** el peso siempre es `1.0`.
- **Pesos negativos:** permitidos en la representación; usar `bellmanFord` o `floydWarshall` (Dijkstra los rechaza).
- **Sin persistencia:** la librería no lee ni escribe archivos; los datos de prueba están en el código de la demo y de los tests.
- **Sin hilos:** las clases no son sincronizadas; cada hilo debe usar su propia instancia.
- **`std::string`:** solo para textos y mensajes, no como contenedor de datos.
- **T con asignación que lanza:** la garantía fuerte cubre fallos de memoria y de construcción/copia; si la asignación de `T` lanza durante una eliminación intermedia, el contenedor puede quedar en estado parcial, aunque sin fugas.

---

## 11. Integrantes

- Sebastián Alsleben
- José Bello
