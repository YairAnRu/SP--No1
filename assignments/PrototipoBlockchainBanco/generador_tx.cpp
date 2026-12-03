#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include "Transaccion.h"

const char* USUARIOS[] = {
    "U001", "U002", "U003", "U004", "U005",
    "U006", "U007", "U008", "U009", "U010"
};
const int NUM_USUARIOS = 10;

const char* OPERACIONES[] = { "DEPOSITO", "PAGO", "RETIRO" };
const int PESO_DEPOSITO = 50;
const int PESO_PAGO     = 30;

const long long MONTO_MIN_CENTAVOS = 1000;
const long long MONTO_MAX_CENTAVOS = 500000;

const char* prefijoNodo = "NOD001";

void generarTxId(char* destino, int tam, int contador, long long marcaTiempo) {
    std::snprintf(destino, tam, "%s-%05d-%lld", prefijoNodo, contador, marcaTiempo);
}

void escribirTransaccion(std::ofstream& archivo, const char* txId, const char* operacion,
                         const char* idUsuario, long long centavos, long long marcaTiempo) {
    char montoStr[40];
    formatearMonto(centavos, montoStr, sizeof(montoStr));
    archivo << "{\"tipo\":\"tx\""
            << ",\"tx_id\":\"" << txId << "\""
            << ",\"operacion\":\"" << operacion << "\""
            << ",\"id_usuario\":\"" << idUsuario << "\""
            << ",\"monto\":" << montoStr
            << ",\"marca_tiempo\":" << marcaTiempo
            << "}" << std::endl;
}

const char* operacionAleatoria() {
    int r = rand() % 100;
    if (r < PESO_DEPOSITO) return OPERACIONES[0];
    if (r < PESO_DEPOSITO + PESO_PAGO) return OPERACIONES[1];
    return OPERACIONES[2];
}

long long montoAleatorio() {
    return MONTO_MIN_CENTAVOS + rand() % (MONTO_MAX_CENTAVOS - MONTO_MIN_CENTAVOS + 1);
}

bool leerCampo(char* buf, int tam) {
    if (!std::cin.getline(buf, tam)) return false;
    return strcmp(buf, "fin") != 0;
}

void modoInteractivo(std::ofstream& archivo, int& contadorTx) {
    char txId[64], operacion[32], idUsuario[32], montoBuf[32];
    char respuesta[8];

    std::cout << std::endl;
    std::cout << "=== Modo interactivo ===" << std::endl;
    std::cout << "Ingrese cada campo. Deje txId en blanco para generarlo automaticamente." << std::endl;
    std::cout << "Escriba 'fin' en cualquier campo para terminar." << std::endl;
    std::cout << "El saldo no se verifica aqui: el consenso descarta los retiros y pagos sin fondos." << std::endl;

    while (true) {
        std::cout << std::endl << "--- Transaccion #" << (contadorTx + 1) << " ---" << std::endl;
        long long marcaTiempo = (long long)time(nullptr) + contadorTx;

        std::cout << "txId (Enter = autogenerar): ";
        if (!leerCampo(txId, sizeof(txId))) break;
        if (strlen(txId) == 0) {
            generarTxId(txId, sizeof(txId), contadorTx + 1, marcaTiempo);
            std::cout << "  -> txId generado: " << txId << std::endl;
        }
        if (!identificadorSeguro(txId)) {
            std::cout << "  txId con caracteres no permitidos, se descarta la transaccion." << std::endl;
            continue;
        }

        std::cout << "Operacion [DEPOSITO/PAGO/RETIRO] (Enter = DEPOSITO): ";
        if (!leerCampo(operacion, sizeof(operacion))) break;
        if (strlen(operacion) == 0) strcpy(operacion, "DEPOSITO");
        if (!operacionValida(operacion)) {
            std::cout << "  Operacion invalida, se descarta la transaccion." << std::endl;
            continue;
        }

        std::cout << "ID usuario (ej. U001): ";
        if (!leerCampo(idUsuario, sizeof(idUsuario))) break;
        if (!identificadorSeguro(idUsuario)) {
            std::cout << "  ID de usuario vacio o con caracteres no permitidos, se descarta la transaccion." << std::endl;
            continue;
        }

        std::cout << "Monto (ej. 1250.50): ";
        if (!leerCampo(montoBuf, sizeof(montoBuf))) break;
        long long centavos = 0;
        if (!montoACentavos(montoBuf, centavos) || centavos <= 0) {
            std::cout << "  Monto invalido (use digitos con hasta 2 decimales, mayor a cero), se descarta la transaccion." << std::endl;
            continue;
        }

        escribirTransaccion(archivo, txId, operacion, idUsuario, centavos, marcaTiempo);
        contadorTx++;
        std::cout << "  -> Transaccion guardada." << std::endl;

        std::cout << "Agregar otra? [s/n]: ";
        if (!std::cin.getline(respuesta, sizeof(respuesta))) break;
        if (respuesta[0] == 'n' || respuesta[0] == 'N') break;
    }
}

void modoAutomatico(std::ofstream& archivo, int cantidad, int& contadorTx) {
    std::cout << std::endl;
    std::cout << "=== Modo automatico: generando " << cantidad << " transacciones ===" << std::endl;
    std::cout << "Usuarios:    " << NUM_USUARIOS << " (" << USUARIOS[0] << "-" << USUARIOS[NUM_USUARIOS - 1] << ")" << std::endl;
    std::cout << "Operaciones: DEPOSITO=" << PESO_DEPOSITO << "% "
              << "PAGO=" << PESO_PAGO << "% "
              << "RETIRO=" << (100 - PESO_DEPOSITO - PESO_PAGO) << "%" << std::endl;
    std::cout << "Monto:       " << Monto{MONTO_MIN_CENTAVOS} << " - " << Monto{MONTO_MAX_CENTAVOS} << std::endl;
    std::cout << "Un pago o retiro sin fondos suficientes se convierte en deposito." << std::endl;
    std::cout << std::endl;

    long long saldos[NUM_USUARIOS] = {0};
    int convertidas = 0;
    long long tiempoBase = (long long)time(nullptr);

    for (int i = 0; i < cantidad; i++) {
        long long marcaTiempo = tiempoBase + i;
        char txId[64];
        generarTxId(txId, sizeof(txId), contadorTx + 1, marcaTiempo);

        const char* operacion = operacionAleatoria();
        int u = rand() % NUM_USUARIOS;
        long long centavos = montoAleatorio();

        if (!esIngreso(operacion) && centavos > saldos[u]) {
            operacion = OPERACIONES[0];
            convertidas++;
        }
        saldos[u] += esIngreso(operacion) ? centavos : -centavos;

        escribirTransaccion(archivo, txId, operacion, USUARIOS[u], centavos, marcaTiempo);
        contadorTx++;

        if ((i + 1) % 10 == 0 || i == cantidad - 1) {
            std::cout << "  Generadas: " << (i + 1) << "/" << cantidad << std::endl;
        }
    }
    std::cout << "  Operaciones convertidas a deposito por falta de fondos: " << convertidas << std::endl;
}

int main(int argc, char* argv[]) {
    const char* nombreArchivo = "transacciones.ndjson";
    int cantidadAuto = 0;
    bool esAutomatico = false;

    if (argc >= 2) nombreArchivo = argv[1];
    if (argc >= 3) {
        cantidadAuto = atoi(argv[2]);
        esAutomatico = (cantidadAuto > 0);
    }
    if (argc >= 4) {
        if (!identificadorSeguro(argv[3])) {
            std::cerr << "Error: prefijo de nodo invalido '" << argv[3] << "'" << std::endl;
            return 1;
        }
        prefijoNodo = argv[3];
    }

    std::cout << "=====================================" << std::endl;
    std::cout << "  Generador de Transacciones NDJSON  " << std::endl;
    std::cout << "=====================================" << std::endl;
    std::cout << "Archivo: " << nombreArchivo << std::endl;
    std::cout << "Nodo:    " << prefijoNodo << std::endl;
    std::cout << "Modo:    " << (esAutomatico ? "automatico" : "interactivo") << std::endl;

    bool modoAppend = false;
    {
        std::ifstream prueba(nombreArchivo);
        if (prueba.is_open()) {
            prueba.close();
            std::cout << std::endl;
            std::cout << "El archivo '" << nombreArchivo << "' ya existe." << std::endl;
            std::cout << "  [a] Agregar al final (append)" << std::endl;
            std::cout << "  [s] Sobreescribir (borrar contenido anterior)" << std::endl;
            std::cout << "  [c] Cancelar" << std::endl;
            std::cout << "Opcion: ";
            char opcion[4] = "c";
            if (!std::cin.getline(opcion, sizeof(opcion))) opcion[0] = 'c';
            if (opcion[0] == 'c' || opcion[0] == 'C') {
                std::cout << "Operacion cancelada." << std::endl;
                return 0;
            }
            modoAppend = (opcion[0] == 'a' || opcion[0] == 'A');
        }
    }

    std::ofstream archivo(nombreArchivo, modoAppend ? std::ios::app : std::ios::trunc);
    if (!archivo.is_open()) {
        std::cerr << "Error: no se pudo abrir el archivo '" << nombreArchivo << "'" << std::endl;
        return 1;
    }

    srand((unsigned int)time(nullptr));

    int contadorTx = 0;
    if (esAutomatico) modoAutomatico(archivo, cantidadAuto, contadorTx);
    else modoInteractivo(archivo, contadorTx);

    archivo.close();

    std::cout << std::endl;
    std::cout << "=====================================" << std::endl;
    std::cout << "Transacciones escritas: " << contadorTx << std::endl;
    std::cout << "Archivo: " << nombreArchivo << std::endl;
    std::cout << "=====================================" << std::endl;
    return 0;
}
