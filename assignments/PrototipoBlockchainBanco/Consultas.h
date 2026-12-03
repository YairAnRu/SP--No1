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

inline long long efectoSaldo(const Transaccion* t) {
    return esIngreso(t->operacion) ? t->centavos : -t->centavos;
}

inline long long consulta2Saldo(const HistorialUsuario& h, const char* usuario, bool& hubo_sobregiro) {
    long long saldo = 0;
    hubo_sobregiro = false;
    for (int i = 0; i < h.txs.size(); i++) {
        saldo += efectoSaldo(h.txs.obtenerEn(i));
        if (saldo < 0) hubo_sobregiro = true;
    }
    std::cout << "[CONSULTA 2] Saldo derivado de " << usuario << " = " << Monto{saldo}
              << (hubo_sobregiro ? "  (hubo sobregiro en algun punto)" : "  (sin sobregiros)") << std::endl;
    return saldo;
}

inline long long consulta2SaldoEnRango(NodoRed* nodo, const char* usuario, int desde, int hasta, int& bloquesVisitados) {
    long long saldo = 0;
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

inline long long saldoEnCadena(NodoRed* nodo, const char* usuario) {
    if (nodo == nullptr || nodo->rol == LIGHT || nodo->cadena == nullptr) return 0;
    ListaEnlazada<Bloque>* cadena = static_cast<ListaEnlazada<Bloque>*>(nodo->cadena);
    long long saldo = 0;
    cadena->paraCada([&](Bloque& b) {
        for (int j = 0; j < b.txList.size(); j++)
            if (std::strcmp(b.txList[j]->idUsuario, usuario) == 0) saldo += efectoSaldo(b.txList[j]);
    });
    return saldo;
}

inline bool validarReglasBancarias(NodoRed* nodo, const DArray<Transaccion*>& previas, int cantPrevias,
                                   const Transaccion* t, const char*& motivo) {
    if (!transaccionBasicaValida(t, motivo)) return false;
    if (esIngreso(t->operacion)) return true;

    long long saldo = saldoEnCadena(nodo, t->idUsuario);
    for (int i = 0; i < cantPrevias; i++) {
        const Transaccion* p = previas.obtenerEn(i);
        if (std::strcmp(p->idUsuario, t->idUsuario) == 0) saldo += efectoSaldo(p);
    }
    if (saldo < t->centavos) {
        motivo = "fondos insuficientes";
        return false;
    }
    return true;
}

#endif
