#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QPushButton>
#include <QLabel>
#include <QSoundEffect>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGraphicsView>
#include <QPropertyAnimation>
#include "elevator.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onExternalCallClicked(int floor);
    void onInternalRequestClicked(int floor);
    void onFloorChanged(int floor);
    void onDirectionChanged(Elevator::Direction direction);
    void onDoorsOpened();
    void onDoorsClosed();
    void onMoving();
    void toggleNightMode(bool enabled);  // ← ДОБАВИЛ ПАРАМЕТР

private:
    Elevator *elevator;
    QGraphicsScene *scene;
    QGraphicsRectItem *elevatorShaft;
    QGraphicsRectItem *elevatorCar;
    QList<QPushButton*> externalButtons;
    QList<QPushButton*> internalButtons;
    QLabel *statusLabel;
    QLabel *floorLabel;
    QLabel *statsLabel;
    QPushButton *nightModeButton;
    QSoundEffect *dingSound;
    QSoundEffect *moveSound;

    int totalPassengers;
    int totalFloorsTraveled;
    bool nightMode;

    void setupUI();
    void createFloorButtons();
    void updateElevatorPosition();
    void updateStatistics();
    void setupGraphics();
    void setupSounds();
};

#endif // MAINWINDOW_H
