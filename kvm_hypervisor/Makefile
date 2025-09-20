CC      := gcc
CFLAGS  := 
TARGET  := out/main
OBJS    := out/main.o out/debug_dump.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

out/main.o: main.c debug_dump.h | out
	$(CC) $(CFLAGS) -c main.c -o $@

out/debug_dump.o: debug_dump.c debug_dump.h | out
	$(CC) $(CFLAGS) -c debug_dump.c -o $@

out:
	mkdir -p out

clean:
	rm -rf out
