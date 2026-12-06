#include <sstream>
#include <string>

#include "FileSystem.h"
#include "Shell.h"
#include "TestFramework.h"

namespace {

// Runs a whole session and returns everything the shell printed.
std::string runShell(const std::string& input, FileSystem& fs) {
    std::istringstream in(input);
    std::ostringstream out;
    Shell shell(fs, in, out);
    shell.run();
    return out.str();
}

std::string runShell(const std::string& input) {
    FileSystem fs;
    return runShell(input, fs);
}

std::size_t count(const std::string& text, const std::string& part) {
    std::size_t result = 0;
    for (std::size_t pos = text.find(part); pos != std::string::npos;
         pos = text.find(part, pos + part.size())) {
        ++result;
    }
    return result;
}

}  // namespace

TEST(Shell, PrintsPromptBeforeEveryCommand) {
    ASSERT_EQ("$ /\n$ ", runShell("pwd\nexit\n"));
}

TEST(Shell, StopsAtEndOfInput) {
    ASSERT_EQ("$ /\n$ ", runShell("pwd\n"));
}

TEST(Shell, ExitStopsTheProgram) {
    ASSERT_EQ("$ ", runShell("exit\npwd\n"));
}

TEST(Shell, IgnoresEmptyLines) {
    ASSERT_EQ("$ $ $ /\n$ ", runShell("\n   \npwd\n"));
}

TEST(Shell, AcceptsWindowsLineEndings) {
    ASSERT_EQ("$ $ $ /a\n$ ", runShell("mkdir a\r\ncd a\r\npwd\r\n"));
}

TEST(Shell, FullSession) {
    const std::string input =
        "mkdir a\n"
        "cd a\n"
        "pwd\n"
        "touch f.txt\n"
        "echo \"hello world\" > f.txt\n"
        "echo \"second\" >> f.txt\n"
        "cat f.txt\n"
        "ls\n"
        "cd ..\n"
        "ls\n"
        "exit\n";
    const std::string expected =
        "$ $ $ /a\n"
        "$ $ $ $ hello world\nsecond\n"
        "$ f.txt\n"
        "$ $ a\n"
        "$ ";
    ASSERT_EQ(expected, runShell(input));
}

TEST(Shell, ErrorsAreReportedAndTheShellContinues) {
    ASSERT_EQ("$ Error: cat: 'missing': no such file or directory\n$ /\n$ ",
              runShell("cat missing\npwd\n"));
}

TEST(Shell, UnknownCommand) {
    ASSERT_EQ("$ Error: unknown command 'foo'\n$ ", runShell("foo\n"));
}

TEST(Shell, FailedCdKeepsTheCurrentDirectory) {
    ASSERT_EQ("$ $ $ Error: cd: 'zzz': no such file or directory\n$ /a\n$ ",
              runShell("mkdir a\ncd a\ncd zzz\npwd\n"));
}

TEST(Shell, LsOfEmptyDirectoryPrintsNothing) {
    ASSERT_EQ("$ $ ", runShell("ls\n"));
}

TEST(Shell, CatOfEmptyFilePrintsNothing) {
    ASSERT_EQ("$ $ $ ", runShell("touch f\ncat f\n"));
}

TEST(Shell, EchoKeepsSpacesAndSymbolsInTheText) {
    ASSERT_EQ("$ $ a > b  c\n$ ", runShell("echo \"a > b  c\" > f\ncat f\n"));
}

TEST(Shell, EchoAppendAndOverwrite) {
    const std::string input =
        "echo \"one\" > f\n"
        "echo \"two\" >> f\n"
        "cat f\n"
        "echo \"three\" > f\n"
        "cat f\n";
    ASSERT_EQ("$ $ $ one\ntwo\n$ $ three\n$ ", runShell(input));
}

TEST(Shell, MalformedEchoIsAnErrorAndCreatesNothing) {
    FileSystem fs;
    const std::string output = runShell(
        "echo hello > f\n"
        "echo \"hello\n"
        "echo \"x\" f\n"
        "echo \"x\" >\n"
        "echo \"x\" > a b\n",
        fs);
    ASSERT_EQ(5u, count(output, "Error:"));
    ASSERT_TRUE(fs.ls().empty());
}

TEST(Shell, WrongArgumentCountIsAnError) {
    const std::string output = runShell(
        "ls extra\n"
        "pwd x\n"
        "cd\n"
        "mkdir a b\n"
        "cat\n"
        "rm\n"
        "touch\n");
    ASSERT_EQ(7u, count(output, "Error: usage:"));
}

TEST(Shell, OnlyCdAcceptsMultiLevelPaths) {
    const std::string output = runShell(
        "mkdir a\n"
        "cd a\n"
        "touch f\n"
        "cd /\n"
        "cat a/f\n"
        "rm a/f\n"
        "touch a/g\n"
        "mkdir x/y\n"
        "cd a/\n"
        "pwd\n");
    ASSERT_EQ(4u, count(output, "Error:"));
    ASSERT_TRUE(output.find("/a\n") != std::string::npos);
}

TEST(Shell, ErrorsOfDirectoryOperations) {
    FileSystem fs;
    const std::string output = runShell(
        "mkdir d\n"
        "mkdir d\n"
        "cat d\n"
        "rm d\n"
        "touch d\n"
        "echo \"x\" > d\n"
        "cd missing\n",
        fs);
    ASSERT_EQ(6u, count(output, "Error:"));
    ASSERT_TRUE(fs.exists("d"));
    ASSERT_EQ(1u, fs.ls().size());
}
