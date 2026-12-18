#include "page_file.h"
#include <sstream>
#include <limits>

PageFile PageFile::Read(std::ifstream& in) {
  PageFile p;
  std::string line;
  if(!std::getline(in, p.url)) // read in the url
    throw std::runtime_error("Failure to read URL");
  if (!std::getline(in, line))  // read in the indices line
    throw std::runtime_error("Failure to read indices line");
  p.indices.clear();
  if (!line.empty()) {
    std::istringstream iss(line);
    long idx;
    while (iss >> idx)
      p.indices.push_back(idx);
  }
  // read in impact
  if (!(in >> p.impact))
    throw std::runtime_error("Failure to read impact");
  in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

  // initialize impact_temp for PageRank
  p.impact_temp = 0.0;
  return p;
}

void PageFile::Write(std::ofstream& out) const {
  out << url << std::endl; // write the page url
  // write outgoing links seperated by a space
  for (unsigned i = 0; i < indices.size(); i++) {
    if (i > 0)
      out << ' ';
    out << indices[i];
  }
  out << std::endl;
  out << impact << std::endl;
}