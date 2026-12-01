// -- Written by Hamza: Robot fleet registry, assignment, and maintenance management
#pragma once
#include "library.h"
#include "Robot.h"
#include "WarehouseGraph.h"

struct RobotNode
{
    Robot *data;
    RobotNode *next;

    // -- Wraps a robot pointer inside a linked list node
    RobotNode(Robot *r) : data(r), next(nullptr) {}
};

class RobotFleet
{
private:
    RobotNode *head;
    // -- Checks whether a line contains digits only
    bool isNumberLine(const string &line) const;
    // -- Trims leading and trailing whitespace characters from text
    string trimText(const string &text) const;

public:
    // -- Initializes an empty robot fleet linked list
    RobotFleet();
    // -- Frees all dynamically allocated robot objects and list nodes
    ~RobotFleet();

    // -- Disables copy construction
    RobotFleet(const RobotFleet &) = delete;
    // -- Disables copy assignment
    RobotFleet &operator=(const RobotFleet &) = delete;

    // -- Loads robot definitions from file and registers them in the fleet
    bool loadRobots(const string &filename, const WarehouseGraph *graph = nullptr);
    // -- Validates and registers a new robot into the fleet
    bool registerRobot(const string &id, const string &type, const string &locID,
                       double battery, double maxCap, const WarehouseGraph *graph = nullptr,
                       const string &status = "Available");

    // -- Searches the fleet and returns the robot matching an ID
    Robot *searchRobot(const string &robotID) const;
    // -- Marks an available robot as assigned to an order
    bool assignRobot(const string &robotID, const string &orderID);
    // -- Releases a robot back to Available status and clears its task
    bool releaseRobot(const string &robotID);
    // -- Toggles maintenance status on a robot and records previous status
    bool setMaintenanceStatus(const string &robotID, bool toMaintenance, string &outOldStatus);

    // -- Computes leg battery drain for a specific robot by ID
    double calculateLegBattery(const string &robotID, int distance, double carriedWeight) const;
    // -- Displays all registered robots and their current status
    void displayAllRobots() const;
    // -- Returns the head node pointer of the fleet list
    RobotNode *getHead() const { return head; }
};
