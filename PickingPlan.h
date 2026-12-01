// -- Written by Ubaid: Picking plan data structures, rack allocation, and robot scheduling
#ifndef PICKINGPLAN_H
#define PICKINGPLAN_H

#include "library.h"

struct PlanRackEntry {
    string rackID;
    int totalQty;
    int reservedQty;
    PlanRackEntry* next;

    // -- Constructs a rack stock entry linked list node
    PlanRackEntry(const string& id, int total, int reserved, PlanRackEntry* nxt = nullptr)
        : rackID(id), totalQty(total), reservedQty(reserved), next(nxt) {}
};

struct ProductNode {
    string prodID;
    string name;
    double unitWeight;
    int reorderLevel;
    PlanRackEntry* rackHead;
    ProductNode* left;
    ProductNode* right;

    // -- Constructs a product node for the mirror inventory BST
    ProductNode(const string& id, const string& prodName, double weight, int reorder)
        : prodID(id), name(prodName), unitWeight(weight), reorderLevel(reorder),
          rackHead(nullptr), left(nullptr), right(nullptr) {}
};

struct LocalInventoryTree {
    ProductNode* root;

    // -- Initializes an empty mirror inventory tree
    LocalInventoryTree() : root(nullptr) {}

    // -- Searches the binary search tree for a product node by ID
    ProductNode* searchProduct(const string& prodID) const {
        ProductNode* cur = root;
        while (cur != nullptr) {
            if (prodID == cur->prodID) return cur;
            cur = (prodID < cur->prodID) ? cur->left : cur->right;
        }
        return nullptr;
    }

    // -- Reserves stock on a specific rack for an order
    virtual bool reserveStock(const string& prodID, const string& rackID, const string& orderID, int qty) { (void)prodID; (void)rackID; (void)orderID; (void)qty; return false; }
    // -- Releases all stock reservations associated with an order
    virtual void releaseOrderReservations(const string& orderID) { (void)orderID; }
    // -- Releases a reservation from one single rack stop
    virtual void releaseSingleStopReservation(const string& prodID, const string& rackID, const string& orderID, int qty) { (void)prodID; (void)rackID; (void)orderID; (void)qty; }
    // -- Commits picked stock on a rack after order delivery
    virtual bool commitPickedStock(const string& prodID, const string& rackID, const string& orderID, int qty) { (void)prodID; (void)rackID; (void)orderID; (void)qty; return false; }
    // -- Virtual destructor for inventory adapter cleanup
    virtual ~LocalInventoryTree() {}
};

struct LocalWarehouseGraph {
    // -- Returns the location ID assigned to a rack
    virtual string getRackLocation(const string& rackID) const = 0;

    // -- Computes shortest OPEN distance between two locations or -1
    virtual int getShortestDistance(const string& startLoc, const string& endLoc) const = 0;

    // -- Finds the nearest reachable packing station and outputs its distance
    virtual string getNearestPackingStation(const string& fromLoc, int& outDist) const { (void)fromLoc; outDist = -1; return ""; }
    // -- Checks whether an open route exists between two locations
    virtual bool isRouteStillOpen(const string& startLoc, const string& endLoc) const { (void)startLoc; (void)endLoc; return true; }

    // -- Virtual destructor for graph adapter cleanup
    virtual ~LocalWarehouseGraph() {}
};

struct AllocationNode {
    string rackID;
    string locationID;
    int allocatedQty;
    int distanceFromRef;
    AllocationNode* next;

    // -- Constructs a rack allocation node with distance and quantity
    AllocationNode(const string& rID, const string& lID, int qty, int dist)
        : rackID(rID), locationID(lID), allocatedQty(qty), distanceFromRef(dist), next(nullptr) {}
};

class AllocationList {
public:
    AllocationNode* head;
    AllocationNode* tail;
    int totalAllocated;
    bool isFullyAllocated;

    // -- Initializes an empty rack allocation list
    AllocationList()
        : head(nullptr), tail(nullptr), totalAllocated(0), isFullyAllocated(false) {}

    // -- Frees all allocation nodes stored in the list
    ~AllocationList();
};

struct CandidateRack {
    string rackID;
    string locationID;
    int availableQty;
    int distance;
    bool used;
    CandidateRack* next;

    // -- Constructs a candidate rack record for nearest-rack sorting
    CandidateRack(const string& rID, const string& lID, int avail, int dist)
        : rackID(rID), locationID(lID), availableQty(avail), distance(dist), used(false), next(nullptr) {}
};

class CandidateList {
public:
    CandidateRack* head;
    CandidateRack* tail;

    // -- Initializes an empty candidate rack list
    CandidateList() : head(nullptr), tail(nullptr) {}
    // -- Frees all candidate rack nodes
    ~CandidateList();
};

// -- Appends a rack allocation entry to an allocation list
void appendAllocationNode(AllocationList& list, const string& rID, const string& lID, int qty, int dist);
// -- Frees all nodes in an allocation list and resets counters
void clearAllocationList(AllocationList& list);
// -- Frees all nodes in a candidate rack list
void clearCandidateList(CandidateRack*& head);

// -- Allocates required product stock across nearest reachable racks
bool allocateRacksForProduct(
    const string& prodID,
    int reqQty,
    const string& refLocationID,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph,
    AllocationList& outList
);

struct OrderedPickStop {
    string prodID;
    string rackID;
    string locationID;
    int pickQty;
    int legDistance;
    bool visited;
    OrderedPickStop* next;

    // -- Constructs an ordered pick stop node along a route
    OrderedPickStop(const string& pID, const string& rID, const string& lID, int qty, int dist)
        : prodID(pID), rackID(rID), locationID(lID), pickQty(qty), legDistance(dist), visited(false), next(nullptr) {}
};

struct OrderedStopList {
    OrderedPickStop* head;
    OrderedPickStop* tail;
    int stopCount;
    int totalUnits;

    // -- Initializes an empty ordered pick stop list
    OrderedStopList()
        : head(nullptr), tail(nullptr), stopCount(0), totalUnits(0) {}

    // -- Frees all ordered pick stops in the list
    ~OrderedStopList();
};

struct PickingTripNode {
    int tripNumber;
    string startLocationID;
    string endLocationID;
    OrderedPickStop* stopsHead;
    OrderedPickStop* stopsTail;
    int tripUnits;
    int totalTripDistance;
    PickingTripNode* next;

    // -- Constructs a single trip node from start location to packing drop-off
    PickingTripNode(int num, const string& startLoc, const string& endLoc)
        : tripNumber(num), startLocationID(startLoc), endLocationID(endLoc),
          stopsHead(nullptr), stopsTail(nullptr), tripUnits(0), totalTripDistance(0), next(nullptr) {}
};

class PickingTripList {
public:
    PickingTripNode* head;
    PickingTripNode* tail;
    int tripCount;
    int totalPlannedUnits;

    // -- Initializes an empty list of planned picking trips
    PickingTripList()
        : head(nullptr), tail(nullptr), tripCount(0), totalPlannedUnits(0) {}

    // -- Frees all trip nodes and their nested pick stops
    ~PickingTripList();
};

// -- Appends a pick stop node to an ordered stop list
void appendOrderedStop(OrderedStopList& list, const string& prodID, const string& rID, const string& lID, int qty, int dist);
// -- Clears and deallocates all stops in an ordered stop list
void clearOrderedStopList(OrderedStopList& list);

// -- Appends a pick stop to a specific trip node and updates trip totals
void appendStopToTrip(PickingTripNode* trip, const string& prodID, const string& rID, const string& lID, int qty, int legDist);
// -- Appends a new trip node to a picking trip list
void appendTripNode(PickingTripList& tripList, const string& startLoc, const string& endLoc);
// -- Clears and frees all trips in a picking trip list
void clearPickingTripList(PickingTripList& tripList);

// -- Removes an allocation node matching a target rack ID
bool removeAllocationByRack(AllocationList& list, const string& targetRackID);

// -- Greedily orders allocated rack stops by nearest reachable location
bool orderStopsByNearestReachable(
    const AllocationList& allocations,
    const string& prodID,
    const string& startLocationID,
    const LocalWarehouseGraph& graph,
    OrderedStopList& orderedOut
);

// -- Splits ordered stops into capacity-bounded trips ending at a packing station
bool splitStopsIntoTrips(
    const OrderedStopList& orderedStops,
    int robotCapacity,
    const string& packingStationID,
    const LocalWarehouseGraph& graph,
    PickingTripList& tripsOut
);

struct OrderItemNode {
    string prodID;
    int requiredQty;
    int deliveredQty;
    OrderItemNode* next;

    // -- Constructs an order line-item node
    OrderItemNode(const string& pID, int req, int del = 0)
        : prodID(pID), requiredQty(req), deliveredQty(del), next(nullptr) {}
};

struct OrderNode {
    string orderID;
    string customerID;
    string status;
    string assignedRobotID;
    OrderItemNode* itemsHead;
    OrderNode* next;

    // -- Constructs an order node for planning and execution queues
    OrderNode(const string& oID, const string& cID)
        : orderID(oID), customerID(cID), status("Pending"), assignedRobotID(""),
          itemsHead(nullptr), next(nullptr) {}
};

struct LocalOrderQueue {
    // -- Returns the front pending order node
    virtual OrderNode* peekFront() const = 0;
    // -- Returns the next pending order node after the current one
    virtual OrderNode* getNextPending(OrderNode* current) const = 0;
    // -- Removes an order from the active pending queue by ID
    virtual void removeOrder(const string& orderID) = 0;
    // -- Pushes an order back to the front of the pending queue
    virtual void pushFront(OrderNode* order) = 0;
    // -- Virtual destructor for order queue adapter cleanup
    virtual ~LocalOrderQueue() {}
};

struct LocalRobot {
    string robotID;
    string type;
    string currentLocationID;
    double batteryLevel;
    double maxCapacity;
    string status;
    string assignedTaskID;
    LocalRobot* next;

    // -- Returns base battery drain rate per distance unit
    virtual double getBatteryRate() const = 0;
    // -- Checks whether robot capacity and type allow handling an order
    virtual bool isEligibleForOrder(double totalWeight, double maxUnitWeight) const = 0;
    // -- Virtual destructor for robot adapter cleanup
    virtual ~LocalRobot() {}
};

struct LocalRobotFleet {
    LocalRobot* head;
    // -- Initializes an empty local robot fleet view
    LocalRobotFleet() : head(nullptr) {}
    // -- Looks up a robot in the fleet by ID
    virtual LocalRobot* searchRobot(const string& robotID) const = 0;
    // -- Assigns a robot to an order ID
    virtual void assignRobot(const string& robotID, const string& orderID) = 0;
    // -- Releases a robot back to Available state
    virtual void releaseRobot(const string& robotID) = 0;
    // -- Virtual destructor for robot fleet adapter cleanup
    virtual ~LocalRobotFleet() {}
};

struct TripMetaNode {
    int tripNumber;
    double tripWeight;
    double tripBattery;
    bool isExecuted;
    TripMetaNode* next;

    // -- Constructs execution metadata for one planned trip
    TripMetaNode(int num, double w, double batt)
        : tripNumber(num), tripWeight(w), tripBattery(batt), isExecuted(false), next(nullptr) {}
};

class PickingPlan {
public:
    string orderID;
    string assignedRobotID;
    PickingTripList trips;
    TripMetaNode* metaHead;
    TripMetaNode* metaTail;
    int totalPlanDistance;
    double totalEstimatedBattery;
    bool isValid;

    // -- Initializes an empty invalid picking plan
    PickingPlan()
        : orderID(""), assignedRobotID(""), metaHead(nullptr), metaTail(nullptr),
          totalPlanDistance(0), totalEstimatedBattery(0.0), isValid(false) {}

    // -- Releases all trip lists and trip metadata nodes
    ~PickingPlan();
    // -- Resets the plan fields and frees all allocated trip data
    void clear();
};

// -- Calculates battery cost for a leg using distance, rate, carried weight, and capacity
double calcLegBattery(int distance, double rate, double carriedWeight, double maxCapacity);

// -- Builds an ordered list of pick stops across all items in an order
bool buildOrderOrderedStops(
    const OrderNode* order,
    const string& startLocationID,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph,
    OrderedStopList& orderedOut,
    bool allowPartialOnShortage = false
);

// -- Generates a multi-trip picking plan and battery estimate for one robot and order
bool buildRobotPickingPlan(
    const LocalRobot* robot,
    const OrderNode* order,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph,
    PickingPlan& planOut,
    bool allowPartialOnShortage = false
);

// -- Selects the first pending order with an eligible lowest-cost robot and reserves stock
bool selectBestRobotAndGeneratePlan(
    LocalOrderQueue& orderQueue,
    LocalInventoryTree& inventory,
    LocalRobotFleet& fleet,
    const LocalWarehouseGraph& graph,
    PickingPlan& finalPlanOut,
    OrderNode*& selectedOrderOut
);

// -- Prints all planned trips, pick stops, distances, and battery usage
void displayPickingPlan(const PickingPlan& plan);

#endif
