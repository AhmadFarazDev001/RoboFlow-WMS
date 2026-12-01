<<<<<<< HEAD
#pragma once
#include "Queue.h"

template <typename T>
Queue<T>::Queue()
{
    frontNode = rearNode = nullptr;
    count = 0;
}

template <typename T>
Queue<T>::Queue(const Queue<T> &other):frontNode(nullptr),rearNode(nullptr),count(0)
{
    if (other.frontNode == nullptr)
        return;

    QueueNode<T> *p = other.frontNode;
    frontNode = new QueueNode<T>(p->data);
    rearNode = frontNode;
    p = p->next;
    while (p)
    {
        QueueNode<T> *t = new QueueNode<T>(p->data);
        rearNode->next = t;
        rearNode = t;
        p = p->next;
    }

    count = other.count;
}

template <typename T>
Queue<T> &Queue<T>::operator=(const Queue<T> &other)
{
    if (this != &other)
    {
        clear();
        if (other.frontNode == nullptr)
            return *this;

        QueueNode<T> *p = other.frontNode;
        frontNode = new QueueNode<T>(p->data);
        rearNode = frontNode;
        p = p->next;
        while (p)
        {
            QueueNode<T> *t = new QueueNode<T>(p->data);
            rearNode->next = t;
            rearNode = t;
            p = p->next;
        }

        count = other.count;
    }

    return *this;
}

template <typename T>
Queue<T>::~Queue()
{
    clear();
}

template <typename T>
void Queue<T>::clear()
{
    QueueNode<T> *curr = frontNode;
    QueueNode<T> *next = nullptr;
    while (curr)
    {
        next = curr->next;
        delete curr;
        curr = next;
    }

    frontNode = rearNode = nullptr;
    count = 0;
}

template <typename T>
void Queue<T>::enqueue(const T &value)
{
    QueueNode<T> *t = new QueueNode<T>(value);
    if (!rearNode)
    {
        frontNode = rearNode = t;
        count++;
        return;
    }

    rearNode->next = t;
    rearNode = t;
    count++;
}

template <typename T>
void Queue<T>::enqueueFront(const T &value)
{
    QueueNode<T> *t = new QueueNode<T>(value);
    t->next = frontNode;
    frontNode = t;
    if (!rearNode)
        rearNode = t;
    count++;
}

template <typename T>
bool Queue<T>::dequeue()
{
    if (isEmpty())
        return false;

    QueueNode<T> *p = frontNode;
    frontNode = frontNode->next;
    if (!frontNode)
        rearNode = nullptr;

    delete p;
    count--;
    return true;
}

template <typename T>
T *Queue<T>::peekFront()
{
    if (isEmpty())
        return nullptr;

    return &(frontNode->data);
}

template <typename T>
const T *Queue<T>::peekFront() const
{
    if (isEmpty())
        return nullptr;

    return &(frontNode->data);
}

template <typename T>
bool Queue<T>::removeByValue(const T &value)
{
    if (isEmpty())
        return false;

    if (frontNode->data == value)
    {
        return dequeue();
    }

    QueueNode<T> *p = frontNode;
    QueueNode<T> *q = nullptr;

    while (p && !(p->data == value))
    {
        q = p;
        p = p->next;
    }

    if (p)
    {
        q->next = p->next;
        if (p == rearNode)
            rearNode = q;

        count--;
        delete p;
        return true;
    }

    return false;
}

template <typename T>
template <typename Predicate>
bool Queue<T>::removeIf(Predicate pred)
{
    if (isEmpty())
        return false;

    QueueNode<T> *p = frontNode;
    QueueNode<T> *q = nullptr;

    while (p)
    {
        if (pred(p->data))
        {
            if (p == frontNode)
            {
                return dequeue();
            }

            q->next = p->next;
            if (p == rearNode)
                rearNode = q;

            count--;
            delete p;
            return true;
        }
        q = p;
        p = p->next;
    }

    return false;
}

template <typename T>
const QueueNode<T> *Queue<T>::getFrontNode() const
{
    return frontNode;
}

template <typename T>
int Queue<T>::getSize() const
{
    return count;
}

template <typename T>
bool Queue<T>::isEmpty() const
{
    return count == 0;
}
=======
#pragma once
#include "Queue.h"

IntQueue::IntQueue() : front(nullptr), rear(nullptr) {}

IntQueue::~IntQueue()
{
    while (!isEmpty())
        dequeue();
}

void IntQueue::enqueue(int val)
{
    IntQueueNode *node = new IntQueueNode(val);
    if (rear == nullptr)
    {
        front = rear = node;
        return;
    }
    rear->next = node;
    rear = node;
}

int IntQueue::dequeue()
{
    if (isEmpty())
        return -1;

    IntQueueNode *temp = front;
    int val = temp->data;
    front = front->next;
    if (front == nullptr)
        rear = nullptr;

    delete temp;
    return val;
}

// SlotQueue functions

SlotQueue::SlotQueue(int slots) : totalSlots(slots), waitFront(nullptr), waitRear(nullptr)
{
    if (totalSlots > 0)
        activeSlots = new std::string[totalSlots];
    else
        activeSlots = nullptr;
}

SlotQueue::~SlotQueue()
{
    delete[] activeSlots;
    while (!isQueueEmpty())
        dequeueRobot();
}

int SlotQueue::findFreeSlot() const
{
    for (int i = 0; i < totalSlots; i++)
    {
        if (activeSlots[i].empty())
            return i;
    }
    return -1;
}

int SlotQueue::findRobotInSlots(const std::string &robotID) const
{
    for (int i = 0; i < totalSlots; i++)
    {
        if (activeSlots[i] == robotID)
            return i;
    }
    return -1;
}

void SlotQueue::assignSlot(int slotIndex, const std::string &robotID)
{
    if (slotIndex >= 0 && slotIndex < totalSlots)
        activeSlots[slotIndex] = robotID;
}

void SlotQueue::clearSlot(int slotIndex)
{
    if (slotIndex >= 0 && slotIndex < totalSlots)
        activeSlots[slotIndex] = "";
}

std::string SlotQueue::getSlotOccupant(int slotIndex) const
{
    if (slotIndex >= 0 && slotIndex < totalSlots)
        return activeSlots[slotIndex];
    return "";
}

void SlotQueue::enqueueRobot(const std::string &robotID)
{
    WaitNode *node = new WaitNode(robotID);
    if (waitRear == nullptr)
    {
        waitFront = waitRear = node;
        return;
    }
    waitRear->next = node;
    waitRear = node;
}

std::string SlotQueue::dequeueRobot()
{
    if (isQueueEmpty())
        return "";

    WaitNode *temp = waitFront;
    std::string id = temp->robotID;
    waitFront = waitFront->next;
    if (waitFront == nullptr)
        waitRear = nullptr;

    delete temp;
    return id;
}

bool SlotQueue::removeFromQueue(const std::string &robotID)
{
    if (isQueueEmpty())
        return false;

    WaitNode *curr = waitFront;
    WaitNode *prev = nullptr;
    while (curr != nullptr)
    {
        if (curr->robotID == robotID)
        {
            if (prev == nullptr)
                waitFront = curr->next;
            else
                prev->next = curr->next;

            if (curr == waitRear)
                waitRear = prev;

            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void SlotQueue::displayQueue() const
{
    if (isQueueEmpty())
    {
        std::cout << "Empty";
        return;
    }

    WaitNode *curr = waitFront;
    while (curr != nullptr)
    {
        std::cout << curr->robotID;
        if (curr->next != nullptr)
            std::cout << " -> ";
        curr = curr->next;
    }
}
>>>>>>> origin/dev-hamza
