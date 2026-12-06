#include "File.h"

#include <utility>

File::File(std::string name, Directory* parent)
    : Node(std::move(name), parent) {}

bool File::isDirectory() const {
    return false;
}

const std::vector<std::string>& File::getLines() const {
    return lines_;
}

void File::setLines(std::vector<std::string> lines) {
    lines_ = std::move(lines);
}

void File::overwrite(const std::string& text) {
    lines_.clear();
    lines_.push_back(text);
}

void File::appendLine(const std::string& text) {
    lines_.push_back(text);
}

bool File::isEmpty() const {
    return lines_.empty();
}
