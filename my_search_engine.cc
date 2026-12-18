
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>
#include "my_search_engine.h"
#include "search_engine.h"

long MySearchEngine::IndexPage(const std::string& url) {
    // create new file from page disk
    long index = page_disk_.NewFile();
    PageFile page(url);
    // store the pagefile
    page_disk_.Put(index, page);
    index_of_url_.Put(url, index);
    return index;
}

long MySearchEngine::IndexWord(const std::string& word) {
    // create new file from word disk
    long index = word_disk_.NewFile();
    WordFile w(word);
    // store the word file
    word_disk_.Put(index, w);
    index_of_word_[word] = index;
    return index;
}

void MySearchEngine::Collect(const std::vector<std::string>& starting_urls) {
    std::queue<long> idxs; // create BFS queue
    for (size_t i = 0; i < starting_urls.size(); i++) {
        const std::string& url = starting_urls[i];
        long index;
        // index page only if it hasn't been indexed yet
        if (index_of_url_.ContainsKey(url)) {
            index = index_of_url_.Get(url);
        } else {
            index = IndexPage(url);
        }
        idxs.push(index);
    }
    // process pages in BFS order
    while (!idxs.empty()) {
        long curr_idx = idxs.front();
        idxs.pop();
        // check page exists in storage
        if (page_disk_.Contains(curr_idx)) {
            PageFile curr_page = page_disk_.Get(curr_idx);
            
            // load page content
            if (browser_.LoadPage(curr_page.url)) {
                std::unordered_set<std::string> urls;
                std::unordered_set<std::string> words;
                std::vector<std::string> browser_urls = browser_.GetURLs();
                // process outgoing links
                for (size_t i = 0; i < browser_urls.size(); i++) {
                    const std::string& url = browser_urls[i];
                    if (urls.count(url) == 0) {  // skip duplicate links on the same page
                        urls.insert(url);
                        
                    long link_idx = 0;
                        if (index_of_url_.ContainsKey(url)) {
                            link_idx = index_of_url_.Get(url);
                        } else {
                            link_idx = IndexPage(url);
                            idxs.push(link_idx);  // add new page to BFS queue 
                        }
                        curr_page.indices.push_back(link_idx);  // store the outgoing link
                    }
                }
                page_disk_.Put(curr_idx, curr_page); // save the updated page
                
                std::vector<std::string> browser_words = browser_.GetWords();
                // process the words on the page
                for (size_t i = 0; i < browser_words.size(); i++) {
                    const std::string& word = browser_words[i];
                    if (words.count(word) == 0) {
                        words.insert(word);

                        long word_idx = 0;
                        if (index_of_word_.count(word) == 0) {  // skip duplicate words on the same page
                            word_idx = IndexWord(word);
                        } else {
                            word_idx = index_of_word_[word];
                        }
                        WordFile w = word_disk_.Get(word_idx);
                        // associate page with word
                        w.indices.push_back(curr_idx);
                        word_disk_.Put(word_idx, w);
                    }
                }
            }
        }
    }
}

void MySearchEngine::Rank() {
    std::vector<long> page_indices = page_disk_.GetIndices();
    // initialize impact and impact_temp for each page
    for (unsigned idx = 0; idx < page_indices.size(); idx++) {
        PageFile p = page_disk_.Get(page_indices[idx]);
        p.impact = 1.0;
        p.impact_temp = 0.0;
        page_disk_.Put(page_indices[idx], p);
    }
    // iterate 20 times
    for (int iter = 0; iter < 20; iter++) {
        double zero_link_impact = 0.0;
        // sum the dead-end impacts
        for (unsigned idx = 0; idx < page_indices.size(); idx++) {
            PageFile p = page_disk_.Get(page_indices[idx]);
            if (p.indices.empty()) {
                zero_link_impact += p.impact;
            }
        }
        zero_link_impact /= page_indices.size();
        // distribute impacts
        for (unsigned idx = 0; idx < page_indices.size(); idx++) {
            PageFile p = page_disk_.Get(page_indices[idx]);
            if (!p.indices.empty()) {
                double share = p.impact / p.indices.size();
                for (unsigned j = 0; j < p.indices.size(); j++) {
                    PageFile linked_p = page_disk_.Get(p.indices[j]);
                    linked_p.impact_temp += share;
                    page_disk_.Put(p.indices[j], linked_p);
                }
            }
        }
        // update impact values for next iteration
        for (unsigned idx = 0; idx < page_indices.size(); idx++) {
            PageFile p = page_disk_.Get(page_indices[idx]);
            p.impact = p.impact_temp + zero_link_impact;
            p.impact_temp = 0.0;
            page_disk_.Put(page_indices[idx], p);
        }
    }
}

bool MySearchEngine::AllEqual(const std::vector<long>& vec) const {
    for (unsigned i = 1; i < vec.size(); i++) {
        if (vec[i] != vec[0]) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> MySearchEngine::Search(const std::vector<std::string>& search_words, int num_results) {
    std::vector<std::string> searches;
    if (num_results == 0 || search_words.empty()) {
        return searches;
    }
    std::vector<std::vector<long>> page_indices;

    for (unsigned i = 0; i < search_words.size(); i++) {
        const std::string& word = search_words[i];
        std::unordered_map<std::string, long>::iterator it = index_of_word_.find(word);
        if (it == index_of_word_.end()) {
            // Word not found, so no pages contain all words
            return {};
        }
        long word_idx = it->second;
        WordFile w = word_disk_.Get(word_idx);
        if (w.indices.empty()) {
            // No pages contain this word
            return {};
        }
        page_indices.push_back(w.indices);
    }

    std::vector<size_t> positions(page_indices.size(), 0);
    struct Search_Result {
        long page_index;
        double impact;
        bool operator<(const Search_Result& other) const {
            return impact > other.impact; // min-heap logic
        }
    };
    std::priority_queue<Search_Result> top_results;
    bool loop = true;
    // merge loop to find pages in all lists
    while (loop) {
        // Check if any pointer reached the end
        bool done = false;
        for (size_t i = 0; i < page_indices.size(); i++) {
            if (positions[i] >= page_indices[i].size()) {
                done = true;
            }
        }
        if (done) {
            loop = false;
        } else if (!done) {
            // Collect current page indices
            std::vector<long> current_indices;
            for (size_t i = 0; i < page_indices.size(); i++) {
                current_indices.push_back(page_indices[i][positions[i]]);
            }

            // Check if all current indices are equal
            if (AllEqual(current_indices)) {
                long page_idx = current_indices[0];

                // Fetch impact for this page
                PageFile pf = page_disk_.Get(page_idx);
                double impact = pf.impact;

                // Keep only top num_results
                if ((int)top_results.size() < num_results) {
                    top_results.push({page_idx, impact});
                } else if (impact > top_results.top().impact) {
                    top_results.pop();
                    top_results.push({page_idx, impact});
                }

                // Advance all pointers
                for (size_t i = 0; i < positions.size(); i++) {
                    positions[i]++;
                }
            } else {
                // Find the max current index
                long max_idx = current_indices[0];
                for (size_t i = 1; i < current_indices.size(); i++) {
                    if (current_indices[i] > max_idx) {
                        max_idx = current_indices[i];
                    }
                }
                // Advance pointers that are behind
                for (size_t i = 0; i < positions.size(); i++) {
                    while (positions[i] < page_indices[i].size() && page_indices[i][positions[i]] < max_idx) {
                        positions[i]++;
                    }
                }
            }
        }
    }
    // extract and return the search results in descending impact order
    std::vector<std::string> results;
    while (!top_results.empty()) {
        Search_Result res = top_results.top();
        top_results.pop();
        PageFile pf = page_disk_.Get(res.page_index);
        results.push_back(pf.url);
    }
    std::reverse(results.begin(), results.end()); // highest impact first
    return results;
}