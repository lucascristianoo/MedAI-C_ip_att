CC = gcc
CFLAGS = -Wall -Wextra
SRCS = codigo_c/main.c codigo_c/auxiliar.c codigo_c/medicos.c codigo_c/pacientes.c codigo_c/integracao.c codigo_c/clinica.c
HEADERS = codigo_c/estruturas.h codigo_c/auxiliar.h codigo_c/medicos.h codigo_c/pacientes.h codigo_c/integracao.h codigo_c/clinica.h
TARGET = medai

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
	rm -rf __pycache__
