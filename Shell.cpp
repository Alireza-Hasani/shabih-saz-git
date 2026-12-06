#include "Shell.h"

#include <exception>
#include <utility>

#include "Exceptions.h"
#include "StringUtils.h"

Shell::Shell(FileSystem& fs, std::istream& in, std::ostream& out)
    : fs_(fs), in_(in), out_(out) {
    registerDefaultCommands();
}

void Shell::registerCommand(const std::string& name, std::unique_ptr<Command> command) {
    commands_[name] = std::move(command);
}

void Shell::registerDefaultCommands() {
    registerCommand("pwd", std::make_unique<PwdCommand>());
    registerCommand("mkdir", std::make_unique<MkdirCommand>());
    registerCommand("cd", std::make_unique<CdCommand>());
    registerCommand("ls", std::make_unique<LsCommand>());
    registerCommand("touch", std::make_unique<TouchCommand>());
    registerCommand("echo", std::make_unique<EchoCommand>());
    registerCommand("cat", std::make_unique<CatCommand>());
    registerCommand("rm", std::make_unique<RmCommand>());
}

void Shell::run() {
    std::string line;
    while (true) {
        out_ << kPrompt << std::flush;
        if (!std::getline(in_, line)) {
            break;
        }
        if (!executeLine(line)) {
            break;
        }
    }
}

bool Shell::executeLine(const std::string& rawLine) {
    const std::string line = strutil::trim(rawLine);
    if (line.empty()) {
        return true;
    }

    const std::size_t space = line.find_first_of(" \t");
    const std::string name = line.substr(0, space);
    const std::string args =
        (space == std::string::npos) ? "" : strutil::trim(line.substr(space));

    if (name == "exit") {
        return false;
    }

    try {
        auto it = commands_.find(name);
        if (it == commands_.end()) {
            throw CommandException("unknown command '" + name + "'");
        }
        CommandContext ctx{fs_, out_};
        it->second->execute(ctx, args);
    } catch (const AppException& e) {
        out_ << "Error: " << e.what() << '\n';
    } catch (const std::exception& e) {
        out_ << "Error: unexpected failure: " << e.what() << '\n';
    }
    return true;
}
