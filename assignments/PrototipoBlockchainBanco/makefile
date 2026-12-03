CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
SRC = main.cpp NodoRed.cpp Grafo.cpp Consenso.cpp
HDR = $(wildcard *.h)
OUT = build/exercise

all: compile run

compile: $(OUT)

$(OUT): $(SRC) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

run:
	./$(OUT) | tee salida_consola.txt

debugvs:
	$(CXX) -std=c++17 -g $(SRC) -o build/dexercise

clean:
	$(RM) build/exercise build/dexercise

.PHONY: all compile run debugvs clean
