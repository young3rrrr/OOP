#include "param_dialog.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

ParamDialog::ParamDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Ввід параметрів — Варіант 2");
    setModal(true);
    setMinimumWidth(360);
    setStyleSheet(
        "QDialog { background-color: #F8FAFC; color: #0F172A; }"
        "QLabel { color: #0F172A; }"
        "QSpinBox, QDoubleSpinBox { background-color: #FFFFFF; color: #0F172A; "
        "border: 1px solid #94A3B8; border-radius: 4px; padding: 4px 6px; }"
        "QPushButton { background-color: #E2E8F0; color: #0F172A; "
        "border: 1px solid #94A3B8; border-radius: 4px; padding: 5px 14px; font-weight: bold; }"
        "QPushButton:default { background-color: #2563EB; color: #FFFFFF; border-color: #1D4ED8; }"
        "QPushButton:hover { background-color: #CBD5E1; }"
        "QPushButton:default:hover { background-color: #1D4ED8; }");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 14, 16, 14);
    mainLayout->setSpacing(12);

    auto *hintLabel = new QLabel(
        "Задайте параметри генерації вектора дробових чисел (double):", this);
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);

    auto *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    countSpin_ = new QSpinBox(this);
    countSpin_->setRange(1, 500);
    countSpin_->setValue(16);

    minSpin_ = new QDoubleSpinBox(this);
    minSpin_->setRange(-10000.0, 10000.0);
    minSpin_->setDecimals(2);
    minSpin_->setSingleStep(1.0);
    minSpin_->setValue(-50.0);

    maxSpin_ = new QDoubleSpinBox(this);
    maxSpin_->setRange(-10000.0, 10000.0);
    maxSpin_->setDecimals(2);
    maxSpin_->setSingleStep(1.0);
    maxSpin_->setValue(50.0);

    formLayout->addRow("Кількість елементів (n):", countSpin_);
    formLayout->addRow("Мінімальне значення (Min):", minSpin_);
    formLayout->addRow("Максимальне значення (Max):", maxSpin_);
    mainLayout->addLayout(formLayout);

    auto *buttonRow = new QHBoxLayout();
    buttonRow->addStretch();

    okButton_ = new QPushButton("Так", this);
    okButton_->setToolTip("Виконати генерацію та сортування");
    okButton_->setDefault(true);
    okButton_->setMinimumWidth(96);

    cancelButton_ = new QPushButton("Відміна", this);
    cancelButton_->setMinimumWidth(96);

    buttonRow->addWidget(okButton_);
    buttonRow->addWidget(cancelButton_);
    mainLayout->addLayout(buttonRow);

    connect(okButton_, &QPushButton::clicked, this, &ParamDialog::onAcceptClicked);
    connect(cancelButton_, &QPushButton::clicked, this, &QDialog::reject);
}

int ParamDialog::elementCount() const {
    return countSpin_->value();
}

double ParamDialog::minValue() const {
    return minSpin_->value();
}

double ParamDialog::maxValue() const {
    return maxSpin_->value();
}

void ParamDialog::setParameters(int n, double minVal, double maxVal) {
    countSpin_->setValue(n);
    minSpin_->setValue(minVal);
    maxSpin_->setValue(maxVal);
}

void ParamDialog::onAcceptClicked() {
    if (minSpin_->value() > maxSpin_->value()) {
        QMessageBox::warning(
            this,
            "Некоректний діапазон",
            "Мінімальне значення Min не може бути більшим за Max.");
        return;
    }
    accept();
}
