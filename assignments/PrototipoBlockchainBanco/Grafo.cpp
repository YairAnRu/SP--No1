// ============================================================
// Grafo.cpp — Módulo 6: red P2P como grafo no dirigido (lista de adyacencia)
// Solo estructuras propias: DArray, Cola. Sin STL.
// ============================================================
#include "Grafo.h"
#include <iostream>

Grafo::Grafo() : cantidad(0) {}

Grafo::~Grafo() {
    for (int i = 0; i < cantidad; i++) {
        delete nodos.obtenerEn(i);
        delete vecinos.obtenerEn(i);
    }
}

// O(1) amortizado
void Grafo::agregarNodo(NodoRed* nodo) {
    if (nodo->id != cantidad) {
        std::cerr << "Grafo: el id del nodo (" << nodo->id
                  << ") debe ser su posicion (" << cantidad << ")" << std::endl;
        delete nodo;
        return;
    }
    nodos.agregar(nodo);
    vecinos.agregar(new DArray<int>());
    cantidad++;
}

static bool contiene(DArray<int>* lista, int x) {
    for (int i = 0; i < lista->size(); i++)
        if (lista->obtenerEn(i) == x) return true;
    return false;
}

// O(grado(u)) por la verificación de duplicados
void Grafo::agregarArista(int u, int v) {
    if (u == v || u < 0 || v < 0 || u >= cantidad || v >= cantidad) return;
    if (contiene(vecinos.obtenerEn(u), v)) return;
    vecinos.obtenerEn(u)->agregar(v);
    vecinos.obtenerEn(v)->agregar(u);
}

// Quita x de la lista conservando el orden de los demás vecinos (determinismo del BFS/DFS).
static void quitar(DArray<int>* lista, int x) {
    int n = lista->size();
    int pos = -1;
    for (int i = 0; i < n; i++) if (lista->obtenerEn(i) == x) { pos = i; break; }
    if (pos < 0) return;
    for (int i = pos; i < n - 1; i++) lista->asignarEn(i, lista->obtenerEn(i + 1));
    lista->fijarTamano(n - 1);
}

// O(grado(u) + grado(v))
void Grafo::eliminarArista(int u, int v) {
    if (u < 0 || v < 0 || u >= cantidad || v >= cantidad) return;
    quitar(vecinos.obtenerEn(u), v);
    quitar(vecinos.obtenerEn(v), u);
}

NodoRed* Grafo::obtenerNodo(int id) const {
    if (id < 0 || id >= cantidad) return nullptr;
    return nodos.obtenerEn(id);
}

int Grafo::cantidadNodos() const { return cantidad; }

int Grafo::cantidadValidators() const {
    int n = 0;
    for (int i = 0; i < cantidad; i++) if (nodos.obtenerEn(i)->esValidator()) n++;
    return n;
}

int Grafo::umbralQuorum() const {
    return (2 * cantidadValidators() + 2) / 3;     // ⌈2n/3⌉ con enteros
}

void Grafo::imprimirGrafo() const {
    for (int i = 0; i < cantidad; i++) {
        NodoRed* n = nodos.obtenerEn(i);
        std::cout << "  Nodo " << i << " (" << nombreRol(n->rol) << ", " << n->nombre << ") -> ";
        DArray<int>* ady = vecinos.obtenerEn(i);
        if (ady->size() == 0) std::cout << "(sin vecinos)";
        for (int j = 0; j < ady->size(); j++) {
            std::cout << ady->obtenerEn(j);
            if (j + 1 < ady->size()) std::cout << ", ";
        }
        std::cout << std::endl;
    }
}

// ── BFS — O(V + E) ───────────────────────────────────────────
int Grafo::propagarBFS(int origen_id, Bloque* /*candidato*/, bool* alcanzados) {
    if (origen_id < 0 || origen_id >= cantidad) return 0;

    bool* visitado = new bool[cantidad]();
    int*  nivel    = new int[cantidad]();
    Cola<int> cola(cantidad);                        // cada nodo se encola una sola vez

    std::cout << "[BFS] Líder: Nodo " << origen_id << " (" << nombreRol(nodos.obtenerEn(origen_id)->rol) << ")" << std::endl;
    visitado[origen_id] = true;
    nivel[origen_id] = 0;
    cola.encolar(origen_id);
    int validatorsAlcanzados = 0;
    int nodosAlcanzados = 0;

    while (!cola.estaVacia()) {
        int actual = cola.frenteActual();
        cola.desencolar();
        nodosAlcanzados++;
        if (nodos.obtenerEn(actual)->esValidator()) validatorsAlcanzados++;
        if (alcanzados != nullptr) alcanzados[actual] = true;

        DArray<int>* ady = vecinos.obtenerEn(actual);
        for (int j = 0; j < ady->size(); j++) {
            int w = ady->obtenerEn(j);
            if (visitado[w]) continue;
            visitado[w] = true;
            nivel[w] = nivel[actual] + 1;
            cola.encolar(w);
            std::cout << "[BFS] Nodo " << w << " recibe propuesta desde Nodo " << actual
                      << " — nivel " << nivel[w] << " (" << nombreRol(nodos.obtenerEn(w)->rol) << ")" << std::endl;
        }
    }
    std::cout << "[BFS] Propagación completa. Nodos alcanzados: " << nodosAlcanzados << "/" << cantidad
              << ". Validators alcanzados: " << validatorsAlcanzados << "/" << cantidadValidators() << std::endl;
    delete[] visitado;
    delete[] nivel;
    return validatorsAlcanzados;
}

// ── DFS — O(V + E) ───────────────────────────────────────────
void Grafo::dfsRecursivo(int id, bool* visitados, int& contador_validators) {
    visitados[id] = true;
    if (nodos.obtenerEn(id)->esValidator()) contador_validators++;
    DArray<int>* ady = vecinos.obtenerEn(id);
    for (int j = 0; j < ady->size(); j++) {
        int w = ady->obtenerEn(j);
        if (!visitados[w]) dfsRecursivo(w, visitados, contador_validators);
    }
}

bool Grafo::verificarConectividad(int lider_id) {
    if (lider_id < 0 || lider_id >= cantidad) return false;
    bool* visitados = new bool[cantidad]();
    int validatorsAlcanzados = 0;
    dfsRecursivo(lider_id, visitados, validatorsAlcanzados);

    int nodosAlcanzados = 0;
    for (int i = 0; i < cantidad; i++) if (visitados[i]) nodosAlcanzados++;
    delete[] visitados;

    int total = cantidadValidators();
    int umbral = umbralQuorum();
    std::cout << "[DFS] Desde el líder Nodo " << lider_id << ": nodos alcanzados " << nodosAlcanzados << "/" << cantidad
              << ", validators alcanzados " << validatorsAlcanzados << "/" << total
              << " (umbral = " << umbral << ")" << std::endl;
    if (nodosAlcanzados < cantidad)
        std::cout << "[DFS] La red está PARTICIONADA (" << (cantidad - nodosAlcanzados) << " nodo(s) fuera del alcance del líder)" << std::endl;
    else
        std::cout << "[DFS] La red es conexa" << std::endl;

    if (validatorsAlcanzados >= umbral) {
        std::cout << "[DFS] Quórum alcanzable — procediendo al consenso" << std::endl;
        return true;
    }
    std::cout << "[DFS] QUÓRUM INALCANZABLE — abortando consenso (" << (total - validatorsAlcanzados)
              << " validator(s) fuera del alcance del líder)" << std::endl;
    return false;
}
