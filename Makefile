# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	Makefile
# @brief  	ThreadV CMake build wrapper
# @authors  Alexey Khomich <reosdev@gmail.com>
#
BUILD ?= build
TOOLCHAIN ?= cmake/riscv32_gnu.cmake
EXAMPLE ?= pthreads
PLATFORM ?= rvvp-generic

CMAKE_FLAGS = -DCMAKE_TOOLCHAIN_FILE=$(TOOLCHAIN) -DTHREADV_EXAMPLE=$(EXAMPLE) -DTHREADV_TARGET_PLATFORM=$(PLATFORM)

.PHONY: all clean run dbg sanity test

all:
	cmake -B $(BUILD) $(CMAKE_FLAGS)
	cmake --build $(BUILD)

clean:
	rm -rf $(BUILD)

run:
	cmake -B $(BUILD) $(CMAKE_FLAGS)
	cmake --build $(BUILD) --target run

dbg:
	cmake -B $(BUILD) $(CMAKE_FLAGS)
	cmake --build $(BUILD) --target dbg

sanity:
	bash ./sanity.sh

test:
	$(MAKE) -C utest/kalloc run
