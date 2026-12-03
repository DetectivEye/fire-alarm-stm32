# PC üzerinde simülasyon testi
# Kullanım:  make -C test run

CC     ?= gcc
CFLAGS  = -std=gnu11 -Wall -Wextra -Werror -Imock -I../Core/Inc

SRCS = host_test.c \
       ../Core/Src/app.c \
       ../Core/Src/sensor.c \
       ../Core/Src/alarm.c \
       ../Core/Src/report.c \
       ../Core/Src/sim.c

host_test: $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $@

run: host_test
	./host_test

clean:
	rm -f host_test host_test.exe

.PHONY: run clean
