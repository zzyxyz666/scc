all: ccompiler

run: ccompiler
	./ccompiler test.c flat.bin

ccompiler: frontend
	gcc -g rv32ima_codegen.c ../../middleend/ir.c -L../../frontend -lfrontend -o ccompiler

frontend:
	make -C ../../frontend

clean:
	rm -f ccompiler flat.bin