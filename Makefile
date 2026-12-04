# Testes no PC (o APK e gerado pelo GitHub Actions; ver HANDOFF.md)
CORE := $(wildcard core/*.c)
CF   := -O1 -g -std=gnu11 -Wall -Icore -fsanitize=address,undefined

.PHONY: host clean
host: build
	@for t in host/test_*.c; do n=$$(basename $$t .c); echo "== $$n"; \
	  gcc $(CF) $$t $(CORE) -lm -lpthread -o build/$$n && ./build/$$n build || exit 1; done
build:
	mkdir -p build
clean:
	rm -rf build
