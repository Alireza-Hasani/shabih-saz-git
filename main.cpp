#include "FileSystem.h"
#include "Shell.h"

int main() {
    FileSystem fileSystem;
    Shell shell(fileSystem);
    shell.run();
    return 0;
}
