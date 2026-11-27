CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread
TARGET = rw
OBJS = main.o monitor_rw.o control_atomico_rw.o verificador.o

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

main.o: monitor_rw.h control_atomico_rw.h control_rw.h verificador.h
monitor_rw.o: monitor_rw.h control_rw.h
control_atomico_rw.o: control_atomico_rw.h control_rw.h
verificador.o: verificador.h monitor_rw.h control_rw.h

# programa de prueba con su propio main(), ejecutable separado
test_verificador: test_verificador.o verificador.o
	$(CXX) $(CXXFLAGS) -o $@ test_verificador.o verificador.o

test_verificador.o: verificador.h monitor_rw.h control_rw.h

test: test_verificador
	./test_verificador

clean:
	rm -f $(OBJS) $(TARGET) test_verificador.o test_verificador
