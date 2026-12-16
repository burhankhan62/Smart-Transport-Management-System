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

static void stations(const Graph& g){
    cout<<"Station IDs (simulated network):\n";
    for(int i=1; i<=g.size(); i++){
        cout<<"  "<<i<<" - "<<g.name(i)<<'\n';
    }
}

static void roads(const Graph& g){
    heading("TRANSPORT NETWORK | adjacency list");
    stations(g);
    cout<<"\nRoad connections (undirected):\n";
    for(int i=1; i<=g.size(); i++){
        for(const Road& e:g.neighbors(i)){
            string state="CLOSED";
            if(e.open){
                state="OPEN";
            }
            if(i<e.to){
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
    for(int id:ids){
        showTrip(s, id);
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
    for(int id:ids){
        showBooking(s, id);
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
