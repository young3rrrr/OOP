#ifndef LAB6_PARAM_DIALOG_H
#define LAB6_PARAM_DIALOG_H

#include <QDialog>

class QDoubleSpinBox;
class QPushButton;
class QSpinBox;

/**
 * @brief Діалогове вікно вводу параметрів генерації вектора (Варіант 2: n, Min, Max).
 */
class ParamDialog : public QDialog {
    Q_OBJECT

public:
    explicit ParamDialog(QWidget *parent = nullptr);

    int elementCount() const;
    double minValue() const;
    double maxValue() const;

    void setParameters(int n, double minVal, double maxVal);

private slots:
    void onAcceptClicked();

private:
    QSpinBox *countSpin_ = nullptr;
    QDoubleSpinBox *minSpin_ = nullptr;
    QDoubleSpinBox *maxSpin_ = nullptr;
    QPushButton *okButton_ = nullptr;
    QPushButton *cancelButton_ = nullptr;
};

#endif // LAB6_PARAM_DIALOG_H
