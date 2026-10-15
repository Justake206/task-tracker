#include "MainWindow.h"
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QLabel>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Task Tracker — менеджер задач");
    resize(800, 600);

    setupUi();

    qDebug() << "[CREATE] MainWindow — каркас приложения готов";
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    createActions();
    createMenus();
    createToolBars();
    createStatusBar();

    // Центральный виджет — заглушка
    QLabel* placeholder = new QLabel(
        "Здесь будет список задач.\n\n"
        "Модель данных (Model-View) добавим в следующих лабораторных работах.",
        this);
    placeholder->setAlignment(Qt::AlignCenter);
    setCentralWidget(placeholder);
}

void MainWindow::createActions()
{
    m_actionNew = new QAction("Новая задача", this);
    m_actionNew->setShortcut(QKeySequence::New);
    connect(m_actionNew, &QAction::triggered, this, []() {
        qDebug() << "[ACTION] Новая задача";
        });

    m_actionOpen = new QAction("Открыть...", this);
    m_actionOpen->setShortcut(QKeySequence::Open);

    m_actionSave = new QAction("Сохранить", this);
    m_actionSave->setShortcut(QKeySequence::Save);

    m_actionExit = new QAction("Выход", this);
    m_actionExit->setShortcut(QKeySequence::Quit);
    connect(m_actionExit, &QAction::triggered, this, &QWidget::close);

    m_actionUndo = new QAction("Отменить", this);
    m_actionUndo->setShortcut(QKeySequence::Undo);

    m_actionRedo = new QAction("Повторить", this);
    m_actionRedo->setShortcut(QKeySequence::Redo);

    m_actionFind = new QAction("Найти...", this);
    m_actionFind->setShortcut(QKeySequence::Find);

    m_actionAbout = new QAction("О программе", this);

    qDebug() << "[SETUP] createActions() — действия созданы";
}

void MainWindow::createMenus()
{
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(m_actionNew);
    fileMenu->addAction(m_actionOpen);
    fileMenu->addAction(m_actionSave);
    fileMenu->addSeparator();
    fileMenu->addAction(m_actionExit);

    QMenu* editMenu = menuBar()->addMenu("Правка");
    editMenu->addAction(m_actionUndo);
    editMenu->addAction(m_actionRedo);
    editMenu->addSeparator();
    editMenu->addAction(m_actionFind);

    QMenu* helpMenu = menuBar()->addMenu("Справка");
    helpMenu->addAction(m_actionAbout);

    qDebug() << "[SETUP] createMenus() — меню Файл, Правка, Справка";
}

void MainWindow::createToolBars()
{
    QToolBar* toolBar = addToolBar("Основная панель");
    toolBar->addAction(m_actionNew);
    toolBar->addAction(m_actionSave);
    toolBar->addSeparator();
    toolBar->addAction(m_actionFind);

    qDebug() << "[SETUP] createToolBars() — панель инструментов создана";
}

void MainWindow::createStatusBar()
{
    statusBar()->showMessage("Готово. Каркас трекера задач запущен.");

    qDebug() << "[SETUP] createStatusBar() — статус-бар создан";
}