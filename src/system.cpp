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

// Surround names with quotes, escaping quote and backslash characters.
// This preserves the exact format of the previous project data files.
static string quoteText(const string &text) {
    string result = "\"";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '"' || text[i] == '\\') result += '\\';
        result += text[i];
    }
    result += '"';
    return result;
}

// Read one record line using an index. Spaces separate fields, except inside quotes.
class RecordReader {
    string line;
    int index;
public:
    RecordReader(string value) { line = value; index = 0; }
    void skipSpaces() {
        while (index < (int)line.size() && (line[index] == ' ' || line[index] == '\t')) index++;
    }
    bool finished() { skipSpaces(); return index == (int)line.size(); }
    bool readWord(string &word) {
        skipSpaces(); word = "";
        while (index < (int)line.size() && line[index] != ' ' && line[index] != '\t') {
            word += line[index]; index++;
        }
        return !word.empty();
    }
    bool readLong(long long &value) {
        string word;
        return readWord(word) && parseNumber(word, value);
    }
    bool readInt(int &value) {
        long long number;
        if (!readLong(number) || number < -2147483647LL - 1 || number > 2147483647LL) return false;
        value = (int)number;
        return true;
    }
    bool readText(string &value) {
        skipSpaces(); value = "";
        if (index == (int)line.size()) return false;
        if (line[index] != '"') return readWord(value);
        index++;
        while (index < (int)line.size()) {
            char c = line[index++];
            if (c == '"') return true;
            if (c == '\\') {
                if (index == (int)line.size()) return false;
                c = line[index++];
            }
            value += c;
        }
        return false; // Missing closing quote.
    }
};

// The system owns trips and passenger histories. The hash tables own only
// their chain nodes, so explicitly release the pointed-to objects here.
TransportSystem::~TransportSystem() {
    for (int id : trips.keys()) delete trips.get(id);
    for (int id : histories.keys()) delete histories.get(id);
}

const char *roleName(int r) {
    switch (r) {
    case Admin:
        return "Admin";
    case Passenger:
        return "Passenger";
    case Driver:
        return "Driver";
    }
    return "Invalid";
}
const char *statusName(int s) {
    switch (s) {
    case Confirmed:
        return "Confirmed";
    case Waiting:
        return "Waiting";
    case Cancelled:
        return "Cancelled";
    }
    return "Invalid";
}
static bool validText(const string &s, size_t max) {
    return !s.empty() && s.size() <= max && s.find_first_of("\r\n\t") == string::npos &&
           s.find_first_not_of(' ') != string::npos;
}
int Trip::freeSeat() const {
    for (size_t i = 0; i < seats.size(); ++i)
        if (!seats[i])
            return (int)i + 1;
    return 0;
}
int Trip::freeCount() const {
    int free = 0;
    for (size_t i = 0; i < seats.size(); i++) {
        if (seats[i] == 0) free++;
    }
    return free;
}
// Validate the ID, insert the account in the hash table, then create a history list.
bool TransportSystem::addUser(int id, string name, string pin, int role) {
    if (id <= 0 || id > 100000000 || !validText(name, 80) || !validText(pin, 32) ||
        role < Admin || role > Driver)
        return false;
    if (!users.insert(id, {id, name, pin, role}))
        return false;
    if (role == Passenger) {
        // Every passenger starts with an empty doubly linked history.
        DoublyList *history = new DoublyList();
        if (!histories.insert(id, history)) {
            delete history;
            users.erase(id);
            return false;
        }
    }
    return true;
}
// Find the user by ID and check both PIN and requested role.
const User *TransportSystem::login(int id, const string &pin, int role) const {
    const User *u = user(id);
    if (u != nullptr && u->pin == pin && u->role == role) return u;
    return nullptr;
}
// Register a vehicle and add its ID to both the AVL tree and schedule BST.
bool TransportSystem::addTrip(int id, int driver, int a, int b, int dep, int cap, string name,
                              bool active) {
    const User *d = user(driver);
    if (id <= 0 || id > 100000000 || !d || d->role != Driver || !network.valid(a) ||
        !network.valid(b) || a == b || dep < 0 || dep >= 1440 || cap < 1 || cap > 200 ||
        !validText(name, 80) || trip(id))
        return false;
    Trip *newTrip = new Trip(id, driver, a, b, dep, cap, name, active);
    // The hash table stores the record; both trees store searchable keys.
    if (!trips.insert(id, newTrip)) {
        delete newTrip;
        return false;
    }
    vehicleIndex.insert(id);
    scheduleIndex.insert({dep, id});
    return true;
}
// Do not delete a vehicle that has booking records; those records must remain valid.
bool TransportSystem::removeTrip(int id) {
    Trip *t = trip(id);
    if (!t || t->records != 0)
        return false; // retain all booking history
    scheduleIndex.erase({t->departure, id});
    vehicleIndex.erase(id);
    trips.erase(id);
    delete t;
    return true;
}
bool TransportSystem::setActive(int id, bool active, int driver) {
    Trip *t = trip(id);
    if (!t || (driver && t->driver != driver))
        return false;
    t->active = active;
    if (!active)
        t->loop.clear();
    return true;
}
void TransportSystem::invalidateLoops() {
    for (int id : trips.keys()) trip(id)->loop.clear();
}
// Save the previous road details on the undo stack before updating the graph.
bool TransportSystem::editRoad(int a, int b, int km, int minutes, int delay, bool open) {
    const Road *existing = network.road(a, b);
    RoadChange old{a, b, existing != nullptr, {}};
    if (existing)
        old.previous = *existing;
    if (!network.setRoad(a, b, km, minutes, delay, open))
        return false;
    undo.push(old);
    invalidateLoops();
    return true;
}
bool TransportSystem::deleteRoad(int a, int b) {
    const Road *e = network.road(a, b);
    if (!e)
        return false;
    RoadChange old{a, b, true, *e};
    network.removeRoad(a, b);
    undo.push(old);
    invalidateLoops();
    return true;
}
// Pop the latest road change and restore or remove the affected edge.
bool TransportSystem::undoRoad() {
    if (undo.empty())
        return false;
    RoadChange c = undo.pop();
    if (c.hadPrevious) {
        Road r = c.previous;
        network.setRoad(c.a, c.b, r.km, r.minutes, r.delay, r.open);
    } else
        network.removeRoad(c.a, c.b);
    invalidateLoops();
    return true;
}
vector<int> TransportSystem::tripIds() const {
    return vehicleIndex.values(); // Inorder traversal produces sorted IDs.
}
vector<int> TransportSystem::schedule(int first, int last) const {
    vector<int> ids;
    vector<ScheduleKey> keys = scheduleIndex.between({first, 0}, {last, 100000000});
    for (const ScheduleKey &key : keys) ids.push_back(key.id);
    return ids;
}
vector<int> TransportSystem::matching(int a, int b) const {
    vector<int> ids;
    for (int id : vehicleIndex.values()) {
        Trip *t = trip(id);
        if (t->source == a && t->destination == b && t->active)
            ids.push_back(id);
    }
    return ids;
}
// Selection sort ranks active services: seats first, departure time second.
vector<int> TransportSystem::rankedTrips(int a, int b) const {
    if (!network.shortest(a, b, Time).found())
        return {};
    // Available seats first, then earliest departure, then ID. A full trip is a waitlist option.
    vector<TripRank> ranks;
    for (int id : matching(a, b)) {
        Trip *t = trip(id);
        ranks.push_back({t->freeCount() == 0, t->departure, id});
    }
    vector<int> ids;
    selectionSort(ranks);
    for (int i = 0; i < (int)ranks.size(); i++) ids.push_back(ranks[i].id);
    return ids;
}
// Create one ledger record, index it by ID, and update history, seat array or queue.
bool TransportSystem::addBookingRecord(Booking b) {
    const User *p = user(b.passenger);
    Trip *t = trip(b.trip);
    if (b.id <= 0 || b.id >= 100000000 || booking(b.id) || !p || p->role != Passenger || !t ||
        b.fare < 0 || b.fare > 120000000050LL || b.status < Confirmed ||
        b.status > Cancelled)
        return false;
    if (b.status != Cancelled) {
        for (int id : history(b.passenger, false)) {
            const Booking *old = booking(id);
            if (old->trip == b.trip && old->status != Cancelled)
                return false;
        }
    }
    if (b.status == Confirmed) {
        if (b.seat < 1 || b.seat > t->capacity || t->seats[b.seat - 1])
            return false;
    } else if (b.seat != 0)
        return false;
    Booking *ptr = bookings.append(b);
    bookingIndex.insert(b.id, ptr);
    histories.get(b.passenger)->append(b.id);
    ++t->records;
    if (b.status == Confirmed)
        t->seats[b.seat - 1] = b.id;
    else if (b.status == Waiting)
        t->waiting.push(b.id);
    if (b.id + 1 > nextBooking) nextBooking = b.id + 1;
    return true;
}
// Check passenger and vehicle, find route and fare, then reserve a seat or wait.
int TransportSystem::book(int passenger, int tripId, string &message) {
    const User *p = user(passenger);
    Trip *t = trip(tripId);
    if (!p || p->role != Passenger || !t || !t->active) {
        message = "Invalid passenger or unavailable trip.";
        return 0;
    }
    for (int id : history(passenger, false)) {
        const Booking *b = booking(id);
        if (b->trip == tripId && b->status != Cancelled) {
            message = "You already have an active reservation for this trip.";
            return 0;
        }
    }
    Route r = network.shortest(t->source, t->destination, Time);
    if (!r.found()) {
        message = "No open road route for this trip.";
        return 0;
    }
    int seat = t->freeSeat(), id = nextBooking;
    int status = Waiting;
    if (seat != 0) status = Confirmed;
    if (!addBookingRecord({id, passenger, tripId, seat, r.fare(), status})) {
        message = "Could not create booking.";
        return 0;
    }
    if (seat != 0) message = "Confirmed; seat " + to_string(seat);
    else message = "Added to FIFO waiting list; position " + to_string(t->waiting.size());
    return id;
}
// Fill each available seat with the first waiting booking (FIFO).
void TransportSystem::promote(Trip &t) {
    int seat = t.freeSeat();
    while (seat && !t.waiting.empty()) {
        int id = t.waiting.pop();
        Booking *b = bookingIndex.get(id);
        b->seat = seat;
        b->status = Confirmed;
        t.seats[seat - 1] = id;
        seat = t.freeSeat();
    }
}