#include "graph.hpp"

using namespace std;

int Graph::addStation(const string &n) {
    if (n.empty() || n.size() > 80 || size() >= 100000 ||
        n.find_first_not_of(' ') == string::npos ||
        n.find_first_of("\r\n\t") != string::npos)
        return 0;
    names.push_back(n);
    adj.emplace_back();
    return size();
}
const Road *Graph::road(int a, int b) const {
    if (!valid(a) || !valid(b))
        return nullptr;
    for (const Road &e : adj[a])
        if (e.to == b)
            return &e;
    return nullptr;
}
bool Graph::setRoad(int a, int b, int km, int minutes, int delay, bool open) {
    if (!valid(a) || !valid(b) || a == b || km < 1 || km > 100000 || minutes < 1 ||
        minutes > 100000 || delay < 0 || delay > 100000)
        return false;
    // An undirected road must appear in both adjacency lists.
    updateOneRoad(a, b, km, minutes, delay, open);
    updateOneRoad(b, a, km, minutes, delay, open);
    return true;
}
void Graph::updateOneRoad(int u, int v, int km, int minutes, int delay, bool open) {
    Road newRoad = {v, km, minutes, delay, open};
    for (size_t i = 0; i < adj[u].size(); i++) {
        if (adj[u][i].to == v) {
            adj[u][i] = newRoad;
            return;
        }
    }
    adj[u].push_back(newRoad);
}
void Graph::removeOneRoad(int u, int v) {
    for (size_t i = 0; i < adj[u].size(); i++) {
        if (adj[u][i].to == v) {
            adj[u].erase(adj[u].begin() + i);
            return;
        }
    }
}
bool Graph::removeRoad(int a, int b) {
    if (road(a, b) == nullptr) return false;
    removeOneRoad(a, b);
    removeOneRoad(b, a);
    return true;
}
Route Graph::describe(const vector<int> &path) const {
    if (path.empty())
        return {};
    for (int id : path)
        if (!valid(id))
            return {};
    Route result;
    result.stops = path;
    for (size_t i = 1; i < path.size(); ++i) {
        const Road *e = road(path[i - 1], path[i]);
        if (!e || !e->open)
            return {};
        result.km += e->km;
        result.minutes += e->minutes + e->delay;
    }
    return result;
}
// Parent links point backward; a linked stack reverses the route for display.
static vector<int> reconstruct(int a, int b, const vector<int> &parent) {
    LinkedStack stack;
    for (int v = b; v != -1; v = parent[v]) {
        stack.push(v);
        if (v == a)
            break;
    }
    vector<int> path;
    while (!stack.empty())
        path.push_back(stack.pop());
    if (!path.empty() && path.front() == a) return path;
    return vector<int>();
}
Route Graph::shortest(int a, int b, int metric, int bannedA, int bannedB) const {
    if (!valid(a) || !valid(b))
        return {};
    // Initially all stations have unknown (infinite) distance.
    const long long INF = 1000000000000LL;
    vector<long long> dist(size() + 1, INF);
    vector<int> parent(size() + 1, -1);
    // Pick the unvisited station with the smallest distance by scanning the array.
    vector<bool> visited(size() + 1, false);
    dist[a] = 0;
    for (int step = 0; step < size(); step++) {
        int u = 0;
        for (int i = 1; i <= size(); i++) {
            if (!visited[i] && (u == 0 || dist[i] < dist[u])) u = i;
        }
        if (u == 0 || dist[u] == INF) break;
        visited[u] = true;
        long long cost = dist[u];
        if (u == b)
            break;
        for (const Road &e : adj[u]) {
            if (!e.open || (u == bannedA && e.to == bannedB) || (u == bannedB && e.to == bannedA))
                continue;
            long long weight = e.minutes + e.delay;
            if (metric == Distance) weight = e.km;
            // Relaxation: keep a shorter path and remember its parent.
            if (cost + weight < dist[e.to]) {
                dist[e.to] = cost + weight;
                parent[e.to] = u;
            }
        }
    }
    if (dist[b] == INF)
        return {};
    return describe(reconstruct(a, b, parent));
}
Route Graph::alternative(int a, int b, int metric) const {
    // Any distinct simple route omits at least one edge of the best route.
    // Re-run Dijkstra for each such exclusion; keep the cheapest alternative.
    Route primary = shortest(a, b, metric), best;
    for (size_t i = 1; i < primary.stops.size(); ++i) {
        Route candidate = shortest(a, b, metric, primary.stops[i - 1], primary.stops[i]);
        long long candidateCost = candidate.minutes;
        long long bestCost = best.minutes;
        if (metric == Distance) {
            candidateCost = candidate.km;
            bestCost = best.km;
        }
        if (candidate.found() && (!best.found() || candidateCost < bestCost))
            best = candidate;
    }
    return best;
}
Route Graph::fewestStops(int a, int b) const {
    if (!valid(a) || !valid(b))
        return {};
    vector<bool> seen(size() + 1, false);
    vector<int> parent(size() + 1, -1);
    // BFS uses an array queue; mark a station when enqueued to avoid duplicates.
    ArrayQueue q(size());
    q.push(a);
    seen[a] = true;
    while (!q.empty()) {
        int u = q.pop();
        if (u == b)
            break;
        for (const Road &e : adj[u])
            if (e.open && !seen[e.to]) {
                seen[e.to] = true;
                parent[e.to] = u;
                q.push(e.to);
            }
    }
    if (seen[b]) return describe(reconstruct(a, b, parent));
    return Route();
}
vector<int> Graph::explore(int a) const {
    vector<int> order;
    if (!valid(a))
        return order;
    vector<bool> seen(size() + 1, false);
    // DFS uses LIFO: take the most recently pushed unvisited station.
    LinkedStack stack;
    stack.push(a);
    while (!stack.empty()) {
        int u = stack.pop();
        if (seen[u])
            continue;
        seen[u] = true;
        order.push_back(u);
        // Push neighbors in reverse order so the first neighbor is visited first.
        for (int i = (int)adj[u].size() - 1; i >= 0; i--) {
            Road e = adj[u][i];
            if (e.open && !seen[e.to]) stack.push(e.to);
        }
    }
    return order;
}