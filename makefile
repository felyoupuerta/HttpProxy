# Compilador y flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I.
LDFLAGS =

# Nombre del ejecutable
TARGET = proxy

# Detectar automáticamente todos los archivos .c y generar sus correspondientes .o
SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)

# Regla por defecto (se ejecuta al poner 'make')
all: $(TARGET)

# Compilación del ejecutable final
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Regla genérica para compilar archivos objeto (.o) a partir de los fuentes (.c)
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpieza de archivos generados
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean