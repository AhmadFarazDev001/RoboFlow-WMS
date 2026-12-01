#include "WarehouseGraph.h"
WarehouseGraph::WarehouseGraph() : vertexHead(nullptr), vertexCount(0) {}
WarehouseGraph::~WarehouseGraph()
{
    LocationVertex *v = vertexHead;
    while (v != nullptr)
    {
        EdgeNode *e = v->edgeHead;
        while (e != nullptr)
        {
            EdgeNode *nextEdge = e->next;
            delete e;
            e = nextEdge;
        }
        LocationVertex *nextVertex = v->next;
        delete v;
        v = nextVertex;
    }
}
// -- Validate that location ID starts with L followed by digits
bool WarehouseGraph::isValidLocationID(const string &id) const
{
    if (id.length() < 2 || id[0] != 'L')
        return false;

    for (size_t i = 1; i < id.length(); i++)
    {
        if (id[i] < '0' || id[i] > '9')
            return false;
    }
    return true;
}

bool WarehouseGraph::isValidLocationType(const string &type) const
{
    return (type == "RACK" || type == "PACKING" || type == "CHARGING");
}
// -- Check whether line contains numeric digits only
bool WarehouseGraph::isNumberLine(const string &line) const
{
    bool hasDigit = false;
    for (size_t i = 0; i < line.length(); i++)
    {
        char c = line[i];
        if (c >= '0' && c <= '9')
            hasDigit = true;
        else if (c != ' ' && c != '\t' && c != '\r')
            return false;
    }
    return hasDigit;
}
// -- Remove leading and trailing whitespace from string
string WarehouseGraph::trimText(const string &text) const
{
    int start = 0;
    int end = (int)text.length() - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r'))
        start++;

    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r'))
        end--;

    if (start > end)
        return "";

    return text.substr(start, end - start + 1);
}
int WarehouseGraph::getVertexIndex(const string &id) const
{
    LocationVertex *curr = vertexHead;
    int idx = 0;
    while (curr != nullptr)
    {
        if (curr->locationID == id)
            return idx;
        curr = curr->next;
        idx++;
    }
    return -1;
}
LocationVertex *WarehouseGraph::getVertexAt(int index) const
{
    LocationVertex *curr = vertexHead;
    int i = 0;
    while (curr != nullptr)
    {
        if (i == index)
            return curr;
        curr = curr->next;
        i++;
    }
    return nullptr;
}
void WarehouseGraph::addEdgeOneWay(LocationVertex *from, const string &toID, int dist, const string &status)
{
    EdgeNode *node = new EdgeNode(toID, dist, status);
    if (from->edgeHead == nullptr)
    {
        from->edgeHead = node;
        return;
    }

    EdgeNode *curr = from->edgeHead;
    while (curr->next != nullptr)
        curr = curr->next;
    curr->next = node;
}

bool WarehouseGraph::removeEdgeOneWay(LocationVertex *from, const string &toID)
{
    EdgeNode *curr = from->edgeHead;
    EdgeNode *prev = nullptr;
    while (curr != nullptr)
    {
        if (curr->targetLocationID == toID)
        {
            if (prev == nullptr)
                from->edgeHead = curr->next;
            else
                prev->next = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool WarehouseGraph::addLocation(const string &id, const string &type, const string &name)
{
    if (!isValidLocationID(id))
    {
        UI::printError("Invalid location ID format: " + id + " (expected L + digits).");
        return false;
    }

    if (!isValidLocationType(type))
    {
        UI::printError("Invalid location type: " + type + " (expected RACK, PACKING, or CHARGING).");
        return false;
    }

    if (searchLocation(id) != nullptr)
    {
        UI::printError("Location already exists: " + id + ".");
        return false;
    }

    // -- Append new location vertex to the end of vertex list
    LocationVertex *newNode = new LocationVertex(id, type, name);
    if (vertexHead == nullptr)
    {
        vertexHead = newNode;
    }
    else
    {
        LocationVertex *curr = vertexHead;
        while (curr->next != nullptr)
            curr = curr->next;
        curr->next = newNode;
    }

    vertexCount++;
    return true;
}

LocationVertex *WarehouseGraph::searchLocation(const string &id) const
{
    LocationVertex *curr = vertexHead;
    while (curr != nullptr)
    {
        if (curr->locationID == id)
            return curr;
        curr = curr->next;
    }
    return nullptr;
}

bool WarehouseGraph::addRackMapping(const string &rackID, const string &locID)
{
    LocationVertex *loc = searchLocation(locID);
    if (loc == nullptr || loc->type != "RACK")
    {
        UI::printError("Valid RACK location not found for rack " + rackID + ".");
        return false;
    }

    if (rackMappings.findIf([&](const RackLocationPair &p) { return p.rackID == rackID; }) != nullptr)
    {
        UI::printError("Rack already mapped: " + rackID + ".");
        return false;
    }

    RackLocationPair pairItem;
    pairItem.rackID = rackID;
    pairItem.locationID = locID;
    rackMappings.insertBack(pairItem);
    return true;
}

string WarehouseGraph::getLocationForRack(const string &rackID) const
{
    const RackLocationPair *p = rackMappings.findIf([&](const RackLocationPair &item) { return item.rackID == rackID; });
    return p ? p->locationID : "";
}

bool WarehouseGraph::addPathway(const string &locA, const string &locB, int dist, const string &status)
{
    if (locA == locB || dist <= 0)
    {
        UI::printError("Invalid pathway details (endpoints must differ and distance > 0).");
        return false;
    }

    if (status != "OPEN" && status != "BLOCKED")
    {
        UI::printError("Pathway status must be OPEN or BLOCKED.");
        return false;
    }

    LocationVertex *vA = searchLocation(locA);
    LocationVertex *vB = searchLocation(locB);
    if (vA == nullptr || vB == nullptr)
    {
        UI::printError("One or both pathway locations do not exist.");
        return false;
    }

    // -- Reject duplicate pathway between same locations
    EdgeNode *check = vA->edgeHead;
    while (check != nullptr)
    {
        if (check->targetLocationID == locB)
        {
            UI::printError("Pathway already exists between " + locA + " and " + locB + ".");
            return false;
        }
        check = check->next;
    }

    // -- Insert undirected edge in both directions
    addEdgeOneWay(vA, locB, dist, status);
    addEdgeOneWay(vB, locA, dist, status);
    return true;
}

bool WarehouseGraph::removePathway(const string &locA, const string &locB)
{
    LocationVertex *vA = searchLocation(locA);
    LocationVertex *vB = searchLocation(locB);
    if (vA == nullptr || vB == nullptr)
    {
        UI::printError("Location not found.");
        return false;
    }

    bool okA = removeEdgeOneWay(vA, locB);
    bool okB = removeEdgeOneWay(vB, locA);

    if (!okA || !okB)
    {
        UI::printError("Pathway not found between " + locA + " and " + locB + ".");
        return false;
    }
    return true;
}

bool WarehouseGraph::setPathwayStatus(const string &locA, const string &locB, const string &status)
{
    if (status != "OPEN" && status != "BLOCKED")
    {
        UI::printError("Pathway status must be OPEN or BLOCKED.");
        return false;
    }

    LocationVertex *vA = searchLocation(locA);
    LocationVertex *vB = searchLocation(locB);
    if (vA == nullptr || vB == nullptr)
    {
        UI::printError("Location not found.");
        return false;
    }

    EdgeNode *eA = vA->edgeHead;
    while (eA != nullptr && eA->targetLocationID != locB)
        eA = eA->next;

    EdgeNode *eB = vB->edgeHead;
    while (eB != nullptr && eB->targetLocationID != locA)
        eB = eB->next;

    if (eA == nullptr || eB == nullptr)
    {
        UI::printError("Pathway not found between " + locA + " and " + locB + ".");
        return false;
    }

    eA->status = status;
    eB->status = status;
    return true;
}

bool WarehouseGraph::loadLocationsAndPathways(const string &locFile, const string &pathFile, const string &racksFile)
{
    string line;

    // -- Load warehouse locations from file
    ifstream fLoc(locFile);
    if (!fLoc.is_open())
    {
        UI::printError("Unable to open location file: " + locFile);
        return false;
    }

    // -- Skip optional record count line
    getline(fLoc, line);
    if (!isNumberLine(line))
    {
        fLoc.clear();
        fLoc.seekg(0);
    }

    string id, type, name;
    while (fLoc >> id >> type)
    {
        getline(fLoc, name);
        name = trimText(name);
        if (name.empty())
            name = id;
        addLocation(id, type, name);
    }
    fLoc.close();

    // -- Load warehouse pathways from file
    ifstream fPath(pathFile);
    if (!fPath.is_open())
    {
        UI::printError("Unable to open pathway file: " + pathFile);
        return false;
    }

    getline(fPath, line);
    if (!isNumberLine(line))
    {
        fPath.clear();
        fPath.seekg(0);
    }

    string locA, locB, status;
    int dist;
    while (fPath >> locA >> locB >> dist)
    {
        getline(fPath, status);
        status = trimText(status);
        if (status.empty())
            status = "OPEN";
        addPathway(locA, locB, dist, status);
    }
    fPath.close();

    // -- Load rack-to-location mappings from file
    ifstream fRack(racksFile);
    if (!fRack.is_open())
    {
        UI::printError("Unable to open rack mapping file: " + racksFile);
        return false;
    }

    getline(fRack, line);
    if (!isNumberLine(line))
    {
        fRack.clear();
        fRack.seekg(0);
    }

    string rackID, locID;
    while (fRack >> rackID >> locID)
    {
        addRackMapping(rackID, locID);
    }
    fRack.close();

    return true;
}

bool WarehouseGraph::isConnectedBFS(const string &startID, const string &endID) const
{
    int startIdx = getVertexIndex(startID);
    int endIdx = getVertexIndex(endID);

    if (startIdx == -1 || endIdx == -1)
        return false;
    if (startIdx == endIdx)
        return true;

    bool *visited = new bool[vertexCount];
    for (int i = 0; i < vertexCount; i++)
        visited[i] = false;

    Queue<int> q;
    visited[startIdx] = true;
    q.enqueue(startIdx);

    bool found = false;
    while (!q.isEmpty())
    {
        int currIdx = *q.peekFront();
        q.dequeue();
        if (currIdx == endIdx)
        {
            found = true;
            break;
        }

        LocationVertex *v = getVertexAt(currIdx);
        EdgeNode *edge = v->edgeHead;
        while (edge != nullptr)
        {
            // -- Traverse only open pathways
            if (edge->status == "OPEN")
            {
                int nextIdx = getVertexIndex(edge->targetLocationID);
                if (nextIdx != -1 && !visited[nextIdx])
                {
                    visited[nextIdx] = true;
                    q.enqueue(nextIdx);
                }
            }
            edge = edge->next;
        }
    }

    delete[] visited;
    return found;
}

bool WarehouseGraph::findShortestRouteDijkstra(const string &startID, const string &endID, RouteResult &outRoute) const
{
    outRoute.clear();

    int startIdx = getVertexIndex(startID);
    int endIdx = getVertexIndex(endID);
    if (startIdx == -1 || endIdx == -1)
        return false;

    if (startIdx == endIdx)
    {
        outRoute.path.insertFront(startID);
        outRoute.totalDistance = 0;
        outRoute.hopCount = 1;
        outRoute.reachable = true;
        return true;
    }

    const int INF = 1000000000;
    bool *visited = new bool[vertexCount];
    int *dist = new int[vertexCount];
    int *hops = new int[vertexCount];
    int *parent = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
    {
        visited[i] = false;
        dist[i] = INF;
        hops[i] = INF;
        parent[i] = -1;
    }

    MinHeap pq(vertexCount);
    dist[startIdx] = 0;
    hops[startIdx] = 1;
    pq.push(0, 1, startIdx);

    while (!pq.isEmpty())
    {
        HeapNode curr = pq.pop();
        int u = curr.index;

        if (visited[u])
            continue;
        visited[u] = true;

        LocationVertex *vU = getVertexAt(u);
        EdgeNode *edge = vU->edgeHead;

        while (edge != nullptr)
        {
            if (edge->status == "OPEN")
            {
                int v = getVertexIndex(edge->targetLocationID);
                if (v != -1 && !visited[v])
                {
                    int newDist = dist[u] + edge->distance;
                    int newHops = hops[u] + 1;

                    // -- Break equal distance ties by fewer hops then smaller location ID
                    bool better = false;
                    if (newDist < dist[v])
                    {
                        better = true;
                    }
                    else if (newDist == dist[v])
                    {
                        if (newHops < hops[v])
                        {
                            better = true;
                        }
                        else if (newHops == hops[v] && parent[v] != -1)
                        {
                            LocationVertex *currParent = getVertexAt(parent[v]);
                            if (vU->locationID < currParent->locationID)
                                better = true;
                        }
                    }

                    if (better)
                    {
                        dist[v] = newDist;
                        hops[v] = newHops;
                        parent[v] = u;
                        pq.push(newDist, newHops, v);
                    }
                }
            }
            edge = edge->next;
        }
    }

    // -- Reconstruct shortest path when destination is reachable
    if (dist[endIdx] < INF)
    {
        outRoute.reachable = true;
        outRoute.totalDistance = dist[endIdx];
        outRoute.hopCount = hops[endIdx];

        int curr = endIdx;
        while (curr != -1)
        {
            outRoute.path.insertFront(getVertexAt(curr)->locationID);
            curr = parent[curr];
        }
    }

    delete[] visited;
    delete[] dist;
    delete[] hops;
    delete[] parent;

    return outRoute.reachable;
}

void WarehouseGraph::displayAllLocations() const
{
    if (vertexHead == nullptr)
    {
        UI::printWarning("No warehouse locations loaded.");
        return;
    }

    UI::printSectionBanner("WAREHOUSE LAYOUT & PATHWAY NETWORK",
                             "Locations & Weighted Adjacency Connections");
    LocationVertex *v = vertexHead;
    while (v != nullptr)
    {
        string row = UI::accent() + v->locationID + UI::reset() +
                          " (" + UI::infoColor() + v->type + UI::reset() +
                          ", " + v->name + ")  ->  ";
        EdgeNode *e = v->edgeHead;
        if (e == nullptr)
        {
            row += UI::dim() + "None" + UI::reset();
        }
        else
        {
            while (e != nullptr)
            {
                row += e->targetLocationID + "(" + to_string(e->distance) + "m)";
                if (e->status == "BLOCKED")
                    row += UI::errColor() + "[BLOCKED]" + UI::reset();
                if (e->next != nullptr)
                    row += ", ";
                e = e->next;
            }
        }
        UI::printRow(row);
        v = v->next;
    }
    UI::drawDecoration('_', '=', '_');
}

void WarehouseGraph::displayRoute(const RouteResult &route) const
{
    if (!route.reachable || route.path.isEmpty())
    {
        UI::printWarning("No open route exists between the specified locations.");
        return;
    }

    string pathStr;
    ListNode<string> *curr = route.path.getHead();
    while (curr != nullptr)
    {
        pathStr += UI::accent() + curr->data + UI::reset();
        if (curr->next != nullptr)
            pathStr += " -> ";
        curr = curr->next;
    }
    pathStr += "  " + UI::okColor() + "(Total Distance: " + to_string(route.totalDistance) + "m)" + UI::reset();

    UI::drawDecoration('+', '-', '+');
    UI::printRow(pathStr);
    UI::drawDecoration('+', '-', '+');
}
