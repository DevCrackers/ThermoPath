.PHONY: all test clean run example examples list-examples

# Example to run with "make example"; change it with NAME=downtown
NAME ?= basic

all:
	$(MAKE) -C compiler

test:
	$(MAKE) -C compiler test

run: all
	node server/server.js

# Run one example:  make example NAME=downtown
example: all
	@if [ ! -f examples/$(NAME).thp ]; then \
		echo "No example called '$(NAME)'. Run 'make list-examples' to see them."; \
		exit 1; \
	fi
	-./compiler/build/thermopath examples/$(NAME).thp

# Run every example, one after another. Examples with errors on purpose
# stop early; that is expected and does not stop this target.
examples: all
	@for file in examples/*.thp; do \
		echo; \
		echo "################ $$file"; \
		head -1 $$file; \
		./compiler/build/thermopath $$file 2>&1 | sed -n '/EVALUATION/,$$p;/error/p;/Warning/p;/stopped/p'; \
	done

# Show the example names and what each one demonstrates
list-examples:
	@for file in examples/*.thp; do \
		printf '%-16s %s\n' "$$(basename $$file .thp)" "$$(head -1 $$file | sed 's|^// *||')"; \
	done

clean:
	$(MAKE) -C compiler clean
