CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O2
SRCS = c_src/main.c c_src/util.c c_src/auth.c c_src/pacientes.c c_src/ponte_python.c c_src/clinica.c
TARGET = medai_c

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRCS) c_src/modelos.h c_src/util.h c_src/auth.h c_src/pacientes.h c_src/ponte_python.h c_src/clinica.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	python3 -m unittest discover -s tests -v

clean:
	rm -f $(TARGET) $(TARGET).exe
	rm -rf build __pycache__ tests/__pycache__ .pytest_cache
