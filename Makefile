CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread
TARGET = rw
OBJS = main.o monitor_rw.o control_atomico_rw.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

main.o: monitor_rw.h control_atomico_rw.h control_rw.h
monitor_rw.o: monitor_rw.h control_rw.h
control_atomico_rw.o: control_atomico_rw.h control_rw.h

clean:
	rm -f $(OBJS) $(TARGET)
