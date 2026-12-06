CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude
TARGET = gestion_reservations
SRCS = src/main.c src/liste_chainee.c src/file_attente.c src/pile_historique.c src/persistance_factures.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c include/structures.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: all clean
