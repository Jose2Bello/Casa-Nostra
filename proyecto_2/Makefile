CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude

TARGET      = bin/grafos_demo
TEST_TARGET = bin/test_grafo

all: $(TARGET)

$(TARGET): src/main.cpp include/*.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp -o $(TARGET)

$(TEST_TARGET): tests/test_grafo.cpp include/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_grafo.cpp -o $(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_TARGET) $(TEST_TARGET).exe
