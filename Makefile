SRC= ticketToRide.c codingGameServer.c main.c
OBJ= $(SRC:.c=.o)
COMPILE = gcc -Wall -g -c $<

all: T2RBot
	mkdir -p bin/
	mv *.o T2RBot bin/

T2RBot: $(OBJ)
	gcc -Wall -g -o $@ $^

%.o: %.c
	$(COMPILE)

.PHONY: clean mrproper run

run:
	./bin/T2RBot
clean:
	rm -rf ./bin/*.o

mrproper: clean
	rm -rf ./bin/T2RBot
