# 兼容旧习惯，实际构建规则统一由 CMake 管理。
.DEFAULT_GOAL := all

.PHONY: all build fs clean help

all:
	cmake -S . -B build
	cmake --build build -j

build:
	cmake -S . -B build
	cmake --build build --target build -j

fs:
	cmake -S . -B build
	cmake --build build --target fs -j

clean:
	cmake --build build --target clean

help:
	cmake --build build --target minux-help
