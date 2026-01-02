#ifndef COMMON_H
#define COMMON_H

#include <QDebug>
#include <QString>
#include <QDateTime>
#include <QWidget>
#include <QList>
#include <QMessageBox>
#include <QFile>
#include <QGuiApplication>
#include <QSettings>
#include "ObjectPool.h"

#if _MSC_VER >= 1600
#pragma execution_character_set("utf-8")
#endif

// 打印调试信息
#define cout qDebug () << "{" << __FILE__ << ":" << __LINE__ << QDateTime::currentDateTime ().toString ("hh:mm:ss") << "}"

// 不适用字符
#define N_A "N/A"

// 曲线类型
#define ATS_24_NAME "美国胸腔协会ATS24条标准曲线"
#define ATS_26_NAME "美国胸腔协会ATS26条标准曲线"
#define ATS_C1_C13_NAME "美国胸腔协会C1-C13条标准曲线"

// 模拟呼气分类枚举
enum Type_Simulate
{
    Type_ATS_24 = 0, // ATS24条标准曲线
    Type_ATA_26,     // ATS26条标准曲线
    Type_C1_C13,     // 欧洲标准曲线
    Type_Calibration // 校准模式
};

// 为ATS-26模块定义的模拟类型
#define SIMULATE_TYPE_ATS26 Type_ATA_26

// 校准数据结构
struct CalibrationData
{
    uint8_t volume;
    uint8_t number;
    uint8_t speed;
};

// CRC校验码计算
QByteArray calculateCRC (const QByteArray &data);

// 读取配置文件
QString getConfigItem (QString filePath, QString term, QString item);

// 设置配置文件
void setConfigItem (QString filePath, QString term, QString item, QString value);

class Common
{
  public:
    Common ();
};

#endif // COMMON_H
