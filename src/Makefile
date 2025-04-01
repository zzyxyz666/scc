CC = gcc
CFLAGS = -g -Wall -I..
LIBS =  -Lccompiler -lcc -Lassembler/riscv32 -lasm -Llinker -llk -Lmcode -lmc -L../lib -lcore
# CLFAGS += -fsanitize=address

all: smcc
smcc: cc asm lib mc lk
	$(CC) $(CFLAGS) smcc.c $(LIBS) -o smcc

lib:
	make -C ../lib

asm:
	make -C assembler/riscv32

mc:
	make -C mcode

cc:
	make -C ccompiler

lk:
	make -C linker

clean:
	make -C ../lib clean
	make -C assembler/riscv32 clean
	make -C ccompiler clean
	make -C mcode clean
	make -C linker clean