CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread
SRCS_SRV := server.cpp bank.cpp account.cpp
SRCS_CLI := client.cpp

.PHONY: all clean

all: server client

server: $(SRCS_SRV)
	$(CXX) $(CXXFLAGS) -o $@ $^

client: $(SRCS_CLI)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f server client accounts.dat
