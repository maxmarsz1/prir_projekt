CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -fopenmp
LDFLAGS = -fopenmp -lcrypto

SRCS = src/sha256_util.cpp src/manifest.cpp src/verifier.cpp src/main.cpp
TARGET = integrity_verifier

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET) manifest.sha256
	rm -rf test_dir

.PHONY: all clean
