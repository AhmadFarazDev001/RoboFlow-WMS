#include "ChargingManager.h"

ChargingManager::ChargingManager() : head(nullptr) {}

ChargingManager::~ChargingManager()
{
    StationNode *curr = head;
    while (curr != nullptr)
    {
        StationNode *nextStation = curr->next;
        delete curr;
        curr = nextStation;
    }
}

// -- Check whether line contains numeric digits only
bool ChargingManager::isNumberLine(const string &line) const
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

bool ChargingManager::addStation(const string &stationID, const string &locID, int numSlots, const WarehouseGraph &graph)
{
    if (stationID.empty() || numSlots <= 0)
    {
        UI::printError("Station ID must be non-empty and have at least 1 charging slot.");
        return false;
    }

    LocationVertex *loc = graph.searchLocation(locID);
    if (loc == nullptr || loc->type != "CHARGING")
    {
        UI::printError("Invalid CHARGING location: " + locID + ".");
        return false;
    }

    if (searchStation(stationID) != nullptr)
    {
        UI::printError("Charging station already exists: " + stationID + ".");
        return false;
    }

    // -- Append station node to end of list
    StationNode *node = new StationNode(stationID, locID, numSlots);
    if (head == nullptr)
    {
        head = node;
    }
    else
    {
        StationNode *curr = head;
        while (curr->next != nullptr)
            curr = curr->next;
        curr->next = node;
    }
    return true;
}

bool ChargingManager::loadChargers(const string &filename, const WarehouseGraph &graph)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        UI::printError("Unable to open charging stations file: " + filename);
        return false;
    }

    // -- Skip optional header count line
    string line;
    getline(file, line);
    if (!isNumberLine(line))
    {
        file.clear();
        file.seekg(0);
    }

    string sID, locID;
    int numSlots;
    while (file >> sID >> locID >> numSlots)
    {
        addStation(sID, locID, numSlots, graph);
    }

    file.close();
    return true;
}

StationNode *ChargingManager::searchStation(const string &stationID) const
{
    StationNode *curr = head;
    while (curr != nullptr)
    {
        if (curr->stationID == stationID)
            return curr;
        curr = curr->next;
    }
    return nullptr;
}

bool ChargingManager::sendRobotToCharge(const string &robotID, RobotFleet &fleet, const WarehouseGraph &graph)
{
    Robot *bot = fleet.searchRobot(robotID);
    if (bot == nullptr)
    {
        UI::printError("Robot not found: " + robotID + ".");
        return false;
    }

    if (bot->getStatus() != "Available")
    {
        UI::printError("Robot " + robotID + " must be Available to start charging (status: " + bot->getStatus() + ").");
        return false;
    }

    if (bot->getBattery() >= 20.0)
    {
        ostringstream oss;
        oss << fixed << setprecision(1) << bot->getBattery();
        UI::printWarning("Robot " + robotID + " battery is " + oss.str() + "% (charging requires < 20.0%).");
        return false;
    }

    // -- Track nearest reachable station with an available slot
    StationNode *bestFree = nullptr;
    int bestFreeDist = 1000000000;
    double bestFreeCost = 0.0;

    // -- Track nearest reachable full station for queue fallback
    StationNode *bestFull = nullptr;
    int bestFullDist = 1000000000;
    double bestFullCost = 0.0;

    StationNode *curr = head;
    while (curr != nullptr)
    {
        RouteResult route;
        if (graph.findShortestRouteDijkstra(bot->getLocation(), curr->locationID, route))
        {
            double cost = bot->calculateLegBattery(route.totalDistance, 0.0);
            if (bot->getBattery() >= cost)
            {
                if (curr->slots.findFreeSlot() != -1)
                {
                    if (bestFree == nullptr || route.totalDistance < bestFreeDist ||
                        (route.totalDistance == bestFreeDist && curr->stationID < bestFree->stationID))
                    {
                        bestFree = curr;
                        bestFreeDist = route.totalDistance;
                        bestFreeCost = cost;
                    }
                }
                else
                {
                    if (bestFull == nullptr || route.totalDistance < bestFullDist ||
                        (route.totalDistance == bestFullDist && curr->stationID < bestFull->stationID))
                    {
                        bestFull = curr;
                        bestFullDist = route.totalDistance;
                        bestFullCost = cost;
                    }
                }
            }
        }
        curr = curr->next;
    }

    if (bestFree != nullptr)
    {
        int slot = bestFree->slots.findFreeSlot();
        bestFree->slots.assignSlot(slot, robotID);
        bot->setBattery(bot->getBattery() - bestFreeCost);
        bot->setLocation(bestFree->locationID);
        bot->setStatus("Charging");

        UI::printSuccess(robotID + " is now charging at station " + bestFree->stationID + " (Slot " + to_string(slot + 1) + ").");
        return true;
    }

    if (bestFull != nullptr)
    {
        bestFull->slots.enqueueRobot(robotID);
        bot->setBattery(bot->getBattery() - bestFullCost);
        bot->setLocation(bestFull->locationID);
        bot->setStatus("Waiting for Charging");

        UI::printInfo("All reachable slots busy. " + robotID + " joined waiting queue at " + bestFull->stationID + ".");
        return true;
    }

    // -- Mark robot unavailable when no charging station is reachable
    bot->setStatus("Unavailable");
    UI::printError(robotID + " cannot reach any charging station with current battery. Marked Unavailable.");
    return false;
}

bool ChargingManager::completeCharging(const string &stationID, const string &robotID, RobotFleet &fleet)
{
    StationNode *st = searchStation(stationID);
    if (st == nullptr)
    {
        UI::printError("Charging station not found: " + stationID + ".");
        return false;
    }

    int slotIdx = st->slots.findRobotInSlots(robotID);
    if (slotIdx == -1)
    {
        UI::printError(robotID + " is not currently charging at station " + stationID + ".");
        return false;
    }

    Robot *bot = fleet.searchRobot(robotID);
    if (bot != nullptr)
    {
        bot->setBattery(100.0);
        bot->setLocation(st->locationID);
        bot->setStatus("Available");
    }

    st->slots.clearSlot(slotIdx);
    UI::printSuccess(robotID + " finished charging at " + stationID + " (100.0% battery, now Available).");

    // -- Move next waiting robot into the freed slot
    if (!st->slots.isQueueEmpty())
    {
        string nextBotID = st->slots.dequeueRobot();
        st->slots.assignSlot(slotIdx, nextBotID);

        Robot *nextBot = fleet.searchRobot(nextBotID);
        if (nextBot != nullptr)
        {
            nextBot->setLocation(st->locationID);
            nextBot->setStatus("Charging");
        }

        UI::printInfo(nextBotID + " promoted from FIFO queue to Slot " + to_string(slotIdx + 1) + " at " + stationID + ".");
    }

    return true;
}

bool ChargingManager::removeFromChargingQueue(const string &robotID, RobotFleet &fleet)
{
    StationNode *curr = head;
    while (curr != nullptr)
    {
        if (curr->slots.removeFromQueue(robotID))
        {
            Robot *bot = fleet.searchRobot(robotID);
            if (bot != nullptr)
                bot->setStatus("Available");

            UI::printSuccess(robotID + " removed from waiting queue at " + curr->stationID + " (now Available).");
            return true;
        }
        curr = curr->next;
    }

    UI::printError(robotID + " was not found in any charging queue.");
    return false;
}

void ChargingManager::displayChargingStations() const
{
    if (head == nullptr)
    {
        UI::printWarning("No charging stations configured.");
        return;
    }

    UI::printSectionBanner("CHARGING STATIONS & FIFO WAITING QUEUES");
    StationNode *curr = head;
    while (curr != nullptr)
    {
        int total = curr->slots.getTotalSlots();
        int freeCount = 0;
        string slotStr;
        for (int i = 0; i < total; i++)
        {
            string occ = curr->slots.getSlotOccupant(i);
            if (occ.empty())
            {
                slotStr += UI::okColor() + "FREE" + UI::reset();
                freeCount++;
            }
            else
            {
                slotStr += UI::warnColor() + occ + UI::reset();
            }
            if (i < total - 1)
                slotStr += ", ";
        }

        string row = UI::accent() + curr->stationID + UI::reset() +
                          " (" + curr->locationID + ") | Free: " +
                          to_string(freeCount) + "/" + to_string(total) +
                          " | Slots: [" + slotStr + "] | Queue: " + curr->slots.formatQueue();
        UI::printRow(row);
        curr = curr->next;
    }
    UI::drawDecoration('_', '=', '_');
}
