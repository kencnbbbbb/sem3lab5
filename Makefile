# make / make build — сборка; make run — запуск.
# make test — тесты логики; make test-gui — проверка ресурсов и отрисовки.
# make deps — зависимости; make clean — очистка; make help — все команды.
.DEFAULT_GOAL := build
CXX = c++
PKG_CONFIG ?= pkg-config
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
SANITIZERS ?= undefined
CPPFLAGS += -I.
SFML_FLAGS = $(shell $(PKG_CONFIG) --cflags sfml-graphics 2>/dev/null)
SFML_LIBS = $(shell $(PKG_CONFIG) --libs sfml-graphics 2>/dev/null)
CORE = cells.cpp board.cpp
HEADERS = cells.h board.h game.h
ifeq ($(shell uname -s),Darwin)
APP = build/Minesweeper.app/Contents/MacOS/minesweeper
endif

.PHONY: all build run test test-gui test-sanitize clean deps help check-deps
all: build
build: build/minesweeper $(APP)

check-deps:
	@command -v $(PKG_CONFIG) >/dev/null || { echo 'Установите зависимости: make deps'; exit 1; }
	@$(PKG_CONFIG) --atleast-version=3.0 sfml-graphics && \
	 ! $(PKG_CONFIG) --atleast-version=4.0 sfml-graphics || \
	 { echo 'Требуется SFML 3.x: make deps'; exit 1; }

build/.dir:
	mkdir -p build
	touch $@

build/minesweeper: main.cpp game.cpp $(CORE) $(HEADERS) | build/.dir check-deps
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SFML_FLAGS) main.cpp game.cpp $(CORE) -o $@ $(LDFLAGS) $(SFML_LIBS)

build/Minesweeper.app/Contents/MacOS/minesweeper: build/minesweeper Info.plist assets/NotoSans.ttf assets/OFL.txt assets/tiles.png
	mkdir -p build/Minesweeper.app/Contents/MacOS build/Minesweeper.app/Contents/Resources
	cp Info.plist build/Minesweeper.app/Contents/Info.plist
	cp -R assets build/Minesweeper.app/Contents/Resources/
	cp build/minesweeper $@

run: build
ifeq ($(shell uname -s),Darwin)
	open -W build/Minesweeper.app
else
	./build/minesweeper
endif

build/test_board: tests/test_board.cpp $(CORE) cells.h board.h | build/.dir
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/test_board.cpp $(CORE) -o $@ $(LDFLAGS)

test: build/test_board
	./build/test_board

build/test_gui: tests/test_gui.cpp $(CORE) cells.h board.h | build/.dir check-deps
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SFML_FLAGS) tests/test_gui.cpp $(CORE) -o $@ $(LDFLAGS) $(SFML_LIBS)

build/test_game: tests/test_game.cpp game.cpp $(CORE) $(HEADERS) | build/.dir check-deps
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SFML_FLAGS) tests/test_game.cpp game.cpp $(CORE) -o $@ $(LDFLAGS) $(SFML_LIBS)

test-gui: build/test_gui build/test_game
	./build/test_gui
	./build/test_game

test-sanitize: | build/.dir
	$(CXX) $(CPPFLAGS) -std=c++17 -O1 -g -Wall -Wextra -Wpedantic -fsanitize=$(SANITIZERS) -fno-sanitize-recover=all -fno-omit-frame-pointer tests/test_board.cpp $(CORE) -o build/test_sanitize
	./build/test_sanitize

deps:
	@if [ "$$(uname -s)" = Darwin ]; then \
	 command -v brew >/dev/null || { echo 'Установите Homebrew: https://brew.sh'; exit 1; }; \
	 HOMEBREW_NO_AUTO_UPDATE=1 HOMEBREW_NO_INSTALL_CLEANUP=1 brew install sfml pkgconf; \
	else echo 'Установите компилятор C++17, pkg-config и SFML 3.x средствами вашей ОС.'; exit 1; fi

clean:
	rm -rf build

help:
	@echo 'make / make build  — собрать C++17 / SFML 3.x'
	@echo 'make run           — запустить Сапёр'
	@echo 'make test          — проверить игровую логику без графики'
	@echo 'make test-gui      — проверить ресурсы, отрисовку и обработчики событий (нужна графическая сессия)'
	@echo 'make test-sanitize — тесты с UndefinedBehaviorSanitizer'
	@echo 'make deps          — установить SFML 3.x и pkg-config через Homebrew (macOS)'
	@echo 'make clean         — удалить каталог build'
	@echo 'Управление: ЛКМ — открыть; ПКМ/Ctrl+ЛКМ — флаг; R/F2 — новая игра; Esc — выход.'
	@echo 'Число мин: нажмите поле, удалите старое число Backspace, введите новое, нажмите Enter.'
	@echo 'Случайно и +/− меняют настройку; применить её можно кнопкой Новая игра.'
