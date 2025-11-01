#ifndef ELEVATOR_H
#define ELEVATOR_H

#include <QObject>
#include <QTimer>
#include <QSet>

class Elevator : public QObject
{
    Q_OBJECT

public:
    explicit Elevator(QObject *parent = nullptr);

    enum Direction { UP, DOWN, STOPPED };

    void callFromFloor(int floor);
    void requestFloor(int floor);
    void move();
    int getCurrentFloor() const { return currentFloor; }
    Direction getCurrentDirection() const { return currentDirection; }

public slots:
    void processNextStep();

signals:
    void floorChanged(int floor);
    void directionChanged(Direction direction);
    void doorsOpened();
    void doorsClosed();
    void moving();

private:
    int currentFloor;
    Direction currentDirection;
    QSet<int> externalRequests;
    QSet<int> internalRequests;
    QTimer* moveTimer;

    int getNextTarget();
    bool hasRequestsAbove();
    bool hasRequestsBelow();
};

#endif // ELEVATOR_H
