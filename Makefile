SRC= ticketToRide.c clientAPI.c main.c dijkstra.c match.c turn_proc.c
OBJ= $(SRC:%.c=bin/%.o) 
COMPILE = gcc -Wall -Iheaders -I../tickettorideapi -Og -g -c $< -o $@

all: T2RBot
	mkdir -p bin/
	mv T2RBot bin/

T2RBot: $(OBJ)
	gcc -Wall -Iheaders -Og -g -o $@ $^

bin/%.o: src/%.c
	$(COMPILE)

.PHONY: clean mrproper run pull

pull:
	git -C ../tickettorideapi pull
run:
	./bin/T2RBot
clean:
	rm -rf ./bin/*.o
mrproper: clean
	rm -rf ./bin/T2RBot
help:
	 @echo pull     : git -C ../tickettorideapi pull
	 @echo run      : ./bin/T2RBot
	 @echo clean    : rm -rf ./bin/*.o
	 @echo mrproper : clean rm -rf ./bin/T2RBot
