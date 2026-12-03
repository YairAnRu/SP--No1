// ============================================================
// NodoRed.cpp — implementación de NodoRed (Módulo 6, parte nodo)
// ============================================================
#include "NodoRed.h"
#include "NDJSON.h"
#include "HashMerkle.h"
#include <cstdio>
#include <cstring>
#include <iostream>

namespace {
    typedef ListaEnlazada<Bloque>           CadenaCompleta;
    typedef ListaEnlazada<EncabezadoBloque> CadenaLigera;

    // altura → clave de texto para la TablaHash ("3")
    void alturaAClave(int altura, char* destino, int cap) {
        std::snprintf(destino, cap, "%d", altura);
    }

    // Copia profunda de un bloque: el nodo no comparte punteros de Transaccion.
    Bloque copiarBloque(const Bloque& origen) {
        Bloque copia;
        copia.encabezado = origen.encabezado;
        for (int i = 0; i < origen.txList.size(); i++)
            copia.txList.agregar(new Transaccion(*origen.txList.obtenerEn(i)));
        return copia;
    }

    void liberarTransacciones(Bloque& b) {
        for (int i = 0; i < b.txList.size(); i++) {
            delete b.txList[i];
            b.txList[i] = nullptr;
        }
    }

    // Registra un bloque (ya dentro de la lista) en los índices del validador.
    void indexar(NodoRed* n, Bloque* b) {
        char clave[16];
        alturaAClave(b->encabezado.height, clave, sizeof(clave));
        n->indice->insertar(clave, b);
        for (int i = 0; i < b->txList.size(); i++)
            n->txExiste->insertar(b->txList[i]->txId, true);
    }
}

NodoRed::NodoRed(int id_, RolNodo rol_, const char* nombre_, int honestidad_)
    : id(id_), rol(rol_), nombre(nullptr), cadena(nullptr),
      indice(nullptr), txExiste(nullptr), honestidad(honestidad_)
{
    nombre = new char[std::strlen(nombre_) + 1];
    std::strcpy(nombre, nombre_);
}

NodoRed::~NodoRed() {
    delete[] nombre;
    if (cadena != nullptr) {
        if (rol == LIGHT) {
            delete static_cast<CadenaLigera*>(cadena);
        } else {
            CadenaCompleta* c = static_cast<CadenaCompleta*>(cadena);
            c->paraCada([](Bloque& b) { liberarTransacciones(b); });
            delete c;
        }
    }
    delete indice;
    delete txExiste;
}

bool NodoRed::cargarCadena(const char* rutaNDJSON) {
    CadenaCompleta temporal;                 // tip al frente
    if (!leerNDJSON(rutaNDJSON, temporal)) return false;

    if (rol == LIGHT) {
        CadenaLigera* ligera = new CadenaLigera();
        // temporal va tip → génesis; para conservar ese orden se recorre en reversa
        DArray<EncabezadoBloque> tmp;
        temporal.paraCada([&](Bloque& b) {
            tmp.agregar(b.encabezado);
            liberarTransacciones(b);          // LIGHT no conserva transacciones
        });
        for (int i = tmp.size() - 1; i >= 0; i--) ligera->agregarInicio(tmp[i]);
        cadena = ligera;
        return true;
    }

    // FULL / VALIDATOR: la lista temporal ya contiene las transacciones propias
    // de este nodo (se leyó el archivo para él); se conserva copiando la lista
    // (copia superficial de Bloque, sin duplicar las Transaccion*).
    CadenaCompleta* completa = new CadenaCompleta();
    *completa = temporal;
    cadena = completa;

    if (rol == VALIDATOR) {
        indice   = new TablaHash<Bloque*>();
        txExiste = new TablaHash<bool>();
        completa->paraCada([&](Bloque& b) { indexar(this, &b); });
    }
    return true;
}

void NodoRed::agregarBloque(Bloque* confirmado) {
    if (rol == LIGHT) {
        if (cadena == nullptr) cadena = new CadenaLigera();
        static_cast<CadenaLigera*>(cadena)->agregarInicio(confirmado->encabezado);
        return;
    }
    if (cadena == nullptr) cadena = new CadenaCompleta();
    CadenaCompleta* c = static_cast<CadenaCompleta*>(cadena);
    c->agregarInicio(copiarBloque(*confirmado));
    if (rol == VALIDATOR) {
        if (indice == nullptr)   indice   = new TablaHash<Bloque*>();
        if (txExiste == nullptr) txExiste = new TablaHash<bool>();
        indexar(this, &c->obtenerEn(0));
    }
}

const EncabezadoBloque* NodoRed::tip() const {
    if (cadena == nullptr) return nullptr;
    if (rol == LIGHT) {
        CadenaLigera* l = static_cast<CadenaLigera*>(cadena);
        return l->estaVacia() ? nullptr : &l->obtenerEn(0);
    }
    CadenaCompleta* c = static_cast<CadenaCompleta*>(cadena);
    return c->estaVacia() ? nullptr : &c->obtenerEn(0).encabezado;
}

bool NodoRed::conoceTx(const char* txId) const {
    if (rol == VALIDATOR) return txExiste != nullptr && txExiste->contiene(txId);
    if (rol == LIGHT || cadena == nullptr) return false;
    // FULL no tiene índice: búsqueda lineal O(n·m) sobre su cadena
    bool hallada = false;
    CadenaCompleta* c = static_cast<CadenaCompleta*>(cadena);
    c->paraCadaMientras([&](Bloque& b) -> bool {
        for (int i = 0; i < b.txList.size(); i++)
            if (std::strcmp(b.txList[i]->txId, txId) == 0) { hallada = true; return false; }
        return true;
    });
    return hallada;
}

bool NodoRed::verificarEncadenamiento(bool verbose) const {
    if (cadena == nullptr) return true;
    // Se arma una lista de encabezados génesis → tip (con puntero a su bloque si lo hay)
    DArray<const EncabezadoBloque*> hs;
    DArray<const Bloque*> bs;
    if (rol == LIGHT) {
        CadenaLigera* l = static_cast<CadenaLigera*>(cadena);
        l->paraCada([&](EncabezadoBloque& h) { hs.agregar(&h); bs.agregar(nullptr); });
    } else {
        CadenaCompleta* c = static_cast<CadenaCompleta*>(cadena);
        c->paraCada([&](Bloque& b) { hs.agregar(&b.encabezado); bs.agregar(&b); });
    }
    bool ok = true;
    for (int k = hs.size() - 1; k >= 0; k--) {          // génesis (último) → tip (primero)
        const EncabezadoBloque* h = hs[k];
        Bloque tmp;
        tmp.encabezado = *h;
        char esperado[17];

        if (bs[k] != nullptr) {
            calcularMerkleRoot(*bs[k], esperado);
            if (std::strcmp(esperado, h->merkleRoot) != 0) {
                ok = false;
                if (verbose) std::cout << "    [FALLA] bloque #" << h->height << ": merkleRoot no coincide" << std::endl;
            }
        }
        calcularBlockHash(tmp, esperado);
        if (std::strcmp(esperado, h->blockHash) != 0) {
            ok = false;
            if (verbose) std::cout << "    [FALLA] bloque #" << h->height << ": blockHash no coincide" << std::endl;
        }
        const char* prevEsperado = (k == hs.size() - 1) ? "0000000000000000" : hs[k + 1]->blockHash;
        if (std::strcmp(h->prevHash, prevEsperado) != 0) {
            ok = false;
            if (verbose) std::cout << "    [FALLA] bloque #" << h->height << ": prevHash no enlaza con el bloque anterior" << std::endl;
        }
    }
    return ok;
}

int NodoRed::alturaCadena() const {
    if (cadena == nullptr) return 0;
    if (rol == LIGHT) return static_cast<CadenaLigera*>(cadena)->tamanoActual();
    return static_cast<CadenaCompleta*>(cadena)->tamanoActual();
}

int NodoRed::totalTransacciones() const {
    if (cadena == nullptr || rol == LIGHT) return 0;
    int total = 0;
    static_cast<CadenaCompleta*>(cadena)->paraCada([&](Bloque& b) { total += b.txList.size(); });
    return total;
}

void NodoRed::imprimir() const {
    std::cout << "Nodo " << id << " [" << nombreRol(rol) << "] " << nombre
              << " | bloques en cadena: " << alturaCadena();
    if (rol != LIGHT) std::cout << " | tx: " << totalTransacciones();
    if (rol == VALIDATOR) std::cout << " | honestidad: " << honestidad;
    std::cout << std::endl;
}

bool NodoRed::esValidator() const { return rol == VALIDATOR; }
