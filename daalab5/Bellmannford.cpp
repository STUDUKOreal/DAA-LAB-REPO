#include <iostream>
#include <vector>
#include <climits>
using namespace std;

struct Edge {
    int u, v, weight;
};

void bellmanFord(vector<Edge>& edges, int V, int source) {

    vector<int> dist(V, INT_MAX);
    dist[source] = 0;

    // Relax all edges V-1 times
    for (int i = 1; i <= V - 1; i++) {

        for (Edge e : edges) {

            if (dist[e.u] != INT_MAX &&
                dist[e.u] + e.weight < dist[e.v]) {

                dist[e.v] = dist[e.u] + e.weight;
            }
        }
    }

    // Check for negative cycle
    for (Edge e : edges) {

        if (dist[e.u] != INT_MAX &&
            dist[e.u] + e.weight < dist[e.v]) {

            cout << "Negative cycle exists";
            return;
        }
    }

    cout << "Vertex\tDistance\n";

    for (int i = 0; i < V; i++) {
        cout << i << "\t" << dist[i] << endl;
    }
}

int main() {

    int V = 5;

    vector<Edge> edges = {
        {0, 1, -1},
        {0, 2, 4},
        {1, 2, 3},
        {1, 3, 2},
        {1, 4, 2},
        {3, 2, 5},
        {3, 1, 1},
        {4, 3, -3}
    };

    bellmanFord(edges, V, 0);

    return 0;
}