#ifndef DIALOG_NUMERICKEYPAD_H
#define DIALOG_NUMERICKEYPAD_H

#include <QDialog>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

/**
 * @brief 数字键盘对话框
 * 用于触摸屏设备的数字输入，不使用OpenGL，与EGLFS兼容
 */
class Dialog_NumericKeypad : public QDialog
{
    Q_OBJECT

  public:
    explicit Dialog_NumericKeypad (const QString &title, int currentValue, int minValue = 0, int maxValue = 999999, QWidget *parent = nullptr);
    ~Dialog_NumericKeypad ();

    int getValue () const;

  private slots:
    void onNumberClicked ();
    void onBackspaceClicked ();
    void onClearClicked ();
    void onConfirmClicked ();
    void onCancelClicked ();

  private:
    void setupUI ();
    void updateDisplay ();

    QLineEdit *m_displayEdit;
    QLabel    *m_titleLabel;
    QString    m_inputValue;
    int        m_minValue;
    int        m_maxValue;
    int        m_result;
};

#endif // DIALOG_NUMERICKEYPAD_H
