CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -pedantic
TARGET = scheduler
SRC = scheduler.cpp
all: $(TARGET)
$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)
clean:
	rm -f $(TARGET)
.PHONY: all clean


