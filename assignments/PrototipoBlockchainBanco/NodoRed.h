#ifndef NODO_RED_H
#define NODO_RED_H

#include "Bloque.h"
#include "ListaEnlazada.h"
#include "TablaHash.h"

enum RolNodo { LIGHT, FULL, VALIDATOR };

inline const char* nombreRol(RolNodo r) {
    return r == LIGHT ? "LIGHT" : (r == FULL ? "FULL" : "VALIDATOR");
}

struct NodoRed {
    int      id;
    RolNodo  rol;
    char*    nombre;

    void* cadena;

    TablaHash<Bloque*>* indice;
    TablaHash<bool>*    txExiste;

    int honestidad;

    NodoRed(int id, RolNodo rol, const char* nombre, int honestidad = 8);

    ~NodoRed();

    NodoRed(const NodoRed&) = delete;
    NodoRed& operator=(const NodoRed&) = delete;

    bool cargarCadena(const char* rutaNDJSON);

    void agregarBloque(Bloque* confirmado);

    const EncabezadoBloque* tip() const;

    bool conoceTx(const char* txId) const;

    bool verificarEncadenamiento(bool verbose = true) const;

    int alturaCadena() const;
    int totalTransacciones() const;

    void imprimir() const;
    bool esValidator() const;
};

#endif
