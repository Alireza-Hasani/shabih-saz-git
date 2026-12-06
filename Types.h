#pragma once

#include <map>
#include <string>
#include <vector>

// A text file is a list of lines.
using FileContent = std::vector<std::string>;

// A set of files: root-relative path (e.g. "src/main.cpp") -> content.
// Used for commit snapshots, the staging area and the working tree view.
// std::map keeps paths sorted in ASCII order, which is the order status/ls need.
using Snapshot = std::map<std::string, FileContent>;
