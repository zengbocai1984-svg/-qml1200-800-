#include "./MainWindow/MainWindow.h"
#include "./Common/Common.h"

#include <QApplication>
#include <QFile>
#include <QTextCodec>
#include <QLocale>
#include <QTranslator>
#include <QDebug>
#include <QMetaType>

// 在任何应用程序实例化之前设置 OpenGL 共享上下文属性
#if defined(Q_OS_LINUX) || defined(Q_OS_UNIX)
// 仅在Linux系统上设置此属性
static void initAttributes ()
{
    QApplication::setAttribute (Qt::AA_ShareOpenGLContexts);
}
Q_CONSTRUCTOR_FUNCTION (initAttributes)
#endif

int main (int argc, char *argv[])
{
// 在Windows上仍然保留这个设置，以保持一致性
#ifdef Q_OS_WIN
    QApplication::setAttribute (Qt::AA_ShareOpenGLContexts);
#endif

    QApplication a (argc, argv);

    // 注册自定义类型到Qt元类型系统，以支持信号槽的QueuedConnection
    qRegisterMetaType<Type_Simulate> ("Type_Simulate");
    qRegisterMetaType<CalibrationData> ("CalibrationData");
    qDebug () << "已注册自定义类型: Type_Simulate 和 CalibrationData";

// 设置全局编码为UTF-8，解决中文乱码问题
#if (QT_VERSION <= QT_VERSION_CHECK(5, 0, 0))
    QTextCodec *codec = QTextCodec::codecForName ("UTF-8");
    QTextCodec::setCodecForLocale (codec);
    QTextCodec::setCodecForCStrings (codec);
    QTextCodec::setCodecForTr (codec);
#else
    QTextCodec::setCodecForLocale (QTextCodec::codecForName ("UTF-8"));
#endif

    // 设置本地化支持
    QLocale::setDefault (QLocale (QLocale::Chinese, QLocale::SimplifiedChineseScript, QLocale::China));
    // 设置日志输出编码
    qSetMessagePattern ("[%{time yyyy-MM-dd hh:mm:ss.zzz}] [%{type}] %{message}");
    qDebug () << "应用程序启动，字符编码设置为UTF-8";
    // 加载qss样式文件
    QFile *qssFile = new QFile (":/style_baby_blue.qss");
    qssFile->open (QFile::ReadOnly);
    QString qss;
    qss = qssFile->readAll ();

    // 调试：检查QSS是否包含新添加的样式
    if (qss.contains ("pushButton_customize_system_debug"))
    {
        qDebug () << "✅ QSS已更新：包含pushButton_customize_system_debug样式";
    }
    else
    {
        qDebug () << "❌ QSS未更新：缺少pushButton_customize_system_debug样式";
    }
    qDebug () << "QSS文件大小:" << qss.size () << "字节";

    a.setStyleSheet (qss);
    MainWindow *w = new MainWindow (nullptr);
    w->show ();
    return a.exec ();
}
