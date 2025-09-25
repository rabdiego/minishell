CC = gcc

CFLAGS = -Wall

SRCDIR = src
BINDIR = bin

SOURCES = $(SRCDIR)/fork.c \
          $(SRCDIR)/fork-print.c \
          $(SRCDIR)/fork-execve.c \
          $(SRCDIR)/mini_shell.c

TARGETS = $(patsubst $(SRCDIR)/%.c, $(BINDIR)/%, $(SOURCES))

all: $(TARGETS)

$(BINDIR)/%: $(SRCDIR)/%.c
	@# Cria o diretório bin/ se ele não existir.
	@mkdir -p $(BINDIR)
	@echo "Compilando $< -> $@"
	@$(CC) $(CFLAGS) $< -o $@

clean:
	@echo "Limpando o diretório de compilação..."
	@rm -rf $(BINDIR)

.PHONY: all clean