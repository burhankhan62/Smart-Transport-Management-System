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
// Verify ownership, release the seat or remove the waiting ID, then promote.
bool TransportSystem::cancel(int passenger, int id, string &message) {
    Booking *ptr = bookingIndex.get(id);
    if (ptr == nullptr || ptr->passenger != passenger || ptr->status == Cancelled) {
        message = "Booking not found, not yours, or already cancelled.";
        return false;
    }
    Booking &b = *ptr;
    Trip &t = *trip(b.trip);
    if (b.status == Confirmed)
        t.seats[b.seat - 1] = 0;
    else
        t.waiting.remove(id);
    b.status = Cancelled;
    b.seat = 0;
    size_t before = t.waiting.size();
    promote(t);
    message = "Booking cancelled.";
    if (before > t.waiting.size())
        message += " First waiting passenger promoted automatically.";
    return true;
}
vector<int> TransportSystem::history(int passenger, bool newest) const {
    vector<int> ids;
    DoublyList *ptr = histories.get(passenger);
    if (ptr != nullptr) return ptr->values(newest);
    return ids;
}
vector<int> TransportSystem::tripBookings(int tripId) const {
    vector<int> ids;
    for (const Booking &b : bookings.values()) {
        if (!tripId || b.trip == tripId)
            ids.push_back(b.id);
    }
    return ids;
}
int TransportSystem::waitPosition(int id) const {
    const Booking *b = booking(id);
    if (!b || b->status != Waiting)
        return 0;
    int position = 0;
    for (int n : trip(b->trip)->waiting.values()) {
        position++;
        if (n == id) return position;
    }
    return 0;
}
// Build the outward and return route in a circular list.
bool TransportSystem::startLoop(int driver, int id) {
    Trip *t = trip(id);
    if (!t || t->driver != driver || !t->active)
        return false;
    Route r = network.shortest(t->source, t->destination, Time);
    t->loop.clear();
    if (!r.found())
        return false;
    for (int station : r.stops)
        t->loop.append(station);
    // Reverse the undirected route, omitting both endpoints to form a continuous loop.
    for (size_t i = r.stops.size() - 1; i > 1; --i)
        t->loop.append(r.stops[i - 1]);
    return true;
}
int TransportSystem::advanceLoop(int driver, int id) {
    Trip *t = trip(id);
    if (t != nullptr && t->driver == driver && t->active && !t->loop.empty())
        return t->loop.next();
    return 0;
}
void TransportSystem::showStats() const {
    size_t confirmed = 0, waiting = 0, cancelled = 0, active = 0, roads = 0, closed = 0;
    long long revenue = 0;
    int drivers = 0, passengers = 0;
    for (int id : users.keys()) {
        const User &u = *user(id);
        if (u.role == Driver) ++drivers;
        if (u.role == Passenger) ++passengers;
    }
    for (const Booking &b : bookings.values()) {
        if (b.status == Confirmed) {
            ++confirmed;
            revenue += b.fare;
        } else if (b.status == Waiting)
            ++waiting;
        else
            ++cancelled;
    }
    for (int id : trips.keys()) {
        Trip *t = trip(id);
        if (t->active)
            ++active;
    }
    for (int i = 1; i <= network.size(); ++i)
        for (const Road &e : network.neighbors(i))
            if (i < e.to) {
                ++roads;
                if (!e.open)
                    ++closed;
            }
    cout << "Stations: " << network.size() << " | Roads: " << roads << " | Closed: " << closed
        << '\n'
        << "Users: " << users.size() << " | Vehicles: " << trips.size() << " | Active: " << active
        << '\n'
        << "Drivers: " << drivers << " | Passengers: " << passengers << '\n'
        << "Confirmed: " << confirmed << " | Waiting: " << waiting << " | Cancelled: " << cancelled
        << '\n'
        << "Total quoted fares (confirmed): PKR " << revenue << " (not actual payments)\n"
        << "AVL height: " << avlHeight() << " | Schedule BST height: " << bstHeight() << '\n';
}
void TransportSystem::listUsers() const {
    vector<int> ids = users.keys();
    mergeSort(ids);
    for (int id : ids) {
        const User *u = user(id);
        cout << id << " | " << roleName(u->role) << " | " << u->name << '\n';
    }
}
// Create the default 128-station demonstration dataset on first launch.
bool TransportSystem::seed() {
    for (const char *name : {"GIKI Gate", "Topi Bazaar", "Swabi Terminal", "Tordher",
                             "Mardan Terminal", "Peshawar Terminal", "Hund", "Nowshera Terminal"})
        network.addStation(name);
    // Fictional educational network; distances and times are not real navigation data.
    network.setRoad(1, 2, 3, 8, 0, true);
    network.setRoad(1, 7, 5, 12, 0, true);
    network.setRoad(2, 3, 12, 20, 0, true);
    network.setRoad(7, 3, 10, 18, 0, true);
    network.setRoad(2, 4, 8, 15, 0, true);
    network.setRoad(4, 3, 6, 10, 0, true);
    network.setRoad(3, 5, 25, 35, 0, true);
    network.setRoad(3, 8, 30, 40, 0, true);
    network.setRoad(5, 6, 35, 50, 0, true);
    network.setRoad(8, 6, 30, 35, 0, true);
    network.setRoad(4, 8, 22, 30, 0, true);
    network.setRoad(7, 8, 32, 45, 0, true);
    addUser(1, "Demo Administrator", "1111", Admin);
    addUser(101, "Ayesha", "1234", Passenger);
    addUser(102, "Hamza", "1234", Passenger);
    addUser(103, "Sara", "1234", Passenger);
    addUser(104, "Bilal", "1234", Passenger);
    addUser(201, "Driver One", "2222", Driver);
    addUser(202, "Driver Two", "2222", Driver);
    addTrip(501, 201, 1, 6, 480, 2, "Campus Express");
    addTrip(502, 202, 1, 6, 540, 8, "City Coach");
    addTrip(503, 201, 1, 3, 420, 4, "Swabi Shuttle");
    addTrip(504, 202, 3, 5, 600, 12, "Mardan Express");
    addTrip(505, 202, 6, 1, 1020, 8, "Return Coach");
    // Expand each of the original eight hubs with eight fictional local stops.
    const string hubs[] = {"GIKI", "Topi", "Swabi", "Tordher", "Mardan",
                           "Peshawar", "Hund", "Nowshera"};
    const string stops[] = {"Campus Stop", "Main Market", "Hospital Stop", "College Stop",
                            "Residential Stop", "Bus Stand", "Service Road Stop", "Park Stop"};
    for (int hub = 1; hub <= 8; ++hub) {
        int first = network.size() + 1;
        for (int j = 0; j < 8; ++j)
            network.addStation(hubs[hub - 1] + " - " + stops[j]);
        // A loop and two shortcuts: 11 new undirected roads per hub.
        network.setRoad(hub, first, 2, 5, 0, true);
        for (int j = 0; j < 7; ++j)
            network.setRoad(first + j, first + j + 1, 2 + j % 3, 5 + j % 3, 0, true);
        network.setRoad(first + 7, hub, 4, 9, 0, true);
        network.setRoad(first + 1, first + 4, 4, 8, 0, true);
        network.setRoad(first + 3, first + 6, 5, 10, 0, true);
    }
    // Preserve the original driver IDs and add 22 new drivers.
    for (int id = 203; id <= 224; ++id)
        if (!addUser(id, "Demo Driver " + to_string(id), "2222", Driver))
            return reportError("Could not create demo driver");
    // 64 local services and 16 regional services, in addition to the original five.
    int vehicle = 506;
    for (int hub = 1; hub <= 8; ++hub) {
        for (int j = 0; j < 8; ++j) {
            int stop = 9 + (hub - 1) * 8 + j;
            int driver = 203 + (vehicle - 506) % 22;
            int capacity = 4 + (j % 4) * 2;
            if (!addTrip(vehicle, driver, hub, stop, 360 + 45 * j, capacity,
                         hubs[hub - 1] + " Local " + to_string(j + 1)))
                return reportError("Could not create local vehicle");
            ++vehicle;
        }
    }
    for (int hub = 1; hub <= 8; ++hub) {
        int next = hub % 8 + 1;
        for (int direction = 0; direction < 2; ++direction) {
            int source = hub, destination = next;
            if (direction != 0) { source = next; destination = hub; }
            int driver = 203 + (vehicle - 506) % 22;
            if (!addTrip(vehicle, driver, source, destination, 720 + hub * 30 + direction * 15,
                         16 + 4 * (hub % 3), hubs[source - 1] + " Regional " + to_string(vehicle)))
                return reportError("Could not create regional vehicle");
            ++vehicle;
        }
    }

    // Nationwide extension: keep all existing station, driver and vehicle IDs.
    // Parent is an earlier station ID; distances and times are simulated.
    struct CityStop {
        string name;
        int parent, km, minutes;
    };
    const CityStop cities[] = {
        {"Haripur", 2, 40, 55},
        {"Abbottabad", 73, 30, 45},
        {"Mansehra", 74, 25, 40},
        {"Balakot", 75, 35, 55},
        {"Naran", 76, 85, 130},
        {"Havelian", 73, 20, 30},
        {"Charsadda", 6, 30, 45},
        {"Shabqadar", 79, 22, 35},
        {"Takht Bhai", 5, 18, 30},
        {"Dargai", 81, 30, 45},
        {"Batkhela", 82, 25, 40},
        {"Mingora", 83, 45, 70},
        {"Khwazakhela", 84, 28, 45},
        {"Timergara", 83, 40, 60},
        {"Upper Dir", 86, 65, 100},
        {"Chitral", 87, 120, 190},
        {"Islamabad", 73, 65, 85},
        {"Rawalpindi", 89, 18, 30},
        {"Wah Cantt", 73, 35, 50},
        {"Taxila", 91, 12, 20},
        {"Attock", 8, 55, 75},
        {"Jhelum", 90, 120, 150},
        {"Gujrat", 94, 55, 75},
        {"Gujranwala", 95, 50, 70},
        {"Lahore", 96, 75, 100},
        {"Sheikhupura", 97, 45, 60},
        {"Faisalabad", 98, 105, 135},
        {"Jhang", 99, 80, 105},
        {"Sargodha", 100, 100, 135},
        {"Chiniot", 99, 40, 55},
        {"Sahiwal", 97, 175, 220},
        {"Okara", 103, 45, 65},
        {"Multan", 103, 180, 230},
        {"Bahawalpur", 105, 95, 125},
        {"Sukkur", 106, 320, 400},
        {"Rohri", 107, 10, 20},
        {"Khairpur", 108, 30, 45},
        {"Larkana", 107, 80, 110},
        {"Shikarpur", 107, 40, 60},
        {"Nawabshah", 109, 160, 200},
        {"Hyderabad", 112, 130, 170},
        {"Mirpur Khas", 113, 70, 95},
        {"Thatta", 113, 100, 130},
        {"Karachi", 115, 100, 135},
        {"Quetta", 111, 330, 450},
        {"Sibi", 117, 160, 220},
        {"Kalat", 117, 145, 200},
        {"Khuzdar", 119, 150, 205},
        {"Hub", 116, 35, 50},
        {"Gwadar", 121, 600, 780},
        {"Gilgit", 77, 220, 350},
        {"Hunza", 123, 100, 150},
        {"Skardu", 123, 200, 300},
        {"Muzaffarabad", 75, 65, 100},
        {"Bagh", 126, 90, 140},
        {"Mirpur (AJK)", 94, 60, 90},
    };
    for (const CityStop &city : cities) {
        int station = network.addStation(city.name);
        if (!network.setRoad(city.parent, station, city.km, city.minutes, 0, true))
            return reportError("Could not connect city");
    }
    // Extra intercity roads give the route planner alternative paths.
    network.setRoad(78, 74, 22, 35, 0, true); // Havelian - Abbottabad
    network.setRoad(92, 90, 38, 55, 0, true); // Taxila - Rawalpindi
    network.setRoad(93, 91, 55, 75, 0, true); // Attock - Wah Cantt
    network.setRoad(97, 104, 130, 170, 0, true); // Lahore - Okara
    network.setRoad(102, 101, 90, 120, 0, true); // Chiniot - Sargodha
    network.setRoad(110, 111, 60, 90, 0, true); // Larkana - Shikarpur
    network.setRoad(120, 121, 300, 420, 0, true); // Khuzdar - Hub
    network.setRoad(127, 128, 110, 160, 0, true); // Bagh - Mirpur (AJK)
    for (int id = 225; id <= 248; ++id)
        if (!addUser(id, "Demo Driver " + to_string(id), "2222", Driver))
            return reportError("Could not create intercity driver");
    // Two services per new city: one in each direction on its connecting road.
    for (int j = 0; j < 56; ++j) {
        int station = 73 + j;
        int parent = cities[j].parent;
        int driver = 225 + j % 24;
        int capacity = 12 + 4 * (j % 5);
        if (!addTrip(vehicle++, driver, parent, station, 360 + 30 * (j % 12),
                     capacity, cities[j].name + " Express") ||
            !addTrip(vehicle++, driver, station, parent, 960 + 30 * (j % 12),
                     capacity, cities[j].name + " Return"))
            return reportError("Could not create intercity service");
    }

    return true;
}
bool TransportSystem::exists() const {
    return fileExists(file) || fileExists(file + ".bak");
}
// Recursive median-first output keeps the schedule BST reasonably balanced
// when it is reconstructed from the snapshot. No recursive lambda is needed.
void TransportSystem::writeBalancedTrips(ofstream &out, const vector<int> &ids,
                                         size_t left, size_t right) const {
    if (left >= right)
        return;
    size_t middle = left + (right - left) / 2;
    int id = ids[middle];
    Trip *t = trip(id);
    out << "T " << id << ' ' << t->driver << ' ' << t->source << ' ' << t->destination << ' '
        << t->departure << ' ' << t->capacity << ' ' << t->active << ' ' << quoteText(t->name) << '\n';
    writeBalancedTrips(out, ids, left, middle);
    writeBalancedTrips(out, ids, middle + 1, right);
}

// Write all records to a text snapshot. Return false if writing or replacing fails.
bool TransportSystem::save() const {
    // Save a complete snapshot to a temporary file before replacing the previous one.
    string tmp = file + ".tmp";
    string backup = file + ".bak";
    // The chosen directory must already exist. A plain filename works anywhere.
    ofstream out(tmp, ios::trunc);
    if (!out)
        return reportError("Cannot open snapshot for writing; check the data path");
    out << "SMART_TRANSPORT 1\n";
    for (int i = 1; i <= network.size(); ++i)
        out << "S " << i << ' ' << quoteText(network.name(i)) << '\n';
    for (int i = 1; i <= network.size(); ++i)
        for (const Road &e : network.neighbors(i))
            if (i < e.to)
                out << "R " << i << ' ' << e.to << ' ' << e.km << ' ' << e.minutes << ' ' << e.delay
                    << ' ' << e.open << '\n';
    for (int id : users.keys()) {
        const User &u = *user(id);
        out << "U " << id << ' ' << u.role << ' ' << quoteText(u.name) << ' '
            << quoteText(u.pin) << '\n';
    }
    // Save in schedule-tree preorder-like balanced insertion order to avoid sorted-key BST reload
    // degeneration.
    vector<int> ids = schedule(0, 1439);
    writeBalancedTrips(out, ids, 0, ids.size());
    for (const Booking &b : bookings.values()) {
        out << "B " << b.id << ' ' << b.passenger << ' ' << b.trip << ' ' << b.seat << ' ' << b.fare
            << ' ' << b.status << '\n';
    }
    out << "END\n";
    out.close();
    if (!out)
        return reportError("Snapshot write failed");
    // rename() and remove() are simple file operations from <cstdio>.
    // Keep the previous good file as a backup before installing the new file.
    if (fileExists(file)) {
        if (fileExists(backup) && remove(backup.c_str()) != 0)
            return reportError("Cannot remove previous backup; check data path");
        if (rename(file.c_str(), backup.c_str()) != 0)
            return reportError("Cannot create backup; check data path");
    }
    if (rename(tmp.c_str(), file.c_str()) != 0) {
        if (!fileExists(file) && fileExists(backup)) rename(backup.c_str(), file.c_str());
        return reportError("Cannot install snapshot; check data path");
    }
    return true;
}
bool TransportSystem::load(){
    string source=file;
    if(!fileExists(file)){
        source=file+".bak";
    }
    ifstream in(source);
    string line;
    if(!getline(in, line)){
        return reportError("Cannot read snapshot header; check data path");
    }
    if(!line.empty() && line.back()=='\r'){
        line.pop_back();
    }
    if(line!="SMART_TRANSPORT 1"){
        return reportError("Invalid snapshot header");
    }
    bool end=false;
    int lastBooking=0;
    while(getline(in, line)){
        if(!line.empty() && line.back()=='\r'){
            line.pop_back();
        }
        if(line=="END"){
            end=true;
            break;
        }
        RecordReader row(line);
        string type;
        bool ok=false;
        if(!row.readWord(type)){
            return reportError("Empty snapshot row");
        }
        if(type=="S"){
            int id;
            string n;
            if(row.readInt(id) && row.readText(n)){
                ok=id==network.size()+1 && network.addStation(n)==id;
            }
        }
        else if(type=="R"){
            int a, b, k, m, d, o;
            if(row.readInt(a) && row.readInt(b) && row.readInt(k) &&
               row.readInt(m) && row.readInt(d) && row.readInt(o)){
                ok=(o==0 || o==1) && !network.road(a, b) &&
                   network.setRoad(a, b, k, m, d, o!=0);
            }
        }
        else if(type=="U"){
            int id, r;
            string n, p;
            if(row.readInt(id) && row.readInt(r) && row.readText(n) && row.readText(p)){
                ok=r>=0 && r<=2 && addUser(id, n, p, r);
            }
        }
        else if(type=="T"){
            int id, d, a, b, dep, c, active;
            string n;
            if(row.readInt(id) && row.readInt(d) && row.readInt(a) && row.readInt(b) &&
               row.readInt(dep) && row.readInt(c) && row.readInt(active) && row.readText(n)){
                ok=(active==0 || active==1) && addTrip(id, d, a, b, dep, c, n, active!=0);
            }
        }
        else if(type=="B"){
            Booking b{};
            int status;
            if(row.readInt(b.id) && row.readInt(b.passenger) && row.readInt(b.trip) &&
               row.readInt(b.seat) && row.readLong(b.fare) && row.readInt(status) &&
               status>=0 && status<=2 && b.id>lastBooking){
                b.status=status;
                ok=addBookingRecord(b);
                lastBooking=b.id;
            }
        }
        if(!ok || !row.finished()){
            return reportError("Invalid snapshot row: "+line.substr(0, 1));
        }
    }
    if(!end){
        return reportError("Incomplete snapshot (missing END)");
    }
    while(getline(in, line)){
        if(!line.empty() && line!="\r"){
            return reportError("Unexpected data after END");
        }
    }
    for(int id:trips.keys()){
        Trip* t=trip(id);
        if(!t->waiting.empty() && t->freeSeat()){
            return reportError("Invalid waitlist: empty seats");
        }
    }
    return true;
}
