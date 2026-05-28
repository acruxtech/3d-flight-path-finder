CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
LDFLAGS = -lm
GL_LDFLAGS = -lGL -lGLU -lGLEW -lglfw -lm

OBJ_DIR = build
BIN_DIR = bin
SRC_DIR = src

OBJS = $(addprefix $(OBJ_DIR)/, main.o Alg.o Var_str.o File_out.o)
GEN_OBJS = $(addprefix $(OBJ_DIR)/, Gen_file.o)
GRAPH_OBJS = $(addprefix $(OBJ_DIR)/, graph_out.o)

all: $(BIN_DIR)/gen_map $(BIN_DIR)/graph_out $(BIN_DIR)/main

$(BIN_DIR)/gen_map: $(GEN_OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(GEN_OBJS) $(LDFLAGS)

$(BIN_DIR)/graph_out: $(GRAPH_OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(GRAPH_OBJS) $(GL_LDFLAGS)

$(BIN_DIR)/main: $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) data/

.PHONY: all clean
