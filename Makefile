# Use gcc as the compiler
CC = gcc

# No additional compilation flags needed
CFLAGS = -Wall -pedantic -std=gnu99 -Wextra

# OpenCV libraries and flags for uqfacedetect
OPENCV_LIBS = -L/usr/lib64 -lopencv_core -lopencv_imgcodecs -lopencv_objdetect -lopencv_imgproc -lpthread

# Define default goal to build both programs
.DEFAULT_GOAL := all
.PHONY: clean all

# Build both programs
all: uqfaceclient uqfacedetect

# Compile without linking
uqfaceclient.o: uqfaceclient.c
	$(CC) $(CFLAGS) -c $^ -o $@

# Link the object file into an executable
uqfaceclient: uqfaceclient.o
	$(CC) $(CFLAGS) $^ -o $@

# Compile uqfacedetect with OpenCV libraries
uqfacedetect: uqfacedetect.c
	$(CC) $(CFLAGS) $^ -o $@ $(OPENCV_LIBS)

# Clean the program, by removing necessary object files and executable
clean:
	rm -f uqfaceclient uqfacedetect *.o
