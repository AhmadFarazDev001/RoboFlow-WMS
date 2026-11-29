// -- Written by Hamza: Charging station slots and FIFO waiting queue manager
#pragma once
#include "library.h"
#include "WarehouseGraph.h"
#include "RobotFleet.h"

class SlotQueue
{
private:
    int totalSlots;
    string *activeSlots;
    Queue<string> waitQueue;

public:
    // -- Allocates active charging slot storage for a station
    SlotQueue(int slots = 0) : totalSlots(slots)
    {
        activeSlots = (totalSlots > 0) ? new string[totalSlots] : nullptr;
    }
    // -- Releases the active charging slot array
    ~SlotQueue() { delete[] activeSlots; }

    // -- Disables copy construction
    SlotQueue(const SlotQueue &) = delete;
    // -- Disables copy assignment
    SlotQueue &operator=(const SlotQueue &) = delete;

    // -- Returns total number of charging slots at the station
    int getTotalSlots() const { return totalSlots; }
    // -- Returns index of the first unoccupied charging slot or -1
    int findFreeSlot() const
    {
        for (int i = 0; i < totalSlots; i++)
            if (activeSlots[i].empty())
                return i;
        return -1;
    }
    // -- Finds which active slot holds a robot ID or returns -1
    int findRobotInSlots(const string &robotID) const
    {
        for (int i = 0; i < totalSlots; i++)
            if (activeSlots[i] == robotID)
                return i;
        return -1;
    }
    // -- Assigns a robot ID into the given charging slot index
    void assignSlot(int slotIndex, const string &robotID)
    {
        if (slotIndex >= 0 && slotIndex < totalSlots)
            activeSlots[slotIndex] = robotID;
    }
    // -- Clears the robot ID from a given charging slot index
    void clearSlot(int slotIndex)
    {
        if (slotIndex >= 0 && slotIndex < totalSlots)
            activeSlots[slotIndex] = "";
    }
    // -- Returns the robot ID occupying a charging slot index
    string getSlotOccupant(int slotIndex) const
    {
        return (slotIndex >= 0 && slotIndex < totalSlots) ? activeSlots[slotIndex] : "";
    }

    // -- Checks whether the waiting queue is empty
    bool isQueueEmpty() const { return waitQueue.isEmpty(); }
    // -- Appends a waiting robot ID to the charging queue
    void enqueueRobot(const string &robotID) { waitQueue.enqueue(robotID); }
    // -- Removes and returns the next waiting robot ID in FIFO order
    string dequeueRobot()
    {
        if (waitQueue.isEmpty())
            return "";
        string id = *waitQueue.peekFront();
        waitQueue.dequeue();
        return id;
    }
    // -- Removes a specific robot ID from the waiting queue
    bool removeFromQueue(const string &robotID) { return waitQueue.removeByValue(robotID); }
    // -- Formats all waiting robot IDs into a readable chain string
    string formatQueue() const
    {
        if (waitQueue.isEmpty())
            return "Empty";
        string out;
        const QueueNode<string> *curr = waitQueue.getFrontNode();
        while (curr != nullptr)
        {
            out += curr->data;
            if (curr->next != nullptr)
                out += " -> ";
            curr = curr->next;
        }
        return out;
    }
    // -- Prints the formatted charging waiting queue
    void displayQueue() const
    {
        cout << formatQueue();
    }
};

struct StationNode
{
    string stationID;
    string locationID;
    SlotQueue slots;
    StationNode *next;

    // -- Constructs a charging station node with location and slot count
    StationNode(const string &sID, const string &lID, int numSlots)
        : stationID(sID), locationID(lID), slots(numSlots), next(nullptr) {}
};

class ChargingManager
{
private:
    StationNode *head;
    // -- Checks whether a text line contains digits only
    bool isNumberLine(const string &line) const;

public:
    // -- Initializes an empty list of charging stations
    ChargingManager();
    // -- Frees all dynamically allocated charging station nodes
    ~ChargingManager();

    // -- Disables copy construction
    ChargingManager(const ChargingManager &) = delete;
    // -- Disables copy assignment
    ChargingManager &operator=(const ChargingManager &) = delete;

    // -- Loads charging stations and their slot counts from file
    bool loadChargers(const string &filename, const WarehouseGraph &graph);
    // -- Registers a new charging station mapped to a valid location
    bool addStation(const string &stationID, const string &locID, int numSlots, const WarehouseGraph &graph);
    // -- Looks up a charging station node by station ID
    StationNode *searchStation(const string &stationID) const;

    // -- Routes a robot to the nearest reachable charging station and assigns slot or queue
    bool sendRobotToCharge(const string &robotID, RobotFleet &fleet, const WarehouseGraph &graph);
    // -- Recharges a robot to full battery and promotes the next queued robot
    bool completeCharging(const string &stationID, const string &robotID, RobotFleet &fleet);
    // -- Removes a robot from a waiting queue and restores its status
    bool removeFromChargingQueue(const string &robotID, RobotFleet &fleet);

    // -- Displays all charging stations, active slots, and waiting queues
    void displayChargingStations() const;
};
