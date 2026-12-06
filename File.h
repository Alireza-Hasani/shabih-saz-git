#pragma once

#include <string>
#include <vector>

#include "Node.h"

// A text file: its content is a list of lines.
class File : public Node {
public:
    File(std::string name, Directory* parent);

    bool isDirectory() const override;

    const std::vector<std::string>& getLines() const;
    void setLines(std::vector<std::string> lines);

    // Replace the whole content with a single line.
    void overwrite(const std::string& text);
    // Add a new line at the end of the file.
    void appendLine(const std::string& text);

    bool isEmpty() const;

private:
    std::vector<std::string> lines_;
};
