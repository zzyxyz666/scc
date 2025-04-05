CC = gcc
AR = ar
CFLAGS = -g -Wall -I../..
MODULES = . riscv32

EXCLUDE = test*.c
SRCS = $(filter-out $(EXCLUDE), $(wildcard $(addsuffix /*.c,$(MODULES))))
OBJS = $(SRCS:.c=.o)

libmc.a: $(OBJS)
	$(AR) rcs $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f libmc.a $(OBJS)
