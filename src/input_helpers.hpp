#ifndef INPUT_HELPERS_HPP
#define INPUT_HELPERS_HPP
#include <string>
using namespace std;
// Read a whole number digit by digit; no stringstream or numeric_limits.
// Our largest stored value is 120000000050, well below this safe bound.
inline bool parseNumber(string text, long long &value) {
    int i = 0, n = text.size();
    while (i < n && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r')) i++;
    bool negative = false;
    if (i < n && (text[i] == '-' || text[i] == '+')) {
        negative = text[i] == '-'; i++;
    }
    int start = i;
    value = 0;
    while (i < n && text[i] >= '0' && text[i] <= '9') {
        if (value > 1000000000000LL) return false;
        value = value * 10 + text[i] - '0';
        i++;
    }
    if (i == start) return false;
    while (i < n && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r')) i++;
    if (i != n) return false;
    if (negative) value = -value;
    return true;
}
#endif

