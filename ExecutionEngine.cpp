
// -- Execution engine functions

#include "library.h"
#include "ExecutionEngine.h"
#include "InputHelper.h"

PickingTripNode* getNextUnexecutedTrip(PickingPlan& plan, TripMetaNode*& metaOut){
    PickingTripNode * t = plan.trips.head;
    TripMetaNode * m = plan.metaHead;
    while(t && m){
        if(!m->isExecuted){
            metaOut = m;
            return t;
        }
        t = t->next;
        m = m->next;
    }
    metaOut = nullptr;
    return nullptr;
}

// -- Validate all constraints before mutating state
bool validateTripBeforeExecution(
    const PickingTripNode* trip,
    const TripMetaNode* meta,
    const LocalRobot* robot,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph,
    string& failReason
){
    if(trip == nullptr || meta == nullptr || robot == nullptr){
        failReason = "Missing trip or robot record.";
        return false;
    }
    if(robot->status != "Assigned"){
        failReason = "Robot is not in Assigned status.";
        return false;
    }
    if(robot->currentLocationID != trip->startLocationID){
        failReason = "Robot is not at trip start location " + trip->startLocationID;
        return false;
    }
    if(meta->tripWeight > robot->maxCapacity){
        failReason = "Trip weight exceeds robot max capacity.";
        return false;
    }
    if(robot->batteryLevel < meta->tripBattery + 10.0){
        failReason = "Insufficient battery for trip + 10% safety reserve.";
        return false;
    }

    // -- Verify each route leg is open and rack stock is reserved
    string prevLoc = trip->startLocationID;
    OrderedPickStop * s = trip->stopsHead;
    while(s){
        if(!graph.isRouteStillOpen(prevLoc, s->locationID) || graph.getShortestDistance(prevLoc, s->locationID) < 0){
            failReason = "Pathway to rack " + s->rackID + " (" + s->locationID + ") is blocked or unreachable.";
            return false;
        }
        if(!s->visited){
            ProductNode * prod = inventory.searchProduct(s->prodID);
            if(prod == nullptr){
                failReason = "Product " + s->prodID + " missing from inventory.";
                return false;
            }
            PlanRackEntry * r = prod->rackHead;
            bool foundRack = false;
            while(r){
                if(r->rackID == s->rackID){
                    foundRack = true;
                    if(r->totalQty < s->pickQty || r->reservedQty < s->pickQty){
                        failReason = "Insufficient stock or reservation at rack " + s->rackID;
                        return false;
                    }
                    break;
                }
                r = r->next;
            }
            if(!foundRack){
                failReason = "Rack " + s->rackID + " not found for product " + s->prodID;
                return false;
            }
        }
        prevLoc = s->locationID;
        s = s->next;
    }

    // -- Verify final return leg to packing station
    if(!graph.isRouteStillOpen(prevLoc, trip->endLocationID) || graph.getShortestDistance(prevLoc, trip->endLocationID) < 0){
        failReason = "Pathway to packing station " + trip->endLocationID + " is blocked or unreachable.";
        return false;
    }

    return true;
}

bool executeNextTrip(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph
){
    if(!plan.isValid || order == nullptr){
        UI::printWarning("No valid active picking plan.");
        return false;
    }

    TripMetaNode * meta = nullptr;
    PickingTripNode * trip = getNextUnexecutedTrip(plan, meta);
    if(trip == nullptr){
        UI::printInfo("All trips in this plan are already executed.");
        return false;
    }

    LocalRobot * robot = fleet.searchRobot(plan.assignedRobotID);
    string failReason = "";

    // -- Run pre-execution validation checks
    if(!validateTripBeforeExecution(trip, meta, robot, inventory, graph, failReason)){
        UI::printError("Trip execution aborted: " + failReason);
        return false;
    }

    // -- Commit stock picks without pushing execution actions to undo stack
    OrderedPickStop * s = trip->stopsHead;
    while(s){
        // -- Skip already-visited stops to avoid double stock deduction
        if(!s->visited){
            inventory.commitPickedStock(s->prodID, s->rackID, order->orderID, s->pickQty);
            s->visited = true;

            OrderItemNode * item = order->itemsHead;
            while(item){
                if(item->prodID == s->prodID){
                    item->deliveredQty += s->pickQty;
                    break;
                }
                item = item->next;
            }
        }
        s = s->next;
    }

    // -- Update robot location and remaining battery
    robot->currentLocationID = trip->endLocationID;
    robot->batteryLevel -= meta->tripBattery;
    if(robot->batteryLevel < 0.0) robot->batteryLevel = 0.0;
    meta->isExecuted = true;

    cout << '\n';
    UI::printSuccess("Trip " + to_string(trip->tripNumber) + " completed! Delivered to packing station " + trip->endLocationID + ".");

    // -- Determine whether all order items are delivered
    bool orderDone = true;
    OrderItemNode * item = order->itemsHead;
    while(item){
        if(item->deliveredQty < item->requiredQty){
            orderDone = false;
            break;
        }
        item = item->next;
    }

    if(orderDone){
        order->status = "Completed";
    }else{
        order->status = "Partially Fulfilled";
    }

    // -- Release robot and clear active plan once final trip completes
    TripMetaNode * nextMeta = nullptr;
    if(getNextUnexecutedTrip(plan, nextMeta) == nullptr){
        fleet.releaseRobot(robot->robotID);
        order->assignedRobotID = "";
        UI::printSuccess("Final trip finished. Order " + order->orderID + " is " + order->status + ". Robot " + robot->robotID + " released.");
        if(robot->batteryLevel < 20.0){
            ostringstream bStr;
            bStr << fixed << setprecision(1) << robot->batteryLevel;
            UI::printWarning("Robot " + robot->robotID + " battery is below 20% (" + bStr.str() + "%). Needs charging!");
        }
        plan.clear();
    }

    return true;
}

// -- Recalculate shortest open leg distances for a blocked trip
bool recalculateTripRoute(
    PickingTripNode* trip,
    TripMetaNode* meta,
    const LocalRobot* robot,
    const LocalInventoryTree& inventory,
    const LocalWarehouseGraph& graph
){
    if(trip == nullptr || meta == nullptr || robot == nullptr || meta->isExecuted){
        return false;
    }

    string prevLoc = robot->currentLocationID;
    int newTotalDist = 0;
    double newBattery = 0.0;
    double carriedWeight = 0.0;
    double rate = robot->getBatteryRate();

    OrderedPickStop * s = trip->stopsHead;
    while(s){
        if(!s->visited){
            int d = graph.getShortestDistance(prevLoc, s->locationID);
            if(d < 0){
                UI::printError("Rack " + s->rackID + " (" + s->locationID + ") is now unreachable! Please Cancel Assignment.");
                return false;
            }
            s->legDistance = d;
            newTotalDist += d;
            newBattery += calcLegBattery(d, rate, carriedWeight, robot->maxCapacity);

            ProductNode * prod = inventory.searchProduct(s->prodID);
            if(prod != nullptr){
                carriedWeight += s->pickQty * prod->unitWeight;
            }
            prevLoc = s->locationID;
        }
        s = s->next;
    }

    int packDist = -1;
    string packLoc = graph.getNearestPackingStation(prevLoc, packDist);
    if(packLoc.empty() || packDist < 0){
        UI::printError("No packing station reachable from " + prevLoc + "! Please Cancel Assignment.");
        return false;
    }

    newTotalDist += packDist;
    newBattery += calcLegBattery(packDist, rate, carriedWeight, robot->maxCapacity);

    trip->startLocationID = robot->currentLocationID;
    trip->endLocationID = packLoc;
    trip->totalTripDistance = newTotalDist;
    meta->tripBattery = newBattery;
    meta->tripWeight = carriedWeight;

    // -- Update starting station of the next trip if packing destination changed
    if(trip->next != nullptr && meta->next != nullptr && !meta->next->isExecuted && trip->next->startLocationID != packLoc){
        trip->next->startLocationID = packLoc;
    }

    ostringstream bStr;
    bStr << fixed << setprecision(1) << newBattery;
    UI::printSuccess("Route recalculated! New distance: " + to_string(newTotalDist) +
                     "m | New est. battery: " + bStr.str() + "%");
    return true;
}

// -- Cancel remaining unexecuted trips and restore robot and unstarted order
void cancelAssignment(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    LocalOrderQueue& orderQueue
){
    if(order == nullptr){
        return;
    }

    // -- Release reservations only for stops not yet picked
    PickingTripNode * t = plan.trips.head;
    while(t){
        OrderedPickStop * s = t->stopsHead;
        while(s){
            if(!s->visited){
                inventory.releaseSingleStopReservation(s->prodID, s->rackID, order->orderID, s->pickQty);
            }
            s = s->next;
        }
        t = t->next;
    }

    if(!plan.assignedRobotID.empty()){
        fleet.releaseRobot(plan.assignedRobotID);
    }
    order->assignedRobotID = "";

    // -- Check whether any order items were already delivered
    bool anyDelivered = false;
    OrderItemNode * item = order->itemsHead;
    while(item){
        if(item->deliveredQty > 0){
            anyDelivered = true;
            break;
        }
        item = item->next;
    }

    if(!anyDelivered){
        order->status = "Pending";
        orderQueue.pushFront(order);
        UI::printInfo("Assignment cancelled. Order " + order->orderID + " returned to front of Pending queue.");
    }else{
        order->status = "Partially Fulfilled";
        UI::printInfo("Assignment cancelled. Items already delivered remain completed.");
    }

    plan.clear();
}

void runExecutionSubMenu(
    PickingPlan& plan,
    OrderNode* order,
    LocalRobotFleet& fleet,
    LocalInventoryTree& inventory,
    LocalWarehouseGraph& graph,
    LocalOrderQueue& orderQueue
){
    while(plan.isValid){
        TripMetaNode * meta = nullptr;
        PickingTripNode * nextTrip = getNextUnexecutedTrip(plan, meta);
        if(nextTrip == nullptr){
            break;
        }

        ostringstream tw, tb;
        tw << fixed << setprecision(1) << meta->tripWeight;
        tb << fixed << setprecision(1) << meta->tripBattery;

        UI::printSectionBanner("EXECUTE PICKING TASK : ORDER " + plan.orderID + " | ROBOT " + plan.assignedRobotID);
        UI::printRow("Next Trip : Trip " + to_string(nextTrip->tripNumber) +
                     " (" + nextTrip->startLocationID + " -> " + nextTrip->endLocationID + ")");
        UI::printRow("Metrics   : Distance " + to_string(nextTrip->totalTripDistance) +
                     "m | Load " + tw.str() + " kg | Est. Battery " + tb.str() + "%");
        UI::drawDecoration('+', '-', '+');
        UI::printRow(UI::accent() + "[ 1 ]" + UI::reset() + " Execute Trip                 - Validate & collect items for this trip");
        UI::printRow(UI::accent() + "[ 2 ]" + UI::reset() + " Recalculate Route            - Re-run Dijkstra if pathways changed");
        UI::printRow(UI::accent() + "[ 3 ]" + UI::reset() + " Cancel Assignment            - Free robot & release uncollected stock");
        UI::printRow(UI::warnColor() + "[ 4 ]" + UI::reset() + " Assign But Execute Later     - Save plan & return to main menu");
        UI::drawDecoration('_', '=', '_');
        cout << '\n';

        int choice = InputHelper::readIntInRange("Select execution action (1-4): ", 1, 4);

        if(choice == 1){
            executeNextTrip(plan, order, fleet, inventory, graph);
        }else if(choice == 2){
            LocalRobot * r = fleet.searchRobot(plan.assignedRobotID);
            recalculateTripRoute(nextTrip, meta, r, inventory, graph);
        }else if(choice == 3){
            cancelAssignment(plan, order, fleet, inventory, orderQueue);
            break;
        }else if(choice == 4){
            UI::printInfo("Plan saved. Resume anytime from Module 6 in the Main Menu.");
            break;
        }
    }
}
