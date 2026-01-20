# Makefile for OpenCL Sobel Filter Assignment (ALMA-compatible)
# Usage: make all (compile everything)
#        make host_1 (compile only host_1)
#        make clean (remove executables)

CXX = g++
CXXFLAGS = -O3 -std=c++11 -Wall
INCLUDES = -I/usr/local/cuda/include
LIBS = -L/usr/local/cuda/lib64 -lOpenCL

# Targets
all: host_1 host_2 host_3 filter_sobel

host_1: host_1.cpp kernel_1.cl
	$(CXX) $(CXXFLAGS) host_1.cpp -o host_1 $(INCLUDES) $(LIBS)

host_2: host_2.cpp kernel_2.cl
	$(CXX) $(CXXFLAGS) host_2.cpp -o host_2 $(INCLUDES) $(LIBS)

host_3: host_3.cpp kernel_3.cl
	$(CXX) $(CXXFLAGS) host_3.cpp -o host_3 $(INCLUDES) $(LIBS)

filter_sobel: filter_sobel.cpp
	$(CXX) $(CXXFLAGS) filter_sobel.cpp -o filter_sobel $(INCLUDES) $(LIBS)

clean:
	rm -f host_1 host_2 host_3 filter_sobel report1.dat

test: all
	@echo "Testing host_1..."
	./host_1
	@echo "\nTesting host_2..."
	./host_2
	@echo "\nTesting host_3..."
	./host_3

.PHONY: all clean test
