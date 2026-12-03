#ifndef NDJSON_H
#define NDJSON_H

#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdlib>
#include "Bloque.h"
#include "ListaEnlazada.h"
#include "DArray.h"

inline bool extraerCampo(const char* linea, const char* clave, char* salida, int maxLen) {
    char patron[64];
    if (std::strlen(clave) + 4 > sizeof(patron)) { salida[0] = '\0'; return false; }
    patron[0] = '"';
    std::strcpy(patron + 1, clave);
    std::strcat(patron, "\":");
    const char* pos = std::strstr(linea, patron);
    if (pos == nullptr) { salida[0] = '\0'; return false; }
    pos += std::strlen(patron);
    while (*pos == ' ') pos++;
    int i = 0;
    if (*pos == '"') {
        pos++;
        while (*pos != '\0' && *pos != '"' && i < maxLen - 1) salida[i++] = *pos++;
    } else {
        while (*pos != '\0' && *pos != ',' && *pos != '}' && i < maxLen - 1) salida[i++] = *pos++;
    }
    salida[i] = '\0';
    return true;
}

inline void cerrarBloqueNDJSON(Bloque& b, bool tieneTimestamp, ListaEnlazada<Bloque>& cadena) {
    if (b.txList.size() != b.encabezado.txCount) {
        std::cerr << "Aviso: bloque #" << b.encabezado.height << " declara tx_count="
                  << b.encabezado.txCount << " pero tiene " << b.txList.size()
                  << " transacciones" << std::endl;
    }
    if (!tieneTimestamp) {
        long long mayor = 0;
        for (int i = 0; i < b.txList.size(); i++)
            if (b.txList[i]->marcaTiempo > mayor) mayor = b.txList[i]->marcaTiempo;
        b.encabezado.timestamp = mayor;
    }
    cadena.agregarInicio(b);
}

inline void liberarTxsBloque(Bloque& b) {
    for (int i = 0; i < b.txList.size(); i++) { delete b.txList[i]; b.txList[i] = nullptr; }
}

inline bool leerNDJSON(const char* nombreArchivo, ListaEnlazada<Bloque>& cadena) {
    std::ifstream archivo(nombreArchivo);
    if (!archivo.is_open()) {
        std::cerr << "Error: no se pudo abrir '" << nombreArchivo << "'" << std::endl;
        return false;
    }
    char linea[512];
    char campo[128];
    Bloque actual;
    bool hayBloque = false;
    bool tieneTimestamp = false;

    while (archivo.getline(linea, sizeof(linea))) {
        int len = (int)std::strlen(linea);
        if (len > 0 && linea[len - 1] == '\r') linea[len - 1] = '\0';
        if (linea[0] == '\0') continue;

        if (linea[0] == '{') {
            if (hayBloque) cerrarBloqueNDJSON(actual, tieneTimestamp, cadena);
            actual = Bloque();
            hayBloque = true;
            tieneTimestamp = false;
            extraerCampo(linea, "height", campo, sizeof(campo));
            actual.encabezado.height = std::atoi(campo);
            extraerCampo(linea, "tx_count", campo, sizeof(campo));
            actual.encabezado.txCount = std::atoi(campo);
            if (extraerCampo(linea, "prev_hash", campo, sizeof(campo))) {
                std::strncpy(actual.encabezado.prevHash, campo, 16);
                actual.encabezado.prevHash[16] = '\0';
            }
            if (extraerCampo(linea, "block_hash", campo, sizeof(campo))) {
                std::strncpy(actual.encabezado.blockHash, campo, 16);
                actual.encabezado.blockHash[16] = '\0';
            }
            if (extraerCampo(linea, "merkle_root", campo, sizeof(campo))) {
                std::strncpy(actual.encabezado.merkleRoot, campo, 16);
                actual.encabezado.merkleRoot[16] = '\0';
            }
            if (extraerCampo(linea, "timestamp", campo, sizeof(campo))) {
                actual.encabezado.timestamp = std::atoll(campo);
                tieneTimestamp = true;
            }
            if (extraerCampo(linea, "round", campo, sizeof(campo)))
                actual.encabezado.round = std::atoi(campo);
            if (extraerCampo(linea, "proposer_id", campo, sizeof(campo)))
                actual.encabezado.proposer_id = std::atoi(campo);

        } else if ((linea[0] == ' ' || linea[0] == '\t') && hayBloque) {
            char txId[64], operacion[64], idUsuario[64], monto[64], marca[64];
            extraerCampo(linea, "tx_id", txId, sizeof(txId));
            extraerCampo(linea, "operacion", operacion, sizeof(operacion));
            extraerCampo(linea, "id_usuario", idUsuario, sizeof(idUsuario));
            extraerCampo(linea, "monto", monto, sizeof(monto));
            extraerCampo(linea, "marca_tiempo", marca, sizeof(marca));

            long long centavos = 0;
            const char* motivo = nullptr;
            bool montoOk = montoACentavos(monto, centavos);
            Transaccion* t = new Transaccion(txId, operacion, idUsuario, centavos, std::atoll(marca));
            if (!montoOk || !transaccionBasicaValida(t, motivo)) {
                std::cerr << "Error: '" << nombreArchivo << "' bloque #" << actual.encabezado.height
                          << ": transaccion '" << txId << "' rechazada ("
                          << (!montoOk ? "monto mal formado: use digitos con hasta 2 decimales" : motivo)
                          << ")" << std::endl;
                delete t;
                liberarTxsBloque(actual);
                cadena.paraCada([](Bloque& b) { liberarTxsBloque(b); });
                return false;
            }
            actual.txList.agregar(t);
        }
    }
    if (hayBloque) cerrarBloqueNDJSON(actual, tieneTimestamp, cadena);
    archivo.close();
    return true;
}

inline bool escribirNDJSON(ListaEnlazada<Bloque>& cadena, const char* nombreArchivo) {
    std::ofstream salida(nombreArchivo);
    if (!salida.is_open()) {
        std::cerr << "Error: no se pudo escribir '" << nombreArchivo << "'" << std::endl;
        return false;
    }
    DArray<Bloque*> asc;
    DArray<Bloque*> tmp;
    cadena.paraCada([&](Bloque& b) { tmp.agregar(&b); });
    for (int i = tmp.size() - 1; i >= 0; i--) asc.agregar(tmp[i]);
    for (int i = 0; i < asc.size(); i++) {
        Bloque& b = *asc[i];
        salida << "{\"tipo\":\"bloque\",\"height\":" << b.encabezado.height
               << ",\"prev_hash\":\"" << b.encabezado.prevHash
               << "\",\"block_hash\":\"" << b.encabezado.blockHash
               << "\",\"merkle_root\":\"" << b.encabezado.merkleRoot
               << "\",\"tx_count\":" << b.encabezado.txCount
               << ",\"timestamp\":" << b.encabezado.timestamp
               << ",\"round\":" << b.encabezado.round
               << ",\"proposer_id\":" << b.encabezado.proposer_id << "}\n";
        for (int j = 0; j < b.txList.size(); j++) {
            Transaccion* t = b.txList[j];
            salida << "  {\"tipo\":\"tx\",\"tx_id\":\"" << t->txId
                   << "\",\"operacion\":\"" << t->operacion
                   << "\",\"id_usuario\":\"" << t->idUsuario
                   << "\",\"monto\":" << Monto{t->centavos}
                   << ",\"marca_tiempo\":" << t->marcaTiempo << "}\n";
        }
    }
    salida.close();
    return true;
}

#endif
