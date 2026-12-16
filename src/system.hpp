#ifndef SYSTEM_HPP
#define SYSTEM_HPP
#include "graph.hpp"
#include <iostream>
#include <fstream>

using namespace std;

// Integer ID is the primary key. Roles are validated before modifying records.
struct Trip {
    int id, driver, source, destination, departure, capacity;
    string name;
    bool active;
    vector<int> seats; // zero means free; index+1 is seat number
    LinkedQueue waiting;
    CircularList loop;
    size_t records = 0;
    Trip(int i, int d, int s, int t, int dep, int cap, string n, bool a)
    {
        id = i;
        driver = d;
        source = s;
        destination = t;
        departure = dep;
        capacity = cap;
        name = n;
        active = a;
        seats.resize(capacity, 0); // Start with all seats empty.
    }
    int freeSeat() const;
    int freeCount() const;
};
class TransportSystem {
    Graph network;
    UserHash users;
    TripHash trips; // owns the Trip objects
    AVLTree vehicleIndex;
    BST scheduleIndex; // departure, vehicle ID
    BookingList bookings;
    BookingHash bookingIndex;
    HistoryHash histories; // owns the history lists
    RoadStack undo;
    int nextBooking = 1;
    string file;
    bool addBookingRecord(Booking b);
    void promote(Trip &t);
    void invalidateLoops();
    void writeBalancedTrips(ofstream &out, const vector<int> &ids, size_t left, size_t right) const;

  public:
    TransportSystem(string p) {
        file = p; // Selected text file path.
    }
    ~TransportSystem();
    // This system owns pointers, so copying it would cause double deletion.
    TransportSystem(const TransportSystem &) = delete;
    TransportSystem &operator=(const TransportSystem &) = delete;
    Graph &graph() {
        return network;
    }
    const Graph &graph() const {
        return network;
    }
    const User *user(int id) const {
        return users.find(id);
    }
    Trip *trip(int id) const {
        return trips.get(id);
    }
    const Booking *booking(int id) const {
        return bookingIndex.get(id);
    }
    bool addUser(int id, string name, string pin, int role);
    const User *login(int id, const string &pin, int role) const;
    bool addTrip(int id, int driver, int a, int b, int departure, int capacity, string name,
                 bool active = true);
    bool removeTrip(int id);
    bool setActive(int id, bool active, int driver = 0);
    bool editRoad(int a, int b, int km, int minutes, int delay, bool open);
    bool deleteRoad(int a, int b);
    bool undoRoad();
    vector<int> tripIds() const;
    vector<int> schedule(int first, int last) const;
    vector<int> matching(int a, int b) const;
    vector<int> rankedTrips(int a, int b) const;
    int book(int passenger, int tripId, string &message);
    bool cancel(int passenger, int bookingId, string &message);
    vector<int> history(int passenger, bool newest) const;
    vector<int> tripBookings(int tripId) const;
    int waitPosition(int bookingId) const;
    bool startLoop(int driver, int id);
    int advanceLoop(int driver, int id);
    void showStats() const;
    vector<int> userIds() const;
    bool seed();
    bool save() const;
    bool load();
    bool exists() const;
    size_t userCount() const {
        return users.size();
    }
    size_t tripCount() const {
        return trips.size();
    }
    size_t bookingCount() const {
        return bookings.size();
    }
    int avlHeight() const {
        return vehicleIndex.height();
    }
    int bstHeight() const {
        return scheduleIndex.height();
    }
};
const char *roleName(int role);
const char *statusName(int status);

#endif
