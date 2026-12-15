#include "my_table.h"

#include <QAbstractItemView>
#include <QCloseEvent>
#include <QHeaderView>
#include <QKeySequence>
#include <QList>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTableWidgetSelectionRange>
#include <QVBoxLayout>

MyTable::MyTable(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Таблиця об’єктів");
    resize(470, 360);
    setMinimumSize(380, 260);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    tableWidget = new QTableWidget(0, 5, this);
    tableWidget->setHorizontalHeaderLabels({"Назва", "x1", "y1", "x2", "y2"});
    tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget->setAlternatingRowColors(true);
    tableWidget->verticalHeader()->setDefaultSectionSize(24);
    tableWidget->horizontalHeader()->setStretchLastSection(false);
    tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int col = 1; col < 5; ++col) {
        tableWidget->horizontalHeader()->setSectionResizeMode(col, QHeaderView::Fixed);
        tableWidget->setColumnWidth(col, 64);
    }

    deleteButton = new QPushButton("Видалити вибраний об’єкт", this);
    deleteButton->setEnabled(false);

    layout->addWidget(tableWidget);
    layout->addWidget(deleteButton);

    connect(tableWidget, &QTableWidget::itemSelectionChanged,
            this, &MyTable::onSelectionChanged);
    connect(deleteButton, &QPushButton::clicked,
            this, &MyTable::onDeleteTriggered);

    auto *delShortcut = new QShortcut(QKeySequence::Delete, this);
    connect(delShortcut, &QShortcut::activated,
            this, &MyTable::onDeleteTriggered);
}

void MyTable::SetRowSelectedCallback(std::function<void(int)> cb) {
    rowSelectedCallback = std::move(cb);
}

void MyTable::SetRowDeleteCallback(std::function<void(int)> cb) {
    rowDeleteCallback = std::move(cb);
}

void MyTable::SetClosedCallback(std::function<void()> cb) {
    closedCallback = std::move(cb);
}

void MyTable::ClearTable() {
    const QSignalBlocker blocker(tableWidget);
    tableWidget->setRowCount(0);
    deleteButton->setEnabled(false);
}

void MyTable::AddObjectRow(const QString &name, long x1, long y1, long x2, long y2) {
    const QSignalBlocker blocker(tableWidget);
    const int row = tableWidget->rowCount();
    tableWidget->insertRow(row);

    auto *nameItem = new QTableWidgetItem(name);
    nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    tableWidget->setItem(row, 0, nameItem);

    const long coords[4] = {x1, y1, x2, y2};
    for (int i = 0; i < 4; ++i) {
        auto *item = new QTableWidgetItem(QString::number(coords[i]));
        item->setTextAlignment(Qt::AlignCenter);
        tableWidget->setItem(row, i + 1, item);
    }
}

void MyTable::SelectRow(int index) {
    const QSignalBlocker blocker(tableWidget);
    if (index >= 0 && index < tableWidget->rowCount()) {
        tableWidget->selectRow(index);
        deleteButton->setEnabled(true);
    } else {
        tableWidget->clearSelection();
        deleteButton->setEnabled(false);
    }
}

int MyTable::RowCount() const {
    return tableWidget->rowCount();
}

int MyTable::SelectedRow() const {
    const QList<QTableWidgetSelectionRange> ranges = tableWidget->selectedRanges();
    return ranges.isEmpty() ? -1 : ranges.first().topRow();
}

void MyTable::onSelectionChanged() {
    const int row = SelectedRow();
    deleteButton->setEnabled(row >= 0);
    if (rowSelectedCallback) {
        rowSelectedCallback(row);
    }
}

void MyTable::onDeleteTriggered() {
    const int row = SelectedRow();
    if (row >= 0 && rowDeleteCallback) {
        rowDeleteCallback(row);
    }
}

void MyTable::closeEvent(QCloseEvent *event) {
    QDialog::closeEvent(event);
    if (closedCallback) {
        closedCallback();
    }
}
