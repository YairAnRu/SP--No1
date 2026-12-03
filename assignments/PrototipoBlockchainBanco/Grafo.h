#ifndef GRAFO_H
#define GRAFO_H

#include "NodoRed.h"
#include "DArray.h"
#include "Cola.h"

class Grafo {
private:
    DArray<NodoRed*>      nodos;
    DArray<DArray<int>*>  vecinos;
    int                   cantidad;

public:

    Grafo();
    ~Grafo();
    Grafo(const Grafo&) = delete;
    Grafo& operator=(const Grafo&) = delete;

    void agregarNodo(NodoRed* nodo);

    void agregarArista(int u, int v);

    void eliminarArista(int u, int v);

    NodoRed* obtenerNodo(int id) const;
    int cantidadNodos() const;
    int cantidadValidators() const;

    int umbralQuorum() const;

    void imprimirGrafo() const;

    int propagarBFS(int origen_id, Bloque* candidato, bool* alcanzados = nullptr);

    bool verificarConectividad(int lider_id);

private:

    void dfsRecursivo(int id, bool* visitados, int& contador_validators);
};

#endif
