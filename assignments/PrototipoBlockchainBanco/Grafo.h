// ============================================================
// Grafo.h  —  TC1031 Mini-Blockchain Educativo (C++)
// Entrega No. 5 — Plantilla (versión corregida)
//
// Grafo no dirigido que modela la red P2P.
// Nodos: NodoRed*  |  Aristas: conexiones entre pares
// Representación: lista de adyacencia con DArray<NodoRed*>
//                 y DArray<DArray<int>*> (vecinos por id)
// ============================================================
#ifndef GRAFO_H
#define GRAFO_H

#include "NodoRed.h"   // NodoRed, RolNodo
#include "DArray.h"    // DArray<T>
#include "Cola.h"      // Cola<int> para el BFS

class Grafo {
private:
    DArray<NodoRed*>      nodos;      // todos los nodos de la red
    DArray<DArray<int>*>  vecinos;    // vecinos[i] = ids conectados al nodo i
    int                   cantidad;   // número actual de nodos

public:
    // ── Constructor / Destructor ─────────────────────────────
    Grafo();
    ~Grafo();  // libera los nodos (el grafo es dueño) y las listas de vecinos
    Grafo(const Grafo&) = delete;
    Grafo& operator=(const Grafo&) = delete;

    // ── Construcción del grafo ───────────────────────────────

    // Agrega un nodo ya construido a la red (su id debe ser su posición).
    // El grafo toma ownership del puntero.
    void agregarNodo(NodoRed* nodo);

    // Crea una arista bidireccional entre los nodos con id u y v.
    // No hace nada si u == v o la arista ya existe.
    void agregarArista(int u, int v);

    // Elimina la arista u–v (en ambas listas de vecinos).
    // Se usa para simular una partición de la red (Flujo 6.2).
    // Sugerencia: intercambiar con el último elemento y reducir el tamaño
    // (asignarEn + fijarTamano de su DArray).
    void eliminarArista(int u, int v);

    // ── Consultas básicas ────────────────────────────────────
    NodoRed* obtenerNodo(int id) const;   // nullptr si no existe
    int cantidadNodos() const;
    int cantidadValidators() const;       // nodos con rol VALIDATOR

    // Umbral de quórum: ⌈2/3 × cantidadValidators()⌉.
    // OJO: con enteros, 2/3 vale 0. Usen (2 * n + 2) / 3.
    int umbralQuorum() const;

    void imprimirGrafo() const;           // lista de adyacencia completa

    // ── BFS — Flujo 6.1 ──────────────────────────────────────
    // Propaga el bloque candidato desde el líder usando BFS (Cola<int> propia).
    // Imprime "Nodo X recibe propuesta desde Nodo Y — nivel N (ROL)".
    // Si 'alcanzados' no es nullptr (arreglo de cantidadNodos() bool),
    // marca los nodos que recibieron la propuesta: solo esos votan y,
    // en COMMIT, solo esos agregan el bloque.
    // Retorna cuántos nodos VALIDATOR fueron alcanzados.
    int propagarBFS(int origen_id, Bloque* candidato, bool* alcanzados = nullptr);

    // ── DFS — Flujo 6.2 ──────────────────────────────────────
    // Cuenta los VALIDATOR alcanzables desde el líder (solo validators).
    // Retorna true  si alcanzados >= umbralQuorum() ("Quórum alcanzable"),
    //         false si no ("QUÓRUM INALCANZABLE", indicando cuántos quedan fuera).
    bool verificarConectividad(int lider_id);

private:
    // Función auxiliar recursiva para DFS.
    // visitados: arreglo de bool de tamaño cantidadNodos()
    // contador_validators: referencia al acumulador
    void dfsRecursivo(int id, bool* visitados, int& contador_validators);
};

#endif // GRAFO_H
