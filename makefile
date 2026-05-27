CC = gcc
FLAGS = -std=c11 -Wall -g -pthread -O3
LDLIBS = -pthread -lm

EXEC = msf.out

all:$(EXEC)

%.out: %.o libfinale.a
	$(CC) $(FLAGS) -o $@ $^ $(LDLIBS) && rm -f *.o *.a

libfinale.a: mialib.o prodconsfunction.o grafofunction.o
	ar rcs $@ $^

%.o: %.c %.h
	$(CC) $(FLAGS) -c $< -o $@
