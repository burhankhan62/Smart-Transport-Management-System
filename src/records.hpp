#ifndef RECORDS_HPP
#define RECORDS_HPP
#include <string>
using namespace std;
// Records store related values together, just like the structures in Lab 1.
const int Admin = 0, Passenger = 1, Driver = 2;
const int Confirmed = 0, Waiting = 1, Cancelled = 2;
const int Distance = 0, Time = 1;
struct User {
    int id;
    string name, pin;
    int role;
};
struct Booking {
    int id, passenger, trip, seat;
    long long fare;
    int status;
};
struct Road {
    int to, km, minutes, delay;
    bool open;
};
struct RoadChange {
    int a, b;
    bool hadPrevious;
    Road previous;
};
struct ScheduleKey {
    int departure, id;
};
struct FareQuote {
    long long fare;
    string label;
};
struct SortKey {
    int value, id;
};
struct TripRank {
    bool full;
    int departure, id;
};
// Ordinary comparison functions: first compare the main field, then the tie-breaker.
inline bool earlierSchedule(ScheduleKey a, ScheduleKey b) {
    if (a.departure != b.departure) return a.departure < b.departure;
    return a.id < b.id;
}
inline bool cheaperFare(FareQuote a, FareQuote b) {
    if (a.fare != b.fare) return a.fare < b.fare;
    return a.label < b.label;
}
inline bool smallerSortKey(SortKey a, SortKey b) {
    if (a.value != b.value) return a.value < b.value;
    return a.id < b.id;
}
inline bool betterTrip(TripRank a, TripRank b) {
    if (a.full != b.full) return !a.full;
    if (a.departure != b.departure) return a.departure < b.departure;
    return a.id < b.id;
}
#endif
