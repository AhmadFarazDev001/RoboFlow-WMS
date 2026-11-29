#include "RobotFleet.h"

RobotFleet::RobotFleet() : head(nullptr) {}

RobotFleet::~RobotFleet()
{
    RobotNode *curr = head;
    while (curr != nullptr)
    {
        RobotNode *nextNode = curr->next;
        delete curr->data;
        delete curr;
        curr = nextNode;
    }
}

// -- Check whether line contains numeric digits only
bool RobotFleet::isNumberLine(const string &line) const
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

string RobotFleet::trimText(const string &text) const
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

bool RobotFleet::registerRobot(const string &id, const string &type, const string &locID,
                               double battery, double maxCap, const WarehouseGraph *graph,
                               const string &status)
{
    if (id.empty())
    {
        UI::printError("Robot ID cannot be empty.");
        return false;
    }

    if (status != "Available" && status != "Assigned" && status != "Waiting for Charging" &&
        status != "Charging" && status != "Unavailable")
    {
        UI::printError("Invalid robot status: " + status + ".");
        return false;
    }

    if (searchRobot(id) != nullptr)
    {
        UI::printError("Robot already registered: " + id + ".");
        return false;
    }

    if (graph != nullptr && graph->searchLocation(locID) == nullptr)
    {
        UI::printError("Location not found in warehouse graph: " + locID + ".");
        return false;
    }

    if (battery < 0.0 || battery > 100.0)
    {
        UI::printError("Battery level out of range (0-100%) for robot " + id + ".");
        return false;
    }

    Robot *newBot = nullptr;

    // -- Validate capacity limit by robot type and instantiate subclass
    if (type == "Picker")
    {
        if (maxCap <= 0.0 || maxCap > 15.0)
        {
            UI::printError("Picker capacity must be > 0 and <= 15 kg.");
            return false;
        }
        newBot = new Picker(id, locID, battery, maxCap, status);
    }
    else if (type == "Carrier")
    {
        if (maxCap < 15.0 || maxCap > 30.0)
        {
            UI::printError("Carrier capacity must be between 15 and 30 kg.");
            return false;
        }
        newBot = new Carrier(id, locID, battery, maxCap, status);
    }
    else if (type == "HeavyDuty")
    {
        if (maxCap <= 0.0 || maxCap > 60.0)
        {
            UI::printError("HeavyDuty capacity must be > 0 and <= 60 kg.");
            return false;
        }
        newBot = new HeavyDuty(id, locID, battery, maxCap, status);
    }
    else
    {
        UI::printError("Unknown robot type: " + type + ".");
        return false;
    }

    // -- Append robot node to end of fleet list
    RobotNode *node = new RobotNode(newBot);
    if (head == nullptr)
    {
        head = node;
    }
    else
    {
        RobotNode *curr = head;
        while (curr->next != nullptr)
            curr = curr->next;
        curr->next = node;
    }
    return true;
}

bool RobotFleet::loadRobots(const string &filename, const WarehouseGraph *graph)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        UI::printError("Unable to open robot fleet file: " + filename);
        return false;
    }

    // -- Skip optional record count line
    string line;
    getline(file, line);
    if (!isNumberLine(line))
    {
        file.clear();
        file.seekg(0);
    }

    string id, type, locID, status;
    double battery, maxCap;

    while (file >> id >> type >> locID >> battery >> maxCap)
    {
        getline(file, status);
        status = trimText(status);
        if (status.empty())
            status = "Available";

        registerRobot(id, type, locID, battery, maxCap, graph, status);
    }

    file.close();
    return true;
}

Robot *RobotFleet::searchRobot(const string &robotID) const
{
    RobotNode *curr = head;
    while (curr != nullptr)
    {
        if (curr->data->getID() == robotID)
            return curr->data;
        curr = curr->next;
    }
    return nullptr;
}

bool RobotFleet::assignRobot(const string &robotID, const string &orderID)
{
    Robot *bot = searchRobot(robotID);
    if (bot == nullptr)
    {
        UI::printError("Robot not found: " + robotID + ".");
        return false;
    }

    if (bot->getStatus() != "Available" || !bot->getAssignedTask().empty())
    {
        UI::printError("Robot " + robotID + " is not Available for assignment.");
        return false;
    }

    bot->setAssignedTask(orderID);
    bot->setStatus("Assigned");
    return true;
}

bool RobotFleet::releaseRobot(const string &robotID)
{
    Robot *bot = searchRobot(robotID);
    if (bot == nullptr)
    {
        UI::printError("Robot not found: " + robotID + ".");
        return false;
    }

    bot->setAssignedTask("");
    bot->setStatus("Available");

    if (bot->getBattery() < 20.0)
    {
        ostringstream oss;
        oss << fixed << setprecision(1) << bot->getBattery();
        UI::printWarning("Robot " + robotID + " battery is low (" + oss.str() + "%). Send to charging station.");
    }
    return true;
}

bool RobotFleet::setMaintenanceStatus(const string &robotID, bool toMaintenance, string &outOldStatus)
{
    Robot *bot = searchRobot(robotID);
    if (bot == nullptr)
    {
        UI::printError("Robot not found: " + robotID + ".");
        return false;
    }

    string currStatus = bot->getStatus();
    if (currStatus == "Assigned" || currStatus == "Charging" || currStatus == "Waiting for Charging")
    {
        UI::printError("Cannot change maintenance status while robot is '" + currStatus + "'.");
        return false;
    }

    if ((toMaintenance && currStatus == "Unavailable") || (!toMaintenance && currStatus == "Available"))
    {
        UI::printWarning("Robot " + robotID + " is already " + currStatus + ".");
        return false;
    }

    outOldStatus = currStatus;
    if (toMaintenance)
        bot->setStatus("Unavailable");
    else
        bot->setStatus("Available");
    return true;
}

double RobotFleet::calculateLegBattery(const string &robotID, int distance, double carriedWeight) const
{
    Robot *bot = searchRobot(robotID);
    if (bot == nullptr)
        return -1.0;
    return bot->calculateLegBattery(distance, carriedWeight);
}

void RobotFleet::displayAllRobots() const
{
    if (head == nullptr)
    {
        UI::printWarning("No robots registered in the fleet.");
        return;
    }

    UI::printSectionBanner("AUTONOMOUS ROBOT FLEET ROSTER");
    RobotNode *curr = head;
    while (curr != nullptr)
    {
        Robot *b = curr->data;
        ostringstream batStr, capStr;
        batStr << fixed << setprecision(1) << b->getBattery();
        capStr << fixed << setprecision(1) << b->getMaxCapacity();

        string stColor = (b->getStatus() == "Available") ? UI::okColor()
                             : ((b->getStatus() == "Unavailable") ? UI::errColor() : UI::warnColor());

        string row = UI::accent() + b->getID() + UI::reset() +
                          " | " + string(b->getType()) +
                          " | Loc: " + b->getLocation() +
                          " | Bat: " + (b->getBattery() < 20.0 ? UI::errColor() : UI::okColor()) + batStr.str() + "%" + UI::reset() +
                          " | Cap: " + capStr.str() + " kg" +
                          " | Status: " + stColor + b->getStatus() + UI::reset();
        if (!b->getAssignedTask().empty())
            row += " (" + b->getAssignedTask() + ")";
        UI::printRow(row);
        curr = curr->next;
    }
    UI::drawDecoration('_', '=', '_');
}
