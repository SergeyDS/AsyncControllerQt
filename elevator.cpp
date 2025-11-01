#include "elevator.h"
#include <QDebug>

Elevator::Elevator(QObject *parent) : QObject(parent),
    currentFloor(1),
    currentDirection(STOPPED)
{
    moveTimer = new QTimer(this);
    connect(moveTimer, &QTimer::timeout, this, &Elevator::processNextStep);
    moveTimer->start(1500);  // Немного медленнее для лучшей визуализации
}

void Elevator::callFromFloor(int floor)
{
    if (floor >= 1 && floor <= 9) {
        externalRequests.insert(floor);
        qDebug() << "External call from floor:" << floor;
        move();
    }
}

void Elevator::requestFloor(int floor)
{
    if (floor >= 1 && floor <= 9) {
        internalRequests.insert(floor);
        qDebug() << "Internal request for floor:" << floor;
        move();
    }
}

void Elevator::move()
{
    if (currentDirection == STOPPED) {
        if (hasRequestsAbove()) {
            currentDirection = UP;
        } else if (hasRequestsBelow()) {
            currentDirection = DOWN;
        }
        emit directionChanged(currentDirection);
    }
}

void Elevator::processNextStep()
{
    if (currentDirection == STOPPED) return;

    // Проверяем, нужно ли остановиться на текущем этаже
    if (externalRequests.contains(currentFloor) || internalRequests.contains(currentFloor)) {
        qDebug() << "Stopping at floor:" << currentFloor;
        externalRequests.remove(currentFloor);
        internalRequests.remove(currentFloor);
        emit doorsOpened();

        // Имитация остановки на 2 секунды
        moveTimer->stop();
        QTimer::singleShot(2000, this, [this]() {
            emit doorsClosed();
            moveTimer->start(1500);
            move();
        });
        return;
    }

    // Двигаемся
    if (currentDirection == UP && currentFloor < 9) {
        currentFloor++;
        emit moving();
    } else if (currentDirection == DOWN && currentFloor > 1) {
        currentFloor--;
        emit moving();
    }

    // Проверяем достижение крайних этажей
    if ((currentDirection == UP && currentFloor == 9) ||
        (currentDirection == DOWN && currentFloor == 1)) {
        currentDirection = STOPPED;
    }

    // Проверяем, есть ли еще запросы в текущем направлении
    if ((currentDirection == UP && !hasRequestsAbove()) ||
        (currentDirection == DOWN && !hasRequestsBelow())) {
        currentDirection = STOPPED;
    }

    emit floorChanged(currentFloor);
    emit directionChanged(currentDirection);

    qDebug() << "Moving to floor:" << currentFloor << "Direction:" << currentDirection;
}

int Elevator::getNextTarget()
{
    if (currentDirection == UP) {
        for (int i = currentFloor + 1; i <= 9; ++i) {
            if (externalRequests.contains(i) || internalRequests.contains(i)) {
                return i;
            }
        }
    } else if (currentDirection == DOWN) {
        for (int i = currentFloor - 1; i >= 1; --i) {
            if (externalRequests.contains(i) || internalRequests.contains(i)) {
                return i;
            }
        }
    }
    return -1;
}

bool Elevator::hasRequestsAbove()
{
    for (int i = currentFloor + 1; i <= 9; ++i) {
        if (externalRequests.contains(i) || internalRequests.contains(i)) {
            return true;
        }
    }
    return false;
}

bool Elevator::hasRequestsBelow()
{
    for (int i = currentFloor - 1; i >= 1; --i) {
        if (externalRequests.contains(i) || internalRequests.contains(i)) {
            return true;
        }
    }
    return false;
}
