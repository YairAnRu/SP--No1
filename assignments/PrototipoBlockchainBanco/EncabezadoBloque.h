#ifndef ENCABEZADOBLOQUE_H
#define ENCABEZADOBLOQUE_H

struct EncabezadoBloque {
    int height;
    int txCount;
    char prevHash[17];
    char blockHash[17];
    char merkleRoot[17];
    long long timestamp;
    int round;
    int proposer_id;
};

#endif
