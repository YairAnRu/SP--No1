#ifndef BLOQUE_H
#define BLOQUE_H

#include <cstring>
#include "EncabezadoBloque.h"
#include "Transaccion.h"
#include "DArray.h"

struct Bloque {
    EncabezadoBloque encabezado;
    DArray<Transaccion*> txList;

    Bloque() {
        encabezado.height = 0;
        encabezado.txCount = 0;
        encabezado.timestamp = 0;
        encabezado.round = 0;          // bloques del NDJSON inicial usan round 0
        encabezado.proposer_id = -1;   // ... y proposer_id -1
        std::strcpy(encabezado.prevHash, "0000000000000000");
        std::strcpy(encabezado.blockHash, "0000000000000000");
        std::strcpy(encabezado.merkleRoot, "0000000000000000");
    }

    int numTx() const {
        return txList.size();
    }

    Transaccion* obtenerTx(int i) const {
        return txList.obtenerEn(i);
    }
};

#endif
