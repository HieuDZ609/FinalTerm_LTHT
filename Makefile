CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -O2 -D_POSIX_C_SOURCE=200809L
TARGET := memsim
SRC := src/main.c src/input.c \
       src/algorithms/util.c src/algorithms/first_fit.c src/algorithms/next_fit.c src/algorithms/best_fit.c src/algorithms/worst_fit.c \
       src/process/ipc.c src/process/signal_handler.c src/process/process_manager.c \
       src/analyzer/analyzer.c src/export/export.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean
