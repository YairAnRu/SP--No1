#ifndef HASH_MERKLE_H
#define HASH_MERKLE_H

// HashMerkle.h — Módulo del curso TC1031
// Proporciona una función hash de 16 caracteres hexadecimales,
// el cálculo del merkleRoot y el hash del encabezado de bloque.
//
// NO MODIFICAR ESTE ARCHIVO.
// Si los campos de tu Transaccion tienen nombres distintos,
// adapta SOLO la función serializarTx() en tu propia copia.
//
// VERSIÓN E5: calcularBlockHash cubre también timestamp, round y proposer_id
// (campos nuevos del EncabezadoBloque). hashSimple, serializarTx y
// calcularMerkleRoot NO cambian respecto a la E4.
//
// API pública:
//   hashSimple(entrada, salida)            — 16 hex + '\0'
//   calcularMerkleRoot(bloque, destino)    — raíz del árbol de Merkle
//   calcularBlockHash(bloque, destino)     — hash del encabezado
// Requiere de Bloque: encabezado.{height, txCount, prevHash, merkleRoot,
//                     timestamp, round, proposer_id},
//                     numTx() y obtenerTx(i).
//
// Versión del profesor: funciones marcadas inline para poder incluir el
// módulo desde varios .cpp sin error de "multiple definition".

#include <cstring>
#include <cstdio>
#include "DArray.h"
#include "Bloque.h"

// ─────────────────────────────────────────────────────────────
// hashSimple — FNV-1a de 64 bits con mezcla de bits (finalizador
// estilo MurmurHash3). NO es criptográfico: sirve para aprender el
// mecanismo. Un sistema real usaría SHA-256.
//   salida: arreglo de al menos 17 chars
// ─────────────────────────────────────────────────────────────
inline void hashSimple(const char* entrada, char* salida) {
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

// ─────────────────────────────────────────────────────────────
// serializarTx  (interna — la ÚNICA parte que cada equipo adapta)
// Dominio: ledger bancario (DEPOSITO / PAGO / RETIRO). Todos los campos separados
// por '|', que no aparece en ningún dato del dominio.
// ─────────────────────────────────────────────────────────────
static inline void serializarTx(const Transaccion* tx, char* buf, int bufLen) {
    char ts[24];
    char monto[40];
    snprintf(ts, sizeof(ts), "%lld", (long long)tx->marcaTiempo);
    formatearMonto(tx->centavos, monto, sizeof(monto));
    snprintf(buf, bufLen, "%s|%s|%s|%s|%s",
        tx->txId,
        ts,
        tx->idUsuario,
        tx->operacion,
        monto);
}

// ─────────────────────────────────────────────────────────────
// calcularMerkleRoot — bottom-up, nivel por nivel con DArray<char*>.
//   1. Hoja i = hashSimple(serializarTx(tx[i]))
//   2. Nivel impar → se duplica el último nodo (convención Bitcoin)
//   3. Padre = hashSimple(hijoIzq + hijoDer)
//   4. Se repite hasta que queda un nodo: el merkleRoot.
// Bloque sin transacciones → "0000000000000000".
// ─────────────────────────────────────────────────────────────
inline void calcularMerkleRoot(const Bloque& bloque, char* destino) {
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

    while (nivel.tamanoActual() > 1) {
        if (nivel.tamanoActual() % 2 != 0) {
            char* copia = new char[17];
            strcpy(copia, nivel.obtenerEn(nivel.tamanoActual() - 1));
            nivel.agregar(copia);
        }
        DArray<char*> siguiente;
        for (int i = 0; i < nivel.tamanoActual(); i += 2) {
            char concat[33];                          // 16 + 16 + '\0'
            strcpy(concat, nivel.obtenerEn(i));
            strcat(concat, nivel.obtenerEn(i + 1));
            char* h = new char[17];
            hashSimple(concat, h);
            siguiente.agregar(h);
        }
        for (int i = 0; i < nivel.tamanoActual(); i++)
            delete[] nivel.obtenerEn(i);
        nivel = siguiente;
    }

    strcpy(destino, nivel.obtenerEn(0));
    delete[] nivel.obtenerEn(0);
}

// ─────────────────────────────────────────────────────────────
// calcularBlockHash — hash de TODO el encabezado (versión E5):
//   height|txCount|prevHash|merkleRoot|timestamp|round|proposer_id
// IMPORTANTE: llamar DESPUÉS de calcularMerkleRoot (usa encabezado.merkleRoot)
// y DESPUÉS de fijar round y proposer_id.
// Al cambiar la fórmula, los hashes calculados con la versión de la E4 ya no
// coinciden: el ledger de la E4 debe volver a sellarse una vez (ver main.cpp).
// ─────────────────────────────────────────────────────────────
inline void calcularBlockHash(const Bloque& bloque, char* destino) {
    char buf[320];
    snprintf(buf, sizeof(buf), "%d|%d|%s|%s|%lld|%d|%d",
        bloque.encabezado.height,
        bloque.encabezado.txCount,
        bloque.encabezado.prevHash,
        bloque.encabezado.merkleRoot,
        (long long)bloque.encabezado.timestamp,
        bloque.encabezado.round,
        bloque.encabezado.proposer_id);
    hashSimple(buf, destino);
}

#endif // HASH_MERKLE_H
