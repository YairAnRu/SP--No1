#include "Consenso.h"
#include "TablaHash.h"
#include "DArray.h"
#include "Consultas.h"
#include <iostream>
#include <cstring>

Consenso::Consenso(Grafo* red_, Cola<Transaccion*>* mempool_, int maxTx)
    : red(red_), mempool(mempool_), maxTxPorBloque(maxTx), rondasEjecutadas(0), commits(0) {}

int Consenso::selectLeader(int round) {
    int total = red->cantidadValidators();
    if (total == 0) return -1;
    int posicion = round % total;
    int visto = 0;
    for (int i = 0; i < red->cantidadNodos(); i++) {
        NodoRed* n = red->obtenerNodo(i);
        if (n->esValidator()) {
            if (visto == posicion) return n->id;
            visto++;
        }
    }
    return -1;
}

Bloque* Consenso::construirBloqueCandidato(int round, int proposer_id) {
    NodoRed* lider = red->obtenerNodo(proposer_id);
    if (lider == nullptr) return nullptr;

    Bloque* candidato = new Bloque();
    TablaHash<bool> enBloque;
    int revisadas = mempool->tamanoActual();
    for (int i = 0; i < revisadas && candidato->numTx() < maxTxPorBloque; i++) {
        Transaccion* t = mempool->frenteActual();
        mempool->desencolar();
        if (lider->conoceTx(t->txId)) {
            std::cout << "[CONSENSO] Líder descarta " << t->txId << " (ya confirmada en su cadena)" << std::endl;
            delete t;
            continue;
        }
        if (enBloque.contiene(t->txId)) {
            std::cout << "[CONSENSO] Líder descarta " << t->txId << " (repetida en el candidato)" << std::endl;
            delete t;
            continue;
        }
        const char* motivo = nullptr;
        if (!validarReglasBancarias(lider, candidato->txList, candidato->numTx(), t, motivo)) {
            std::cout << "[CONSENSO] Líder descarta " << t->txId << " (" << motivo << ")" << std::endl;
            delete t;
            continue;
        }
        enBloque.insertar(t->txId, true);
        candidato->txList.agregar(t);
    }
    if (candidato->numTx() == 0) {
        delete candidato;
        return nullptr;
    }

    const EncabezadoBloque* tip = lider->tip();
    EncabezadoBloque& h = candidato->encabezado;
    h.height = (tip == nullptr) ? 0 : tip->height + 1;
    std::strcpy(h.prevHash, (tip == nullptr) ? "0000000000000000" : tip->blockHash);
    h.txCount = candidato->numTx();
    calcularMerkleRoot(*candidato, h.merkleRoot);
    long long masReciente = 0;
    for (int i = 0; i < candidato->numTx(); i++)
        if (candidato->obtenerTx(i)->marcaTiempo > masReciente) masReciente = candidato->obtenerTx(i)->marcaTiempo;
    h.timestamp = masReciente;
    h.round = round;
    h.proposer_id = proposer_id;
    h.blockHash[0] = '\0';
    return candidato;
}

bool Consenso::verificarBloque(NodoRed* validador, Bloque* candidato, const char** motivo) {
    const char* razon = nullptr;
    for (int i = 0; i < candidato->numTx(); i++) {
        if (validador->conoceTx(candidato->obtenerTx(i)->txId)) {
            if (motivo) *motivo = "transaccion ya confirmada";
            return false;
        }
    }

    for (int i = 0; i < candidato->numTx(); i++) {
        if (!validarReglasBancarias(validador, candidato->txList, i, candidato->obtenerTx(i), razon)) {
            if (motivo) *motivo = razon;
            return false;
        }
    }

    if (candidato->encabezado.txCount != candidato->numTx()) {
        if (motivo) *motivo = "txCount no coincide";
        return false;
    }
    char raiz[17];
    calcularMerkleRoot(*candidato, raiz);
    if (std::strcmp(raiz, candidato->encabezado.merkleRoot) != 0) {
        if (motivo) *motivo = "merkleRoot no coincide";
        return false;
    }

    const EncabezadoBloque* tip = validador->tip();
    int alturaEsperada = (tip == nullptr) ? 0 : tip->height + 1;
    const char* prevEsperado = (tip == nullptr) ? "0000000000000000" : tip->blockHash;
    if (candidato->encabezado.height != alturaEsperada) {
        if (motivo) *motivo = "altura inesperada";
        return false;
    }
    if (std::strcmp(candidato->encabezado.prevHash, prevEsperado) != 0) {
        if (motivo) *motivo = "prevHash no enlaza con el tip";
        return false;
    }
    return true;
}

bool Consenso::ejecutarRonda(int round, Bloque* candidato) {
    rondasEjecutadas++;
    int lider = candidato->encabezado.proposer_id;
    int total = red->cantidadValidators();
    int umbral = red->umbralQuorum();
    int n = red->cantidadNodos();

    std::cout << "[CONSENSO] Ronda " << round << " — Líder: Nodo " << lider << std::endl;

    if (!red->verificarConectividad(lider)) {
        std::cout << "[CONSENSO] Ronda " << round << " abortada antes de proponer: quórum inalcanzable" << std::endl;
        return false;
    }

    bool* alcanzados = new bool[n]();
    int validatorsAlcanzados = red->propagarBFS(lider, candidato, alcanzados);
    std::cout << "[CONSENSO] BFS propagación completada. Validators alcanzados: "
              << validatorsAlcanzados << "/" << total << std::endl;

    int votosOk = 0;
    for (int i = 0; i < n; i++) {
        NodoRed* v = red->obtenerNodo(i);
        if (!alcanzados[i] || !v->esValidator()) continue;
        const char* motivo = nullptr;
        bool valido = verificarBloque(v, candidato, &motivo);
        bool simulado = simularRespuestaValidator(v->honestidad);
        bool voto = valido && simulado;
        if (voto) votosOk++;
        std::cout << "[CONSENSO] Nodo " << v->id << " (VALIDATOR):  " << (voto ? "VOTE_OK" : "VOTE_FAIL");
        if (!voto) std::cout << (valido ? "  <- validator malicioso/fallido" : "  <- bloque inválido para su cadena");
        if (!voto && !valido && motivo != nullptr) std::cout << " (" << motivo << ")";
        std::cout << std::endl;
    }

    bool commit = (votosOk >= umbral);
    if (commit) {
        std::cout << "[CONSENSO] Votos OK: " << votosOk << "/" << total
                  << " — Quórum alcanzado (necesario: ⌈2/3 × " << total << "⌉ = " << umbral << ")" << std::endl;
        calcularBlockHash(*candidato, candidato->encabezado.blockHash);
        for (int i = 0; i < n; i++)
            if (alcanzados[i]) red->obtenerNodo(i)->agregarBloque(candidato);
        commits++;
        std::cout << "[CONSENSO] COMMIT — Bloque #" << candidato->encabezado.height << " confirmado. proposer_id="
                  << lider << ", round=" << round << ", blockHash=" << candidato->encabezado.blockHash << std::endl;
    } else {
        std::cout << "[CONSENSO] Votos OK: " << votosOk << "/" << total
                  << " — Quórum NO alcanzado (necesario: " << umbral << ")" << std::endl;
    }
    delete[] alcanzados;
    return commit;
}

void Consenso::devolverAMempool(Bloque* candidato) {

    int pendientes = mempool->tamanoActual();
    DArray<Transaccion*> resto;
    for (int i = 0; i < pendientes; i++) {
        resto.agregar(mempool->frenteActual());
        mempool->desencolar();
    }
    for (int i = 0; i < candidato->numTx(); i++) mempool->encolar(candidato->obtenerTx(i));
    for (int i = 0; i < resto.size(); i++) mempool->encolar(resto[i]);
}

void Consenso::liberarCandidato(Bloque* candidato, bool conTransacciones) {
    if (candidato == nullptr) return;
    if (conTransacciones)
        for (int i = 0; i < candidato->numTx(); i++) delete candidato->txList[i];
    delete candidato;
}

bool Consenso::intentarRonda(int& round) {
    int lider = selectLeader(round);
    std::cout << "[CONSENSO] Round " << round << ": el líder Nodo " << lider
              << " arma el candidato con hasta " << maxTxPorBloque << " tx de la Mempool" << std::endl;
    Bloque* candidato = construirBloqueCandidato(round, lider);
    if (candidato == nullptr) {
        std::cout << "[CONSENSO] Ronda " << round << " — Líder: Nodo " << lider
                  << ": no hay transacciones válidas en la Mempool" << std::endl;
        return false;
    }
    bool ok = ejecutarRonda(round, candidato);
    if (ok) {
        liberarCandidato(candidato, true);
        round++;
        return true;
    }
    devolverAMempool(candidato);
    liberarCandidato(candidato, false);
    round++;
    std::cout << "[CONSENSO] NO_COMMIT. Las tx regresan a la Mempool. Round " << round
              << " — Nuevo líder: Nodo " << selectLeader(round) << std::endl;
    return false;
}
