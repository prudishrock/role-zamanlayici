CXX ?= g++
CXXFLAGS ?= -std=c++14 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined

test: build/test_schedule
	./$<

build/test_schedule: tests/test_schedule.cpp role-zamanlayici/Schedule.cpp role-zamanlayici/Schedule.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ tests/test_schedule.cpp role-zamanlayici/Schedule.cpp

clean:
	rm -rf build
.PHONY: test clean
