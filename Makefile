CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

# Sources
UTILS_SRCS = src/utils/StringUtils.cpp src/utils/FileSystem.cpp src/utils/KmpSearch.cpp src/utils/EditDistance.cpp
PARSER_SRCS = src/parser/CodeParser.cpp
INDEX_SRCS = src/index/InvertedIndex.cpp src/index/Trie.cpp
SEARCH_SRCS = src/search/Ranker.cpp src/search/SearchEngine.cpp
HISTORY_SRCS = src/history/SearchHistory.cpp
TEST_SRCS = tests/test_runner.cpp tests/test_utils.cpp tests/test_parser.cpp tests/test_index.cpp tests/test_trie.cpp tests/test_search.cpp tests/test_history.cpp

# Objects
UTILS_OBJS = $(UTILS_SRCS:.cpp=.o)
PARSER_OBJS = $(PARSER_SRCS:.cpp=.o)
INDEX_OBJS = $(INDEX_SRCS:.cpp=.o)
SEARCH_OBJS = $(SEARCH_SRCS:.cpp=.o)
HISTORY_OBJS = $(HISTORY_SRCS:.cpp=.o)
TEST_OBJS = $(TEST_SRCS:.cpp=.o)

ALL_OBJS = $(UTILS_OBJS) $(PARSER_OBJS) $(INDEX_OBJS) $(SEARCH_OBJS) $(HISTORY_OBJS)

all: test_runner smart_search benchmark_runner

test_runner: $(ALL_OBJS) $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o test_runner.exe $(ALL_OBJS) $(TEST_OBJS)

smart_search: $(ALL_OBJS) src/main.o
	$(CXX) $(CXXFLAGS) -o smart_search.exe $(ALL_OBJS) src/main.o -lpsapi

benchmark_runner: $(ALL_OBJS) benchmarks/benchmark_runner.o
	$(CXX) $(CXXFLAGS) -o benchmark_runner.exe $(ALL_OBJS) benchmarks/benchmark_runner.o -lpsapi

src/main.o: src/main.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

benchmarks/benchmark_runner.o: benchmarks/benchmark_runner.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/utils/%.o: src/utils/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/parser/%.o: src/parser/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/index/%.o: src/index/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/search/%.o: src/search/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/history/%.o: src/history/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

tests/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del /f /q src\*.o src\utils\*.o src\parser\*.o src\index\*.o src\search\*.o src\history\*.o tests\*.o benchmarks\*.o test_runner.exe smart_search.exe benchmark_runner.exe 2>nul || exit 0
