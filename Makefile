NASM = nasm
CC = gcc
CLANG = clang
LD = ld
AR = ar

NASMFLAGS = -f elf64
CFLAGS = -Wall -Wextra -Werror -O0 -g
LDFLAGS = -static -no-pie -e _start

BUILD = part1/build
SRC = part1/src
TESTS = part1/tests

P2_BUILD = part2/build
P2_SRC = part2/src
P2_TESTS = part2/tests
P2_INC = part2/include
P2_CFLAGS = -std=gnu11 -Wall -Wextra -Werror -O2 -g
P2_SANFLAGS = -std=gnu11 -Wall -Wextra -Werror -O1 -g \
              -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all test check clean clean-measurements \
        part2-all part2-test part2-sanitize part2-shared \
        part2-compiler-check part2-bad-constraint part2-benchmark part2-clean

# ============================================================
# Общая сборка
# ============================================================

all: $(BUILD)/program $(BUILD)/program_test \
     $(BUILD)/abi_test part2-all

# ============================================================
# Часть 1
# ============================================================

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/solve_mod.o: $(SRC)/solve_mod.asm | $(BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(BUILD)/program.o: $(SRC)/program.asm | $(BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(BUILD)/program: $(BUILD)/program.o $(BUILD)/solve_mod.o
	$(LD) $(LDFLAGS) $^ -o $@

$(BUILD)/program_test.o: $(SRC)/program.asm | $(BUILD)
	$(NASM) -DSELFTEST=1 $(NASMFLAGS) $< -o $@

$(BUILD)/program_test: $(BUILD)/program_test.o $(BUILD)/solve_mod.o
	$(LD) $(LDFLAGS) $^ -o $@

$(BUILD)/abi_check.o: $(SRC)/abi_check.asm | $(BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(BUILD)/abi_test: $(SRC)/abi_test.c $(BUILD)/abi_check.o $(BUILD)/solve_mod.o
	$(CC) $(CFLAGS) -no-pie $^ -o $@

# ============================================================
# Часть 2: объектные файлы и библиотеки
# ============================================================

$(P2_BUILD):
	mkdir -p $(P2_BUILD)

$(P2_BUILD)/matrix_asm.o: $(P2_SRC)/matrix_asm.asm | $(P2_BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(P2_BUILD)/matrix_ref.o: $(P2_SRC)/matrix_ref.c $(P2_INC)/matrix.h | $(P2_BUILD)
	$(CC) $(P2_CFLAGS) -I$(P2_INC) -c $< -o $@

$(P2_BUILD)/matrix_inline.o: $(P2_SRC)/matrix_inline.c $(P2_INC)/matrix.h | $(P2_BUILD)
	$(CC) $(P2_CFLAGS) -I$(P2_INC) -c $< -o $@

$(P2_BUILD)/matrix_cli: $(P2_SRC)/main.c $(P2_INC)/matrix.h $(P2_INC)/prng.h \
                       $(P2_BUILD)/matrix_ref.o \
                       $(P2_BUILD)/matrix_inline.o \
                       $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $(P2_SRC)/main.c \
		$(P2_BUILD)/matrix_ref.o \
		$(P2_BUILD)/matrix_inline.o \
		$(P2_BUILD)/matrix_asm.o -o $@

$(P2_BUILD)/abi_matrix_check.o: $(P2_TESTS)/abi_matrix_check.asm | $(P2_BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(P2_BUILD)/hostile_callback.o: $(P2_TESTS)/hostile_callback.asm | $(P2_BUILD)
	$(NASM) $(NASMFLAGS) $< -o $@

$(P2_BUILD)/libmatrix_asm.a: $(P2_BUILD)/matrix_asm.o
	$(AR) rcs $@ $^

$(P2_BUILD)/libmatrix_asm.so: $(P2_BUILD)/matrix_asm.o
	$(CC) -shared -Wl,-z,defs -Wl,-z,text -Wl,-z,now -o $@ $^

# ============================================================
# Часть 2: тестовые программы
# ============================================================

$(P2_BUILD)/test_ref: $(P2_TESTS)/test_ref.c $(P2_BUILD)/matrix_ref.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_all: $(P2_TESTS)/test_asm.c \
                      $(P2_BUILD)/matrix_ref.o \
                      $(P2_BUILD)/matrix_inline.o \
                      $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_random: $(P2_TESTS)/test_random.c \
                         $(P2_BUILD)/matrix_ref.o \
                         $(P2_BUILD)/matrix_inline.o \
                         $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_abi: $(P2_TESTS)/test_abi.c \
                      $(P2_BUILD)/abi_matrix_check.o \
                      $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_hostile: $(P2_TESTS)/test_hostile.c \
                          $(P2_BUILD)/matrix_ref.o \
                          $(P2_BUILD)/matrix_asm.o \
                          $(P2_BUILD)/hostile_callback.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_guard: $(P2_TESTS)/test_guard.c \
                        $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $^ -o $@

# Статическая библиотека

$(P2_BUILD)/test_static: $(P2_TESTS)/test_asm.c \
                         $(P2_BUILD)/matrix_ref.o \
                         $(P2_BUILD)/matrix_inline.o \
                         $(P2_BUILD)/libmatrix_asm.a
	$(CC) $(P2_CFLAGS) -I$(P2_INC) \
		$(P2_TESTS)/test_asm.c \
		$(P2_BUILD)/matrix_ref.o \
		$(P2_BUILD)/matrix_inline.o \
		$(P2_BUILD)/libmatrix_asm.a -o $@

# Динамическая библиотека: lazy binding

$(P2_BUILD)/test_shared_lazy: $(P2_TESTS)/test_asm.c \
                              $(P2_BUILD)/matrix_ref.o \
                              $(P2_BUILD)/matrix_inline.o \
                              $(P2_BUILD)/libmatrix_asm.so
	$(CC) $(P2_CFLAGS) -I$(P2_INC) \
		$(P2_TESTS)/test_asm.c \
		$(P2_BUILD)/matrix_ref.o \
		$(P2_BUILD)/matrix_inline.o \
		-L$(P2_BUILD) -lmatrix_asm \
		-Wl,-rpath,'$$ORIGIN' -Wl,-z,lazy -o $@

# Динамическая библиотека: eager binding

$(P2_BUILD)/test_shared_now: $(P2_TESTS)/test_asm.c \
                             $(P2_BUILD)/matrix_ref.o \
                             $(P2_BUILD)/matrix_inline.o \
                             $(P2_BUILD)/libmatrix_asm.so
	$(CC) $(P2_CFLAGS) -I$(P2_INC) \
		$(P2_TESTS)/test_asm.c \
		$(P2_BUILD)/matrix_ref.o \
		$(P2_BUILD)/matrix_inline.o \
		-L$(P2_BUILD) -lmatrix_asm \
		-Wl,-rpath,'$$ORIGIN' -Wl,-z,now -o $@

# ============================================================
# Запуск тестов
# ============================================================

part2-all: $(P2_BUILD)/libmatrix_asm.a \
           $(P2_BUILD)/libmatrix_asm.so \
           $(P2_BUILD)/test_ref \
           $(P2_BUILD)/test_all \
           $(P2_BUILD)/test_random \
           $(P2_BUILD)/test_abi \
           $(P2_BUILD)/test_hostile \
           $(P2_BUILD)/test_guard \
           $(P2_BUILD)/test_static \
           $(P2_BUILD)/test_shared_lazy \
           $(P2_BUILD)/test_shared_now \
           $(P2_BUILD)/matrix_cli

part2-test: part2-all
	./$(P2_BUILD)/test_ref
	./$(P2_BUILD)/test_all
	./$(P2_BUILD)/test_random
	./$(P2_BUILD)/test_abi
	./$(P2_BUILD)/test_hostile
	./$(P2_BUILD)/test_guard
	./$(P2_BUILD)/test_static
	./$(P2_BUILD)/test_shared_lazy
	./$(P2_BUILD)/test_shared_now

# ============================================================
# AddressSanitizer и UndefinedBehaviorSanitizer
# ============================================================

$(P2_BUILD)/test_ref_san: $(P2_TESTS)/test_ref.c $(P2_SRC)/matrix_ref.c
	$(CC) $(P2_SANFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_all_san: $(P2_TESTS)/test_asm.c \
                          $(P2_SRC)/matrix_ref.c \
                          $(P2_SRC)/matrix_inline.c \
                          $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_SANFLAGS) -I$(P2_INC) $^ -o $@

$(P2_BUILD)/test_random_san: $(P2_TESTS)/test_random.c \
                             $(P2_SRC)/matrix_ref.c \
                             $(P2_SRC)/matrix_inline.c \
                             $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_SANFLAGS) -I$(P2_INC) $^ -o $@

part2-sanitize: $(P2_BUILD)/test_ref_san \
                $(P2_BUILD)/test_all_san \
                $(P2_BUILD)/test_random_san
	ASAN_OPTIONS=detect_leaks=1 ./$(P2_BUILD)/test_ref_san
	ASAN_OPTIONS=detect_leaks=1 ./$(P2_BUILD)/test_all_san
	ASAN_OPTIONS=detect_leaks=1 ./$(P2_BUILD)/test_random_san

# ============================================================
# Дополнительные проверки
# ============================================================

part2-shared: $(P2_BUILD)/test_shared_lazy $(P2_BUILD)/test_shared_now
	./$(P2_BUILD)/test_shared_lazy
	./$(P2_BUILD)/test_shared_now

part2-compiler-check: | $(P2_BUILD)
	$(CC) -std=gnu11 -Wall -Wextra -Werror -O0 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_gcc_O0.o
	$(CC) -std=gnu11 -Wall -Wextra -Werror -O1 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_gcc_O1.o
	$(CC) -std=gnu11 -Wall -Wextra -Werror -O2 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_gcc_O2.o
	$(CLANG) -std=gnu11 -Wall -Wextra -Werror -O0 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_clang_O0.o
	$(CLANG) -std=gnu11 -Wall -Wextra -Werror -O1 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_clang_O1.o
	$(CLANG) -std=gnu11 -Wall -Wextra -Werror -O2 -I$(P2_INC) -c $(P2_SRC)/matrix_inline.c -o $(P2_BUILD)/matrix_inline_clang_O2.o

part2-bad-constraint: | $(P2_BUILD)
	$(CC) -O2 $(P2_TESTS)/inline_bad_constraint.c -o $(P2_BUILD)/inline_bad_constraint_gcc
	$(CLANG) -O2 $(P2_TESTS)/inline_bad_constraint.c -o $(P2_BUILD)/inline_bad_constraint_clang
	./$(P2_BUILD)/inline_bad_constraint_gcc
	./$(P2_BUILD)/inline_bad_constraint_clang

# ============================================================
# Часть 1: тесты и внешняя проверка
# ============================================================

test: $(BUILD)/program_test $(BUILD)/abi_test part2-test
	./$(BUILD)/program_test
	./$(BUILD)/abi_test

check: $(BUILD)/program
	gdb -q -batch -x $(TESTS)/external_check.gdb ./$(BUILD)/program

$(P2_BUILD)/benchmark: $(P2_SRC)/benchmark.c \
                         $(P2_INC)/matrix.h $(P2_INC)/prng.h \
                         $(P2_BUILD)/matrix_ref.o \
                         $(P2_BUILD)/matrix_inline.o \
                         $(P2_BUILD)/matrix_asm.o
	$(CC) $(P2_CFLAGS) -I$(P2_INC) $(P2_SRC)/benchmark.c \
		$(P2_BUILD)/matrix_ref.o \
		$(P2_BUILD)/matrix_inline.o \
		$(P2_BUILD)/matrix_asm.o -o $@

part2-benchmark: $(P2_BUILD)/benchmark
	./$(P2_BUILD)/benchmark 256 100
	./$(P2_BUILD)/benchmark 2048 5

# ============================================================
# Очистка
# ============================================================

part2-clean:
	rm -f $(P2_BUILD)/*.o
	rm -f $(P2_BUILD)/*.a $(P2_BUILD)/*.so
	rm -f $(P2_BUILD)/test_ref $(P2_BUILD)/test_all
	rm -f $(P2_BUILD)/test_random $(P2_BUILD)/test_abi
	rm -f $(P2_BUILD)/test_hostile $(P2_BUILD)/test_guard
	rm -f $(P2_BUILD)/test_static $(P2_BUILD)/test_shared
	rm -f $(P2_BUILD)/test_shared_lazy $(P2_BUILD)/test_shared_now
	rm -f $(P2_BUILD)/matrix_cli
	rm -f $(P2_BUILD)/benchmark
	rm -f $(P2_BUILD)/test_ref_san $(P2_BUILD)/test_all_san
	rm -f $(P2_BUILD)/test_random_san
	rm -f $(P2_BUILD)/inline_bad_constraint_gcc
	rm -f $(P2_BUILD)/inline_bad_constraint_clang

	rm -f $(P2_BUILD)/test_gcc_O0 $(P2_BUILD)/test_gcc_O2
	rm -f $(P2_BUILD)/test_clang_O0 $(P2_BUILD)/test_clang_O2
	rm -f $(P2_BUILD)/check $(P2_BUILD)/check_layout $(P2_BUILD)/layout
clean: part2-clean
	rm -f $(BUILD)/*.o
	rm -f $(BUILD)/program $(BUILD)/program_test $(BUILD)/abi_test

clean-measurements:
	rm -f $(BUILD)/measure_base $(BUILD)/measure_mod
	rm -f $(BUILD)/measure_gcc $(BUILD)/measure_clang
	rm -f $(BUILD)/callgrind_*.out
	rm -f $(BUILD)/*.s
