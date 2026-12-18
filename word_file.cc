#include "word_file.h"
#include <limits>

WordFile WordFile::Read(std::ifstream& in) {
  WordFile w;
  // read in the word
  if (!std::getline(in, w.word))
    throw std::runtime_error("Failure to read word");
  // read in the pages
  int pages;
  if (!(in >> pages))
    throw std::runtime_error("Failure to read number of pages");
  in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  w.indices.clear();
  // read in and populate indices
  for (int i = 0; i < pages; i++) {
    std::string line;
    if (!std::getline(in, line))
      throw std::runtime_error("Failure to read page index");
    // Convert line to number
    long idx = std::stol(line);
    w.indices.push_back(idx);
  }
   return w;
}

void WordFile::Write(std::ofstream& out) const {
  // output word
  out << word << std::endl;
  // output number of pages
  out << indices.size() << std::endl;
  // output indices
  for (unsigned i = 0; i < indices.size(); i++) {
    out << indices[i] << std::endl;
  }
}