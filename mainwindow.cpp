#include "mainwindow.h"
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsTextItem>
#include <QSoundEffect>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , elevator(new Elevator(this))
    , scene(new QGraphicsScene(this))
    , totalPassengers(0)
    , totalFloorsTraveled(0)
    , nightMode(false)
    , dingSound(nullptr)
    , moveSound(nullptr)
{
    setWindowTitle("Elevator Simulation - Premium Edition");
    setFixedSize(1200, 800);

    setupUI();
    setupSounds();

    // Подключаем сигналы лифта
    connect(elevator, &Elevator::floorChanged, this, &MainWindow::onFloorChanged);
    connect(elevator, &Elevator::directionChanged, this, &MainWindow::onDirectionChanged);
    connect(elevator, &Elevator::doorsOpened, this, &MainWindow::onDoorsOpened);
    connect(elevator, &Elevator::doorsClosed, this, &MainWindow::onDoorsClosed);
    connect(elevator, &Elevator::moving, this, &MainWindow::onMoving);
}

MainWindow::~MainWindow()
{
    delete dingSound;
    delete moveSound;
}

void MainWindow::setupSounds()
{
    dingSound = new QSoundEffect(this);
    dingSound->setSource(QUrl("qrc:/ding.wav"));
    dingSound->setVolume(0.8f);

    moveSound = new QSoundEffect(this);
    moveSound->setSource(QUrl("qrc:/elevator_move.wav"));
    moveSound->setVolume(0.4f);
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // Главный layout
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // === ЛЕВАЯ ПАНЕЛЬ - Внешние вызовы ===
    QWidget *externalPanel = new QWidget;
    externalPanel->setFixedWidth(200);
    QVBoxLayout *externalLayout = new QVBoxLayout(externalPanel);

    QLabel *externalTitle = new QLabel("🎯 EXTERNAL CALLS");
    externalTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; padding: 10px;");
    externalLayout->addWidget(externalTitle);

    // Создаем кнопки вызова для каждого этажа (9-1 сверху вниз)
    for (int floor = 9; floor >= 1; --floor) {
        QPushButton *btn = new QPushButton(QString("🏢 Floor %1").arg(floor));
        btn->setFixedSize(160, 60);
        btn->setStyleSheet(QString(
            "QPushButton { "
            "font-size: 14px; font-weight: bold; "
            "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 #3498db, stop:1 #2980b9); "
            "color: white; border-radius: 10px; border: 2px solid #2c3e50;"
            "}"
            "QPushButton:hover { "
            "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 #5dade2, stop:1 #3498db); "
            "}"
            "QPushButton:pressed { background-color: #21618c; }"
        ));

        connect(btn, &QPushButton::clicked, this, [this, floor]() {
            onExternalCallClicked(floor);
        });
        externalLayout->addWidget(btn);
        externalButtons.append(btn);
    }

    externalLayout->addStretch();

    // === ЦЕНТРАЛЬНАЯ ПАНЕЛЬ - Шахта лифта ===
    QWidget *centerPanel = new QWidget;
    QVBoxLayout *centerLayout = new QVBoxLayout(centerPanel);

    QLabel *shaftTitle = new QLabel("🏗️ ELEVATOR SHAFT");
    shaftTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; text-align: center;");
    centerLayout->addWidget(shaftTitle);

    QGraphicsView *elevatorView = new QGraphicsView(scene);
    elevatorView->setFixedSize(300, 600);
    elevatorView->setSceneRect(0, 0, 250, 540);
    elevatorView->setStyleSheet("background-color: #ecf0f1; border: 3px solid #bdc3c7; border-radius: 15px;");

    setupGraphics();

    centerLayout->addWidget(elevatorView);
    centerLayout->setAlignment(elevatorView, Qt::AlignCenter);

    // === ПРАВАЯ ПАНЕЛЬ - Кнопки внутри лифта ===
    QWidget *internalPanel = new QWidget;
    internalPanel->setFixedWidth(200);
    QVBoxLayout *internalLayout = new QVBoxLayout(internalPanel);

    QLabel *internalTitle = new QLabel("🔘 INSIDE ELEVATOR");
    internalTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; padding: 10px;");
    internalLayout->addWidget(internalTitle);

    QGridLayout *buttonGrid = new QGridLayout;
    buttonGrid->setSpacing(10);

    // Создаем кнопки для этажей 9-1 в сетке 3x3
    for (int i = 0; i < 9; ++i) {
        int floor = 9 - i;
        QPushButton *btn = new QPushButton(QString::number(floor));
        btn->setFixedSize(50, 50);
        btn->setStyleSheet(QString(
            "QPushButton { "
            "font-size: 18px; font-weight: bold; "
            "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 %1, stop:1 %2); "
            "color: white; border-radius: 25px; border: 2px solid %3;"
            "}"
            "QPushButton:hover { "
            "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 %4, stop:1 %5); "
            "}"
            "QPushButton:pressed { background-color: %6; }"
        ).arg("#27ae60").arg("#229954").arg("#1e8449")
         .arg("#58d68d").arg("#2ecc71").arg("#196f3d"));

        connect(btn, &QPushButton::clicked, this, [this, floor]() {
            onInternalRequestClicked(floor);
        });
        buttonGrid->addWidget(btn, i / 3, i % 3);
        internalButtons.append(btn);
    }

    internalLayout->addLayout(buttonGrid);
    internalLayout->addStretch();

    // === ПАНЕЛЬ СТАТУСА ===
    QWidget *statusPanel = new QWidget;
    statusPanel->setFixedWidth(250);
    QVBoxLayout *statusLayout = new QVBoxLayout(statusPanel);

    QLabel *statusTitle = new QLabel("📊 ELEVATOR STATUS");
    statusTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; padding: 10px;");
    statusLayout->addWidget(statusTitle);

    floorLabel = new QLabel("🎯 Current Floor: 1");
    floorLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50; padding: 15px; background-color: #d5f5e3; border-radius: 10px;");

    statusLabel = new QLabel("🛑 Status: STOPPED");
    statusLabel->setStyleSheet("font-size: 16px; padding: 15px; background-color: #3498db; color: white; border-radius: 10px; font-weight: bold;");

    // Статистика
    statsLabel = new QLabel("📈 Statistics:\n👥 Passengers: 0\n📊 Floors traveled: 0");
    statsLabel->setStyleSheet("font-size: 14px; background-color: #f8f9fa; padding: 15px; border: 2px solid #dee2e6; border-radius: 10px;");

    // Кнопка ночного режима
    nightModeButton = new QPushButton("🌙 Night Mode");
    nightModeButton->setCheckable(true);
    nightModeButton->setStyleSheet(
        "QPushButton { "
        "font-size: 14px; padding: 10px; background-color: #34495e; color: white; border-radius: 8px;"
        "}"
        "QPushButton:checked { background-color: #f39c12; }"
    );
    connect(nightModeButton, &QPushButton::toggled, this, &MainWindow::toggleNightMode);

    statusLayout->addWidget(floorLabel);
    statusLayout->addWidget(statusLabel);
    statusLayout->addWidget(statsLabel);
    statusLayout->addWidget(nightModeButton);
    statusLayout->addStretch();

    // === ФИНАЛЬНАЯ КОМПОНОВКА ===
    mainLayout->addWidget(externalPanel);
    mainLayout->addWidget(centerPanel);
    mainLayout->addWidget(internalPanel);
    mainLayout->addWidget(statusPanel);
}

void MainWindow::setupGraphics()
{
    // Очищаем сцену
    scene->clear();

    // Рисуем шахту лифта с градиентом
    elevatorShaft = new QGraphicsRectItem(75, 0, 100, 540);
    QLinearGradient shaftGradient(0, 0, 0, 540);
    shaftGradient.setColorAt(0, QColor(236, 240, 241));
    shaftGradient.setColorAt(1, QColor(189, 195, 199));
    elevatorShaft->setBrush(QBrush(shaftGradient));
    elevatorShaft->setPen(QPen(QColor(149, 165, 166), 3));
    scene->addItem(elevatorShaft);

    // Рисуем этажи с номерами
    for (int i = 0; i < 9; ++i) {
        int floorNumber = 9 - i;
        int yPos = i * 60;

        // Линия этажа
        QGraphicsRectItem *floorLine = new QGraphicsRectItem(70, yPos, 110, 3);
        floorLine->setBrush(QBrush(QColor(52, 73, 94)));
        scene->addItem(floorLine);

        // Номер этажа
        QGraphicsTextItem *floorText = new QGraphicsTextItem(QString::number(floorNumber));
        floorText->setPos(40, yPos - 10);
        floorText->setDefaultTextColor(QColor(44, 62, 80));
        floorText->setFont(QFont("Arial", 12, QFont::Bold));
        scene->addItem(floorText);
    }

    // Рисуем кабину лифта с красивым градиентом
    elevatorCar = new QGraphicsRectItem(80, 500, 90, 40);
    QLinearGradient carGradient(0, 0, 0, 40);
    carGradient.setColorAt(0, QColor(52, 152, 219));
    carGradient.setColorAt(1, QColor(41, 128, 185));
    elevatorCar->setBrush(QBrush(carGradient));
    elevatorCar->setPen(QPen(QColor(31, 97, 141), 2));
    scene->addItem(elevatorCar);

    // Добавляем "окна" в лифте
    QGraphicsRectItem *window1 = new QGraphicsRectItem(90, 510, 20, 20);
    window1->setBrush(QBrush(QColor(174, 214, 241, 180)));
    window1->setPen(QPen(Qt::NoPen));
    scene->addItem(window1);

    QGraphicsRectItem *window2 = new QGraphicsRectItem(120, 510, 20, 20);
    window2->setBrush(QBrush(QColor(174, 214, 241, 180)));
    window2->setPen(QPen(Qt::NoPen));
    scene->addItem(window2);
}

void MainWindow::onExternalCallClicked(int floor)
{
    elevator->callFromFloor(floor);
    totalPassengers++;
    updateStatistics();
    qDebug() << "External call button pressed for floor:" << floor;
}

void MainWindow::onInternalRequestClicked(int floor)
{
    elevator->requestFloor(floor);
    totalFloorsTraveled += qAbs(elevator->getCurrentFloor() - floor);
    updateStatistics();
    qDebug() << "Internal button pressed for floor:" << floor;
}

void MainWindow::onFloorChanged(int floor)
{
    floorLabel->setText(QString("🎯 Current Floor: %1").arg(floor));
    updateElevatorPosition();
}

void MainWindow::onDirectionChanged(Elevator::Direction direction)
{
    QString directionText;
    QString styleSheet;

    switch (direction) {
    case Elevator::UP:
        directionText = "🔼 MOVING UP";
        styleSheet = "font-size: 16px; padding: 15px; background-color: #27ae60; color: white; border-radius: 10px; font-weight: bold;";
        break;
    case Elevator::DOWN:
        directionText = "🔽 MOVING DOWN";
        styleSheet = "font-size: 16px; padding: 15px; background-color: #e74c3c; color: white; border-radius: 10px; font-weight: bold;";
        break;
    case Elevator::STOPPED:
        directionText = "🛑 STOPPED";
        styleSheet = "font-size: 16px; padding: 15px; background-color: #3498db; color: white; border-radius: 10px; font-weight: bold;";
        break;
    }

    statusLabel->setText(QString("Status: %1").arg(directionText));
    statusLabel->setStyleSheet(styleSheet);
}

void MainWindow::onDoorsOpened()
{
    // Меняем цвет лифта на зеленый при открытии дверей
    QLinearGradient gradient(0, 0, 0, 40);
    gradient.setColorAt(0, QColor(46, 204, 113));
    gradient.setColorAt(1, QColor(39, 174, 96));
    elevatorCar->setBrush(QBrush(gradient));

    statusLabel->setText("🚪 Status: DOORS OPEN");
    statusLabel->setStyleSheet("font-size: 16px; padding: 15px; background-color: #f39c12; color: white; border-radius: 10px; font-weight: bold;");

    // Воспроизводим звук
    if (dingSound) {
        dingSound->play();
    }
}

void MainWindow::onDoorsClosed()
{
    // Возвращаем обычный цвет лифта
    QLinearGradient gradient(0, 0, 0, 40);
    gradient.setColorAt(0, QColor(52, 152, 219));
    gradient.setColorAt(1, QColor(41, 128, 185));
    elevatorCar->setBrush(QBrush(gradient));
}

void MainWindow::onMoving()
{
    // Мигание при движении
    QLinearGradient gradient(0, 0, 0, 40);
    gradient.setColorAt(0, QColor(155, 89, 182));
    gradient.setColorAt(1, QColor(142, 68, 173));
    elevatorCar->setBrush(QBrush(gradient));

    // Воспроизводим звук движения
    if (moveSound) {
        moveSound->play();
    }

    // Возвращаем обычный цвет через 200 мс
    QTimer::singleShot(200, this, [this]() {
        if (elevator->getCurrentDirection() == Elevator::UP) {
            QLinearGradient grad(0, 0, 0, 40);
            grad.setColorAt(0, QColor(52, 152, 219));
            grad.setColorAt(1, QColor(41, 128, 185));
            elevatorCar->setBrush(QBrush(grad));
        }
    });
}

void MainWindow::updateElevatorPosition()
{
    // Позиционируем лифт (9 этажей = 540 пикселей, каждый этаж = 60px)
    int floorHeight = 60;
    int yPos = (9 - elevator->getCurrentFloor()) * floorHeight;
    elevatorCar->setRect(80, yPos, 90, 40);

    // Также обновляем позиции окон
    QList<QGraphicsItem*> items = elevatorCar->childItems();
    if (items.size() >= 2) {
        items[0]->setPos(90, yPos + 10); // Первое окно
        items[1]->setPos(120, yPos + 10); // Второе окно
    }
}

void MainWindow::updateStatistics()
{
    statsLabel->setText(QString("📈 Statistics:\n👥 Passengers: %1\n📊 Floors traveled: %2")
                       .arg(totalPassengers).arg(totalFloorsTraveled));
}

void MainWindow::toggleNightMode(bool enabled)
{
    nightMode = enabled;
    if (nightMode) {
        // Ночной режим - темная тема
        centralWidget()->setStyleSheet(
            "QWidget { "
            "background-color: #2c3e50; "
            "color: #ecf0f1; "
            "}"
            "QLabel { "
            "color: #ecf0f1; "
            "background-color: transparent;"
            "}"
            "QPushButton { "
            "background-color: #34495e; "
            "color: #ecf0f1; "
            "border: 2px solid #7f8c8d;"
            "}"
        );

        // Обновляем специфичные стили
        floorLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #ecf0f1; padding: 15px; background-color: #27ae60; border-radius: 10px;");
        statusLabel->setStyleSheet("font-size: 16px; padding: 15px; background-color: #3498db; color: white; border-radius: 10px; font-weight: bold;");
        statsLabel->setStyleSheet("font-size: 14px; background-color: #34495e; color: #ecf0f1; padding: 15px; border: 2px solid #7f8c8d; border-radius: 10px;");

        nightModeButton->setText("☀️ Day Mode");
        nightModeButton->setStyleSheet(
            "QPushButton { "
            "font-size: 14px; padding: 10px; background-color: #f39c12; color: white; border-radius: 8px;"
            "}"
        );
    } else {
        // Дневной режим - светлая тема
        centralWidget()->setStyleSheet("");

        // Возвращаем оригинальные стили
        floorLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50; padding: 15px; background-color: #d5f5e3; border-radius: 10px;");
        statusLabel->setStyleSheet("font-size: 16px; padding: 15px; background-color: #3498db; color: white; border-radius: 10px; font-weight: bold;");
        statsLabel->setStyleSheet("font-size: 14px; background-color: #f8f9fa; padding: 15px; border: 2px solid #dee2e6; border-radius: 10px;");

        // Восстанавливаем стили кнопок
        for (QPushButton* btn : externalButtons) {
            btn->setStyleSheet(QString(
                "QPushButton { "
                "font-size: 14px; font-weight: bold; "
                "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
                "stop:0 #3498db, stop:1 #2980b9); "
                "color: white; border-radius: 10px; border: 2px solid #2c3e50;"
                "}"
                "QPushButton:hover { "
                "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
                "stop:0 #5dade2, stop:1 #3498db); "
                "}"
                "QPushButton:pressed { background-color: #21618c; }"
            ));
        }

        for (QPushButton* btn : internalButtons) {
            btn->setStyleSheet(QString(
                "QPushButton { "
                "font-size: 18px; font-weight: bold; "
                "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
                "stop:0 #27ae60, stop:1 #229954); "
                "color: white; border-radius: 25px; border: 2px solid #1e8449;"
                "}"
                "QPushButton:hover { "
                "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
                "stop:0 #58d68d, stop:1 #2ecc71); "
                "}"
                "QPushButton:pressed { background-color: #196f3d; }"
            ));
        }

        nightModeButton->setText("🌙 Night Mode");
        nightModeButton->setStyleSheet(
            "QPushButton { "
            "font-size: 14px; padding: 10px; background-color: #34495e; color: white; border-radius: 8px;"
            "}"
            "QPushButton:checked { background-color: #f39c12; }"
        );
    }
}
