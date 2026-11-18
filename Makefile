# KMUTT ITS — build file
#   make        build the server  (kmutt-server, or kmutt-server.exe on Windows)
#   make run    build, then start it on http://localhost:8080
#   make test   build and run the formula tests
#   make clean  delete the built files (your data/ folder is kept)

CC       = gcc
CFLAGS  ?= -std=gnu11 -O2 -Wall -Wextra
SRC      = src/util.c src/sha256.c src/http.c src/flowlog.c src/db.c src/quiz.c src/gamify.c src/tracker.c \
           src/pages_layout.c src/pages_public.c src/pages_auth.c src/pages_test.c src/pages_dashboard.c \
           src/pages_focus.c src/pages_resources.c src/pages_admin.c src/main.c
LOGIC    = src/util.c src/sha256.c src/flowlog.c src/quiz.c src/gamify.c src/tracker.c

ifeq ($(OS),Windows_NT)
  EXE    = .exe
  LIBS   = -lws2_32
  CFLAGS += -D__USE_MINGW_ANSI_STDIO=1
else
  EXE    =
  LIBS   =
endif

SERVER   = kmutt-server$(EXE)
TESTS    = test-formulas$(EXE)

all: $(SERVER)

$(SERVER): $(SRC) src/*.h
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LIBS)

run: $(SERVER)
	./$(SERVER)

$(TESTS): tests/test_formulas.c $(LOGIC) src/*.h
	$(CC) $(CFLAGS) -o $@ tests/test_formulas.c $(LOGIC) $(LIBS)

test: $(TESTS)
	./$(TESTS)

clean:
	rm -f kmutt-server kmutt-server.exe test-formulas test-formulas.exe

.PHONY: all run test clean
