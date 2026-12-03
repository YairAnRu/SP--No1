CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
SRC = main.cpp NodoRed.cpp Grafo.cpp Consenso.cpp
HDR = $(wildcard *.h)
OUT = build/blockchain_banco
GEN = build/generador_tx
PRUEBA = build/prueba_validacion

all: compile run

compile: $(OUT)

$(OUT): $(SRC) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

run:
	./$(OUT) | tee salida_consola.txt

generador: $(GEN)

$(GEN): generador_tx.cpp Transaccion.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) generador_tx.cpp -o $(GEN)

prueba: $(PRUEBA)
	./$(PRUEBA)

$(PRUEBA): prueba_validacion.cpp NodoRed.cpp Grafo.cpp Consenso.cpp $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) prueba_validacion.cpp NodoRed.cpp Grafo.cpp Consenso.cpp -o $(PRUEBA)

debugvs:
	@mkdir -p build
	$(CXX) -std=c++17 -g $(SRC) -o build/dblockchain_banco

clean:
	$(RM) build/blockchain_banco build/dblockchain_banco build/generador_tx build/prueba_validacion

.PHONY: all compile run generador prueba debugvs clean
