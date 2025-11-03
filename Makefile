CXX = g++
CXXFLAGS = -Wall -O2

LIBS = -lfreeglut -lglew32 -lopengl32 -lglu32
TARGETS = main.exe cube.exe

all: $(TARGETS)

main.exe: main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LIBS)

cube.exe: cube.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LIBS)

run-main: main.exe
	./main.exe

run-cube: cube.exe
	./cube.exe

clean:
	rm -f *.exe
