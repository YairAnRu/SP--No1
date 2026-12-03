// ============================================================
// Consenso.h  —  TC1031 Mini-Blockchain Educativo (C++)
// Entrega No. 5 — Plantilla (versión corregida)
//
// Implementa el protocolo PBFT simplificado:
//   PROPOSE → VOTE → COMMIT / NO_COMMIT
// El líder rota entre validators: validators[round % cantidad_validators]
// ============================================================
#ifndef CONSENSO_H
#define CONSENSO_H

#include <cstdlib>       // rand(), srand()
#include <ctime>         // time()
#include "Grafo.h"       // Grafo, NodoRed
#include "Bloque.h"      // Bloque, EncabezadoBloque, Transaccion
#include "Cola.h"        // Cola<Transaccion*> (Mempool)
#include "HashMerkle.h"  // calcularMerkleRoot, calcularBlockHash (versión E5)

class Consenso {
private:
    Grafo*              red;              // grafo de la red (no owned)
    Cola<Transaccion*>* mempool;          // transacciones pendientes (no owned)
    int                 maxTxPorBloque;   // máximo de tx por bloque candidato
    int                 rondasEjecutadas; // rondas iniciadas (con COMMIT, NO_COMMIT o abortadas)
    int                 commits;          // rondas que terminaron en COMMIT

public:
    // ── Constructor ──────────────────────────────────────────
    // red     : grafo ya construido y poblado con nodos y aristas
    // mempool : cola de transacciones pendientes de donde el líder toma las tx
    Consenso(Grafo* red, Cola<Transaccion*>* mempool, int maxTxPorBloque = 3);

    // ── Selección de líder ───────────────────────────────────
    // Retorna el ID del nodo VALIDATOR que lidera la ronda:
    //   validators[round % cantidadValidators]
    // "validators" = sublista de nodos con rol VALIDATOR, en el orden en que
    // se agregaron al grafo. OJO: round % cantidadValidators es una POSICIÓN
    // en esa sublista, no el id del nodo.
    int selectLeader(int round);

    // ── Construcción del bloque candidato ────────────────────
    // El líder (nodo proposer_id) construye el bloque candidato:
    //   1. Toma hasta maxTxPorBloque transacciones de la Mempool, descartando
    //      las que ya están en SU cadena (conoceTx) o repetidas en el bloque.
    //   2. Calcula el merkleRoot con las transacciones válidas.
    //   3. Llena el EncabezadoBloque: height = tip + 1, prevHash = blockHash
    //      del tip, merkleRoot, timestamp, round y proposer_id.
    //      OJO: blockHash se deja vacío — se calcula solo si hay COMMIT.
    // Retorna un Bloque* creado con new (el llamador lo libera),
    // o nullptr si no hay transacciones válidas.
    Bloque* construirBloqueCandidato(int round, int proposer_id);

    // ── Verificación de un bloque candidato ──────────────────
    // La ejecuta CADA VALIDATOR sobre el bloque recibido, contra SU cadena:
    //   - ninguna transacción del bloque está ya en su txExiste;
    //   - el merkleRoot del encabezado coincide con el recalculado;
    //   - el bloque se encadena con su tip (height y prevHash).
    // Retorna true → VOTE_OK, false → VOTE_FAIL.
    bool verificarBloque(NodoRed* validador, Bloque* candidato);

    // ── Ronda completa de consenso ───────────────────────────
    // El líder es candidato->encabezado.proposer_id.
    //   1. verificarConectividad(lider) — abortar si el quórum es inalcanzable.
    //   2. propagarBFS(lider, candidato, alcanzados) — difundir el bloque.
    //   3. Cada VALIDATOR alcanzado vota:
    //        verificarBloque(v, candidato) && simularRespuestaValidator(v->honestidad)
    //   4. Si votos_ok >= umbralQuorum() → COMMIT: calcular blockHash y que cada
    //      nodo alcanzado llame agregarBloque(). Si no → NO_COMMIT.
    // Retorna true si COMMIT. En NO_COMMIT no libera el candidato: quien llama
    // debe devolverAMempool(candidato), liberarlo, incrementar round, elegir
    // nuevo líder y construir un candidato nuevo.
    bool ejecutarRonda(int round, Bloque* candidato);

    // ── Intento completo de una ronda (líder → candidato → ejecutarRonda) ──
    // Conveniencia para la demo: selecciona líder, construye el candidato y
    // ejecuta la ronda. En NO_COMMIT / aborto devuelve las tx a la Mempool y
    // libera el candidato. 'round' se incrementa siempre al terminar
    // (la siguiente ronda tendrá nuevo líder). Retorna true si hubo COMMIT.
    bool intentarRonda(int& round);

    // Libera el bloque candidato. conTransacciones = true tras un COMMIT
    // (los nodos ya guardaron sus copias); false tras NO_COMMIT (las Transaccion*
    // regresaron a la Mempool y siguen siendo suyas).
    static void liberarCandidato(Bloque* candidato, bool conTransacciones);

    int totalRondas() const  { return rondasEjecutadas; }
    int totalCommits() const { return commits; }

    // ── NO_COMMIT ────────────────────────────────────────────
    // Regresa las transacciones del candidato al FRENTE de la Mempool,
    // conservando su orden, para que no se pierdan.
    void devolverAMempool(Bloque* candidato);

    // ── Simulador de respuesta de validator ──────────────────
    // Simula si un validator vota VOTE_OK (true) o VOTE_FAIL (false).
    //
    // Parámetro honesty_level (0-10):
    //   10 → siempre VOTE_OK   (validator perfecto)
    //    8 → 80% VOTE_OK       (valor por defecto — red saludable)
    //    2 → 20% VOTE_OK       (validator malicioso / fallido)
    //    0 → siempre VOTE_FAIL (validator completamente malicioso)
    //
    // Uso recomendado en la demo:
    //   srand(1);                          // resultado reproducible
    //   simularRespuestaValidator(8);      // ronda exitosa
    //   simularRespuestaValidator(2);      // forzar NO_COMMIT
    //   srand(time(0));                    // comportamiento distinto cada vez
    static bool simularRespuestaValidator(int honesty_level = 8) {
        return (rand() % 10) < honesty_level;
    }
};

#endif // CONSENSO_H
