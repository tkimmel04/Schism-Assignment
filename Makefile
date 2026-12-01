CFLAGS = -O2 -Wall -Wextra

schsim: main.c csv_io.c policies.c queue.c simulator.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f schsim
