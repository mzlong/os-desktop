#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "AppManager.h"
#include "AppConfig.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "NotificationManager.h"
#include "SystemUtils.h"
#include <QSurfaceFormat> // 必须引入
#include <QQuickWindow>   // 必须引入
#include <QProcess>       // 用于启动 picom
// #include <QtWebEngineQuick/qtwebenginequickglobal.h> // WebEngine Quick
#include <QtWebEngineQuick/QtWebEngineQuick>


#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>

#include <QThread> // 【新增】

#include "JobScheduler.h"
#include "JobWorker.h"


enum class LogLevel {
    Debug = 0,
    Info,
    Warn,
    Error,
    Fatal
};

constexpr LogLevel DEFAULT_LOG_LEVEL = LogLevel::Info;

LogLevel parseLogLevel(const QByteArray &v)
{
    if (v.isEmpty())
        return DEFAULT_LOG_LEVEL;

    QByteArray val = v.trimmed().toUpper();

    if (val == "DEBUG") return LogLevel::Debug;
    if (val == "INFO")  return LogLevel::Info;
    if (val == "WARN")  return LogLevel::Warn;
    if (val == "ERROR") return LogLevel::Error;
    if (val == "FATAL") return LogLevel::Fatal;

    return DEFAULT_LOG_LEVEL;
}

// ⭐ 环境变量控制
static LogLevel g_logLevel =
    parseLogLevel(qgetenv("OS_LOG_LEVEL"));

// ⭐ 日志文件
static QFile g_logFile;
static bool g_logReady = false;

static void initLogger()
{
    QString path = QDir::homePath() + "/log/os-desktop.log";

    QDir dir(QFileInfo(path).dir());
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    g_logFile.setFileName(path);
    if (g_logFile.open(QIODevice::Append | QIODevice::Text)) {
        g_logReady = true;
    }
}


void messageHandler(QtMsgType type,
                    const QMessageLogContext &,
                    const QString &msg)
{
    if (!g_logReady)
        return;

    auto levelFromType = [](QtMsgType t) {
        switch (t) {
        case QtDebugMsg:    return LogLevel::Debug;
        case QtInfoMsg:     return LogLevel::Info;
        case QtWarningMsg:  return LogLevel::Warn;
        case QtCriticalMsg: return LogLevel::Error;
        case QtFatalMsg:    return LogLevel::Fatal;
        }
        return LogLevel::Debug;
    };

    LogLevel msgLevel = levelFromType(type);

    // ⭐ 等级过滤（QML 也走这里）
    if (msgLevel < g_logLevel)
        return;

    QTextStream ts(&g_logFile);

    const char *levelStr = "";
    switch (msgLevel) {
    case LogLevel::Debug: levelStr = "DEBUG"; break;
    case LogLevel::Info:  levelStr = "INFO";  break;
    case LogLevel::Warn:  levelStr = "WARN";  break;
    case LogLevel::Error: levelStr = "ERROR"; break;
    case LogLevel::Fatal: levelStr = "FATAL"; break;
    }

    ts << QDateTime::currentDateTime()
              .toString("yyyy-MM-dd HH:mm:ss.zzz")
       << " [" << levelStr << "] "
       << msg << "\n";

    ts.flush();

    if (type == QtFatalMsg)
        abort();
}


int main(int argc, char *argv[])
{
    initLogger();
    qInstallMessageHandler(messageHandler);

    qDebug() << "=== os-desktop START ===";
    qWarning() << "Log level:"
           << static_cast<int>(g_logLevel)
           << "(0=Debug 1=Info 2=Warn 3=Error 4=Fatal)";

    qCritical() << "critical test";
    qInfo() << "=== os-desktop INFO ===";

    // 【关键】强制设置输入法环境变量为 fcitx5（必须在创建 QGuiApplication 之前）
    // 这会让 Qt 6 加载 fcitx5-qt6 插件，提供更好的输入法支持
    // 确保系统已安装 fcitx5-qt6 包：sudo pacman -S fcitx5-qt6
    qputenv("QT_IM_MODULE", QByteArray("fcitx5"));
    
    // 【修改点】Qt 6 不需要这行代码，删除它以消除警告
    // QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    // --- 【新增代码开始】 ---
    // 设置默认的 Surface 格式，请求 Alpha (透明) 通道
    QSurfaceFormat format;
    format.setAlphaBufferSize(8); // 8位透明通道
    QSurfaceFormat::setDefaultFormat(format);
    // --- 【新增代码结束】 ---

    QGuiApplication app(argc, argv);

    // 1. 初始化调度器 (主线程)
    JobScheduler::instance()->start();
    // 2. 创建后台工作线程
    QThread workerThread;
    
    // 3. 创建执行器 (先不指定父对象，方便 moveToThread)
    JobWorker *worker = new JobWorker();
    
    // 4. 【关键】将执行器移动到后台线程
    worker->moveToThread(&workerThread);

    // 5. 连接信号槽
    // Qt::QueuedConnection 确保信号跨线程安全传递
    QObject::connect(JobScheduler::instance(), &JobScheduler::jobTriggered, 
                     worker, &JobWorker::onJobTriggered, 
                     Qt::QueuedConnection);
    // 6. 线程生命周期管理
    // 当线程结束时，销毁 worker 对象
    QObject::connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);
    
    // 7. 启动线程
    workerThread.start();

    // --- 注册任务 ---
    // 1. 系统状态检查 (替代 SystemManager 的 Timer)
    // 5秒一次，后台执行 nmcli，不卡 UI
    JobScheduler::instance()->registerJob("CHECK_SYSTEM_STATUS", 5000);
    
    // 2. 通知文件兜底检查 (替代 NotificationManager 的 Timer)
    // 10秒一次足矣，主要靠 FileWatcher
    JobScheduler::instance()->registerJob("CHECK_NOTIFICATIONS", 10000);


    // 🔑 强制激活输入法
    app.inputMethod()->setVisible(true);
    QObject::connect(&app, &QGuiApplication::focusObjectChanged,
        [&](QObject *obj) {
            if (obj)
                app.inputMethod()->show();
        }
    );

    // WebEngine Quick 会自动初始化，只需要链接库即可
    app.setApplicationName("KDE Custom App");
    app.setOrganizationName("Custom");

    // 设置样式
    QQuickStyle::setStyle("Material");

    // 注册 C++ 类型到 QML
    qmlRegisterType<AppManager>("AppManager", 1, 0, "AppManager");
    qmlRegisterType<SystemManager>("SystemManager", 1, 0, "SystemManager");
    qmlRegisterType<NotificationManager>("NotificationManager", 1, 0, "NotificationManager");

    
                     
    QQmlApplicationEngine engine;

    // 创建并注入实例
    AppManager *appManager = new AppManager(&app);
    engine.rootContext()->setContextProperty("appManager", appManager);

    SystemManager *systemManager = new SystemManager(&app);
    engine.rootContext()->setContextProperty("systemManager", systemManager);


    // ✅ 【关键】连接 Worker 到 SystemManager
    // 当后台 Worker 完成检查后，通知主线程的 SystemManager 更新 UI
    QObject::connect(worker, &JobWorker::wifiStatusUpdated, 
                     systemManager, &SystemManager::updateWifiStatus,
                     Qt::QueuedConnection);
                     
    
    WindowManager *windowManager = new WindowManager(&engine, &app);
    engine.rootContext()->setContextProperty("windowManager", windowManager);
    
    NotificationManager *notificationManager = new NotificationManager(&app);
    engine.rootContext()->setContextProperty("notificationManager", notificationManager);

    SystemUtils *systemUtils = new SystemUtils(&app);
    engine.rootContext()->setContextProperty("systemUtils", systemUtils);

    AppConfig *appConfig = new AppConfig(&app);
    engine.rootContext()->setContextProperty("appConfig", appConfig);

    // 【注意】
    // 因为你的 CMake 环境实际上在使用 Qt 6，
    // 如果你使用的是我上一步提供的 "Qt 5 风格 CMakeLists.txt" (手动管理 qml.qrc)，
    // 那么这里必须使用 "qrc:/" 方式加载。
    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
    
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    // 2. 【双保险】 遍历所有窗口，强制开启透明属性
    auto rootObjects = engine.rootObjects();
    if (!rootObjects.isEmpty()) {
        QWindow *window = qobject_cast<QWindow *>(rootObjects.first());
        if (window) {
            // 如果是 QQuickWindow，设置背景颜色为透明
            if (auto quickWindow = qobject_cast<QQuickWindow*>(window)) {
                // Qt 6 已移除 setClearBeforeRendering，删除下面这行即可：
                // quickWindow->setClearBeforeRendering(true); 
                
                // 只保留这一行：
                quickWindow->setColor(QColor(Qt::transparent));
            }
        }
    }
    QtWebEngineQuick::initialize();

    int ret = app.exec();

    // 程序退出前，优雅停止线程
    JobScheduler::instance()->stop();
    workerThread.quit();
    workerThread.wait();

    return ret;
}