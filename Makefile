CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

TARGET = P3

$(TARGET): main.o scanner.o parser.o token.o semantics.o
	$(CXX) $(CXXFLAGS) $^ -o $@

%.o: %.cpp scanner.h parser.h token.h semantics.h
	$(CXX) $(CXXFLAGS) -c $<

.PHONY: clean

clean:
	rm -f tmp_input.fs26s2 *.o $(TARGET)
