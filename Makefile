# make        -> derler
# make run    -> ornek config ile calistirir
# make clean  -> derleme ciktilarini siler
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_DEFAULT_SOURCE -pthread -Isrc
LDFLAGS = -pthread

HEDEF  = simulasyon
KAYNAK = $(wildcard src/*.c) $(wildcard src/common/*.c)
NESNE  = $(KAYNAK:%.c=obj/%.o)
BASLIK = $(wildcard src/*.h) $(wildcard src/common/*.h)

all: $(HEDEF)

$(HEDEF): $(NESNE)
	$(CC) $(NESNE) -o $@ $(LDFLAGS)

obj/%.o: %.c $(BASLIK)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(HEDEF)
	./$(HEDEF) config.txt

clean:
	rm -rf obj $(HEDEF)

.PHONY: all run clean
