#ifndef GRAPH_HPP
#define GRAPH_HPP
#include "structures.hpp"
#include <string>
#include <vector>

using namespace std;

struct Route {
    vector<int> stops;
    long long km = 0, minutes = 0;
    bool found() const {
        return !stops.empty();
    }
    long long fare() const {
        if (found()) return 50 + 12 * km;
        return 0;
    }
};
class Graph {
    vector<string> names{""}; // index 0 is unused; station IDs start at 1.
    vector<vector<Road>> adj{1}; // adjacency list: one row of roads per station.
    void updateOneRoad(int u, int v, int km, int minutes, int delay, bool open);
    void removeOneRoad(int u, int v);

  public:
    int size() const {
        return (int)names.size() - 1;
    }
    bool valid(int id) const {
        return id > 0 && id <= size();
    }
    const string &name(int id) const {
        return names.at(id);
    }
    const vector<Road> &neighbors(int id) const {
        return adj.at(id);
    }
    int addStation(const string &name);
    const Road *road(int a, int b) const;
    bool setRoad(int a, int b, int km, int minutes, int delay, bool open);
    bool removeRoad(int a, int b);
    Route shortest(int a, int b, int metric, int bannedA = 0, int bannedB = 0) const;
    Route alternative(int a, int b, int metric) const;
    Route fewestStops(int a, int b) const;
    vector<int> explore(int a) const;
    Route describe(const vector<int> &path) const;
};

#endif
