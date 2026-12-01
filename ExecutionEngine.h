// -- Written by Ubaid: Trip-by-trip execution, route recalculation, and cancellation handler
#ifndef EXECUTIONENGINE_H
#define EXECUTIONENGINE_H

#include "PickingPlan.h"

// -- Returns the next unexecuted trip node and its matching metadata node
PickingTripNode* getNextUnexecutedTrip(PickingPlan& plan, TripMetaNode*& metaOut);

// -- Validates pathway availability and robot battery before executing a trip
bool validateTripBeforeExecution(
    const PickingTripNode* trip,
    const TripMetaNode* meta,
    const LocalRobot* robot,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph,
    string& failReason
);

// -- Executes the next unexecuted trip, updates battery, inventory, and order status
bool executeNextTrip(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph
);

// -- Recomputes shortest OPEN leg distances along a blocked trip
bool recalculateTripRoute(
    PickingTripNode* trip,
    TripMetaNode* meta,
    const LocalRobot* robot,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph
);

// -- Cancels remaining unexecuted trips and releases robot and stock reservations
void cancelAssignment(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    LocalOrderQueue& orderQueue
);

// -- Runs interactive CLI execution controls for an assigned picking plan
void runExecutionSubMenu(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    LocalWarehouseGraph& graph,
    LocalOrderQueue& orderQueue
);

#endif
