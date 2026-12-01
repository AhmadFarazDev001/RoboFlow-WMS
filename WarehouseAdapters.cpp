#include "WarehouseAdapters.h"

// -- WarehouseGraphAdapter methods

string WarehouseGraphAdapter::getRackLocation(const string &rackID) const
{
    return realGraph.getLocationForRack(rackID);
}

int WarehouseGraphAdapter::getShortestDistance(const string &startLoc, const string &endLoc) const
{
    RouteResult route;
    if (realGraph.findShortestRouteDijkstra(startLoc, endLoc, route))
    {
        return route.totalDistance;
    }
    return -1;
}

string WarehouseGraphAdapter::getNearestPackingStation(const string &fromLoc, int &outDist) const
{
    outDist = -1;
    string bestLoc = "";
    LocationVertex *v = realGraph.getVertexHead();
    while (v != nullptr)
    {
        if (v->type == "PACKING")
        {
            RouteResult route;
            if (realGraph.findShortestRouteDijkstra(fromLoc, v->locationID, route))
            {
                if (outDist == -1 || route.totalDistance < outDist ||
                    (route.totalDistance == outDist && v->locationID < bestLoc))
                {
                    outDist = route.totalDistance;
                    bestLoc = v->locationID;
                }
            }
        }
        v = v->next;
    }
    return bestLoc;
}

bool WarehouseGraphAdapter::isRouteStillOpen(const string &startLoc, const string &endLoc) const
{
    RouteResult route;
    return realGraph.findShortestRouteDijkstra(startLoc, endLoc, route);
}

// -- InventoryTreeAdapter methods

void InventoryTreeAdapter::clearMirrorTree(ProductNode *node)
{
    if (!node)
        return;
    clearMirrorTree(node->left);
    clearMirrorTree(node->right);

    PlanRackEntry *r = node->rackHead;
    while (r)
    {
        PlanRackEntry *nxt = r->next;
        delete r;
        r = nxt;
    }
    delete node;
}

ProductNode *InventoryTreeAdapter::insertMirrorNode(ProductNode *node, const Product &prod)
{
    if (!node)
    {
        ProductNode *created = new ProductNode(prod.productID, prod.name, prod.unitWeight, prod.reorderLevel);
        PlanRackEntry *tail = nullptr;
        ListNode<RackEntry> *r = prod.racks.getHead();
        while (r)
        {
            PlanRackEntry *entry = new PlanRackEntry(r->data.rackID, r->data.totalQty, r->data.reservedQty);
            if (!created->rackHead)
            {
                created->rackHead = entry;
                tail = entry;
            }
            else
            {
                tail->next = entry;
                tail = entry;
            }
            r = r->next;
        }
        return created;
    }

    if (prod.productID < node->prodID)
        node->left = insertMirrorNode(node->left, prod);
    else if (prod.productID > node->prodID)
        node->right = insertMirrorNode(node->right, prod);

    return node;
}

PlanRackEntry *InventoryTreeAdapter::findMirrorRack(const string &prodID, const string &rackID)
{
    ProductNode *p = searchProduct(prodID);
    if (!p)
        return nullptr;
    PlanRackEntry *r = p->rackHead;
    while (r)
    {
        if (r->rackID == rackID)
            return r;
        r = r->next;
    }
    return nullptr;
}

InventoryTreeAdapter::~InventoryTreeAdapter()
{
    clearMirrorTree(root);
    root = nullptr;
}

void InventoryTreeAdapter::refresh()
{
    clearMirrorTree(root);
    root = nullptr;
    realInv.getCatalog().traverseInOrder([&](const string &id, const Product &prod)
                                         {
        (void)id;
        root = insertMirrorNode(root, prod); });
}

bool InventoryTreeAdapter::reserveStock(const string &prodID, const string &rackID, const string &orderID, int qty)
{
    if (!realInv.reserveRackStock(orderID, prodID, rackID, qty))
        return false;

    if (PlanRackEntry *mr = findMirrorRack(prodID, rackID))
    {
        mr->reservedQty += qty;
    }
    return true;
}

void InventoryTreeAdapter::releaseOrderReservations(const string &orderID)
{
    realInv.releaseOrderReservations(orderID);
    refresh();
}

void InventoryTreeAdapter::releaseSingleStopReservation(const string &prodID, const string &rackID, const string &orderID, int qty)
{
    if (realInv.releaseSingleStopReservation(orderID, prodID, rackID, qty))
    {
        if (PlanRackEntry *mr = findMirrorRack(prodID, rackID))
        {
            mr->reservedQty -= qty;
            if (mr->reservedQty < 0)
                mr->reservedQty = 0;
        }
    }
}

bool InventoryTreeAdapter::commitPickedStock(const string &prodID, const string &rackID, const string &orderID, int qty)
{
    if (!realInv.commitPickedStock(orderID, prodID, rackID, qty))
        return false;

    if (PlanRackEntry *mr = findMirrorRack(prodID, rackID))
    {
        mr->reservedQty -= qty;
        mr->totalQty -= qty;
        if (mr->reservedQty < 0)
            mr->reservedQty = 0;
        if (mr->totalQty < 0)
            mr->totalQty = 0;
    }
    return true;
}

// -- RobotAdapter and RobotFleetAdapter methods

RobotAdapter::RobotAdapter(Robot *r) : realRobot(r)
{
    robotID = r->getID();
    type = r->getType();
    currentLocationID = r->getLocation();
    batteryLevel = r->getBattery();
    maxCapacity = r->getMaxCapacity();
    status = r->getStatus();
    assignedTaskID = r->getAssignedTask();
    next = nullptr;
}

double RobotAdapter::getBatteryRate() const
{
    return realRobot ? realRobot->getBatteryRate() : 0.0;
}

bool RobotAdapter::isEligibleForOrder(double totalWeight, double maxUnitWeight) const
{
    return realRobot ? realRobot->isEligibleForOrder(totalWeight, maxUnitWeight) : false;
}

void RobotFleetAdapter::clearList()
{
    LocalRobot *curr = head;
    while (curr)
    {
        LocalRobot *nxt = curr->next;
        delete curr;
        curr = nxt;
    }
    head = nullptr;
}

RobotFleetAdapter::~RobotFleetAdapter()
{
    clearList();
}

void RobotFleetAdapter::refresh()
{
    clearList();
    LocalRobot *tail = nullptr;
    RobotNode *curr = realFleet.getHead();
    while (curr)
    {
        RobotAdapter *node = new RobotAdapter(curr->data);
        if (!head)
        {
            head = node;
            tail = node;
        }
        else
        {
            tail->next = node;
            tail = node;
        }
        curr = curr->next;
    }
}

void RobotFleetAdapter::syncToReal()
{
    LocalRobot *curr = head;
    while (curr)
    {
        RobotAdapter *ad = static_cast<RobotAdapter *>(curr);
        if (ad->realRobot)
        {
            ad->realRobot->setLocation(ad->currentLocationID);
            ad->realRobot->setBattery(ad->batteryLevel);
            ad->realRobot->setStatus(ad->status);
            ad->realRobot->setAssignedTask(ad->assignedTaskID);
        }
        curr = curr->next;
    }
}

void RobotFleetAdapter::syncFromReal()
{
    LocalRobot *curr = head;
    while (curr)
    {
        RobotAdapter *ad = static_cast<RobotAdapter *>(curr);
        if (ad->realRobot)
        {
            ad->currentLocationID = ad->realRobot->getLocation();
            ad->batteryLevel = ad->realRobot->getBattery();
            ad->status = ad->realRobot->getStatus();
            ad->assignedTaskID = ad->realRobot->getAssignedTask();
        }
        curr = curr->next;
    }
}

LocalRobot *RobotFleetAdapter::searchRobot(const string &robotID) const
{
    LocalRobot *curr = head;
    while (curr)
    {
        if (curr->robotID == robotID)
            return curr;
        curr = curr->next;
    }
    return nullptr;
}

void RobotFleetAdapter::assignRobot(const string &robotID, const string &orderID)
{
    realFleet.assignRobot(robotID, orderID);
    if (LocalRobot *r = searchRobot(robotID))
    {
        r->status = "Assigned";
        r->assignedTaskID = orderID;
    }
}

void RobotFleetAdapter::releaseRobot(const string &robotID)
{
    if (LocalRobot *r = searchRobot(robotID))
    {
        RobotAdapter *ad = static_cast<RobotAdapter *>(r);
        if (ad->realRobot)
        {
            ad->realRobot->setLocation(ad->currentLocationID);
            ad->realRobot->setBattery(ad->batteryLevel);
        }
        realFleet.releaseRobot(robotID);
        r->status = "Available";
        r->assignedTaskID = "";
    }
    else
    {
        realFleet.releaseRobot(robotID);
    }
}

// -- OrderQueueAdapter methods

void OrderQueueAdapter::clearOrderChain(OrderNode *&chainHead)
{
    while (chainHead)
    {
        OrderNode *nxtOrder = chainHead->next;
        OrderItemNode *item = chainHead->itemsHead;
        while (item)
        {
            OrderItemNode *nxtItem = item->next;
            delete item;
            item = nxtItem;
        }
        delete chainHead;
        chainHead = nxtOrder;
    }
}

OrderNode *OrderQueueAdapter::cloneOrder(const Order &ord)
{
    OrderNode *node = new OrderNode(ord.orderID, ord.customerID);
    node->status = ord.status;
    node->assignedRobotID = ord.assignedRobotID;

    OrderItemNode *tail = nullptr;
    const ListNode<OrderItem> *it = ord.items.getHead();
    while (it)
    {
        OrderItemNode *itemNode = new OrderItemNode(it->data.productID, it->data.requiredQty, it->data.deliveredQty);
        if (!node->itemsHead)
        {
            node->itemsHead = itemNode;
            tail = itemNode;
        }
        else
        {
            tail->next = itemNode;
            tail = itemNode;
        }
        it = it->next;
    }
    return node;
}

OrderQueueAdapter::~OrderQueueAdapter()
{
    clearOrderChain(pendingHead);
    clearOrderChain(archivedHead);
}

void OrderQueueAdapter::refreshPending()
{
    clearOrderChain(pendingHead);

    OrderNode *tail = nullptr;
    const QueueNode<string> *qNode = realOrders.getPendingQueueFront();
    while (qNode)
    {
        const Order *ord = realOrders.getOrder(qNode->data);
        if (ord && ord->status == "Pending")
        {
            OrderNode *cloned = cloneOrder(*ord);
            if (!pendingHead)
            {
                pendingHead = cloned;
                tail = cloned;
            }
            else
            {
                tail->next = cloned;
                tail = cloned;
            }
        }
        qNode = qNode->next;
    }
}

void OrderQueueAdapter::syncOrderToReal(const OrderNode *order)
{
    if (!order)
        return;

    Order *realOrd = realOrders.getOrder(order->orderID);
    if (!realOrd)
        return;

    realOrd->status = order->status;
    realOrd->assignedRobotID = order->assignedRobotID;

    const OrderItemNode *src = order->itemsHead;
    while (src)
    {
        OrderItem *dst = realOrd->items.findIf([&](const OrderItem &it)
                                               { return it.productID == src->prodID; });
        if (dst)
        {
            dst->deliveredQty = src->deliveredQty;
        }
        src = src->next;
    }
    realOrders.syncOrderReservations(order->orderID);
}

void OrderQueueAdapter::removeOrder(const string &orderID)
{
    OrderNode *prev = nullptr;
    OrderNode *curr = pendingHead;
    while (curr)
    {
        if (curr->orderID == orderID)
        {
            if (prev)
                prev->next = curr->next;
            else
                pendingHead = curr->next;

            curr->next = archivedHead;
            archivedHead = curr;

            realOrders.removeFromPendingQueue(orderID);
            syncOrderToReal(curr);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    realOrders.removeFromPendingQueue(orderID);
}

void OrderQueueAdapter::pushFront(OrderNode *order)
{
    if (!order)
        return;

    // -- Detach from archived chain to avoid double ownership
    OrderNode *prev = nullptr;
    OrderNode *curr = archivedHead;
    while (curr)
    {
        if (curr == order)
        {
            if (prev)
                prev->next = curr->next;
            else
                archivedHead = curr->next;
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    order->next = pendingHead;
    pendingHead = order;

    realOrders.pushFrontPendingOrder(order->orderID);
    syncOrderToReal(order);
}
