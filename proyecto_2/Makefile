CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc
LDFLAGS  =

ifeq ($(OS),Windows_NT)
LDFLAGS += -static
endif

TARGET      = bin/grafos_demo
TEST_TARGET = bin/test_grafo

all: $(TARGET)

$(TARGET): src/main.cpp src/*.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp $(LDFLAGS) -o $(TARGET)

$(TEST_TARGET): tests/test_grafo.cpp src/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_grafo.cpp $(LDFLAGS) -o $(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_TARGET) $(TEST_TARGET).exe
