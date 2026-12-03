// ============================================================
// NodoRed.h  —  TC1031 Mini-Blockchain Educativo (C++)
// Entrega No. 5 — Plantilla (versión corregida)
//
// Representa un nodo de la red P2P.
// Cada nodo mantiene su PROPIA copia de la cadena en memoria,
// cargada al arrancar desde el NDJSON compartido.
// ============================================================
#ifndef NODO_RED_H
#define NODO_RED_H

#include "Bloque.h"           // Bloque, EncabezadoBloque
#include "ListaEnlazada.h"    // ListaEnlazada<T>
#include "TablaHash.h"        // TablaHash<Valor> (clave char*)

// Roles posibles de un nodo en la red
enum RolNodo { LIGHT, FULL, VALIDATOR };

inline const char* nombreRol(RolNodo r) {
    return r == LIGHT ? "LIGHT" : (r == FULL ? "FULL" : "VALIDATOR");
}

struct NodoRed {
    int      id;      // Identificador único del nodo (0, 1, 2, ...) = su posición en el grafo
    RolNodo  rol;     // LIGHT | FULL | VALIDATOR
    char*    nombre;  // Nombre descriptivo, ej. "nodo-banco-mty"

    // ── Cadena local ─────────────────────────────────────────
    // LIGHT    → ListaEnlazada<EncabezadoBloque>* (sin transacciones)
    // FULL     → ListaEnlazada<Bloque>*
    // VALIDATOR→ ListaEnlazada<Bloque>*
    // Se declara void* para practicar el cast explícito según el rol.
    void* cadena;

    // ── Índices (solo VALIDATOR; LIGHT y FULL los dejan en nullptr) ──
    // indice   : altura → Bloque*  (clave = altura convertida a texto, p. ej. "3")
    // txExiste : txId   → true     (para que verificarBloque detecte duplicados en O(1))
    TablaHash<Bloque*>* indice;
    TablaHash<bool>*    txExiste;

    // ── Simulación ───────────────────────────────────────────
    // Nivel de honestidad 0–10 que se pasa a simularRespuestaValidator().
    int honestidad;

    // ── Constructor ──────────────────────────────────────────
    // Copia el nombre con new char[]; cadena, indice y txExiste quedan en
    // nullptr hasta cargarCadena().
    NodoRed(int id, RolNodo rol, const char* nombre, int honestidad = 8);

    // ── Destructor ───────────────────────────────────────────
    // Libera nombre, cadena (con el cast según el rol), indice y txExiste.
    // DECISIÓN: cada nodo es DUEÑO de las Transaccion* de su propia cadena
    // (agregarBloque guarda copias), así que el destructor las libera.
    ~NodoRed();

    // Un nodo posee memoria dinámica: no se copia.
    NodoRed(const NodoRed&) = delete;
    NodoRed& operator=(const NodoRed&) = delete;

    // ── Carga inicial desde NDJSON ───────────────────────────
    // LIGHT:     llena ListaEnlazada<EncabezadoBloque>
    // FULL:      llena ListaEnlazada<Bloque>
    // VALIDATOR: llena ListaEnlazada<Bloque> + construye indice y txExiste
    // Retorna false si no pudo abrir el archivo.
    bool cargarCadena(const char* rutaNDJSON);

    // ── Actualización en COMMIT ───────────────────────────────
    // Llamada por ejecutarRonda() cuando la ronda termina en COMMIT.
    // LIGHT:     agrega el EncabezadoBloque a su cadena
    // FULL:      agrega el Bloque completo a su cadena
    // VALIDATOR: agrega el Bloque completo + actualiza indice y txExiste
    // Sugerencia: cada nodo guarde su propia copia de las transacciones
    // (constructor de copia de Transaccion) para no compartir punteros.
    void agregarBloque(Bloque* confirmado);

    // ── Consultas que usa el Consenso ─────────────────────────
    // Encabezado del bloque más reciente (tip) de su cadena, O(1).
    const EncabezadoBloque* tip() const;

    // true si el txId ya está confirmado en su cadena (usa txExiste).
    bool conoceTx(const char* txId) const;

    // Recorre SU cadena de génesis a tip y comprueba: merkleRoot (solo FULL y
    // VALIDATOR, que tienen transacciones), blockHash recalculado y que
    // prevHash = blockHash del bloque anterior. 'verbose' imprime cada falla.
    bool verificarEncadenamiento(bool verbose = true) const;

    // Número de bloques / transacciones de su cadena (LIGHT: 0 transacciones).
    int alturaCadena() const;
    int totalTransacciones() const;

    // ── Utilidades ───────────────────────────────────────────
    void imprimir() const;      // id, rol, nombre y tamaño de la cadena
    bool esValidator() const;   // rol == VALIDATOR
};

#endif // NODO_RED_H
