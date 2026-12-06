#include "Commands.h"

#include <vector>

#include "Exceptions.h"
#include "StringUtils.h"

namespace {

// Splits `args` into tokens and checks that exactly `expected` were given.
std::vector<std::string> parseArgs(const std::string& args, std::size_t expected,
                                   const std::string& usage) {
    std::vector<std::string> tokens = strutil::splitWhitespace(args);
    if (tokens.size() != expected) {
        throw CommandException("usage: " + usage);
    }
    return tokens;
}

}  // namespace

void PwdCommand::execute(CommandContext& ctx, const std::string& args) const {
    parseArgs(args, 0, "pwd");
    ctx.out << ctx.fs.pwd() << '\n';
}

void MkdirCommand::execute(CommandContext& ctx, const std::string& args) const {
    auto tokens = parseArgs(args, 1, "mkdir <DIRECTORY_NAME>");
    ctx.fs.mkdir(tokens[0]);
}

void CdCommand::execute(CommandContext& ctx, const std::string& args) const {
    auto tokens = parseArgs(args, 1, "cd <DIRECTORY_ADDRESS>");
    ctx.fs.cd(tokens[0]);
}

void LsCommand::execute(CommandContext& ctx, const std::string& args) const {
    parseArgs(args, 0, "ls");
    for (const std::string& name : ctx.fs.ls()) {
        ctx.out << name << '\n';
    }
}

void TouchCommand::execute(CommandContext& ctx, const std::string& args) const {
    auto tokens = parseArgs(args, 1, "touch <FILE_NAME>");
    ctx.fs.touch(tokens[0]);
}

void EchoCommand::execute(CommandContext& ctx, const std::string& args) const {
    const std::string usage =
        "echo \"<TEXT>\" > <FILE_NAME>  or  echo \"<TEXT>\" >> <FILE_NAME>";

    const std::string line = strutil::trim(args);
    if (line.empty() || line.front() != '"') {
        throw CommandException("usage: " + usage);
    }

    // The text is everything between the first and the LAST quote, so it may
    // contain spaces, '>' and even quote characters.
    const std::size_t closing = line.rfind('"');
    if (closing == 0) {
        throw CommandException("echo: missing closing quote");
    }
    const std::string text = line.substr(1, closing - 1);
    std::string rest = strutil::trim(line.substr(closing + 1));

    bool append = false;
    if (rest.compare(0, 2, ">>") == 0) {
        append = true;
        rest = rest.substr(2);
    } else if (!rest.empty() && rest.front() == '>') {
        rest = rest.substr(1);
    } else {
        throw CommandException("usage: " + usage);
    }

    const std::vector<std::string> names = strutil::splitWhitespace(rest);
    if (names.size() != 1) {
        throw CommandException("usage: " + usage);
    }

    if (append) {
        ctx.fs.append(names[0], text);
    } else {
        ctx.fs.write(names[0], text);
    }
}

void CatCommand::execute(CommandContext& ctx, const std::string& args) const {
    auto tokens = parseArgs(args, 1, "cat <FILE_NAME>");
    for (const std::string& line : ctx.fs.cat(tokens[0])) {
        ctx.out << line << '\n';
    }
}

void RmCommand::execute(CommandContext& ctx, const std::string& args) const {
    auto tokens = parseArgs(args, 1, "rm <FILE_NAME>");
    ctx.fs.rm(tokens[0]);
}
