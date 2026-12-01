// -- Written by Ubaid: Integration adapters connecting Ahmad and Hamza modules with planner and engine
#pragma once

#include "library.h"
#include "WarehouseGraph.h"
#include "RobotFleet.h"
#include "ChargingManager.h"
#include "productAVL.h"
#include "orderManager.h"
#include "undoManager.h"
#include "PickingPlan.h"
#include "ExecutionEngine.h"

class WarehouseGraphAdapter : public LocalWarehouseGraph
{
private:
    WarehouseGraph &realGraph;

public:
    // -- Wraps the warehouse graph reference for the planner interface
    explicit WarehouseGraphAdapter(WarehouseGraph &graph) : realGraph(graph) {}

    // -- Looks up the warehouse location ID for a rack
    string getRackLocation(const string &rackID) const override;
    // -- Returns shortest OPEN Dijkstra distance between two locations
    int getShortestDistance(const string &startLoc, const string &endLoc) const override;
    // -- Finds the nearest reachable packing station and outputs distance
    string getNearestPackingStation(const string &fromLoc, int &outDist) const override;
    // -- Checks whether an open route exists between two locations
    bool isRouteStillOpen(const string &startLoc, const string &endLoc) const override;
};

class InventoryTreeAdapter : public LocalInventoryTree
{
private:
    ProductAVL &realInv;

    // -- Recursively frees mirror product BST nodes
    void clearMirrorTree(ProductNode *node);
    // -- Inserts a mirrored product record and rack list into the local BST
    ProductNode *insertMirrorNode(ProductNode *node, const Product &prod);
    // -- Finds a rack entry inside the mirror BST for live updates
    PlanRackEntry *findMirrorRack(const string &prodID, const string &rackID);

public:
    // -- Initializes the adapter and populates the mirror inventory tree
    explicit InventoryTreeAdapter(ProductAVL &inv) : realInv(inv) { refresh(); }
    // -- Frees the mirror BST nodes on destruction
    ~InventoryTreeAdapter() override;

    // -- Rebuilds the mirror tree from the live ProductAVL catalog
    void refresh();
    // -- Reserves stock in the live catalog and updates the mirror node
    bool reserveStock(const string &prodID, const string &rackID, const string &orderID, int qty) override;
    // -- Releases all order reservations in the live catalog and refreshes mirror
    void releaseOrderReservations(const string &orderID) override;
    // -- Releases one stop reservation in the live catalog and updates mirror
    void releaseSingleStopReservation(const string &prodID, const string &rackID, const string &orderID, int qty) override;
    // -- Commits picked stock in the live catalog and updates mirror
    bool commitPickedStock(const string &prodID, const string &rackID, const string &orderID, int qty) override;
};

struct RobotAdapter : public LocalRobot
{
    Robot *realRobot;

    // -- Copies state from a live Robot instance into a LocalRobot adapter
    explicit RobotAdapter(Robot *r);
    // -- Delegates battery drain rate lookup to the live robot
    double getBatteryRate() const override;
    // -- Delegates weight eligibility check to the live robot
    bool isEligibleForOrder(double totalWeight, double maxUnitWeight) const override;
};

class RobotFleetAdapter : public LocalRobotFleet
{
private:
    RobotFleet &realFleet;
    // -- Deletes all adapted robot nodes in the linked list
    void clearList();

public:
    // -- Initializes the fleet adapter and mirrors live robots
    explicit RobotFleetAdapter(RobotFleet &fleet) : realFleet(fleet) { refresh(); }
    // -- Frees all adapted robot nodes
    ~RobotFleetAdapter() override;

    // -- Rebuilds the local robot list from the live RobotFleet
    void refresh();
    // -- Pushes adapted robot location, battery, status, and task back to live robots
    void syncToReal();
    // -- Pulls updated battery, location, status, and task from live robots
    void syncFromReal();
    // -- Searches adapted robots by robot ID
    LocalRobot *searchRobot(const string &robotID) const override;
    // -- Marks both live and adapted robot as assigned to an order
    void assignRobot(const string &robotID, const string &orderID) override;
    // -- Releases both live and adapted robot back to Available
    void releaseRobot(const string &robotID) override;
};

class OrderQueueAdapter : public LocalOrderQueue
{
private:
    OrderManager &realOrders;
    OrderNode *pendingHead;
    OrderNode *archivedHead;

    // -- Deallocates a linked chain of adapted order nodes and items
    void clearOrderChain(OrderNode *&chainHead);
    // -- Creates an adapted OrderNode copy from a live Order struct
    OrderNode *cloneOrder(const Order &ord);

public:
    // -- Initializes the queue adapter and mirrors pending orders
    explicit OrderQueueAdapter(OrderManager &mgr) : realOrders(mgr), pendingHead(nullptr), archivedHead(nullptr) { refreshPending(); }
    // -- Frees both pending and archived adapted order chains
    ~OrderQueueAdapter() override;

    // -- Rebuilds the pending order chain from OrderManager
    void refreshPending();
    // -- Synchronizes order status, delivered quantities, and robot assignment back to live OrderManager
    void syncOrderToReal(const OrderNode *order);

    // -- Returns the front pending order node
    OrderNode *peekFront() const override { return pendingHead; }
    // -- Returns the next pending order node in the queue
    OrderNode *getNextPending(OrderNode *current) const override { return current ? current->next : nullptr; }
    // -- Removes an order from the live queue and archives its local node
    void removeOrder(const string &orderID) override;
    // -- Restores an order back to the front of both live and adapted pending queues
    void pushFront(OrderNode *order) override;
};
