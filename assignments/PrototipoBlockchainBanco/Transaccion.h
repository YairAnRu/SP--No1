#ifndef TRANSACCION_H
#define TRANSACCION_H

#include <iostream>
#include <cstring>
#include <cstdio>
#include <cmath>

inline long long aCentavos(double pesos) {
    return std::llround(pesos * 100.0);
}

inline bool montoACentavos(const char* texto, long long& centavos) {
    if (texto == nullptr) return false;
    long long entera = 0;
    int digEnteros = 0;
    while (*texto >= '0' && *texto <= '9') {
        if (++digEnteros > 12) return false;
        entera = entera * 10 + (*texto - '0');
        texto++;
    }
    if (digEnteros == 0) return false;
    long long fraccion = 0;
    if (*texto == '.') {
        texto++;
        int digDecimales = 0;
        while (*texto >= '0' && *texto <= '9') {
            if (++digDecimales > 2) return false;
            fraccion = fraccion * 10 + (*texto - '0');
            texto++;
        }
        if (digDecimales == 0) return false;
        if (digDecimales == 1) fraccion *= 10;
    }
    while (*texto == ' ') texto++;
    if (*texto != '\0') return false;
    centavos = entera * 100 + fraccion;
    return true;
}

inline void formatearMonto(long long centavos, char* destino, int capacidad) {
    const char* signo = (centavos < 0) ? "-" : "";
    long long a = (centavos < 0) ? -centavos : centavos;
    std::snprintf(destino, capacidad, "%s%lld.%02lld", signo, a / 100, a % 100);
}

struct Monto { long long centavos; };
inline std::ostream& operator<<(std::ostream& os, Monto m) {
    char buf[40];
    formatearMonto(m.centavos, buf, sizeof(buf));
    return os << buf;
}

inline bool operacionValida(const char* op) {
    return std::strcmp(op, "DEPOSITO") == 0 ||
           std::strcmp(op, "PAGO") == 0 ||
           std::strcmp(op, "RETIRO") == 0;
}

inline bool esIngreso(const char* op) {
    return std::strcmp(op, "DEPOSITO") == 0;
}

inline bool identificadorSeguro(const char* s) {
    if (s == nullptr || s[0] == '\0') return false;
    for (const char* p = s; *p; ++p)
        if (*p == '"' || *p == '\\' || *p == '|' || *p == ',' || *p == '{' || *p == '}' ||
            *p == ' ' || *p == '\t')
            return false;
    return true;
}

struct Transaccion {
    char* txId;
    char* operacion;
    char* idUsuario;
    long long centavos;
    long long marcaTiempo;

    Transaccion() {
        txId = new char[1];
        operacion = new char[1];
        idUsuario = new char[1];
        txId[0] = '\0';
        operacion[0] = '\0';
        idUsuario[0] = '\0';
        centavos = 0;
        marcaTiempo = 0;
    }

    Transaccion(const char* id, const char* op, const char* usr, long long montoCentavos, long long t) {
        txId = new char[strlen(id) + 1];
        strcpy(txId, id);
        operacion = new char[strlen(op) + 1];
        strcpy(operacion, op);
        idUsuario = new char[strlen(usr) + 1];
        strcpy(idUsuario, usr);
        centavos = montoCentavos;
        marcaTiempo = t;
    }

    Transaccion(const Transaccion& otra) {
        txId = new char[strlen(otra.txId) + 1];
        strcpy(txId, otra.txId);
        operacion = new char[strlen(otra.operacion) + 1];
        strcpy(operacion, otra.operacion);
        idUsuario = new char[strlen(otra.idUsuario) + 1];
        strcpy(idUsuario, otra.idUsuario);
        centavos = otra.centavos;
        marcaTiempo = otra.marcaTiempo;
    }

    Transaccion& operator=(const Transaccion& otra) {
        if (this != &otra) {
            delete[] txId;
            delete[] operacion;
            delete[] idUsuario;
            txId = new char[strlen(otra.txId) + 1];
            strcpy(txId, otra.txId);
            operacion = new char[strlen(otra.operacion) + 1];
            strcpy(operacion, otra.operacion);
            idUsuario = new char[strlen(otra.idUsuario) + 1];
            strcpy(idUsuario, otra.idUsuario);
            centavos = otra.centavos;
            marcaTiempo = otra.marcaTiempo;
        }
        return *this;
    }

    ~Transaccion() {
        delete[] txId;
        delete[] operacion;
        delete[] idUsuario;
    }

    void imprimir() {
        std::cout << "txId: " << txId
                  << " | operacion: " << operacion
                  << " | usuario: " << idUsuario
                  << " | monto: " << Monto{centavos}
                  << " | tiempo: " << marcaTiempo << std::endl;
    }
};

inline bool transaccionBasicaValida(const Transaccion* t, const char*& motivo) {
    if (!identificadorSeguro(t->txId))        { motivo = "txId vacio o con caracteres no permitidos"; return false; }
    if (!identificadorSeguro(t->idUsuario))   { motivo = "id_usuario vacio o con caracteres no permitidos"; return false; }
    if (!operacionValida(t->operacion))       { motivo = "operacion invalida: solo DEPOSITO, PAGO o RETIRO"; return false; }
    if (t->centavos <= 0)                     { motivo = "monto no positivo"; return false; }
    return true;
}

#endif
