#include "Common.h"

Common::Common ()
{
}

// CRC校验码计算
QByteArray calculateCRC (const QByteArray &data)
{
    uint16_t crc = 0xFFFF;
    for (int pos = 0; pos < data.length (); pos++)
    {
        crc ^= (uint8_t)data[pos];
        for (int i = 8; i != 0; i--)
        {
            if ((crc & 0x0001) != 0)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }
    QByteArray crcBytes;
    crcBytes.append (crc & 0xFF);        // 低字节
    crcBytes.append ((crc >> 8) & 0xFF); // 高字节
    return crcBytes;
}

// 读取配置文件
QString getConfigItem (QString filePath, QString term, QString item)
{
    QString   path = QCoreApplication::applicationDirPath () + filePath;
    QFile     file (path);
    QSettings settings (path, QSettings::IniFormat);
    settings.beginGroup (term);
    QString value = settings.value (item).toString ();
    settings.endGroup ();
    return value;
}

// 设置配置文件
void setConfigItem (QString filePath, QString term, QString item, QString value)
{
    QSettings settings (QCoreApplication::applicationDirPath () + filePath, QSettings::IniFormat);
    settings.beginGroup (term);
    settings.setValue (item, value);
    settings.endGroup ();
    settings.sync ();
}
