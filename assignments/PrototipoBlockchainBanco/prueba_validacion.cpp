#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <cstdio>
#include "Transaccion.h"
#include "Bloque.h"
#include "ListaEnlazada.h"
#include "Cola.h"
#include "HashMerkle.h"
#include "NDJSON.h"
#include "NodoRed.h"
#include "Grafo.h"
#include "Consenso.h"
#include "Consultas.h"

static int fallos = 0;

#define VERIFICAR(cond) \
    do { \
        if (cond) std::cout << "  [OK]    " #cond << std::endl; \
        else { std::cout << "  [FALLA] " #cond << std::endl; fallos++; } \
    } while (0)

static void titulo(const char* texto) {
    std::cout << "\n--- " << texto << " ---" << std::endl;
}

static void escribirLedger(const char* ruta, const char* txLinea) {
    std::ofstream f(ruta);
    f << "{\"tipo\":\"bloque\",\"height\":0,\"prev_hash\":\"0000\",\"block_hash\":\"0000\",\"tx_count\":1}\n";
    f << "  " << txLinea << "\n";
}

static bool ledgerSeRechaza(const char* txLinea) {
    const char* ruta = "prueba_tmp.ndjson";
    escribirLedger(ruta, txLinea);
    std::ostringstream sink;
    std::streambuf* anterior = std::cerr.rdbuf(sink.rdbuf());
    ListaEnlazada<Bloque> cadena;
    bool ok = leerNDJSON(ruta, cadena);
    std::cerr.rdbuf(anterior);
    if (ok) cadena.paraCada([](Bloque& b) { for (int i = 0; i < b.txList.size(); i++) delete b.txList[i]; });
    std::remove(ruta);
    return !ok;
}

static void pruebaMontos() {
    titulo("1) Conversion de montos a centavos enteros");
    long long c = 0;
    VERIFICAR(montoACentavos("3500.0", c) && c == 350000);
    VERIFICAR(montoACentavos("89.9", c) && c == 8990);
    VERIFICAR(montoACentavos("0.01", c) && c == 1);
    VERIFICAR(montoACentavos("1200", c) && c == 120000);
    VERIFICAR(!montoACentavos("1.234", c));
    VERIFICAR(!montoACentavos("-5.00", c));
    VERIFICAR(!montoACentavos("abc", c));
    VERIFICAR(!montoACentavos("", c));
    VERIFICAR(!montoACentavos("10.", c));
    char buf[40];
    formatearMonto(5, buf, sizeof(buf));
    VERIFICAR(std::strcmp(buf, "0.05") == 0);
    formatearMonto(172875, buf, sizeof(buf));
    VERIFICAR(std::strcmp(buf, "1728.75") == 0);
}

static void pruebaLectura() {
    titulo("2) El lector de NDJSON rechaza transacciones invalidas");
    VERIFICAR(ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-1\",\"operacion\":\"TRANSFERENCIA\",\"id_usuario\":\"U001\",\"monto\":10.00,\"marca_tiempo\":1}"));
    VERIFICAR(ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-2\",\"operacion\":\"RETIRO\",\"id_usuario\":\"U001\",\"monto\":-50.00,\"marca_tiempo\":1}"));
    VERIFICAR(ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-3\",\"operacion\":\"PAGO\",\"id_usuario\":\"U001\",\"monto\":10.123,\"marca_tiempo\":1}"));
    VERIFICAR(ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-4\",\"operacion\":\"DEPOSITO\",\"id_usuario\":\"\",\"monto\":10.00,\"marca_tiempo\":1}"));
    VERIFICAR(ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-5\",\"operacion\":\"DEPOSITO\",\"id_usuario\":\"U001\",\"monto\":0.00,\"marca_tiempo\":1}"));
    VERIFICAR(!ledgerSeRechaza("{\"tipo\":\"tx\",\"tx_id\":\"X-6\",\"operacion\":\"DEPOSITO\",\"id_usuario\":\"U001\",\"monto\":10.50,\"marca_tiempo\":1}"));
}

static Transaccion* tx(const char* id, const char* op, const char* usuario, double pesos, long long t) {
    return new Transaccion(id, op, usuario, aCentavos(pesos), t);
}

static void pruebaConsenso() {
    titulo("3) Consenso: el lider descarta lo que viola reglas bancarias");
    Grafo red;
    red.agregarNodo(new NodoRed(0, VALIDATOR, "banco-mty", 10));
    red.agregarNodo(new NodoRed(1, VALIDATOR, "banco-cdmx", 10));
    red.agregarNodo(new NodoRed(2, VALIDATOR, "banco-gdl", 10));
    red.agregarArista(0, 1);
    red.agregarArista(1, 2);
    red.agregarArista(0, 2);
    for (int i = 0; i < 3; i++) VERIFICAR(red.obtenerNodo(i)->cargarCadena("blockchain_sellado_E5.ndjson"));

    NodoRed* v = red.obtenerNodo(1);
    VERIFICAR(saldoEnCadena(v, "U001") == aCentavos(2049.25));

    Cola<Transaccion*> mempool(12);
    Consenso pbft(&red, &mempool, 3);
    mempool.encolar(tx("P-A", "RETIRO", "U001", 5000.00, 1760000001));
    mempool.encolar(tx("P-B", "DEPOSITO", "U001", 1000.00, 1760000002));
    mempool.encolar(tx("P-C", "RETIRO", "U001", 3000.00, 1760000003));
    mempool.encolar(tx("P-D", "TRANSFERENCIA", "U002", 10.00, 1760000004));
    mempool.encolar(tx("P-E", "DEPOSITO", "U002", 0.00, 1760000005));
    mempool.encolar(tx("P-F", "PAGO", "U001", 100.00, 1760000006));

    int round = 1;
    bool ok = pbft.intentarRonda(round);
    VERIFICAR(ok);
    VERIFICAR(mempool.estaVacia());
    VERIFICAR(v->alturaCadena() == 5);
    VERIFICAR(v->totalTransacciones() == 11);
    VERIFICAR(v->conoceTx("P-B") && v->conoceTx("P-C"));
    VERIFICAR(!v->conoceTx("P-A") && !v->conoceTx("P-D") && !v->conoceTx("P-E") && !v->conoceTx("P-F"));
    VERIFICAR(saldoEnCadena(v, "U001") == aCentavos(49.25));
    VERIFICAR(v->verificarEncadenamiento(false));

    titulo("4) Un validator rechaza el bloque de un lider malicioso");
    const EncabezadoBloque* tip = v->tip();

    Bloque honesto;
    honesto.txList.agregar(tx("M-1", "RETIRO", "U001", 49.25, 1760000100));
    honesto.encabezado.height = tip->height + 1;
    honesto.encabezado.txCount = 1;
    std::strcpy(honesto.encabezado.prevHash, tip->blockHash);
    calcularMerkleRoot(honesto, honesto.encabezado.merkleRoot);
    honesto.encabezado.timestamp = 1760000100;
    honesto.encabezado.round = 9;
    honesto.encabezado.proposer_id = 1;
    const char* motivo = nullptr;
    VERIFICAR(pbft.verificarBloque(v, &honesto, &motivo));

    Bloque malicioso;
    malicioso.txList.agregar(tx("M-2", "RETIRO", "U001", 49.26, 1760000200));
    malicioso.encabezado.height = tip->height + 1;
    malicioso.encabezado.txCount = 1;
    std::strcpy(malicioso.encabezado.prevHash, tip->blockHash);
    calcularMerkleRoot(malicioso, malicioso.encabezado.merkleRoot);
    malicioso.encabezado.timestamp = 1760000200;
    malicioso.encabezado.round = 9;
    malicioso.encabezado.proposer_id = 1;
    motivo = nullptr;
    VERIFICAR(!pbft.verificarBloque(v, &malicioso, &motivo));
    VERIFICAR(motivo != nullptr && std::strcmp(motivo, "fondos insuficientes") == 0);

    Bloque encadenado;
    encadenado.txList.agregar(tx("M-3", "RETIRO", "U001", 30.00, 1760000300));
    encadenado.txList.agregar(tx("M-4", "PAGO", "U001", 20.00, 1760000301));
    encadenado.encabezado.height = tip->height + 1;
    encadenado.encabezado.txCount = 2;
    std::strcpy(encadenado.encabezado.prevHash, tip->blockHash);
    calcularMerkleRoot(encadenado, encadenado.encabezado.merkleRoot);
    encadenado.encabezado.timestamp = 1760000301;
    encadenado.encabezado.round = 9;
    encadenado.encabezado.proposer_id = 1;
    motivo = nullptr;
    VERIFICAR(!pbft.verificarBloque(v, &encadenado, &motivo));
    VERIFICAR(motivo != nullptr && std::strcmp(motivo, "fondos insuficientes") == 0);

    for (int i = 0; i < honesto.numTx(); i++) delete honesto.txList[i];
    for (int i = 0; i < malicioso.numTx(); i++) delete malicioso.txList[i];
    for (int i = 0; i < encadenado.numTx(); i++) delete encadenado.txList[i];
}

int main() {
    pruebaMontos();
    pruebaLectura();
    pruebaConsenso();
    std::cout << "\nResultado: " << (fallos == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY PRUEBAS FALLIDAS")
              << " (fallos: " << fallos << ")" << std::endl;
    return fallos == 0 ? 0 : 1;
}
