// -- Written by Hamza: Robot base hierarchy and specialized warehouse robot subclasses
#pragma once
#include "library.h"

class Robot
{
protected:
    string robotID;
    string type;
    string currentLocationID;
    double batteryLevel;
    double maxCapacity;
    string status;
    string assignedTaskID;

public:
    // -- Initializes common robot attributes
    Robot(const string &id, const string &t, const string &loc,
          double bat, double cap, const string &st = "Available");
    // -- Virtual destructor for derived robot types
    virtual ~Robot() {}

    // -- Returns base battery drain rate per distance unit
    virtual double getBatteryRate() const = 0;
    // -- Checks whether robot capacity and type satisfy an order's weights
    virtual bool isEligibleForOrder(double totalOrderWeight, double maxUnitWeight) const = 0;

    // -- Computes battery drain for one travel leg under carried weight
    double calculateLegBattery(int distance, double carriedWeight) const;

    // -- Returns unique robot identifier
    string getID() const { return robotID; }
    // -- Returns robot class name
    string getType() const { return type; }
    // -- Returns robot's current warehouse location ID
    string getLocation() const { return currentLocationID; }
    // -- Returns current battery percentage
    double getBattery() const { return batteryLevel; }
    // -- Returns maximum carrying weight capacity
    double getMaxCapacity() const { return maxCapacity; }
    // -- Returns current operational status string
    string getStatus() const { return status; }
    // -- Returns currently assigned order or task ID
    string getAssignedTask() const { return assignedTaskID; }

    // -- Updates robot's current warehouse location ID
    void setLocation(const string &loc) { currentLocationID = loc; }
    // -- Updates robot battery percentage clamped between 0 and 100
    void setBattery(double bat);
    // -- Updates robot's current operational status
    void setStatus(const string &st) { status = st; }
    // -- Updates robot's assigned order or task ID
    void setAssignedTask(const string &taskID) { assignedTaskID = taskID; }
};

class Picker : public Robot
{
public:
    // -- Constructs a Picker robot instance
    Picker(const string &id, const string &loc, double bat, double cap, const string &st = "Available");
    // -- Returns Picker battery consumption rate
    double getBatteryRate() const override;
    // -- Checks Picker eligibility limits for order weights
    bool isEligibleForOrder(double totalOrderWeight, double maxUnitWeight) const override;
};

class Carrier : public Robot
{
public:
    // -- Constructs a Carrier robot instance
    Carrier(const string &id, const string &loc, double bat, double cap, const string &st = "Available");
    // -- Returns Carrier battery consumption rate
    double getBatteryRate() const override;
    // -- Checks Carrier capacity eligibility for total order weight
    bool isEligibleForOrder(double totalOrderWeight, double maxUnitWeight) const override;
};

class HeavyDuty : public Robot
{
public:
    // -- Constructs a HeavyDuty robot instance
    HeavyDuty(const string &id, const string &loc, double bat, double cap, const string &st = "Available");
    // -- Returns HeavyDuty battery consumption rate
    double getBatteryRate() const override;
    // -- Checks HeavyDuty capacity eligibility for total order weight
    bool isEligibleForOrder(double totalOrderWeight, double maxUnitWeight) const override;
};
