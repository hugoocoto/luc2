OUT     = luc
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:%.c=$(BUILD)/%.o)
BUILD   = build
HEADERS = $(wildcard src/*.h)
CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -ggdb -Wno-error=infinite-recursion
LDFLAGS =
LDLIBS  =
CLANG_FORMAT = clang-format

.PHONY: all
all: $(OUT) run

.PHONY: run
run: $(OUT)
	./$(OUT)
	cat test.ssa
	@ qbe -o test.s test.ssa
	@ cc test.s -o test
	./test
	@ echo "status: $$?"

$(OUT): $(OBJ) 
	$(CC) $(LDFLAGS) $(OBJ) $(LDLIBS) -o $@

$(BUILD)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

format:
	$(CLANG_FORMAT) -i $(SRC) $(HEADERS)

check-format:
	$(CLANG_FORMAT) --dry-run -Werror $(SRC) $(HEADERS)

