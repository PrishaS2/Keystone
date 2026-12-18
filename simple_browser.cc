#include <iostream>
#include "simple_browser.h"
#include <cctype>
#include <algorithm>
#include <fstream>
#include <sstream>

std::string SimpleBrowser::NormalizeUrl(const std::string& url) {
    std::string str = url;
    // strip the http/https part off to identify domain and path
    if (str.substr(0,7) == "http://")
        str = str.substr(7);
    else if (str.substr(0,8) == "https://")
        str = str.substr(8);

    // find and store the domain and path
    unsigned int slash_pos = str.find('/');
     std::string domain;
     std::string path;
    if (slash_pos == std::string::npos) {
    domain = str;
    path = "";
    } else {
        domain = str.substr(0, slash_pos);
        path = str.substr(slash_pos);
    }
    // traverse and split domain
    int idx = 0;
    size_t dot_pos;
    std::vector<std::string> chunks;
    while ((dot_pos = domain.find('.',idx)) != std::string::npos) {
        chunks.push_back(domain.substr(idx, dot_pos - idx));
    idx = dot_pos + 1;
    }
    chunks.push_back(domain.substr(idx));
    // reverse the domain order and convert to lowercase
    std::string normal_url;
    for (int i = chunks.size()-1; i >= 0; i--) {
        std::string chunk = chunks[i];
    std::transform(chunk.begin(), chunk.end(), chunk.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    normal_url += chunk;
    if (i != 0)
        normal_url += '.';
    }
    std::transform(path.begin(), path.end(), path.begin(),
                [](unsigned char c){ return std::tolower(c); });
    normal_url += path;
    // remove any trailing slashes
    while (!normal_url.empty() && normal_url.back() == '/')
        normal_url.pop_back();
    return normal_url;   
}

bool SimpleBrowser::LoadPage(const std::string& url) {
    std::ifstream inFS(url);
    if (!inFS.is_open())  // safety check
        return false;
    // clear previous data
    words_.clear();
    urls_.clear();

    std::string line;
    std::string last;
    // read in file one line at a time
    while (std::getline(inFS,line)) {
        // look for href tags
        size_t pos = line.find("<a href=");
        if (pos != std::string::npos) {
            // extract the url inside quotes
            size_t start_link =  pos+9;
            size_t end_link = line.find('"', start_link);
            if (end_link != std::string::npos) {
                std::string link = line.substr(start_link, end_link-start_link);
                // normalize the url
                std::string normal_url = NormalizeUrl(link);
                urls_.push_back(normal_url);
            }
        }  // find the last line without html tag that contsins the key words
        bool html = (line.find('<') != std::string::npos);
        if (!line.empty() && !html) {
            last = line;
        }
    }    
    std::istringstream iss(last);
    std::string word;
// extract the key words
    while (iss >> word) {
        std::transform(word.begin(), word.end(), word.begin(),
                [](unsigned char c){ return std::tolower(c); });
        words_.push_back(word);     //store the key words
    }
    inFS.close();
    return true;
}
   
    

