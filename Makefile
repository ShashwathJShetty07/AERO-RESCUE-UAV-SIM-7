# Makefile for 3D Drone Disaster Rescue & Emergency Response Simulator
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lopengl32 -lglu32 -lgdi32 -luser32 -lwinmm

TARGET = drone_rescue_sim.exe
SRCS = main.c drone.c city.c disaster.c particles.c render.c math_utils.c audio.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo Build complete: $(TARGET)

%.o: %.c drone_sim.h
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all run clean
