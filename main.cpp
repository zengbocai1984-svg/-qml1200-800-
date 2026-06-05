#include "./Common/Common.h"
#include "./Common/AppController.h"
#include "./Common/WifiManager.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QFile>
#include <QTextCodec>
#include <QLocale>
#include <QTranslator>
#include <QDebug>
#include <QMetaType>
#include <QQmlContext>
#include <QIcon>

// 在任何应用程序实例化之前设置 OpenGL 共享上下文属性
#if defined(Q_OS_LINUX) || defined(Q_OS_UNIX)
// 仅在Linux系统上设置此属性
static void initAttributes ()
{
    QGuiApplication::setAttribute (Qt::AA_ShareOpenGLContexts);
    QGuiApplication::setAttribute (Qt::AA_SynthesizeMouseForUnhandledTouchEvents);
    QGuiApplication::setAttribute (Qt::AA_SynthesizeTouchForUnhandledMouseEvents);
}
Q_CONSTRUCTOR_FUNCTION (initAttributes)
#endif

int main (int argc, char *argv[])
{
// 在Windows上仍然保留这个设置，以保持一致性
#ifdef Q_OS_WIN
    QGuiApplication::setAttribute (Qt::AA_ShareOpenGLContexts);
    QGuiApplication::setAttribute (Qt::AA_SynthesizeMouseForUnhandledTouchEvents);
    QGuiApplication::setAttribute (Qt::AA_SynthesizeTouchForUnhandledMouseEvents);
#endif

    QGuiApplication app (argc, argv);
    app.setWindowIcon (QIcon (":/logo.ico"));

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
    
    // 初始化后台逻辑控制器
    AppController appController;
    WifiManager wifiManager;
    QObject::connect(&appController, &AppController::simulationStarted, &wifiManager, [&wifiManager]() {
        wifiManager.setStatusRefreshPaused(true);
    });
    QObject::connect(&appController, &AppController::simulationFinished, &wifiManager, [&wifiManager]() {
        wifiManager.setStatusRefreshPaused(false);
    });

    QQmlApplicationEngine engine;
    
    // 注入上下文属性到 QML
    engine.rootContext ()->setContextProperty ("appCore", &appController);
    engine.rootContext ()->setContextProperty ("wifiManager", &wifiManager);

    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec ();
}
