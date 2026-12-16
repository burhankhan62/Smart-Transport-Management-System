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
static int number(const string& prompt, int low, int high){
    while(!inputEnded && !saveFailed){
        string input=text(prompt);
        if(inputEnded){
            return 0;
        }
        long long x;
        if(parseNumber(input, x) && x>=low && x<=high){
            return (int)x;
        }
        cout<<"Enter a whole number between "<<low<<" and "<<high<<".\n";
    }
    return 0;
}

static void heading(const string& title){
    cout<<"\n============================================================\n"
         <<title<<"\n============================================================\n";
}

static string timeLabel(int m){
    string hour=to_string(m/60);
    string minute=to_string(m%60);
    if(m/60<10){
        hour="0"+hour;
    }
    if(m%60<10){
        minute="0"+minute;
    }
    return hour+":"+minute;
}

static int departure(const string& prefix){
    int h=number(prefix+" hour (0-23): ", 0, 23);
    return 60*h+number(prefix+" minute (0-59): ", 0, 59);
}

static bool showPage(int shown,int limit,const char* columns){
    if(shown%limit!=0){
        return true;
    }
    if(shown>0 && !number("Next page? (1=yes, 0=stop listing): ",0,1)){
        return false;
    }
    cout<<"\n"<<columns<<"\n----------------------------------------\n";
    return true;
}

static void stations(const Graph& g){
    for(int i=1; i<=g.size(); i++){
        if(!showPage(i-1,15,"ID | Station")){
            break;
        }
        cout<<"  "<<i<<" | "<<g.name(i)<<'\n';
    }
}

static void roads(const Graph& g){
    heading("TRANSPORT NETWORK | adjacency list");
    stations(g);
    int shown=0;
    for(int i=1; i<=g.size(); i++){
        for(const Road& e:g.neighbors(i)){
            string state="CLOSED";
            if(e.open){
                state="OPEN";
            }
            if(i<e.to){
                if(!showPage(shown,15,"Road connections | Distance | Travel time + delay | Status")){
                    return;
                }
                shown++;
                cout<<i<<" <-> "<<e.to<<" | "<<e.km<<" km | "<<e.minutes<<" min + "
                     <<e.delay<<" delay | "<<state<<'\n';
            }
        }
    }
}

struct Endpoints{
    int source, destination;
};

static Endpoints endpoints(const Graph& g){
    stations(g);
    int a=number("Source station ID: ", 1, g.size());
    int b=number("Destination station ID: ", 1, g.size());
    return {a, b};
}

static void printRoute(const Graph& g, const Route& r, const string& label){
    cout<<label<<":";
    if(!r.found()){
        cout<<" No open route found.\n";
        return;
    }
    cout<<"\n  ";
    size_t column=2;
    for(size_t i=0; i<r.stops.size(); i++){
        const string& station=g.name(r.stops[i]);
        if(i){
            cout<<" ->";
            column+=3;
            if(column+1+station.size()>92){
                cout<<"\n  ";
                column=2;
            }
            else{
                cout<<' ';
                column++;
            }
        }
        cout<<station;
        column+=station.size();
    }
    cout<<"\n  "<<r.km<<" km | "<<r.minutes<<" min | "<<r.stops.size()-1
         <<" road hops | PKR "<<r.fare()<<"\n";
}

static void routeMenu(const Graph& g){
    heading("SMART ROUTE PLANNER | Dijkstra + BFS");
    Endpoints points=endpoints(g);
    int a=points.source, b=points.destination;
    if(a==b){
        cout<<"Choose distinct stations.\n";
        return;
    }
    Route shortest=g.shortest(a, b, Distance);
    Route fastest=g.shortest(a, b, Time);
    Route hops=g.fewestStops(a, b);
    printRoute(g, shortest, "Shortest distance");
    printRoute(g, fastest, "Fastest time (booking route)");
    printRoute(g, hops, "Fewest road hops (BFS)");
    vector<FareQuote> fares;
    if(shortest.found()){
        fares.push_back({shortest.fare(), "Distance"});
    }
    if(fastest.found()){
        fares.push_back({fastest.fare(), "Time"});
    }
    if(hops.found()){
        fares.push_back({hops.fare(), "Hops"});
    }
    bubbleSort(fares);
    if(!fares.empty()){
        cout<<"Fare comparison (bubble sort): ";
        for(const FareQuote& quote:fares){
            cout<<quote.label<<"="<<quote.fare<<" PKR; ";
        }
        cout<<'\n';
    }
    if(number("Find alternative fastest route? (1=yes, 0=no): ", 0, 1)){
        printRoute(g, g.alternative(a, b, Time), "Best distinct alternative");
    }
}

static void showTrip(const TransportSystem& s, int id, bool route=false){
    const Trip* t=s.trip(id);
    if(!t){
        cout<<"Vehicle not found.\n";
        return;
    }
    string state="PAUSED";
    if(t->active){
        state="ACTIVE";
    }
    cout<<"Vehicle "<<t->id<<" | "<<t->name<<" | Driver "<<t->driver<<" | "
         <<state<<'\n'
         <<"  "<<s.graph().name(t->source)<<" -> "<<s.graph().name(t->destination)
         <<" | Dep "<<timeLabel(t->departure)<<" | Free "<<t->freeCount()<<'/'
         <<t->capacity<<" | Waiting "<<t->waiting.size()<<'\n';
    if(route){
        printRoute(s.graph(), s.graph().shortest(t->source, t->destination, Time),
                   "  Current fastest route");
    }
}

static void showTrips(const TransportSystem& s, const vector<int>& ids){
    if(ids.empty()){
        cout<<"No matching vehicles.\n";
    }
    int shown=0;
    for(int id:ids){
        if(!showPage(shown,10,"Vehicle ID | Name | Driver | Status\n  Route | Departure | Free seats | Waiting")){
            break;
        }
        showTrip(s, id);
        shown++;
    }
}

static void availableVehicles(const TransportSystem& s){
    heading("AVAILABLE VEHICLES | ID, route, departure and seats");
    cout<<"Active services with an open route; FULL means waitlist only.\n";
    int listed=0;
    for(int id:s.tripIds()){
        const Trip* t=s.trip(id);
        if(!t->active || !s.graph().shortest(t->source, t->destination, Time).found()){
            continue;
        }
        if(!showPage(listed,10,"Vehicle ID | Name | Route | Departure | Free seats | Status")){
            break;
        }
        string availability="FULL - WAITLIST";
        if(t->freeCount()>0){
            availability="AVAILABLE";
        }
        cout<<"ID "<<id<<" | "<<t->name<<" | "<<t->source<<' '<<s.graph().name(t->source)
             <<" -> "<<t->destination<<' '<<s.graph().name(t->destination)
             <<" | "<<timeLabel(t->departure)<<" | Free "<<t->freeCount()<<'/'<<t->capacity
             <<" | "<<availability<<'\n';
        listed++;
    }
    cout<<"Listed services: "<<listed<<'\n';
    if(!listed){
        cout<<"No active vehicles with an open route.\n";
    }
}

static void showBooking(const TransportSystem& s, int id){
    const Booking* b=s.booking(id);
    if(!b){
        return;
    }
    cout<<"Booking "<<id<<" | Passenger "<<b->passenger<<" | Vehicle "<<b->trip<<" | "
         <<statusName(b->status)<<" | Quoted fare PKR "<<b->fare;
    if(b->seat){
        cout<<" | Seat "<<b->seat;
    }
    if(b->status==Waiting){
        cout<<" | Queue position "<<s.waitPosition(id);
    }
    cout<<'\n';
}

static void showBookings(const TransportSystem& s, const vector<int>& ids){
    if(ids.empty()){
        cout<<"No bookings.\n";
    }
    int shown=0;
    for(int id:ids){
        if(!showPage(shown,15,"Booking ID | Passenger | Vehicle | Status | Fare | Seat or queue position")){
            break;
        }
        showBooking(s, id);
        shown++;
    }
}

static void seatMap(const Trip& t){
    cout<<"Seat map (array; -- = free, number = booking ID)\n";
    for(size_t i=0; i<t.seats.size(); i++){
        cout<<'['<<i+1<<':';
        if(t.seats[i]){
            cout<<t.seats[i];
        }
        else{
            cout<<"--";
        }
        cout<<"] ";
        if((i+1)%5==0){
            cout<<'\n';
        }
    }
    cout<<'\n';
}

static void saveOrStop(TransportSystem& s){
    if(inputEnded || saveFailed){
        return;
    }
    if(!s.save()){
        cerr<<"Changes could not be saved. Program stopped; check the data path.\n";
        saveFailed=true;
    }
}

static void saveResult(TransportSystem& s, bool success){
    if(inputEnded || saveFailed){
        return;
    }
    if(success){
        saveOrStop(s);
        if(!saveFailed){
            cout<<"Success. Records saved.\n";
        }
    }
    else{
        cout<<"Operation rejected. Check IDs, values or existing records.\n";
    }
}

struct Request{
    int priority, sequence, passenger, source;
};

struct Session{
    vector<Request> requests;
    int sequence=0;
};

static int nextRequest(const vector<Request>& requests){
    int best=0;
    for(int i=1; i<(int)requests.size(); i++){
        if(requests[i].priority<requests[best].priority ||
            (requests[i].priority==requests[best].priority &&
             requests[i].sequence<requests[best].sequence)){
            best=i;
        }
    }
    return best;
}

static void dispatch(TransportSystem& s, Session& session){
    if(session.requests.empty()){
        cout<<"No pending dispatch requests.\n";
        return;
    }
    int requestIndex=nextRequest(session.requests);
    Request r=session.requests[requestIndex];
    int bestId=0;
    long long bestMinutes=0;
    for(int id:s.tripIds()){
        Trip* t=s.trip(id);
        if(!t->active || !t->freeCount()){
            continue;
        }
        int location=t->source;
        if(!t->loop.empty()){
            location=t->loop.get();
        }
        Route path=s.graph().shortest(location, r.source, Time);
        if(path.found() && (bestId==0 || path.minutes<bestMinutes ||
            (path.minutes==bestMinutes && id<bestId))){
            bestId=id;
            bestMinutes=path.minutes;
        }
    }
    cout<<"Next request #"<<r.sequence<<" | passenger "<<r.passenger<<" | priority "
         <<r.priority<<'\n';
    if(bestId==0){
        cout<<"No reachable available vehicle; request remains pending.\n";
        return;
    }
    long long minutes=bestMinutes;
    int id=bestId;
    cout<<"Suggested vehicle "<<id<<" | simulated pickup ETA "<<minutes<<" min.\n";
    cout<<"Recommendation only; no seat or vehicle is reserved.\n";
    if(number("Acknowledge and remove request? (1=yes,0=no): ", 0, 1)){
        session.requests.erase(session.requests.begin()+requestIndex);
    }
}

static void manageRoads(TransportSystem& s){
    while(!inputEnded && !saveFailed){
        heading("ROAD AND TRAFFIC MANAGEMENT");
        cout<<"1. Add/update road\n2. Change traffic delay / open status\n3. Remove road\n4. "
                "Undo last road edit (array stack)\n5. View network\n0. Back\n";
        int c=number("Choice: ", 0, 5);
        if(!c){
            return;
        }
        if(c==4){
            saveResult(s, s.undoRoad());
            continue;
        }
        if(c==5){
            roads(s.graph());
            continue;
        }
        Endpoints points=endpoints(s.graph());
        int a=points.source, b=points.destination;
        if(c==3){
            saveResult(s, s.deleteRoad(a, b));
            continue;
        }
        int km=0, minutes=0;
        if(c==2){
            const Road* e=s.graph().road(a, b);
            if(!e){
                cout<<"Road not found.\n";
                continue;
            }
            km=e->km;
            minutes=e->minutes;
        }
        else{
            km=number("Distance km: ", 1, 100000);
            minutes=number("Base minutes: ", 1, 100000);
        }
        int delay=number("Extra traffic delay (minutes): ", 0, 100000);
        bool open=number("Open? (1=yes,0=no): ", 0, 1)!=0;
        if(inputEnded){
            return;
        }
        saveResult(s, s.editRoad(a, b, km, minutes, delay, open));
    }
}

// A sorting record holds the value to sort on and the associated vehicle ID.
static void manageVehicles(TransportSystem &s) {
    while (!inputEnded && !saveFailed) {
        heading("VEHICLE MANAGEMENT | AVL + BST + hash table");
        cout << "1. Add vehicle\n2. Remove unused vehicle\n3. Lookup by ID (hash)\n4. List by ID "
                "(AVL inorder)\n5. Departure range (BST)\n6. Sort by capacity (quick sort)\n7. "
                "Pause/resume vehicle\n8. Find ID in sorted array (binary search)\n0. Back\n";
        int c = number("Choice: ", 0, 8);
        if (!c)
            return;
        if (c == 1) {
            int id = number("Vehicle ID: ", 1, 100000000);
            string name = text("Vehicle name: ");
            int driver = number("Driver ID: ", 1, 100000000);
            Endpoints points = endpoints(s.graph());
            int a = points.source, b = points.destination;
            int dep = departure("Departure");
            int cap = number("Capacity: ", 1, 200);
            if (inputEnded) return;
            saveResult(s, s.addTrip(id, driver, a, b, dep, cap, name));
        }
        if (c == 2)
            saveResult(s, s.removeTrip(number("Vehicle ID: ", 1, 100000000)));
        if (c == 3)
            showTrip(s, number("Vehicle ID: ", 1, 100000000), true);
        if (c == 4)
            showTrips(s, s.tripIds());
        if (c == 5) {
            int first = departure("From"), last = departure("To");
            if (first > last)
                cout << "Use a same-day interval.\n";
            else
                showTrips(s, s.schedule(first, last));
        }
        if (c == 6) {
            vector<int> ids = s.tripIds();
            vector<SortKey> keys;
            for (int id : ids) keys.push_back({s.trip(id)->capacity, id});
            quickSort(keys);
            ids.clear();
            for (const SortKey &key : keys) ids.push_back(key.id);
            showTrips(s, ids);
        }
        if (c == 7) {
            int id = number("Vehicle ID: ", 1, 100000000);
            bool active = number("Active? (1=yes,0=no): ", 0, 1) != 0;
            if (inputEnded) return;
            saveResult(s, s.setActive(id, active));
        }
        if (c == 8) {
            vector<int> ids = s.tripIds();
            int id = number("Vehicle ID: ", 1, 100000000);
            int index = binarySearch(ids, id);
            cout << "Sorted array index (zero-based): " << index << '\n';
            if (index >= 0)
                showTrip(s, id);
        }
    }
}
static void registerUser(TransportSystem &s, int r) {
    int id = number("New unique user ID: ", 1, 100000000);
    if (s.user(id) != nullptr) {
        cout << "User ID already exists. Please choose a different ID.\n";
        return;
    }
    string name = text("Name: ");
    string pin = text("Demo PIN: ");
    if (inputEnded) return;
    saveResult(s, s.addUser(id, name, pin, r));
}
static void showUsers(const TransportSystem& s){
    int shown=0;
    for(int id:s.userIds()){
        if(!showPage(shown,15,"User ID | Role | Name")){
            break;
        }
        const User* u=s.user(id);
        cout<<id<<" | "<<roleName(u->role)<<" | "<<u->name<<'\n';
        shown++;
    }
}

// Administrator options: graph, vehicle records, reports and dispatch.
static void adminMenu(TransportSystem &s, Session &session, const User &u) {
    while (!inputEnded && !saveFailed) {
        heading("ADMIN PANEL | " + u.name);
        cout << "1. Add station\n2. Manage roads and traffic\n3. Manage vehicles\n4. Register "
                "driver\n5. List users (merge sort)\n6. View all bookings\n7. Network and booking "
                "statistics\n8. DFS reachable stations\n9. Process simulated priority "
                "dispatch\n10. Route planner\n0. Logout\n";
        int c = number("Choice: ", 0, 10);
        if (!c)
            return;
        switch (c) {
        case 1: {
            string name = text("Station name: ");
            if (inputEnded) return;
            int id = s.graph().addStation(name);
            if (id)
                cout << "Station ID: " << id << '\n';
            saveResult(s, id != 0);
            break;
        }
        case 2:
            manageRoads(s);
            break;
        case 3:
            manageVehicles(s);
            break;
        case 4:
            registerUser(s, Driver);
            break;
        case 5:
            showUsers(s);
            break;
        case 6:
            showBookings(s, s.tripBookings(0));
            break;
        case 7:
            s.showStats();
            break;
        case 8: {
            stations(s.graph());
            vector<int> order = s.graph().explore(number("Start station: ", 1, s.graph().size()));
            cout << "DFS order: ";
            for (int id : order)
                cout << id << ' ';
            cout << "\nReachable count: " << order.size() << '\n';
            break;
        }
        case 9:
            dispatch(s, session);
            break;
        case 10:
            routeMenu(s.graph());
            break;
        }
    }
}
// Passenger options: route search, booking, cancellation and history.
static void passengerMenu(TransportSystem &s, Session &session, const User &u) {
    while (!inputEnded && !saveFailed) {
        heading("PASSENGER PANEL | " + u.name);
        cout << "1. Plan route / compare fares\n2. Find and rank available vehicles\n3. Book "
                "ticket / join waitlist\n4. Cancel my ticket\n5. My booking history\n6. My waiting "
                "position\n7. Submit simulated priority dispatch request\n8. View all available vehicles\n0. Logout\n";
        int c = number("Choice: ", 0, 8);
        if (!c)
            return;
        if (c == 1)
            routeMenu(s.graph());
        if (c == 2) {
            Endpoints points = endpoints(s.graph());
            int a = points.source, b = points.destination;
            heading("VEHICLES | seats first, earliest departure next");
            showTrips(s, s.rankedTrips(a, b));
        }
        if (c == 8)
            availableVehicles(s);
        if (c == 3) {
            Endpoints points={0,0};
            int id=number("Vehicle ID (-1=find by route, 0=back): ",-1,100000000);
            if(id==-1){
                points=endpoints(s.graph());
                if(inputEnded) return;
                vector<int> ids=s.rankedTrips(points.source,points.destination);
                showTrips(s,ids);
                if(ids.empty()) continue;
                id=number("Vehicle ID (0=back): ",0,100000000);
            }
            if (!id) continue;
            Trip *t = s.trip(id);
            if (!t) {
                cout << "Vehicle not found.\n";
                continue;
            }
            if(points.source && (t->source!=points.source || t->destination!=points.destination)){
                cout<<"Choose a vehicle from the selected route.\n";
                continue;
            }
            if (!t->active || !s.graph().shortest(t->source, t->destination, Time).found()) {
                cout << "Vehicle unavailable: paused or no open route. Choose another vehicle.\n";
                continue;
            }
            showTrip(s, id, true);
            if (!number("Accept quote and reserve/join waitlist? (1=yes,0=no): ", 0, 1))
                continue;
            string message;
            int b = s.book(u.id, id, message);
            cout << message << '\n';
            if (b) {
                saveOrStop(s);
                if (!saveFailed) showBooking(s, b);
            }
        }
        if (c == 4) {
            string message;
            bool ok = s.cancel(u.id, number("Booking ID: ", 1, 99999999), message);
            cout << message << '\n';
            if (ok)
                saveOrStop(s);
        }
        if (c == 5) {
            bool newest = number("Newest first? (1=yes,0=oldest first): ", 0, 1) != 0;
            showBookings(s, s.history(u.id, newest));
        }
        if (c == 6) {
            int id = number("Booking ID: ", 1, 99999999);
            const Booking *b = s.booking(id);
            if (b && b->passenger == u.id)
                showBooking(s, id);
            else
                cout << "Not your booking.\n";
        }
        if (c == 7) {
            stations(s.graph());
            int a = number("Pickup station: ", 1, s.graph().size());
            int priority = number("Simulated priority (1=high, 2=medium, 3=normal): ", 1, 3);
            if (inputEnded) return;
            session.requests.push_back({priority, ++session.sequence, u.id, a});
            cout << "Queued classroom request #" << session.sequence
                 << ". Not a real emergency service.\n";
        }
    }
}
// Driver options: only the assigned vehicles can be accessed.
static void driverMenu(TransportSystem &s, const User &u) {
    while (!inputEnded && !saveFailed) {
        heading("DRIVER PANEL | " + u.name);
        cout << "1. My assigned vehicles (insertion sort by departure)\n2. Show current route\n3. "
                "View seat map / passenger manifest\n4. Pause/resume my vehicle\n5. Start circular "
                "shuttle simulation\n6. Advance to next stop\n0. Logout\n";
        int c = number("Choice: ", 0, 6);
        if (!c)
            return;
        if (c == 1) {
            vector<int> ids = s.tripIds();
            vector<SortKey> keys;
            // Select only this driver's vehicles and sort by departure time.
            for (int id : ids) {
                Trip *vehicle = s.trip(id);
                if (vehicle->driver == u.id) keys.push_back({vehicle->departure, id});
            }
            insertionSort(keys);
            ids.clear();
            for (const SortKey &key : keys) ids.push_back(key.id);
            showTrips(s, ids);
            continue;
        }
        int id = number("Vehicle ID: ", 1, 100000000);
        Trip *t = s.trip(id);
        if (!t || t->driver != u.id) {
            cout << "Not your assigned vehicle.\n";
            continue;
        }
        if (c == 2)
            showTrip(s, id, true);
        if (c == 3) {
            seatMap(*t);
            showBookings(s, s.tripBookings(id));
        }
        if (c == 4) {
            bool active = number("Active? (1=yes,0=no): ", 0, 1) != 0;
            if (inputEnded) return;
            saveResult(s, s.setActive(id, active, u.id));
        }
        if (c == 5) {
            if (s.startLoop(u.id, id)) {
                cout << "Circular route: ";
                for (int station : t->loop.values()) cout << s.graph().name(station) << " -> ";
                cout << s.graph().name(t->loop.get()) << " (repeat)\n";
            } else
                cout << "No open route / paused vehicle.\n";
        }
        if (c == 6) {
            int station = s.advanceLoop(u.id, id);
            if (station)
                cout << "Simulated current stop: " << s.graph().name(station) << '\n';
            else
                cout << "Start or restart the loop first.\n";
        }
    }
}
// All three roles share the same retry loop; 0 returns to the main menu.
static const User *loginMenu(const TransportSystem &s, int role) {
    heading(string(roleName(role)) + " LOGIN");
    while (!inputEnded && !saveFailed) {
        int id = number("User ID (0=back): ", 0, 100000000);
        if (id == 0) return nullptr;
        string pin = text("PIN: ");
        if (inputEnded) return nullptr;
        const User *u = s.login(id, pin, role);
        if (u) {
            cout << "Login successful. Welcome, " << u->name << "!\n";
            return u;
        }
        cout << "Incorrect user ID or PIN, or wrong login role. Please try again.\n"
             << "Enter your credentials again, or enter 0 as the user ID to go back.\n";
    }
    return nullptr;
}

// Program starts here. Command-line flags are only for testing or selecting a data file.
int main(int argc, char *argv[]) {
    string file = "transport.txt";
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--data" && i + 1 < argc)
            file = argv[++i];
        else {
            cerr << "Usage: smart_transport [--data FILE]\n";
            return 2;
        }
    }
    TransportSystem s(file);
    if (s.exists()) {
        if (!s.load()) {
            cerr << "Program stopped to avoid overwriting invalid data.\n";
            return 1;
        }
    } else {
        if (!s.seed() || !s.save()) return 1;
    }
    if (s.graph().size() < 2) {
        cerr << "At least two stations required.\n";
        return 1;
    }
    cout << "Loaded " << s.graph().size() << " stations and " << s.tripCount()
         << " vehicles from " << file << "\n";
    Session session;
    while (!inputEnded && !saveFailed) {
        heading("SMART TRANSPORT MANAGEMENT SYSTEM | CS-214");
        cout << "Console edition - educational simulation\n1. Administrator login\n2. "
                "Passenger login\n3. Driver login\n4. Register passenger\n5. View network\n6. "
                "Public route planner\n7. View all available vehicles\n0. Exit\n";
        int c = number("Choice: ", 0, 7);
        if (!c) {
            cout << "Goodbye. Saved records are retained.\n";
            return 0;
        }
        if (c == 4) {
            registerUser(s, Passenger);
            continue;
        }
        if (c == 5) {
            roads(s.graph());
            continue;
        }
        if (c == 6) {
            routeMenu(s.graph());
            continue;
        }
        if (c == 7) {
            availableVehicles(s);
            continue;
        }
        int r = Driver;
        if (c == 1) r = Admin;
        else if (c == 2) r = Passenger;
        const User *u = loginMenu(s, r);
        if (!u) continue;
        if (r == Admin)
            adminMenu(s, session, *u);
        else if (r == Passenger)
            passengerMenu(s, session, *u);
        else
            driverMenu(s, *u);
    }
    if (saveFailed) return 1;
    return 0;
}
