CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -g -Iinclude

COMMON  = src/token.c src/lexer.c src/ast.c src/parser.c \
          src/semantic.c src/tac.c src/engine.c

BUILD   = build
EXAMPLES = ../examples

.PHONY: all test clean

all: $(BUILD)/thermopath

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/thermopath: $(COMMON) src/main.c include/*.h | $(BUILD)
	$(CC) $(CFLAGS) $(COMMON) src/main.c -o $@

$(BUILD)/lexer_test: src/token.c src/lexer.c tests/lexer/test_lexer.c include/*.h | $(BUILD)
	$(CC) $(CFLAGS) src/token.c src/lexer.c tests/lexer/test_lexer.c -o $@

$(BUILD)/parser_test: $(COMMON) tests/parser/test_parser.c include/*.h | $(BUILD)
	$(CC) $(CFLAGS) $(COMMON) tests/parser/test_parser.c -o $@

test: $(BUILD)/thermopath $(BUILD)/lexer_test $(BUILD)/parser_test
	@echo "--- lexer test"
	@$(BUILD)/lexer_test $(EXAMPLES)/basic.thp > /dev/null && echo PASS
	@echo "--- parser test"
	@$(BUILD)/parser_test 2> /dev/null | tail -1
	@for name in basic downtown evening_stroll heatwave; do \
		echo "--- $$name.thp must compile"; \
		$(BUILD)/thermopath $(EXAMPLES)/$$name.thp > /dev/null && echo PASS || exit 1; \
	done
	@for name in errors syntax_error lexical_error; do \
		echo "--- $$name.thp must be rejected"; \
		! $(BUILD)/thermopath $(EXAMPLES)/$$name.thp > /dev/null 2>&1 && echo PASS || exit 1; \
	done
	@echo "--- expected recommendations"
	@$(BUILD)/thermopath $(EXAMPLES)/basic.thp | grep -q "Recommended route: RouteA" && \
	 $(BUILD)/thermopath $(EXAMPLES)/downtown.thp | grep -q "Recommended route: Riverside" && \
	 $(BUILD)/thermopath $(EXAMPLES)/evening_stroll.thp | grep -q "Recommended route: ViaGarden" && \
	 $(BUILD)/thermopath $(EXAMPLES)/heatwave.thp | grep -q "Fewest violations: RiverPath" && \
	 echo PASS

clean:
	rm -rf $(BUILD)
