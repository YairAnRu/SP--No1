#ifndef CONSULTAS_H
#define CONSULTAS_H

#include <iostream>
#include <cstring>
#include <cstdio>
#include "NodoRed.h"
#include "DArray.h"

struct HistorialUsuario {
    DArray<Transaccion*> txs;
    DArray<int>          alturas;
    int bloquesRecorridos;
    HistorialUsuario() : bloquesRecorridos(0) {}
};

inline void consulta1Historial(NodoRed* nodo, const char* usuario, HistorialUsuario& out, bool imprimir = true) {
    ListaEnlazada<Bloque>* cadena = static_cast<ListaEnlazada<Bloque>*>(nodo->cadena);
    DArray<Bloque*> asc;
    DArray<Bloque*> tmp;
    cadena->paraCada([&](Bloque& b) { tmp.agregar(&b); });
    for (int i = tmp.size() - 1; i >= 0; i--) asc.agregar(tmp[i]);

    if (imprimir) std::cout << "[CONSULTA 1] Historial del usuario " << usuario
                            << " en la cadena del Nodo " << nodo->id << " (" << nodo->nombre << ")" << std::endl;
    for (int i = 0; i < asc.size(); i++) {
        out.bloquesRecorridos++;
        Bloque* b = asc[i];
        for (int j = 0; j < b->txList.size(); j++) {
            Transaccion* t = b->txList[j];
            if (std::strcmp(t->idUsuario, usuario) != 0) continue;
            out.txs.agregar(t);
            out.alturas.agregar(b->encabezado.height);
            if (imprimir) {
                std::cout << "  bloque #" << b->encabezado.height << " (timestamp " << b->encabezado.timestamp << ") | ";
                t->imprimir();
            }
        }
    }
    if (imprimir) std::cout << "  Bloques recorridos: " << out.bloquesRecorridos
                            << " | transacciones que coinciden: " << out.txs.size() << std::endl;
}

inline double efectoSaldo(const Transaccion* t) {
    if (std::strcmp(t->operacion, "DEPOSITO") == 0) return t->monto;
    return -t->monto;
}

inline double consulta2Saldo(const HistorialUsuario& h, const char* usuario, bool& hubo_sobregiro) {
    double saldo = 0.0;
    hubo_sobregiro = false;
    for (int i = 0; i < h.txs.size(); i++) {
        saldo += efectoSaldo(h.txs.obtenerEn(i));
        if (saldo < -0.005) hubo_sobregiro = true;
    }
    std::cout << "[CONSULTA 2] Saldo derivado de " << usuario << " = " << saldo
              << (hubo_sobregiro ? "  (hubo sobregiro en algun punto)" : "  (sin sobregiros)") << std::endl;
    return saldo;
}

inline double consulta2SaldoEnRango(NodoRed* nodo, const char* usuario, int desde, int hasta, int& bloquesVisitados) {
    double saldo = 0.0;
    bloquesVisitados = 0;
    for (int h = desde; h <= hasta; h++) {
        char clave[16];
        std::snprintf(clave, sizeof(clave), "%d", h);
        Bloque** pb = nodo->indice->buscar(clave);
        if (pb == nullptr) continue;
        bloquesVisitados++;
        Bloque* b = *pb;
        for (int j = 0; j < b->txList.size(); j++)
            if (std::strcmp(b->txList[j]->idUsuario, usuario) == 0) saldo += efectoSaldo(b->txList[j]);
    }
    return saldo;
}

#endif
