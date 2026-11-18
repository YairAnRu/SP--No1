#ifndef HASH_MERKLE_H
#define HASH_MERKLE_H


#include <cstring>
#include <cstdio>
#include "DArray.h"
#include "Bloque.h"

void hashSimple(const char* entrada, char* salida) {
    unsigned long long h = 14695981039346656037ULL;   // FNV offset basis
    for (const char* p = entrada; *p; ++p) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;                        // FNV prime
        h ^= (h >> 33);
        h *= 0xff51afd7ed558ccdULL;
        h ^= (h >> 33);
    }
    const char* hex = "0123456789abcdef";
    for (int i = 15; i >= 0; i--) {
        salida[i] = hex[h & 0xF];
        h >>= 4;
    }
    salida[16] = '\0';
}

static void serializarTx(const Transaccion* tx, char* buf, int bufLen) {
    char monto[32];
    snprintf(ts, sizeof(ts), "%lld", (long long)tx->marcaTiempo);
    snprintf(monto, sizeof(monto), "%.2f", tx->monto);
    snprintf(buf, bufLen, "%s|%s|%s|%s|%s",
        tx->txId,
        ts,
        tx->operacion,
        tx->idUsuario,
        monto);
}

void calcularMerkleRoot(const Bloque& bloque, char* destino) {
    int n = bloque.numTx();
    if (n == 0) {
        strcpy(destino, "0000000000000000");
        return;
    }

    DArray<char*> nivel;
    for (int i = 0; i < n; i++) {
        char serial[512];
        serializarTx(bloque.obtenerTx(i), serial, sizeof(serial));
        char* h = new char[17];
        hashSimple(serial, h);
        nivel.agregar(h);
    }

    while (nivel.size() > 1) {
        if (nivel.size() % 2 != 0) {
            char* copia = new char[17];
            strcpy(copia, nivel.obtenerEn(nivel.size() - 1));
            nivel.agregar(copia);
        }

        DArray<char*> siguiente;
        for (int i = 0; i < nivel.size(); i += 2) {
            char concat[33];                          // 16 + 16 + '\0'
            strcpy(concat, nivel.obtenerEn(i));
            strcat(concat, nivel.obtenerEn(i + 1));
            char* h = new char[17];
            hashSimple(concat, h);
            siguiente.agregar(h);
        }

        for (int i = 0; i < nivel.size(); i++)
            delete[] nivel.obtenerEn(i);

        nivel = siguiente;
    }

    strcpy(destino, nivel.obtenerEn(0));
    delete[] nivel.obtenerEn(0);
}


void calcularBlockHash(const Bloque& bloque, char* destino) {
    char buf[256];
    snprintf(buf, sizeof(buf), "%d|%d|%s|%s",
        bloque.encabezado.height,
        bloque.encabezado.txCount,
        bloque.encabezado.prevHash,
        bloque.encabezado.merkleRoot);
    hashSimple(buf, destino);
}

#endif // HASH_MERKLE_H
