CXX ?= g++
OMP ?= -fopenmp
surface: surface.cpp
	$(CXX) -O3 -std=c++17 -Wall -Wextra $(OMP) $< -o $@
