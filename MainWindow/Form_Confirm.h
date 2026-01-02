#ifndef FORM_CONFIRM_H
#define FORM_CONFIRM_H

#include <QWidget>
#include "./Common/Common.h"
#include <cstdlib>
#include <QMessageBox>


namespace Ui {
class Form_Confirm;
}

class Form_Confirm : public QWidget
{
    Q_OBJECT
    
public:
    explicit Form_Confirm(QWidget *parent = nullptr);
    ~Form_Confirm();
    
public slots:
    // 获取操作类型
    void slots_operatorType(uint8_t operatorType);
    
private slots:
    // 确定
    void on_pushButton_confirm_yes_clicked();
    // 取消
    void on_pushButton_confirm_no_clicked();
    
private:
    Ui::Form_Confirm *ui;
    
    // 操作类型
    uint8_t m_operatorType;
    
    // 设置QMessageBox的样式
    void setMessageBoxStyle(QMessageBox* msgBox);
    
};

#endif // FORM_CONFIRM_H
