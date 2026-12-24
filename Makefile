# 在电脑上跑测试，不需要板子
CFLAGS = -std=c11 -Wall -Wextra -Werror -O2 -g -fsanitize=address,undefined

# 小屋的玩法测试，需要 node
test-web:
	node tests/house_test.js
	node tests/trek_web_test.js

test: build/checkin_test build/growth_test build/trek_test build/brain_test build/face_test
	./build/checkin_test
	./build/growth_test
	./build/trek_test
	./build/brain_test
	./build/face_test

build/checkin_test: tests/checkin_test.c core/checkin.c core/checkin.h
	mkdir -p build
	$(CC) $(CFLAGS) -Icore tests/checkin_test.c core/checkin.c -o $@

build/growth_test: tests/growth_test.c core/growth.c core/growth.h core/checkin.c core/checkin.h
	mkdir -p build
	$(CC) $(CFLAGS) -Icore tests/growth_test.c core/growth.c core/checkin.c -o $@

build/trek_test: tests/trek_test.c core/trek.c core/trek.h core/growth.c core/growth.h core/checkin.c core/checkin.h
	mkdir -p build
	$(CC) $(CFLAGS) -Icore tests/trek_test.c core/trek.c core/growth.c core/checkin.c -o $@

build/brain_test: tests/brain_test.c core/brain.c core/brain.h core/checkin.c core/checkin.h face/cat_face.h
	mkdir -p build
	$(CC) $(CFLAGS) -Icore -Iface tests/brain_test.c core/brain.c core/checkin.c -lm -o $@

build/face_test: tests/face_test.c face/cat_face.c face/cat_moods.c face/cat_face.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iface tests/face_test.c face/cat_face.c face/cat_moods.c -lm -o $@

.PHONY: test
