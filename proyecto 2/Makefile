CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude

TARGET   = bin/grafos_demo
TEST_BIN = bin/test_grafo

all: $(TARGET)

$(TARGET): src/main.cpp include/*.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): tests/test_grafo.cpp include/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_grafo.cpp -o $(TEST_BIN)

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_BIN) $(TEST_BIN).exe
