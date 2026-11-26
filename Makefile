CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pthread

rw: main.cpp monitor_rw.cpp monitor_rw.h control_rw.h
	$(CXX) $(CXXFLAGS) $(LDFLAGS) main.cpp monitor_rw.cpp $(LDLIBS) -o $@
