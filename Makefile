.PHONY: all test clean run

all:
	$(MAKE) -C compiler

test:
	$(MAKE) -C compiler test

run: all
	node server/server.js

clean:
	$(MAKE) -C compiler clean
