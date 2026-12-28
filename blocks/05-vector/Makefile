CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g
LDLIBS   := -lgtest -lgtest_main -pthread

HEADERS  := $(wildcard *.hpp)

.PHONY: test tsan clean

# make       -> build with ASan + UBSan and run the tests
test: test_asan
	./test_asan $(ARGS)

# make tsan  -> build with TSan and run the tests (for concurrent blocks)
tsan: test_tsan
	./test_tsan $(ARGS)

test_asan: test.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined test.cpp $(LDLIBS) -o $@

test_tsan: test.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -O1 -fsanitize=thread test.cpp $(LDLIBS) -o $@

clean:
	rm -f test_asan test_tsan
