# Makefile simples para projeto SDL2

CXX = g++
CXXFLAGS = -Wall -O2
LIBS = -lSDL2
SRC = main.cpp
OUT = jogo

all:
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT) $(LIBS)

run: all
	./$(OUT)

clean:
	rm -f $(OUT)
