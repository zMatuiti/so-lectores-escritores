CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pthread

rw: rw.cpp monitor_rw.cpp monitor_rw.h control_rw.h
	$(CXX) $(CXXFLAGS) $(LDFLAGS) rw.cpp monitor_rw.cpp $(LDLIBS) -o $@
