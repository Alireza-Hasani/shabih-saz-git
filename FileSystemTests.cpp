#include <string>
#include <vector>

#include "Exceptions.h"
#include "FileSystem.h"
#include "TestFramework.h"

namespace {
using Names = std::vector<std::string>;
}

// ---------- pwd / mkdir / ls ----------

TEST(FileSystem, StartsAtTheRoot) {
    FileSystem fs;
    ASSERT_EQ("/", fs.pwd());
    ASSERT_TRUE(fs.ls().empty());
}

TEST(FileSystem, MkdirCreatesDirectoryInCurrentDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    ASSERT_EQ(Names({"a"}), fs.ls());
    ASSERT_TRUE(fs.exists("a"));
    ASSERT_TRUE(fs.findNode("a")->isDirectory());
}

TEST(FileSystem, MkdirDoesNotChangeCurrentDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    ASSERT_EQ("/", fs.pwd());
}

TEST(FileSystem, LsIsSortedInAsciiOrder) {
    FileSystem fs;
    fs.mkdir("b");
    fs.mkdir("alpha");
    fs.mkdir("a");
    fs.mkdir("_u");
    fs.mkdir("Zed");
    ASSERT_EQ(Names({"Zed", "_u", "a", "alpha", "b"}), fs.ls());
}

TEST(FileSystem, LsListsFilesAndDirectoriesTogether) {
    FileSystem fs;
    fs.touch("f.txt");
    fs.mkdir("d");
    ASSERT_EQ(Names({"d", "f.txt"}), fs.ls());
}

TEST(FileSystem, NamesAreCaseSensitive) {
    FileSystem fs;
    fs.mkdir("a");
    fs.mkdir("A");
    fs.touch("File");
    fs.touch("file");
    ASSERT_EQ(Names({"A", "File", "a", "file"}), fs.ls());
}

TEST(FileSystem, SameNameInDifferentDirectoriesIsIndependent) {
    FileSystem fs;
    fs.mkdir("a");
    fs.mkdir("b");
    fs.cd("a");
    fs.write("f", "in a");
    fs.cd("../b");
    fs.write("f", "in b");
    ASSERT_EQ(Names({"in b"}), fs.cat("f"));
    fs.cd("/a");
    ASSERT_EQ(Names({"in a"}), fs.cat("f"));
}

// ---------- cd / pwd ----------

TEST(FileSystem, CdRelativeAndPwd) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    ASSERT_EQ("/a", fs.pwd());
    fs.mkdir("b");
    fs.cd("b");
    ASSERT_EQ("/a/b", fs.pwd());
}

TEST(FileSystem, CdMultiLevelPaths) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.mkdir("b");
    fs.cd("b");
    fs.mkdir("c");
    fs.cd("/");

    fs.cd("a/b/c");
    ASSERT_EQ("/a/b/c", fs.pwd());
    fs.cd("../..");
    ASSERT_EQ("/a", fs.pwd());
    fs.cd("../a/b");
    ASSERT_EQ("/a/b", fs.pwd());
}

TEST(FileSystem, CdAbsolutePath) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.mkdir("b");
    fs.cd("/a/b");
    ASSERT_EQ("/a/b", fs.pwd());
    fs.cd("/");
    ASSERT_EQ("/", fs.pwd());
}

TEST(FileSystem, CdParentFromRootStaysAtRoot) {
    FileSystem fs;
    fs.cd("..");
    ASSERT_EQ("/", fs.pwd());
    fs.cd("../../..");
    ASSERT_EQ("/", fs.pwd());
}

TEST(FileSystem, CdAcceptsTrailingAndDoubleSlashesAndDot) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.mkdir("b");
    fs.cd("/");
    fs.cd("a//b/");
    ASSERT_EQ("/a/b", fs.pwd());
    fs.cd("./.");
    ASSERT_EQ("/a/b", fs.pwd());
    fs.cd("/a/./b/../b");
    ASSERT_EQ("/a/b", fs.pwd());
}

TEST(FileSystem, CdWithEmptyPathStaysInPlace) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.cd("");
    ASSERT_EQ("/a", fs.pwd());
}

TEST(FileSystem, CdIntoMissingDirectoryFailsAndKeepsCurrentDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    ASSERT_THROWS(NotFoundException, fs.cd("nothere"));
    ASSERT_THROWS(NotFoundException, fs.cd("/nothere"));
    ASSERT_THROWS(NotFoundException, fs.cd("../nothere"));
    ASSERT_EQ("/a", fs.pwd());
}

TEST(FileSystem, CdFailsWhenAMiddlePartIsMissing) {
    FileSystem fs;
    fs.mkdir("a");
    ASSERT_THROWS(NotFoundException, fs.cd("a/nothere/.."));
    ASSERT_EQ("/", fs.pwd());
}

TEST(FileSystem, CdIntoFileFails) {
    FileSystem fs;
    fs.touch("f.txt");
    ASSERT_THROWS(NotADirectoryException, fs.cd("f.txt"));
    ASSERT_THROWS(NotADirectoryException, fs.cd("f.txt/x"));
    ASSERT_THROWS(NotADirectoryException, fs.cd("/f.txt"));
    ASSERT_EQ("/", fs.pwd());
}

// ---------- touch ----------

TEST(FileSystem, TouchCreatesEmptyFile) {
    FileSystem fs;
    fs.touch("f.txt");
    ASSERT_EQ(Names({"f.txt"}), fs.ls());
    ASSERT_TRUE(fs.cat("f.txt").empty());
    ASSERT_FALSE(fs.findNode("f.txt")->isDirectory());
}

TEST(FileSystem, TouchOnExistingFileKeepsItsContent) {
    FileSystem fs;
    fs.write("f.txt", "keep me");
    ASSERT_NO_THROW(fs.touch("f.txt"));
    ASSERT_EQ(Names({"keep me"}), fs.cat("f.txt"));
    ASSERT_EQ(1u, fs.ls().size());
}

// ---------- echo > / echo >> ----------

TEST(FileSystem, WriteCreatesMissingFile) {
    FileSystem fs;
    fs.write("f.txt", "hello world");
    ASSERT_EQ(Names({"hello world"}), fs.cat("f.txt"));
}

TEST(FileSystem, WriteReplacesOldContent) {
    FileSystem fs;
    fs.write("f.txt", "one");
    fs.append("f.txt", "two");
    fs.write("f.txt", "three");
    ASSERT_EQ(Names({"three"}), fs.cat("f.txt"));
}

TEST(FileSystem, AppendAddsNewLines) {
    FileSystem fs;
    fs.write("f.txt", "a");
    fs.append("f.txt", "b");
    fs.append("f.txt", "c");
    ASSERT_EQ(Names({"a", "b", "c"}), fs.cat("f.txt"));
}

TEST(FileSystem, AppendToEmptyFileWritesTheFirstLine) {
    FileSystem fs;
    fs.touch("f.txt");
    fs.append("f.txt", "first");
    ASSERT_EQ(Names({"first"}), fs.cat("f.txt"));
}

TEST(FileSystem, AppendCreatesMissingFile) {
    FileSystem fs;
    fs.append("new.txt", "x");
    ASSERT_EQ(Names({"x"}), fs.cat("new.txt"));
}

TEST(FileSystem, TextKeepsSpacesAndSymbols) {
    FileSystem fs;
    fs.write("f.txt", "a > b   \"c\"");
    ASSERT_EQ(Names({"a > b   \"c\""}), fs.cat("f.txt"));
}

// ---------- cat / rm ----------

TEST(FileSystem, CatReturnsTheLines) {
    FileSystem fs;
    fs.write("f.txt", "line1");
    fs.append("f.txt", "line2");
    ASSERT_EQ(Names({"line1", "line2"}), fs.cat("f.txt"));
}

TEST(FileSystem, RmRemovesFile) {
    FileSystem fs;
    fs.touch("f.txt");
    fs.touch("g.txt");
    fs.rm("f.txt");
    ASSERT_EQ(Names({"g.txt"}), fs.ls());
    ASSERT_FALSE(fs.exists("f.txt"));
}

TEST(FileSystem, RmOnlyAffectsTheCurrentDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    fs.touch("f");
    fs.cd("a");
    fs.touch("f");
    fs.rm("f");
    ASSERT_TRUE(fs.exists("/f"));
    ASSERT_FALSE(fs.exists("/a/f"));
}

TEST(FileSystem, FileCanBeRecreatedAfterRm) {
    FileSystem fs;
    fs.write("f.txt", "old");
    fs.rm("f.txt");
    fs.touch("f.txt");
    ASSERT_TRUE(fs.cat("f.txt").empty());
}

// ---------- path helpers ----------

TEST(FileSystem, ExistsAndFindNodeUseThePath) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.touch("f.txt");
    fs.cd("/");

    ASSERT_TRUE(fs.exists("/"));
    ASSERT_TRUE(fs.exists("a"));
    ASSERT_TRUE(fs.exists("a/f.txt"));
    ASSERT_TRUE(fs.exists("/a/f.txt"));
    ASSERT_TRUE(fs.exists(".."));
    ASSERT_FALSE(fs.exists("a/zzz"));
    ASSERT_FALSE(fs.exists("a/f.txt/x"));
    ASSERT_TRUE(fs.findNode("a")->isDirectory());
    ASSERT_FALSE(fs.findNode("a/f.txt")->isDirectory());
    ASSERT_TRUE(fs.findNode("zzz") == nullptr);
}

TEST(FileSystem, AbsolutePathOfARelativePath) {
    FileSystem fs;
    fs.mkdir("a");
    ASSERT_EQ("/a/f.txt", fs.absolutePath("a/../a/./f.txt").toString());
    fs.cd("a");
    ASSERT_EQ("/b", fs.absolutePath("../b").toString());
    ASSERT_EQ("/y", fs.absolutePath("/x/../y").toString());
    ASSERT_EQ("/a", fs.absolutePath("").toString());
    ASSERT_EQ("/", fs.absolutePath("../..").toString());
}

TEST(FileSystem, NodesKnowTheirAbsolutePath) {
    FileSystem fs;
    ASSERT_EQ("/", fs.root().getPath());
    fs.mkdir("a");
    fs.cd("a");
    fs.mkdir("b");
    fs.touch("f.txt");
    ASSERT_EQ("/a", fs.findNode("/a")->getPath());
    ASSERT_EQ("/a/b", fs.findNode("b")->getPath());
    ASSERT_EQ("/a/f.txt", fs.findNode("f.txt")->getPath());
}
