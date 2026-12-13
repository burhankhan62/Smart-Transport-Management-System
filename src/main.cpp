#include "system.hpp"
#include "input_helpers.hpp"
#include <iostream>

using namespace std;

// The flags allow every menu to return normally if input or saving fails.
static bool inputEnded = false;
static bool saveFailed = false;

static string text(const string &prompt) {
    if (inputEnded || saveFailed) return "";
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nInput ended. Previously saved records retained.\n";
        inputEnded = true;
        return "";
    }
    return s;
}