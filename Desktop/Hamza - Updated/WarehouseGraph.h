// -- Written by Hamza: Weighted warehouse graph with BFS connectivity and Dijkstra routing
#pragma once
#include "library.h"
#include "MinHeap.h"

struct RackLocationPair
{
    string rackID;
    string locationID;
};

struct EdgeNode
{
    string targetLocationID;
    int distance;
    string status;
    EdgeNode *next;

    // -- Constructs a pathway edge to a destination vertex
    EdgeNode(const string &target, int dist, const string &st = "OPEN")
        : targetLocationID(target), distance(dist), status(st), next(nullptr) {}
};

struct LocationVertex
{
    string locationID;
    string type;
    string name;
    EdgeNode *edgeHead;
    LocationVertex *next;

    // -- Constructs a warehouse location vertex with empty edge list
    LocationVertex(const string &id, const string &t, const string &n)
        : locationID(id), type(t), name(n), edgeHead(nullptr), next(nullptr) {}
};

struct RouteResult
{
    SinglyLinkedList<string> path;
    int totalDistance;
    int hopCount;
    bool reachable;

    // -- Initializes an empty unreachable route result
    RouteResult() : totalDistance(0), hopCount(0), reachable(false) {}
    // -- Resets the path list, metrics, and reachability state
    void clear()
    {
        path.clear();
        totalDistance = 0;
        hopCount = 0;
        reachable = false;
    }
};

class WarehouseGraph
{
private:
    LocationVertex *vertexHead;
    SinglyLinkedList<RackLocationPair> rackMappings;
    int vertexCount;

    // -- Checks whether a location ID follows the valid format
    bool isValidLocationID(const string &id) const;
    // -- Checks whether a location type is RACK, PACKING, or CHARGING
    bool isValidLocationType(const string &type) const;
    // -- Checks whether a line contains only digits
    bool isNumberLine(const string &line) const;
    // -- Strips surrounding whitespace from a text string
    string trimText(const string &text) const;
    // -- Returns the sequential index of a vertex ID or -1 if absent
    int getVertexIndex(const string &id) const;
    // -- Returns the vertex pointer corresponding to a sequential index
    LocationVertex *getVertexAt(int index) const;
    // -- Adds a directed edge from one location vertex to another
    void addEdgeOneWay(LocationVertex *from, const string &toID, int dist, const string &status);
    // -- Removes a directed edge from one location vertex to a target ID
    bool removeEdgeOneWay(LocationVertex *from, const string &toID);

public:
    // -- Initializes an empty warehouse graph
    WarehouseGraph();
    // -- Deallocates all location vertices and pathway edges
    ~WarehouseGraph();

    // -- Disables copy construction
    WarehouseGraph(const WarehouseGraph &) = delete;
    // -- Disables copy assignment
    WarehouseGraph &operator=(const WarehouseGraph &) = delete;

    // -- Loads locations, pathways, and rack mappings from data files
    bool loadLocationsAndPathways(const string &locFile, const string &pathFile, const string &racksFile);
    // -- Adds a new location vertex if its ID and type are valid
    bool addLocation(const string &id, const string &type, const string &name);
    // -- Finds and returns a location vertex by its ID
    LocationVertex *searchLocation(const string &id) const;

    // -- Registers or updates a rack-to-location mapping
    bool addRackMapping(const string &rackID, const string &locID);
    // -- Looks up the location ID assigned to a rack
    string getLocationForRack(const string &rackID) const;

    // -- Adds an undirected weighted pathway between two locations
    bool addPathway(const string &locA, const string &locB, int dist, const string &status = "OPEN");
    // -- Deletes the pathway connecting two locations in both directions
    bool removePathway(const string &locA, const string &locB);
    // -- Sets the status of a pathway between two locations to OPEN or BLOCKED
    bool setPathwayStatus(const string &locA, const string &locB, const string &status);

    // -- Checks reachability between two locations over OPEN edges using BFS
    bool isConnectedBFS(const string &startID, const string &endID) const;
    // -- Finds the shortest OPEN route between two locations using Dijkstra
    bool findShortestRouteDijkstra(const string &startID, const string &endID, RouteResult &outRoute) const;

    // -- Displays all warehouse locations and their connected edges
    void displayAllLocations() const;
    // -- Prints a formatted path, total distance, and hop count for a route
    void displayRoute(const RouteResult &route) const;
    // -- Returns the total number of location vertices in the graph
    int getLocationCount() const { return vertexCount; }
    // -- Returns the head pointer of the vertex linked list
    LocationVertex *getVertexHead() const { return vertexHead; }
};
