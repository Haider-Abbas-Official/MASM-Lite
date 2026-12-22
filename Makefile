WINCC ?= x86_64-w64-mingw32-gcc
WINDRES ?= x86_64-w64-mingw32-windres
PYTHON ?= python3

.PHONY: all test
all: MASM\ Lite.exe

app.ico: icon.py
	$(PYTHON) icon.py

app.o: app.rc app.ico
	$(WINDRES) --preprocessor=$(WINCC) --preprocessor-arg=-E --preprocessor-arg=-xc app.rc -O coff -o app.o

MASM\ Lite.exe: studio.c paint.h syntax.h rails.h railmath.h app.o
	$(WINCC) -Wall -Os -mwindows -s studio.c app.o -o "MASM Lite.exe" -lcomdlg32 -lgdi32 -lole32

test:
	$(CC) -I. tests/test.c -o syntax-test.exe
	$(CC) -I. tests/railtest.c -o rails-test.exe
	./syntax-test.exe
	./rails-test.exe
