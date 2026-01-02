#include "Form_Confirm.h"
#include "ui_Form_Confirm.h"
#include "MainWindow.h"
#include <QScreen>
#include <QApplication>
#include <QMessageBox>
#include <QStyle>


Form_Confirm::Form_Confirm(QWidget *parent) : QWidget(parent), ui(new Ui::Form_Confirm)
{
    ui->setupUi(this);
    
    // 设置窗口为模态
    setWindowModality(Qt::ApplicationModal);
    // 设置窗口标志为无边框
    setWindowFlags(Qt::FramelessWindowHint);
    
    // 移动窗口到屏幕中央
    QScreen *screen = QApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - this->width()) / 2;
    int y = (screenGeometry.height() - this->height()) / 2;
    this->move(x, y);
    
    ObjectPool *objectPool = ObjectPool::Instance();
    objectPool->insertObject("Form_Confirm", this);
    
    MainWindow *mainWindow = (MainWindow*)objectPool->getObject("MainWindow");
    connect(mainWindow, &MainWindow::signal_operatorType, this, &Form_Confirm::slots_operatorType, Qt::UniqueConnection);
    
}

Form_Confirm::~Form_Confirm()
{
    delete ui;
}

// 设置QMessageBox的样式
void Form_Confirm::setMessageBoxStyle(QMessageBox* msgBox)
{
    if (!msgBox) return;
    
    // 设置QMessageBox的样式表
    msgBox->setStyleSheet(
        "QMessageBox {"
        "    background-color: #2D2D2D;"
        "    color: #FFFFFF;"
        "}"
        "QMessageBox QLabel {"
        "    color: #FFFFFF;"
        "}"
        "QPushButton {"
        "    background-color: #3D3D3D;"
        "    border: 1px solid #555555;"
        "    border-radius: 3px;"
        "    color: #FFFFFF;"
        "    min-width: 80px;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #4D4D4D;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #2D2D2D;"
        "}"
    );
}

// 获取操作类型
void Form_Confirm::slots_operatorType(uint8_t operatorType)
{
    m_operatorType = operatorType;
}

void Form_Confirm::on_pushButton_confirm_yes_clicked()
{
    QMessageBox msgBox;
    setMessageBoxStyle(&msgBox);
    
    if (m_operatorType == 1) // 重启
    {
        system("sudo shutdown -r now");
    }
    else if(m_operatorType == 2) // 关机
    {
        system("sudo shutdown -h now");
    }
}

void Form_Confirm::on_pushButton_confirm_no_clicked()
{
    setVisible(false);
}
