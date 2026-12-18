# variables
CXX:= g++
CXXFLAGS := -Wall -Werror -std=c++17

all:  collect rank search

collect: collect.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc
	$(CXX) $(CXXFLAGS) collect.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc -o collect
rank: rank.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc
	$(CXX) $(CXXFLAGS) rank.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc -o rank
search: search.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc
	$(CXX) $(CXXFLAGS) search.cc my_search_engine.cc simple_browser.cc page_file.cc word_file.cc -o search

# clean command
clean: 
	rm -f collect rank search
.PHONY: all clean