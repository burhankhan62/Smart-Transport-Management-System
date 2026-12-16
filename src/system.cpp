#include "system.hpp"
#include <fstream>
#include <cstdio>
#include <cerrno>
#include "input_helpers.hpp"
#include <iostream>

using namespace std;

// A failed operation reports its reason and returns false. No try/catch needed.
static bool reportError(const string &message) {
    cerr << "ERROR: " << message << '\n';
    return false;
}

// Check whether a file is present. If it exists but cannot be opened, treat
// it as existing so startup refuses to overwrite it instead of seeding data.
static bool fileExists(const string &path) {
    errno = 0;
    FILE *file = fopen(path.c_str(), "rb");
    if (file != NULL) {
        fclose(file);
        return true;
    }
    return errno != ENOENT;
}