all:
	gcc flight.c -o flight
	gcc logger.c -o logger
	gcc main.c -o main

run:
	./main

clean:
	rm -f main flight logger
