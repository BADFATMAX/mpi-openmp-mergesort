CXX = mpic++
CXXFLAGS = -fopenmp -O3 -Wall
TARGET = mpi_sort

all: $(TARGET)

$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp

clean:
	rm -f $(TARGET)
