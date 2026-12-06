#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "FileSystem.h"
#include "TestFramework.h"

namespace {

using Names = std::vector<std::string>;

// Runs `action` and returns the exception of type Ex it throws.
template <typename Ex>
Ex capture(const std::function<void()>& action) {
    try {
        action();
    } catch (const Ex& error) {
        return error;
    }
    testing::fail(__FILE__, __LINE__, "the expected exception was not thrown");
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.compare(0, prefix.size(), prefix) == 0;
}

}  // namespace

// ---------- exception hierarchy ----------

TEST(Errors, FileSystemErrorsShareTheCommonBaseClasses) {
    FileSystem fs;
    ASSERT_THROWS(FileSystemException, fs.cat("missing"));
    ASSERT_THROWS(AppException, fs.cat("missing"));
    ASSERT_THROWS(std::runtime_error, fs.cat("missing"));
    ASSERT_THROWS(FileSystemException, fs.mkdir("a/b"));
    ASSERT_THROWS(FileSystemException, fs.cd("nothere"));
}

// ---------- NotFoundException ----------

TEST(Errors, CatOfMissingFile) {
    FileSystem fs;
    auto error = capture<NotFoundException>([&] { fs.cat("missing"); });
    ASSERT_EQ("cat", error.operation());
    ASSERT_EQ("missing", error.target());
    ASSERT_EQ("cat: 'missing': no such file or directory", std::string(error.what()));
}

TEST(Errors, RmOfMissingFile) {
    FileSystem fs;
    auto error = capture<NotFoundException>([&] { fs.rm("missing"); });
    ASSERT_EQ("rm: 'missing': no such file or directory", std::string(error.what()));
}

TEST(Errors, CdIntoMissingDirectory) {
    FileSystem fs;
    auto error = capture<NotFoundException>([&] { fs.cd("a/b"); });
    ASSERT_EQ("cd: 'a/b': no such file or directory", std::string(error.what()));
}

TEST(Errors, CatAndRmDoNotAcceptPaths) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.touch("f");
    fs.cd("/");
    ASSERT_THROWS(NotFoundException, fs.cat("a/f"));
    ASSERT_THROWS(NotFoundException, fs.rm("a/f"));
}

// ---------- AlreadyExistsException ----------

TEST(Errors, MkdirOfExistingDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    auto error = capture<AlreadyExistsException>([&] { fs.mkdir("a"); });
    ASSERT_EQ("mkdir: 'a': already exists", std::string(error.what()));
    ASSERT_EQ(1u, fs.ls().size());
}

TEST(Errors, MkdirWithTheNameOfAFile) {
    FileSystem fs;
    fs.touch("f.txt");
    ASSERT_THROWS(AlreadyExistsException, fs.mkdir("f.txt"));
}

// ---------- NotADirectoryException ----------

TEST(Errors, CdIntoFile) {
    FileSystem fs;
    fs.touch("f.txt");
    auto error = capture<NotADirectoryException>([&] { fs.cd("f.txt"); });
    ASSERT_EQ("cd: 'f.txt': not a directory", std::string(error.what()));
}

TEST(Errors, CdThroughAFile) {
    FileSystem fs;
    fs.touch("f.txt");
    ASSERT_THROWS(NotADirectoryException, fs.cd("f.txt/inner"));
    ASSERT_THROWS(NotADirectoryException, fs.cd("f.txt/.."));
}

// ---------- IsADirectoryException ----------

TEST(Errors, CatOfDirectory) {
    FileSystem fs;
    fs.mkdir("d");
    auto error = capture<IsADirectoryException>([&] { fs.cat("d"); });
    ASSERT_EQ("cat: 'd': is a directory", std::string(error.what()));
}

TEST(Errors, RmOfDirectory) {
    FileSystem fs;
    fs.mkdir("d");
    auto error = capture<IsADirectoryException>([&] { fs.rm("d"); });
    ASSERT_EQ("rm: 'd': is a directory", std::string(error.what()));
    ASSERT_TRUE(fs.exists("d"));
}

TEST(Errors, TouchOfDirectory) {
    FileSystem fs;
    fs.mkdir("d");
    auto error = capture<IsADirectoryException>([&] { fs.touch("d"); });
    ASSERT_EQ("touch: 'd': is a directory", std::string(error.what()));
}

TEST(Errors, EchoIntoDirectory) {
    FileSystem fs;
    fs.mkdir("d");
    auto overwrite = capture<IsADirectoryException>([&] { fs.write("d", "x"); });
    ASSERT_EQ("echo: 'd': is a directory", std::string(overwrite.what()));
    ASSERT_THROWS(IsADirectoryException, fs.append("d", "x"));
}

// ---------- InvalidNameException ----------

TEST(Errors, MkdirWithInvalidName) {
    FileSystem fs;
    auto error = capture<InvalidNameException>([&] { fs.mkdir("x/y"); });
    ASSERT_EQ("mkdir", error.operation());
    ASSERT_EQ("x/y", error.target());
    ASSERT_TRUE(startsWith(error.what(), "mkdir: 'x/y': invalid name"));
}

TEST(Errors, InvalidNamesAreRejectedByEveryCreatingCommand) {
    FileSystem fs;
    const Names badNames = {"", ".", "..", "a b", "a/b", "a\"b", "a*"};
    for (const std::string& name : badNames) {
        ASSERT_THROWS(InvalidNameException, fs.mkdir(name));
        ASSERT_THROWS(InvalidNameException, fs.touch(name));
        ASSERT_THROWS(InvalidNameException, fs.write(name, "x"));
        ASSERT_THROWS(InvalidNameException, fs.append(name, "x"));
    }
    ASSERT_TRUE(fs.ls().empty());
}

// ---------- failed operations change nothing ----------

TEST(Errors, FailedOperationsLeaveTheFileSystemUnchanged) {
    FileSystem fs;
    fs.mkdir("d");
    fs.write("f", "keep");
    const Names before = fs.ls();

    ASSERT_THROWS(AppException, fs.mkdir("d"));
    ASSERT_THROWS(AppException, fs.mkdir("f"));
    ASSERT_THROWS(AppException, fs.mkdir("x/y"));
    ASSERT_THROWS(AppException, fs.touch("d"));
    ASSERT_THROWS(AppException, fs.touch("bad name"));
    ASSERT_THROWS(AppException, fs.write("d", "x"));
    ASSERT_THROWS(AppException, fs.append("d", "x"));
    ASSERT_THROWS(AppException, fs.rm("d"));
    ASSERT_THROWS(AppException, fs.rm("zzz"));
    ASSERT_THROWS(AppException, fs.cat("zzz"));
    ASSERT_THROWS(AppException, fs.cd("zzz"));
    ASSERT_THROWS(AppException, fs.cd("f"));

    ASSERT_EQ(before, fs.ls());
    ASSERT_EQ(Names({"keep"}), fs.cat("f"));
    ASSERT_EQ("/", fs.pwd());
}

TEST(Errors, FileSystemStillWorksAfterAnError) {
    FileSystem fs;
    ASSERT_THROWS(NotFoundException, fs.cat("missing"));
    ASSERT_NO_THROW(fs.mkdir("a"));
    ASSERT_NO_THROW(fs.cd("a"));
    ASSERT_EQ("/a", fs.pwd());
}

// ---------- lower level errors ----------

TEST(Errors, DirectoryRejectsDuplicateChildren) {
    FileSystem fs;
    fs.root().addDirectory("a");
    auto error = capture<AlreadyExistsException>([&] { fs.root().addFile("a"); });
    ASSERT_EQ("'a': already exists", std::string(error.what()));
    ASSERT_THROWS(AlreadyExistsException, fs.root().addDirectory("a"));
}

TEST(Errors, DirectoryRemoveOfMissingChild) {
    FileSystem fs;
    auto error = capture<NotFoundException>([&] { fs.root().remove("zzz"); });
    ASSERT_EQ("'zzz': no such file or directory", std::string(error.what()));
}
