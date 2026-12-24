# 在电脑上跑规则测试，不需要板子
test: build/checkin_test
	./build/checkin_test

build/checkin_test: tests/checkin_test.c core/checkin.c core/checkin.h
	mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Icore tests/checkin_test.c core/checkin.c -o $@

.PHONY: test
