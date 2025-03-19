CC = gcc
CFLAGS = -g -Wall

all = rv32-vm

CFLAGS += -DDEFAULT_FILE='\"flat.bin\"'
rv32-vm:
	$(CC) $(CFLAGS) -g -o rv32-vm .\ripes-vm.c
