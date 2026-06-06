PORT = 4242
MAX_CLIENTS = 10000
MAX_GROUPS = 2000
CFLAGS = -DPORT=$(PORT) -DMAX_CLIENTS=$(MAX_CLIENTS) -DMAX_GROUPS=$(MAX_GROUPS) -g -Wall

all: chatserver chatclient

chatserver: chatserver.o strops.o
	gcc ${CFLAGS} -o $@ $^

chatclient: chatclient.o strops.o
	gcc ${CFLAGS} -o $@ $^

%.o: %.c strops.h chat.h
	gcc ${CFLAGS} -c $<

clean:
	rm *.o chatserver chatclient