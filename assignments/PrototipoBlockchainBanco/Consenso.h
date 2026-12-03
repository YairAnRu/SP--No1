#ifndef CONSENSO_H
#define CONSENSO_H

#include <cstdlib>
#include <ctime>
#include "Grafo.h"
#include "Bloque.h"
#include "Cola.h"
#include "HashMerkle.h"

class Consenso {
private:
    Grafo*              red;
    Cola<Transaccion*>* mempool;
    int                 maxTxPorBloque;
    int                 rondasEjecutadas;
    int                 commits;

public:

    Consenso(Grafo* red, Cola<Transaccion*>* mempool, int maxTxPorBloque = 3);

    int selectLeader(int round);

    Bloque* construirBloqueCandidato(int round, int proposer_id);

    bool verificarBloque(NodoRed* validador, Bloque* candidato, const char** motivo = nullptr);

    bool ejecutarRonda(int round, Bloque* candidato);

    bool intentarRonda(int& round);

    static void liberarCandidato(Bloque* candidato, bool conTransacciones);

    int totalRondas() const  { return rondasEjecutadas; }
    int totalCommits() const { return commits; }

    void devolverAMempool(Bloque* candidato);

    static bool simularRespuestaValidator(int honesty_level = 8) {
        return (rand() % 10) < honesty_level;
    }
};

#endif
