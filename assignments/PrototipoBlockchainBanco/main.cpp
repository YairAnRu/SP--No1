// ============================================================
// main.cpp — Entrega 5 (final): Mini-Blockchain Educativo bancario
// Integra: NDJSON re-sellado, Grafo<red> con BFS/DFS, Consenso PBFT, consultas.
// Compilar: g++ -std=c++17 -Wall -Wextra *.cpp -o build/exercise   (ver makefile)
// ============================================================
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include "Transaccion.h"
#include "Bloque.h"
#include "DArray.h"
#include "ListaEnlazada.h"
#include "Cola.h"
#include "TablaHash.h"
#include "HashMerkle.h"
#include "NDJSON.h"
#include "NodoRed.h"
#include "Grafo.h"
#include "Consenso.h"
#include "Consultas.h"
using std::cout;
using std::endl;

static void titulo(const char* texto) {
    cout << "\n=====================================================" << endl;
    cout << " " << texto << endl;
    cout << "=====================================================" << endl;
}

// ── txId con el formato de las entregas anteriores: NOD001-<secuencia 5 dígitos>-<marca> ──
static Transaccion* crearTransaccion(int& secuencia, const char* operacion, const char* usuario,
                                     double monto, long long marcaTiempo) {
    char id[64];
    secuencia++;
    std::snprintf(id, sizeof(id), "NOD001-%05d-%lld", secuencia, marcaTiempo);
    return new Transaccion(id, operacion, usuario, monto, marcaTiempo);
}

// ── Re-sellado del ledger (una sola vez): génesis → tip ──
//    prevHash = blockHash anterior; merkleRoot; blockHash (fórmula E5 con round/proposer/timestamp)
static void resellar(ListaEnlazada<Bloque>& cadena) {
    DArray<Bloque*> tmp;
    cadena.paraCada([&](Bloque& b) { tmp.agregar(&b); });
    for (int i = tmp.size() - 1; i >= 0; i--) {
        Bloque& b = *tmp[i];
        if (i == tmp.size() - 1) std::strcpy(b.encabezado.prevHash, "0000000000000000");
        else                     std::strcpy(b.encabezado.prevHash, tmp[i + 1]->encabezado.blockHash);
        calcularMerkleRoot(b, b.encabezado.merkleRoot);
        calcularBlockHash(b, b.encabezado.blockHash);
        cout << "  Bloque #" << b.encabezado.height << " txs=" << b.encabezado.txCount
             << " merkleRoot=" << b.encabezado.merkleRoot << " blockHash=" << b.encabezado.blockHash
             << " (round=" << b.encabezado.round << ", proposer_id=" << b.encabezado.proposer_id
             << ", timestamp=" << b.encabezado.timestamp << ")" << endl;
    }
}

static void liberarCadena(ListaEnlazada<Bloque>& cadena) {
    cadena.paraCada([](Bloque& b) {
        for (int i = 0; i < b.txList.size(); i++) { delete b.txList[i]; b.txList[i] = nullptr; }
    });
}

static void imprimirMempool(Cola<Transaccion*>& mempool) {
    int n = mempool.tamanoActual();
    for (int i = 0; i < n; i++) {
        Transaccion* t = mempool.frenteActual();
        mempool.desencolar();
        cout << "    " << (i + 1) << ". " << t->txId << " " << t->operacion << " " << t->idUsuario << " " << t->monto << endl;
        mempool.encolar(t);
    }
}

int main(int argc, char* argv[]) {
    const char* ndjsonInicial = (argc > 1) ? argv[1] : "blockchain.ndjson";
    const char* ndjsonSellado = "blockchain_sellado_E5.ndjson";
    const char* ndjsonFinal   = "blockchain_final_E5.ndjson";
    srand(1);                                   // secuencia de votos reproducible

    int metricaRondas = 0;

    // ───────────────────────────────────────────────────────
    titulo("1) Carga del NDJSON inicial y re-sellado con la formula E5");
    {
        ListaEnlazada<Bloque> ledger;
        if (!leerNDJSON(ndjsonInicial, ledger)) return 1;
        cout << "Bloques leidos de '" << ndjsonInicial << "': " << ledger.tamanoActual() << endl;
        resellar(ledger);
        if (!escribirNDJSON(ledger, ndjsonSellado)) return 1;
        cout << "Ledger re-sellado guardado en '" << ndjsonSellado << "'" << endl;
        liberarCadena(ledger);
    }

    // ───────────────────────────────────────────────────────
    titulo("2) Red de nodos (Modulo 6): roles y lista de adyacencia");
    Grafo red;
    red.agregarNodo(new NodoRed(0, LIGHT,     "cajero-movil-01"));
    red.agregarNodo(new NodoRed(1, VALIDATOR, "banco-mty"));
    red.agregarNodo(new NodoRed(2, FULL,      "auditor-interno"));
    red.agregarNodo(new NodoRed(3, VALIDATOR, "banco-cdmx"));
    red.agregarNodo(new NodoRed(4, LIGHT,     "cajero-movil-02"));
    red.agregarNodo(new NodoRed(5, VALIDATOR, "banco-gdl"));
    red.agregarNodo(new NodoRed(6, FULL,      "auditor-externo"));
    const int ARISTAS[][2] = { {0,1}, {1,3}, {2,3}, {3,4}, {2,5}, {5,6}, {4,6} };
    for (int i = 0; i < 7; i++) red.agregarArista(ARISTAS[i][0], ARISTAS[i][1]);

    for (int i = 0; i < red.cantidadNodos(); i++) {
        if (!red.obtenerNodo(i)->cargarCadena(ndjsonSellado)) return 1;
    }
    cout << "Cada nodo cargo su propia copia de la cadena desde '" << ndjsonSellado << "':" << endl;
    for (int i = 0; i < red.cantidadNodos(); i++) red.obtenerNodo(i)->imprimir();
    cout << "\nverificarEncadenamiento() en cada nodo (merkleRoot, blockHash, prevHash):" << endl;
    for (int i = 0; i < red.cantidadNodos(); i++) {
        NodoRed* n = red.obtenerNodo(i);
        cout << "  Nodo " << n->id << " (" << nombreRol(n->rol) << "): "
             << (n->verificarEncadenamiento() ? "VALIDO" : "ROTO") << endl;
    }
    cout << "\nLista de adyacencia:" << endl;
    red.imprimirGrafo();
    cout << "\nValidators: " << red.cantidadValidators() << " | umbral de quorum = ceil(2/3 x "
         << red.cantidadValidators() << ") = " << red.umbralQuorum() << endl;

    // ───────────────────────────────────────────────────────
    titulo("3) DFS: verificacion de conectividad (Flujo 6.2)");
    cout << "\n[a] Red conexa, lider = Nodo 3:" << endl;
    red.verificarConectividad(3);

    cout << "\n[b] Particion que NO afecta el quorum: se elimina la arista 0-1 (el LIGHT queda aislado)"
            " y las aristas 5-6 y 4-6 (el FULL 6 queda aislado):" << endl;
    red.eliminarArista(0, 1);
    red.eliminarArista(5, 6);
    red.eliminarArista(4, 6);
    red.verificarConectividad(3);
    red.agregarArista(0, 1);
    red.agregarArista(5, 6);
    red.agregarArista(4, 6);
    cout << "  (aristas restauradas)" << endl;

    cout << "\n[c] Particion que SI impide el quorum: se eliminan 1-3, 2-5 y 5-6"
            " (los validators 1 y 5 quedan fuera del alcance del lider 3):" << endl;
    red.eliminarArista(1, 3);
    red.eliminarArista(2, 5);
    red.eliminarArista(5, 6);
    red.verificarConectividad(3);
    cout << "  Lista de adyacencia con la particion:" << endl;
    red.imprimirGrafo();
    red.agregarArista(1, 3);
    red.agregarArista(2, 5);
    red.agregarArista(5, 6);
    cout << "  (aristas restauradas)" << endl;

    // ───────────────────────────────────────────────────────
    titulo("4) Mempool con transacciones pendientes");
    int secuencia = 9;                          // el NDJSON inicial llega hasta NOD001-00009
    Cola<Transaccion*> mempool(12);
    Consenso pbft(&red, &mempool, 3);
    {
        Transaccion* pend[10];
        pend[0] = crearTransaccion(secuencia, "DEPOSITO", "U005", 1500.00, 1759600000);
        // reenvio de una transaccion ya confirmada en el bloque #1 (el lider debe descartarla)
        pend[1] = new Transaccion("NOD001-00003-1759590600", "PAGO", "U001", 450.75, 1759590600);
        pend[2] = crearTransaccion(secuencia, "PAGO",     "U001",  320.50, 1759600010);
        pend[3] = crearTransaccion(secuencia, "RETIRO",   "U003",  800.00, 1759600020);
        pend[4] = crearTransaccion(secuencia, "PAGO",     "U004",   75.00, 1759600030);
        pend[5] = crearTransaccion(secuencia, "DEPOSITO", "U002", 2200.00, 1759600040);
        pend[6] = crearTransaccion(secuencia, "PAGO",     "U005",  199.90, 1759600050);
        pend[7] = crearTransaccion(secuencia, "RETIRO",   "U001",  500.00, 1759600060);
        pend[8] = crearTransaccion(secuencia, "DEPOSITO", "U006",  950.00, 1759600070);
        pend[9] = crearTransaccion(secuencia, "PAGO",     "U003",  410.00, 1759600080);
        for (int i = 0; i < 10; i++) mempool.encolar(pend[i]);
    }
    cout << "Mempool (" << mempool.tamanoActual() << "/" << mempool.capacidadActual() << "), orden FIFO:" << endl;
    imprimirMempool(mempool);
    cout << "(la 2a es un reenvio de una tx ya confirmada; maxTxPorBloque = 3)" << endl;

    // ───────────────────────────────────────────────────────
    titulo("5) Consenso PBFT (Modulo 7): rondas completas");
    int round = 1;

    cout << "\n--- Caso A: ronda exitosa (validators honestidad 8, 80% VOTE_OK) ---" << endl;
    pbft.intentarRonda(round);

    cout << "\n--- Caso B: sin quorum por validators maliciosos (nodos 1 y 3 con honestidad 0) ---" << endl;
    red.obtenerNodo(1)->honestidad = 0;
    red.obtenerNodo(3)->honestidad = 0;
    red.obtenerNodo(5)->honestidad = 10;
    pbft.intentarRonda(round);
    cout << "Mempool tras NO_COMMIT (las tx regresaron al frente, mismo orden):" << endl;
    imprimirMempool(mempool);

    cout << "\n--- Caso C: particion de red -> la ronda se aborta por quorum inalcanzable ---" << endl;
    red.obtenerNodo(1)->honestidad = 8;
    red.obtenerNodo(3)->honestidad = 8;
    red.obtenerNodo(5)->honestidad = 8;
    red.eliminarArista(1, 3);
    red.eliminarArista(2, 5);
    red.eliminarArista(5, 6);
    pbft.intentarRonda(round);
    red.agregarArista(1, 3);
    red.agregarArista(2, 5);
    red.agregarArista(5, 6);
    cout << "  (aristas restauradas)" << endl;

    cout << "\n--- Caso D: red sana otra vez, el nuevo lider confirma las mismas transacciones ---" << endl;
    pbft.intentarRonda(round);
    metricaRondas = pbft.totalRondas();

    // ───────────────────────────────────────────────────────
    titulo("6) Integracion: estado de cada nodo tras los COMMIT");
    for (int i = 0; i < red.cantidadNodos(); i++) red.obtenerNodo(i)->imprimir();
    cout << "\nverificarEncadenamiento() tras el consenso:" << endl;
    bool todosValidos = true;
    for (int i = 0; i < red.cantidadNodos(); i++) {
        NodoRed* n = red.obtenerNodo(i);
        bool ok = n->verificarEncadenamiento();
        todosValidos = todosValidos && ok;
        cout << "  Nodo " << n->id << " (" << nombreRol(n->rol) << "): " << (ok ? "VALIDO" : "ROTO") << endl;
    }
    NodoRed* v1 = red.obtenerNodo(1);
    cout << "\nIndice altura -> Bloque* del validator 1 (O(1) promedio):" << endl;
    for (int h = 3; h <= v1->tip()->height; h++) {
        char clave[16];
        std::snprintf(clave, sizeof(clave), "%d", h);
        Bloque** pb = v1->indice->buscar(clave);
        if (pb) cout << "  indice[\"" << h << "\"] -> bloque #" << (*pb)->encabezado.height
                     << " (round=" << (*pb)->encabezado.round << ", proposer_id=" << (*pb)->encabezado.proposer_id
                     << ", tx=" << (*pb)->encabezado.txCount << ")" << endl;
    }
    cout << "txExiste del validator 1: " << v1->txExiste->tamano() << " txId confirmados" << endl;

    // Tx reenviada despues del COMMIT: txExiste la detecta en O(1)
    cout << "Reenvio de NOD001-00010-1759600000 (confirmada en el COMMIT): validator 1 conoceTx = "
         << (v1->conoceTx("NOD001-00010-1759600000") ? "true (duplicado detectado)" : "false") << endl;

    // ───────────────────────────────────────────────────────
    titulo("7) Consultas sobre la cadena (Parte 3.1)");
    cout << "\n";
    HistorialUsuario hist;
    consulta1Historial(v1, "U001", hist);
    cout << "\n";
    bool sobregiro = false;
    double saldo = consulta2Saldo(hist, "U001", sobregiro);

    int altTip = v1->tip()->height;
    int visitados = 0;
    double saldoRango = consulta2SaldoEnRango(v1, "U001", 0, altTip, visitados);
    cout << "  Estrategia A (recorrer la cadena, " << hist.bloquesRecorridos << " bloques): saldo = " << saldo << endl;
    cout << "  Estrategia B (TablaHash indice, " << visitados << " accesos O(1)): saldo = " << saldoRango
         << ((saldoRango - saldo < 0.005 && saldo - saldoRango < 0.005) ? "  -> coinciden" : "  -> NO coinciden") << endl;
    int desde = altTip - 1;
    int visitados2 = 0;
    double soloUltimos = consulta2SaldoEnRango(v1, "U001", desde, altTip, visitados2);
    cout << "  Movimiento neto de U001 solo en los bloques #" << desde << "-#" << altTip
         << " via indice (" << visitados2 << " accesos directos, sin recorrer la lista): " << soloUltimos << endl;

    // ───────────────────────────────────────────────────────
    titulo("8) Guardado del ledger final y metricas de la demo");
    {
        ListaEnlazada<Bloque>* cadena = static_cast<ListaEnlazada<Bloque>*>(v1->cadena);
        if (escribirNDJSON(*cadena, ndjsonFinal))
            cout << "Ledger final (cadena del validator 1) guardado en '" << ndjsonFinal << "'" << endl;
    }
    int totalTx = v1->totalTransacciones();
    cout << "\nMETRICAS DE LA DEMO" << endl;
    cout << "  Nodos en la red                : " << red.cantidadNodos() << " (3 VALIDATOR, 2 FULL, 2 LIGHT)" << endl;
    cout << "  Bloques en la cadena           : " << v1->alturaCadena() << endl;
    cout << "  Transacciones totales          : " << totalTx << endl;
    cout << "  Rondas de consenso ejecutadas  : " << metricaRondas << " (COMMIT: " << pbft.totalCommits()
         << ", NO_COMMIT/abortadas: " << (metricaRondas - pbft.totalCommits()) << ")" << endl;
    cout << "  Transacciones aun en Mempool   : " << mempool.tamanoActual() << endl;
    cout << "  Cadenas verificadas            : " << (todosValidos ? "todas VALIDAS" : "HAY CADENAS ROTAS") << endl;

    // limpieza: lo que sigue en la Mempool es de la Mempool
    while (!mempool.estaVacia()) { delete mempool.frenteActual(); mempool.desencolar(); }
    cout << "\nFin del programa." << endl;
    return 0;
}
