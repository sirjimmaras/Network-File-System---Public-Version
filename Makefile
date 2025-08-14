CC = gcc
CFLAGS = -Wall -Wextra -I./include -pthread
SRC = src
OBJ = obj
BIN = bin

all: $(BIN)/nfs_manager $(BIN)/nfs_console $(BIN)/nfs_client

$(OBJ)/%.o: $(SRC)/%.c
	@mkdir -p $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN)/nfs_manager: $(OBJ)/nfs_manager.o $(OBJ)/utils.o $(OBJ)/queue.o
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) $^ -o $@

$(BIN)/nfs_console: $(OBJ)/nfs_console.o $(OBJ)/utils.o
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) $^ -o $@

$(BIN)/nfs_client: $(OBJ)/nfs_client.o $(OBJ)/utils.o
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -rf $(OBJ) $(BIN) *.log

.PHONY: all clean