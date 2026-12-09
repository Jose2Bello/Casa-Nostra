# Proyecto 2 — Librería Genérica de Grafos ("Incluir y Usar")

Librería en C++17 *header-only* para trabajar con **grafos genéricos de cualquier tipo de dato** (`template <typename T>`), implementada **sin contenedores de la STL** (`vector`, `list`, `map`, `queue`, `stack`, etc.; todas las estructuras dinámicas están construidas desde cero con memoria dinámica y RAII). `std::string` se usa únicamente para mensajes y texto de la demostración, no como contenedor de la librería.

Soporta de forma uniforme **Listas de Adyacencia** (`GrafoLista<T>`) y **Matrices de Adyacencia** (`GrafoMatriz<T>`), con protección estricta contra fallos de índice fuera de rango (*out of index*), desbordamientos aritméticos/de capacidad (*overflow*) y errores de memoria.

---

## Estructura del proyecto

```
proyecto_2/
├── README.md
├── Makefile
├── compilar.bat
├── compilar_tests.bat
├── ejecutar.bat
├── src/
│   ├── grafo.hpp              <- Cabecera única "incluir y usar"
│   ├── grafo_comun.hpp        <- Excepciones, seguridad anti-overflow y estructuras propias (sin STL)
│   ├── grafo_algoritmos.hpp   <- Algoritmos genéricos (BFS, DFS, Dijkstra, Bellman-Ford, etc.)
│   ├── grafo_lista.hpp        <- Implementación con Lista de Adyacencia
│   ├── grafo_matriz.hpp       <- Implementación con Matriz de Adyacencia
│   └── main.cpp               <- Demostración y menú interactivo
├── tests/
│   └── test_grafo.cpp         <- Pruebas automatizadas de la librería
└── bin/
    └── .gitkeep
```

---

## Uso rápido ("Incluir y usar")

Solo incluye `grafo.hpp` (no necesitas enlazar archivos `.cpp` adicionales para usar la librería):

```cpp
#include "grafo.hpp"
#include <iostream>
#include <string>

int main() {
    // Grafo no dirigido y ponderado usando Lista de Adyacencia
    grafos::GrafoLista<std::string> grafo(false, true);

    grafo.agregarVertice("A");
    grafo.agregarVertice("B");
    grafo.agregarVertice("C");

    grafo.agregarArista("A", "B", 3.5);
    grafo.agregarArista("B", "C", 2.0);
    grafo.agregarArista("A", "C", 10.0);

    // Recorridos
    auto recorridoBFS = grafo.bfs("A");
    auto recorridoDFS = grafo.dfs("A");

    // Camino más corto (selecciona BFS, Dijkstra o Bellman-Ford automáticamente)
    auto ruta = grafo.caminoMasCorto("A", "C");
    if (ruta.existe) {
        std::cout << "Costo mínimo: " << ruta.costoTotal << "\n";
    }

    return 0;
}
```

Para cambiar a **Matriz de Adyacencia**, solo reemplaza `GrafoLista<T>` por `GrafoMatriz<T>`: ambos comparten exactamente la misma API.

Las cabeceras de la librería viven en `src/`, así que al compilar tu programa agrega `-Isrc` (o incluye la ruta completa) para que `#include "grafo.hpp"` se resuelva.

### Soporte para cualquier tipo de dato (`T`)
- Funciona con primitivos (`int`, `double`, `char`), `std::string` y **cualquier `struct` o `class`** propio.
- Único requisito mínimo sobre `T`: ser copiable/movible y definir `operator==`. **No se exige constructor por defecto.**
- Incluso si un `struct` **no** define `operator<<`, `imprimir()` compila y funciona de forma segura gracias a detección en tiempo de compilación (`EsImprimible<T>`).

---

## Seguridad y resistencia a fallos

| Tipo de fallo | Mecanismo de protección | Excepción lanzada |
|---|---|---|
| **Out of index** | Validación estricta en `ArregloDinamico`, `ColaDinamica`, `PilaDinamica`, `MonticuloMin`, `ConjuntoDisjunto`, `MatrizDistancias` y métodos por índice | `GrafoIndiceInvalidoException` (`std::out_of_range`) |
| **Overflow** | Verificación previa en multiplicaciones (`n * n` de matriz), crecimiento de capacidad (`duplicarCapacidadSegura`) y suma acumulada de pesos (`sumarPesosSeguros`) | `GrafoDesbordamientoException` (`std::overflow_error`) |
| **Errores de memoria** | Regla de los Cinco (destructor, copia, movimiento), garantía fuerte ante `std::bad_alloc` (el estado previo no se corrompe) y DFS iterativo (sin *stack overflow*) | `GrafoMemoriaException` (`std::runtime_error`) |
| **Vértice inexistente** | Comprobación explícita en búsquedas y aristas | `GrafoVerticeNoEncontradoException` (`std::invalid_argument`) |
| **Operaciones inválidas** | Pesos `NaN`/`Inf`, pesos negativos en Dijkstra, ciclos en `ordenTopologico`, grafos dirigidos en Prim/Kruskal | `GrafoOperacionInvalidaException` (`std::logic_error`) |

---

## API y algoritmos disponibles

### Gestión básica
- `agregarVertice(dato)`, `eliminarVertice(dato)`, `eliminarVerticePorIndice(idx)`, `existeVertice(dato)`
- `obtenerIndice(dato)`, `obtenerVertice(idx)`, `obtenerVertices()`
- `agregarArista(u, v, peso)`, `eliminarArista(u, v)`, `existeArista(u, v)`, `obtenerPeso(u, v)`, `actualizarPeso(u, v, peso)`
- `obtenerAdyacentes(dato)`, `gradoEntrada(dato)`, `gradoSalida(dato)`, `grado(dato)`, `densidad()`, `imprimir()`, `limpiar()`

### Recorridos
- `bfs(inicio)` / `bfsCompleto()` — Recorrido en Anchura
- `dfs(inicio)` / `dfsCompleto()` — Recorrido en Profundidad (iterativo)

### Caminos más cortos
- `caminoMasCorto(origen, destino)` — Selector automático (BFS / Dijkstra / Bellman-Ford)
- `caminoMasCortoBFS(origen, destino)` — Camino mínimo en saltos (no ponderado)
- `dijkstra(origen, destino)` — Pesos no negativos (con `MonticuloMin` propio)
- `bellmanFord(origen, destino)` — Soporta pesos negativos y detecta ciclos negativos
- `floydWarshall()` — Todos los pares de vértices (`MatrizDistancias`)

### Análisis estructural y árboles
- `esConexo()`, `esFuertementeConexo()`, `componentesConexas()`
- `tieneCiclo()` (dirigidos y no dirigidos)
- `esBipartito()`
- `ordenTopologico()` (Algoritmo de Kahn para DAGs)
- `prim(inicio)`, `kruskal()` — Árbol de Expansión Mínima (MST)

---

## Compilación y ejecución

### Linux / macOS (`make`)
```bash
make          # Compila la demo en bin/grafos_demo
make run      # Compila y ejecuta la demo interactiva
```

### Windows
- Ejecutar `compilar.bat` para compilar `bin\grafos_demo.exe`
- Ejecutar `ejecutar.bat` para compilar y abrir la demo

### Compilación directa
En Windows/MinGW se agrega `-static` para que el ejecutable no dependa de DLLs externas:
```bash
g++ -std=c++17 -Wall -Wextra -O2 -static -Isrc src/main.cpp -o bin/grafos_demo
```

---

## Pruebas automatizadas

El archivo `tests/test_grafo.cpp` verifica las dos implementaciones (`GrafoLista<T>` y `GrafoMatriz<T>`) con **277 verificaciones** que cubren:

- Operaciones básicas, recorridos, caminos mínimos (BFS, Dijkstra, Bellman-Ford, Floyd-Warshall) y MST (Prim, Kruskal).
- Métricas y operaciones complementarias: `actualizarPeso`, `grado`, `densidad`, `eliminarArista`, `obtenerAdyacentes` y `componentesConexas`.
- Tipos personalizados, incluido un tipo **sin constructor por defecto** y sin `operator<<`.
- Resiliencia: índices fuera de rango, desbordamientos, pesos `NaN`/`Inf`, vértices inexistentes y operaciones inválidas.
- Seguridad de memoria: copias interrumpidas y `limpiar()` sin fugas (con un tipo que cuenta instancias y lanza al copiarse).

### Linux / macOS
```bash
make test
```

### Windows
```bat
compilar_tests.bat
```

### Compilación directa
```bash
g++ -std=c++17 -Wall -Wextra -O2 -static -Isrc tests/test_grafo.cpp -o bin/test_grafo
./bin/test_grafo
```

---

## Integrantes

- Sebastián Alsleben
- José Bello
