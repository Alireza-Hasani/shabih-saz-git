#pragma once

#include <ostream>
#include <string>

#include "FileSystem.h"

// Everything a command needs to run. Later phases can add the repository here.
struct CommandContext {
    FileSystem& fs;
    std::ostream& out;
};

// Base class of all commands (Command pattern).
// `args` is the raw text after the command name, already trimmed.
class Command {
public:
    virtual ~Command() = default;
    virtual void execute(CommandContext& ctx, const std::string& args) const = 0;
};

class PwdCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class MkdirCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class CdCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class LsCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class TouchCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

// echo "<TEXT>" > <FILE_NAME>   and   echo "<TEXT>" >> <FILE_NAME>
class EchoCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class CatCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};

class RmCommand : public Command {
public:
    void execute(CommandContext& ctx, const std::string& args) const override;
};
