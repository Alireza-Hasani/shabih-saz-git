#pragma once

#include <stdexcept>
#include <string>

// Base class of every error the simulator reports to the user.
// The main loop should catch SimulatorError, print "Error: <what()>" and
// show the "$" prompt again. File-system / command-line errors written in
// other sections can derive from it as well.
class SimulatorError : public std::runtime_error {
public:
    explicit SimulatorError(const std::string& message) : std::runtime_error(message) {}
};

// Errors raised by the version control logic.
class GitError : public SimulatorError {
public:
    explicit GitError(const std::string& message) : SimulatorError(message) {}
};
