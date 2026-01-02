#include "Dialog_NumericKeypad.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

Dialog_NumericKeypad::Dialog_NumericKeypad (const QString &title, int currentValue, int minValue, int maxValue, QWidget *parent)
    : QDialog (parent), m_minValue (minValue), m_maxValue (maxValue), m_result (currentValue)
{
    m_inputValue = QString::number (currentValue);
    setWindowTitle (title);
    setWindowFlags (Qt::Dialog | Qt::FramelessWindowHint);
    setModal (true);

    // 设置固定大小
    setFixedSize (400, 520);

    setupUI ();
}

Dialog_NumericKeypad::~Dialog_NumericKeypad ()
{
}

int Dialog_NumericKeypad::getValue () const
{
    return m_result;
}

void Dialog_NumericKeypad::setupUI ()
{
    QVBoxLayout *mainLayout = new QVBoxLayout (this);
    mainLayout->setSpacing (10);
    mainLayout->setContentsMargins (20, 20, 20, 20);

    // 标题
    m_titleLabel = new QLabel (windowTitle (), this);
    m_titleLabel->setAlignment (Qt::AlignCenter);
    m_titleLabel->setStyleSheet ("font-size: 20px; font-weight: bold; color: #00B4EB; padding: 10px;");
    mainLayout->addWidget (m_titleLabel);

    // 显示输入框
    m_displayEdit = new QLineEdit (this);
    m_displayEdit->setReadOnly (true);
    m_displayEdit->setAlignment (Qt::AlignRight | Qt::AlignVCenter);
    m_displayEdit->setText (m_inputValue);
    m_displayEdit->setStyleSheet ("QLineEdit {"
                                  "    font-size: 36px;"
                                  "    font-weight: bold;"
                                  "    padding: 15px;"
                                  "    border: 2px solid #00B4EB;"
                                  "    border-radius: 8px;"
                                  "    background-color: white;"
                                  "    color: #333333;"
                                  "}");
    m_displayEdit->setMinimumHeight (70);
    mainLayout->addWidget (m_displayEdit);

    // 数字键盘网格
    QGridLayout *keypadLayout = new QGridLayout ();
    keypadLayout->setSpacing (8);

    // 按钮样式
    QString buttonStyle = "QPushButton {"
                          "    font-size: 28px;"
                          "    font-weight: bold;"
                          "    min-height: 65px;"
                          "    border: 1px solid #CCCCCC;"
                          "    border-radius: 8px;"
                          "    background-color: #F5F5F5;"
                          "    color: #333333;"
                          "}"
                          "QPushButton:pressed {"
                          "    background-color: #00B4EB;"
                          "    color: white;"
                          "}";

    QString functionButtonStyle = "QPushButton {"
                                  "    font-size: 20px;"
                                  "    font-weight: bold;"
                                  "    min-height: 65px;"
                                  "    border: 1px solid #CCCCCC;"
                                  "    border-radius: 8px;"
                                  "    background-color: #E0E0E0;"
                                  "    color: #666666;"
                                  "}"
                                  "QPushButton:pressed {"
                                  "    background-color: #BDBDBD;"
                                  "}";

    // 数字按钮 1-9
    for (int i = 1; i <= 9; i++)
    {
        QPushButton *btn = new QPushButton (QString::number (i), this);
        btn->setStyleSheet (buttonStyle);
        btn->setCursor (Qt::PointingHandCursor);
        connect (btn, &QPushButton::clicked, this, &Dialog_NumericKeypad::onNumberClicked);
        keypadLayout->addWidget (btn, (i - 1) / 3, (i - 1) % 3);
    }

    // 清除按钮
    QPushButton *btnClear = new QPushButton ("清除", this);
    btnClear->setStyleSheet (functionButtonStyle);
    btnClear->setCursor (Qt::PointingHandCursor);
    connect (btnClear, &QPushButton::clicked, this, &Dialog_NumericKeypad::onClearClicked);
    keypadLayout->addWidget (btnClear, 3, 0);

    // 0 按钮
    QPushButton *btn0 = new QPushButton ("0", this);
    btn0->setStyleSheet (buttonStyle);
    btn0->setCursor (Qt::PointingHandCursor);
    connect (btn0, &QPushButton::clicked, this, &Dialog_NumericKeypad::onNumberClicked);
    keypadLayout->addWidget (btn0, 3, 1);

    // 退格按钮
    QPushButton *btnBackspace = new QPushButton ("←", this);
    btnBackspace->setStyleSheet (functionButtonStyle);
    btnBackspace->setCursor (Qt::PointingHandCursor);
    connect (btnBackspace, &QPushButton::clicked, this, &Dialog_NumericKeypad::onBackspaceClicked);
    keypadLayout->addWidget (btnBackspace, 3, 2);

    mainLayout->addLayout (keypadLayout);

    // 确认/取消按钮
    QHBoxLayout *actionLayout = new QHBoxLayout ();
    actionLayout->setSpacing (15);

    QPushButton *btnConfirm = new QPushButton ("确认", this);
    btnConfirm->setStyleSheet ("QPushButton {"
                               "    font-size: 22px;"
                               "    font-weight: bold;"
                               "    min-height: 55px;"
                               "    border: none;"
                               "    border-radius: 8px;"
                               "    background-color: #4CAF50;"
                               "    color: white;"
                               "}"
                               "QPushButton:pressed {"
                               "    background-color: #388E3C;"
                               "}");
    btnConfirm->setCursor (Qt::PointingHandCursor);
    connect (btnConfirm, &QPushButton::clicked, this, &Dialog_NumericKeypad::onConfirmClicked);

    QPushButton *btnCancel = new QPushButton ("取消", this);
    btnCancel->setStyleSheet ("QPushButton {"
                              "    font-size: 22px;"
                              "    font-weight: bold;"
                              "    min-height: 55px;"
                              "    border: none;"
                              "    border-radius: 8px;"
                              "    background-color: #9E9E9E;"
                              "    color: white;"
                              "}"
                              "QPushButton:pressed {"
                              "    background-color: #757575;"
                              "}");
    btnCancel->setCursor (Qt::PointingHandCursor);
    connect (btnCancel, &QPushButton::clicked, this, &Dialog_NumericKeypad::onCancelClicked);

    actionLayout->addWidget (btnConfirm);
    actionLayout->addWidget (btnCancel);
    mainLayout->addLayout (actionLayout);

    // 对话框背景样式
    setStyleSheet ("QDialog { background-color: #FAFAFA; border: 2px solid #00B4EB; border-radius: 12px; }");
}

void Dialog_NumericKeypad::updateDisplay ()
{
    m_displayEdit->setText (m_inputValue.isEmpty () ? "0" : m_inputValue);
}

void Dialog_NumericKeypad::onNumberClicked ()
{
    QPushButton *btn = qobject_cast<QPushButton *> (sender ());
    if (!btn)
        return;

    QString digit = btn->text ();

    // 防止输入过长的数字
    if (m_inputValue.length () >= 8)
        return;

    // 防止开头多个0
    if (m_inputValue == "0")
    {
        m_inputValue = digit;
    }
    else
    {
        m_inputValue += digit;
    }

    updateDisplay ();
}

void Dialog_NumericKeypad::onBackspaceClicked ()
{
    if (!m_inputValue.isEmpty ())
    {
        m_inputValue.chop (1);
        updateDisplay ();
    }
}

void Dialog_NumericKeypad::onClearClicked ()
{
    m_inputValue.clear ();
    updateDisplay ();
}

void Dialog_NumericKeypad::onConfirmClicked ()
{
    int value = m_inputValue.isEmpty () ? 0 : m_inputValue.toInt ();

    // 范围检查
    if (value < m_minValue)
    {
        value = m_minValue;
    }
    else if (value > m_maxValue)
    {
        value = m_maxValue;
    }

    m_result = value;
    accept ();
}

void Dialog_NumericKeypad::onCancelClicked ()
{
    reject ();
}
