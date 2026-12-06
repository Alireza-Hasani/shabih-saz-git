#include <string>
#include <vector>

#include "Exceptions.h"
#include "Path.h"
#include "TestFramework.h"

namespace {
using Names = std::vector<std::string>;
}

TEST(Path, ParsesAbsolutePath) {
    Path path("/a/b");
    ASSERT_TRUE(path.isAbsolute());
    ASSERT_FALSE(path.isRoot());
    ASSERT_EQ(Names({"a", "b"}), path.components());
}

TEST(Path, ParsesRelativePath) {
    Path path("a/b");
    ASSERT_FALSE(path.isAbsolute());
    ASSERT_EQ(Names({"a", "b"}), path.components());
}

TEST(Path, IgnoresEmptyAndDotComponents) {
    Path path("a//b/./c/");
    ASSERT_EQ(Names({"a", "b", "c"}), path.components());
    ASSERT_EQ("a/b/c", path.toString());
}

TEST(Path, RootPath) {
    Path root("/");
    ASSERT_TRUE(root.isAbsolute());
    ASSERT_TRUE(root.isRoot());
    ASSERT_TRUE(root.components().empty());
    ASSERT_EQ("/", root.toString());
}

TEST(Path, EmptyPath) {
    ASSERT_TRUE(Path("").isEmpty());
    ASSERT_TRUE(Path(".").isEmpty());
    ASSERT_TRUE(Path().isEmpty());
    ASSERT_FALSE(Path("").isAbsolute());
    ASSERT_EQ(".", Path("").toString());
    ASSERT_FALSE(Path("/").isEmpty());
}

TEST(Path, KeepsDotDotComponents) {
    Path path("../a/..");
    ASSERT_EQ(Names({"..", "a", ".."}), path.components());
    ASSERT_EQ("../a/..", path.toString());
}

TEST(Path, NormalizedResolvesDotDotInAbsolutePaths) {
    ASSERT_EQ("/a/c", Path("/a/b/../c").normalized().toString());
    ASSERT_EQ("/", Path("/a/..").normalized().toString());
    ASSERT_EQ("/a", Path("/a/b/..").normalized().toString());
}

TEST(Path, ParentOfRootIsRoot) {
    ASSERT_EQ("/", Path("/..").normalized().toString());
    ASSERT_EQ("/a", Path("/../../a").normalized().toString());
}

TEST(Path, NormalizedKeepsLeadingDotDotInRelativePaths) {
    ASSERT_EQ("..", Path("a/../..").normalized().toString());
    ASSERT_EQ("../..", Path("../..").normalized().toString());
    ASSERT_EQ("..", Path("../a/..").normalized().toString());
}

TEST(Path, NormalizedCanBecomeEmpty) {
    Path path = Path("a/..").normalized();
    ASSERT_TRUE(path.isEmpty());
    ASSERT_EQ(".", path.toString());
}

TEST(Path, JoinAppendsRelativePath) {
    ASSERT_EQ("/a/b/c", Path("/a").join(Path("b/c")).toString());
    ASSERT_EQ("a/b", Path("a").join(Path("b")).toString());
    ASSERT_EQ("/a", Path("/").join(Path("a")).toString());
}

TEST(Path, JoinWithAbsolutePathReplacesTheBase) {
    ASSERT_EQ("/b", Path("/a").join(Path("/b")).toString());
}

TEST(Path, FilenameAndParent) {
    Path path("/a/b/c.txt");
    ASSERT_EQ("c.txt", path.filename());
    ASSERT_EQ("/a/b", path.parent().toString());
    ASSERT_EQ("", Path("/").filename());
    ASSERT_EQ("/", Path("/").parent().toString());
    ASSERT_EQ("/", Path("/a").parent().toString());
}

TEST(Path, RelativeToBase) {
    ASSERT_EQ("src/a.txt", Path("/p/src/a.txt").relativeTo(Path("/p")).toString());
    ASSERT_EQ("a/b", Path("/a/b").relativeTo(Path("/")).toString());
    ASSERT_EQ(".", Path("/p").relativeTo(Path("/p")).toString());
}

TEST(Path, RelativeToGoesUpWhenNeeded) {
    ASSERT_EQ("../..", Path("/p").relativeTo(Path("/p/src/deep")).toString());
    ASSERT_EQ("../../x/y", Path("/x/y").relativeTo(Path("/p/q")).toString());
}

TEST(Path, RelativeToNormalizesBothPaths) {
    ASSERT_EQ("src", Path("/p/x/../src").relativeTo(Path("/p/./")).toString());
}

TEST(Path, RelativeToRequiresAbsolutePaths) {
    ASSERT_THROWS(InvalidPathException, Path("a/b").relativeTo(Path("/p")));
    ASSERT_THROWS(InvalidPathException, Path("/a/b").relativeTo(Path("p")));
}

TEST(Path, EqualityIsStructural) {
    ASSERT_TRUE(Path("/a/b") == Path("/a//b/"));
    ASSERT_TRUE(Path("a") != Path("/a"));
    ASSERT_TRUE(Path("a/b") != Path("a/c"));
}

TEST(Path, AcceptsValidNames) {
    ASSERT_TRUE(Path::isValidName("file"));
    ASSERT_TRUE(Path::isValidName("a.txt"));
    ASSERT_TRUE(Path::isValidName("my-file_1"));
    ASSERT_TRUE(Path::isValidName(".gitignore"));
    ASSERT_TRUE(Path::isValidName("A"));
    ASSERT_TRUE(Path::isValidName("..."));
    ASSERT_TRUE(Path::isValidName("123"));
}

TEST(Path, RejectsInvalidNames) {
    ASSERT_FALSE(Path::isValidName(""));
    ASSERT_FALSE(Path::isValidName("."));
    ASSERT_FALSE(Path::isValidName(".."));
    ASSERT_FALSE(Path::isValidName("a b"));
    ASSERT_FALSE(Path::isValidName("a/b"));
    ASSERT_FALSE(Path::isValidName("a\"b"));
    ASSERT_FALSE(Path::isValidName("a*"));
    ASSERT_FALSE(Path::isValidName("a\tb"));
    ASSERT_FALSE(Path::isValidName("\xC3\xA9"));
}
