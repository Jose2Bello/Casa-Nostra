#ifndef GRAFO_HPP
#define GRAFO_HPP

/**
 * @file grafo.hpp
 * @brief Cabecera principal "incluir y usar" de la librería de grafos genéricos.
 *
 * Incluye:
 *  - Estructuras dinámicas propias sin STL (ArregloDinamico, ColaDinamica, PilaDinamica, MonticuloMin, ConjuntoDisjunto)
 *  - Excepciones seguras contra índices fuera de rango, desbordamientos y fallos de memoria
 *  - GrafoLista<T> (Lista de adyacencia)
 *  - GrafoMatriz<T> (Matriz de adyacencia)
 *  - Algoritmos: BFS, DFS, Dijkstra, Bellman-Ford, Floyd-Warshall, Prim, Kruskal,
 *                Orden Topológico, Componentes Conexas, Detección de Ciclos y Bipartito.
 *
 * Uso rápido:
 *   #include "grafo.hpp"
 *   grafos::GrafoLista<std::string> g(false, true);
 *   g.agregarVertice("Caracas");
 *   g.agregarVertice("Valencia");
 *   g.agregarArista("Caracas", "Valencia", 160.0);
 *   auto camino = g.caminoMasCorto("Caracas", "Valencia");
 */

#include "grafo_comun.hpp"
#include "grafo_algoritmos.hpp"
#include "grafo_lista.hpp"
#include "grafo_matriz.hpp"

#endif // GRAFO_HPP
