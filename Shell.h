#pragma once

#include <iostream>
#include <map>
#include <memory>
#include <string>

#include "Commands.h"
#include "FileSystem.h"

// The command line: prints the prompt, reads a line, finds the command by its
// first word and runs it. Errors are reported and the loop continues.
class Shell {
public:
    explicit Shell(FileSystem& fs, std::istream& in = std::cin, std::ostream& out = std::cout);

    // Later phases register more commands here, e.g. registerCommand("git", ...).
    void registerCommand(const std::string& name, std::unique_ptr<Command> command);

    void run();

    // Runs one line. Returns false when the program should stop (`exit`).
    bool executeLine(const std::string& line);

private:
    void registerDefaultCommands();

    static constexpr const char* kPrompt = "$ ";

    FileSystem& fs_;
    std::istream& in_;
    std::ostream& out_;
    std::map<std::string, std::unique_ptr<Command>> commands_;
};
