#include "Dialog_CalibrationSettings.h"
#include "ui_Dialog_CalibrationSettings.h"
#include "Dialog_NumericKeypad.h"

Dialog_CalibrationSettings::Dialog_CalibrationSettings (QWidget *parent) : QDialog (parent), ui (new Ui::Dialog_CalibrationSettings)
{
    ui->setupUi (this);

    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Dialog_CalibrationSettings", this);

    // 去掉标题栏
    setWindowFlags (Qt::Window | Qt::FramelessWindowHint);

    // 初始化校准值
    QString oneCricle = getConfigItem ("/config.ini", "System", "one_cricle");
    ui->lineEdit_calibration_number->setText (oneCricle);

    QString oneSpeed = getConfigItem ("/config.ini", "System", "one_speed");
    ui->lineEdit_calibration_speed->setText (oneSpeed);

    // 设置输入框样式
    QString lineEditStyle = "QLineEdit {"
                            "    font-size: 28px;"
                            "    font-weight: bold;"
                            "    padding: 10px;"
                            "    border: 2px solid #00B4EB;"
                            "    border-radius: 8px;"
                            "    background-color: white;"
                            "    color: #333333;"
                            "}"
                            "QLineEdit:focus {"
                            "    border: 3px solid #0088CC;"
                            "    background-color: #FFFEF0;"
                            "}";

    ui->lineEdit_calibration_number->setStyleSheet (lineEditStyle);
    ui->lineEdit_calibration_speed->setStyleSheet (lineEditStyle);

    // 安装事件过滤器，监听输入框点击
    ui->lineEdit_calibration_number->installEventFilter (this);
    ui->lineEdit_calibration_speed->installEventFilter (this);

    // 设置鼠标为手型，提示用户可点击
    ui->lineEdit_calibration_number->setCursor (Qt::PointingHandCursor);
    ui->lineEdit_calibration_speed->setCursor (Qt::PointingHandCursor);
}

Dialog_CalibrationSettings::~Dialog_CalibrationSettings ()
{
    delete ui;
}

bool Dialog_CalibrationSettings::eventFilter (QObject *obj, QEvent *event)
{
    if (event->type () == QEvent::MouseButtonPress)
    {
        if (obj == ui->lineEdit_calibration_number)
        {
            showKeypadForCricle ();
            return true;
        }
        else if (obj == ui->lineEdit_calibration_speed)
        {
            showKeypadForSpeed ();
            return true;
        }
    }
    return QDialog::eventFilter (obj, event);
}

void Dialog_CalibrationSettings::showKeypadForCricle ()
{
    int                   currentValue = ui->lineEdit_calibration_number->text ().toInt ();
    Dialog_NumericKeypad *keypad       = new Dialog_NumericKeypad ("电机推动气缸一升所需圈数", currentValue, 0, 9999999, this);

    if (keypad->exec () == QDialog::Accepted)
    {
        ui->lineEdit_calibration_number->setText (QString::number (keypad->getValue ()));
    }

    delete keypad;
}

void Dialog_CalibrationSettings::showKeypadForSpeed ()
{
    int                   currentValue = ui->lineEdit_calibration_speed->text ().toInt ();
    Dialog_NumericKeypad *keypad       = new Dialog_NumericKeypad ("每秒一升所需要速度", currentValue, 0, 99999, this);

    if (keypad->exec () == QDialog::Accepted)
    {
        ui->lineEdit_calibration_speed->setText (QString::number (keypad->getValue ()));
    }

    delete keypad;
}

// 确认
void Dialog_CalibrationSettings::on_pushButton_system_calibration_confirm_clicked ()
{
    // 获取设定值
    QString oneCricle = ui->lineEdit_calibration_number->text ();
    QString oneSpeed  = ui->lineEdit_calibration_speed->text ();

    // 写入值到配置文件
    setConfigItem ("/config.ini", "System", "one_cricle", oneCricle);
    setConfigItem ("/config.ini", "System", "one_speed", oneSpeed);

    close ();
}

// 取消
void Dialog_CalibrationSettings::on_pushButton_system_calibration_cancel_clicked ()
{
    close ();
}
