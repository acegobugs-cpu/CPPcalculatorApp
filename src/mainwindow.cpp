#include "headers/mainwindow.h"
#include <QLineEdit>
#include <QRadioButton>
#include <QPushButton>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QButtonGroup>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), resultSoFar(0.0), waitingForOperand(true), memory(0.0)
{
    // ===== DISPLAY =====
    display = new QLineEdit("0");
    display->setReadOnly(true);
    display->setAlignment(Qt::AlignLeft);
    display->setMaxLength(25);
    display->setMinimumHeight(50);

    // ===== MODE BUTTONS (Radio-like PushButtons) =====
    QPushButton *scientificMode = new QPushButton("Scientific");
    QPushButton *trigMode = new QPushButton("Trigonometry");
    QPushButton *funcMode = new QPushButton("Functions");
    QPushButton *calcMode = new QPushButton("Calculus");

    // Make them act like radio buttons
    for (auto btn : {scientificMode, trigMode, funcMode, calcMode}) {
        btn->setCheckable(true);
        btn->setMinimumWidth(80);
        btn->setStyleSheet(
            "QPushButton { padding: 6px; border: 1px solid #ccc; border-radius: 4px; }"
            "QPushButton:checked { background-color: #4CAF50; color: white; }"
        );
    }

    // Group them for exclusivity
    QButtonGroup *modeGroup = new QButtonGroup(this);
    modeGroup->setExclusive(true);
    for (auto btn : {scientificMode, trigMode, funcMode, calcMode})
        modeGroup->addButton(btn);
    scientificMode->setChecked(true); // Default mode

    // Layout for mode buttons
    QHBoxLayout *modeLayout = new QHBoxLayout;
    for (auto btn : {scientificMode, trigMode, funcMode, calcMode}) {
        modeLayout->addWidget(btn);
    }


    // ===== HEADER BUTTONS =====
    QStringList headerButtons = {"◷", "←", "→", "⏎", "⌫"};

    QGridLayout *mainLayout = new QGridLayout;
    mainLayout->addWidget(display, 0, 0, 1, 5);
    for (int i = 0; i < headerButtons.size(); ++i) {
        QString text = headerButtons[i];
        QPushButton *btn = new QPushButton(text);
        btn->setMinimumSize(50, 50);

        if (text == "⏎") connect(btn, &QPushButton::clicked, this, &MainWindow::equalClicked);
        else if (text == "⌫") connect(btn, &QPushButton::clicked, this, &MainWindow::backspaceClicked);
        else if (text == "◷") connect(btn, &QPushButton::clicked, this, &MainWindow::clearClicked);
        else if (text == "←") connect(btn, &QPushButton::clicked, this, &MainWindow::memoryStoreClicked);
        else if (text == "→") connect(btn, &QPushButton::clicked, this, &MainWindow::memoryRecallClicked);

        mainLayout->addWidget(btn, 1, i);
    }

    // ===== BUTTON GRID =====
    QStringList buttonRows = {
        "sin,cos,tan,π,e",
        "7,8,9,/,√",
        "4,5,6,*,x²",
        "1,2,3,-,x^y",
        "=,0,.,+,logX"
    };

    for (int r = 0; r < buttonRows.size(); ++r) {
        QStringList row = buttonRows[r].split(",");
        for (int c = 0; c < row.size(); ++c) {
            QString text = row[c];
            QPushButton *btn = new QPushButton(text);
            btn->setMinimumSize(50, 50);

            if (text == "=") connect(btn, &QPushButton::clicked, this, &MainWindow::equalClicked);
            else if (text == ".") connect(btn, &QPushButton::clicked, this, &MainWindow::pointClicked);
            else if (text == "π" || text == "e" || text == "sin" || text == "cos" ||
                     text == "tan" || text == "√" || text == "x²" || text == "x^y" || text == "logX")
                connect(btn, &QPushButton::clicked, this, &MainWindow::functionClicked);
            else if (text >= "0" && text <= "9")
                connect(btn, &QPushButton::clicked, this, &MainWindow::digitClicked);
            else
                connect(btn, &QPushButton::clicked, this, &MainWindow::operatorClicked);

            mainLayout->addWidget(btn, r + 3, c);
        }
    }

    // ===== MODE BAR ON TOP =====
    mainLayout->addLayout(modeLayout, 2, 0, 1, 5);

    // ===== CENTERING =====
    QWidget *container = new QWidget;
    container->setLayout(mainLayout);
    container->setFixedSize(370, 400);

    QHBoxLayout *centerLayout = new QHBoxLayout;
    centerLayout->addStretch();
    centerLayout->addWidget(container);
    centerLayout->addStretch();

    QVBoxLayout *wrapperLayout = new QVBoxLayout;
    wrapperLayout->addStretch();
    wrapperLayout->addLayout(centerLayout);
    wrapperLayout->addStretch();

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setLayout(wrapperLayout);
    setCentralWidget(centralWidget);
}

MainWindow::~MainWindow() {}

// ===== LOGIC =====
void MainWindow::digitClicked() {
    auto btn = qobject_cast<QPushButton *>(sender());
    QString val = btn->text();

    if (waitingForOperand) {
        display->clear();
        waitingForOperand = false;
    }

    display->setText(display->text() == "0" ? val : display->text() + val);
}

void MainWindow::operatorClicked() {
    auto btn = qobject_cast<QPushButton *>(sender());
    QString op = btn->text();
    double operand = display->text().toDouble();

    if (!pendingOperator.isEmpty()) calculate();
    else resultSoFar = operand;

    pendingOperator = op;
    waitingForOperand = true;
}

void MainWindow::functionClicked() {
    auto btn = qobject_cast<QPushButton *>(sender());
    QString func = btn->text();
    double val = display->text().toDouble();
    double res = 0.0;

    if (func == "sin") res = sin(val * M_PI / 180);
    else if (func == "cos") res = cos(val * M_PI / 180);
    else if (func == "tan") res = tan(val * M_PI / 180);
    else if (func == "√") res = sqrt(val);
    else if (func == "x²") res = val * val;
    else if (func == "π") res = M_PI;
    else if (func == "e") res = M_E;
    else if (func == "logX") {
        if (val <= 0) { display->setText("Error: Log"); waitingForOperand = true; return; }
        res = log10(val);
    }

    display->setText(QString::number(res));
    waitingForOperand = true;
}

void MainWindow::pointClicked() {
    if (waitingForOperand) display->setText("0.");
    else if (!display->text().contains('.')) display->setText(display->text() + ".");
    waitingForOperand = false;
}

void MainWindow::backspaceClicked() {
    QString text = display->text();
    text.chop(1);
    if (text.isEmpty()) { text = "0"; waitingForOperand = true; }
    display->setText(text);
}

void MainWindow::clearClicked() {
    resultSoFar = 0.0;
    pendingOperator.clear();
    display->setText("0");
    waitingForOperand = true;
}

void MainWindow::memoryStoreClicked() { memory = display->text().toDouble(); }
void MainWindow::memoryRecallClicked() { display->setText(QString::number(memory)); waitingForOperand = true; }

void MainWindow::equalClicked() {
    calculate();
    pendingOperator.clear();
    waitingForOperand = true;
}

void MainWindow::calculate() {
    double operand = display->text().toDouble();

    if (pendingOperator == "+") resultSoFar += operand;
    else if (pendingOperator == "-") resultSoFar -= operand;
    else if (pendingOperator == "*") resultSoFar *= operand;
    else if (pendingOperator == "/") {
        if (operand == 0.0) { display->setText("Error: Div by 0"); return; }
        resultSoFar /= operand;
    } else if (pendingOperator == "x^y") resultSoFar = pow(resultSoFar, operand);
    else resultSoFar = operand;

    display->setText(QString::number(resultSoFar));
}
