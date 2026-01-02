#include "Form_ATS_26.h"
#include "ui_Form_ATS_26.h"
#include "../Module_Home/Form_Home.h"
#include "../MainWindow/MainWindow.h"
#include "../Common/ObjectPool.h"
#include <QList>
#include <QPushButton>
#include <QDebug> // Added for qDebug

// 使用Common.h中定义的宏
// #define ATS_26_NAME "ATS-26"

Form_ATS_26::Form_ATS_26 (QWidget *parent) : QWidget (parent), ui (new Ui::Form_ATS_26)
{
    ui->setupUi (this);

    m_generator = new ATS26CurveGenerator ();

    ObjectPool *objectPool = ObjectPool::Instance ();
    objectPool->insertObject ("Form_ATS_26", this);

    // 连接信号到首页和主窗口
    Form_Home *form_Home = (Form_Home *)objectPool->getObject ("Form_Home");
    if (form_Home)
    {
        connect (this, &Form_ATS_26::signal_sendCurve, form_Home, &Form_Home::slot_recvCurve, Qt::UniqueConnection);
        connect (this, &Form_ATS_26::signal_simulateType, form_Home, &Form_Home::slot_recvSimulateType, Qt::UniqueConnection);
    }

    MainWindow *mainWindow = (MainWindow *)objectPool->getObject ("MainWindow");
    if (mainWindow)
    {
        // 修正槽函数名称
        connect (this, &Form_ATS_26::signal_setHome, mainWindow, &MainWindow::slot_setHome, Qt::UniqueConnection);
    }

    // 初始化数据和按钮
    InitAts26Data ();
    InitButtons ();
}

Form_ATS_26::~Form_ATS_26 ()
{
    // 清理曲线数据
    if (m_ats26Data)
    {
        qDeleteAll (*m_ats26Data);
        m_ats26Data->clear ();
        delete m_ats26Data;
        m_ats26Data = nullptr;
    }

    if (m_generator)
    {
        delete m_generator;
        m_generator = nullptr;
    }

    delete ui;
}

void Form_ATS_26::InitAts26Data ()
{
    if (!m_generator)
    {
        qDebug () << "ATS26曲线生成器未初始化";
        return;
    }

    // 确保m_ats26Data已初始化
    if (!m_ats26Data)
    {
        m_ats26Data = new QVector<ATSCurveData *> ();
    }
    else
    {
        // 清空旧数据
        qDeleteAll (*m_ats26Data);
        m_ats26Data->clear ();
    }

    qDebug () << "开始初始化ATS26曲线数据...";

    for (int i = 1; i <= 26; ++i)
    {
        CurveParamsATS26 params = m_generator->getCurveParams (i);
        // 创建ATSCurveData对象并设置参数
        ATSCurveData *data = new ATSCurveData ();
        data->fev1         = params.FEV1;
        data->pef          = params.PEF;
        // 其他参数设置为默认值或从标准表格中获取
        data->fvc         = params.FEV1 * 1.2; // 估算值，实际应从标准获取
        data->fev1Percent = 75.0;              // 估算值，实际应从标准获取
        data->vext        = 0.1;               // 默认值
        data->vextPercent = 2.0;               // 默认值
        data->fef2575     = params.PEF * 0.5;  // 估算值，实际应从标准获取

        m_ats26Data->append (data);
        qDebug () << "已添加ATS26曲线" << i << "，FEV1:" << data->fev1 << "，PEF:" << data->pef;
    }

    qDebug () << "ATS26曲线数据初始化完成，共" << m_ats26Data->size () << "条曲线";
}

void Form_ATS_26::InitButtons ()
{
    // 查找所有曲线按钮
    QList<QPushButton *> buttons;
    // 遍历所有可能的按钮名称格式
    for (int i = 1; i <= 26; ++i)
    {
        QString      buttonName = QString ("pushButton_m_ats_26_%1").arg (i);
        QPushButton *button     = this->findChild<QPushButton *> (buttonName);
        if (button)
        {
            buttons.append (button);
        }
    }
    // 绑定按钮事件
    for (int i = 0; i < buttons.count (); ++i)
    {
        if (!m_ats26Data || i >= m_ats26Data->size ())
            break; // 防止越界

        connect (buttons.at (i), &QPushButton::clicked,
                 [=] ()
                 {
                     // 发送模拟类型信号
                     emit signal_simulateType (SIMULATE_TYPE_ATS26); // 使用Common.h中定义的宏

                     // 发送数据
                     emit signal_sendCurve (ATS_26_NAME, buttons.at (i)->text (), m_ats26Data->at (i));

                     // 跳转到首页
                     emit signal_setHome ();
                 });
    }
}
