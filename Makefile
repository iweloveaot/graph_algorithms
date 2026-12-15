BUILD_DIR ?= build/ubuntu-tests

.PHONY: build test

build:
	cmake -S . -B "$(BUILD_DIR)" -DGRAPH_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
	cmake --build "$(BUILD_DIR)"

test: build
	ctest --test-dir "$(BUILD_DIR)" --verbose --output-on-failure
