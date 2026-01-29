#include "WindowManager.h"
#include <QQmlContext>
#include <QQmlComponent>
#include <QDebug>
#include <QScreen>
#include <QGuiApplication>
#include <QProcess>
#include <QWindow>
#include <QTimer>
#include <QStandardPaths>
#include <QDir>
#include <QSharedPointer>
#include <functional>
#include <QEvent>
#include <QMouseEvent>
#include <QQuickWindow>
#include <QDateTime>
#include <QQuickItem> // 【新增】修复 incomplete type QQuickItem 错误 
#ifdef Q_OS_LINUX
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <unistd.h>
#include <xcb/xcb.h> // 必须引入 XCB 才能解析 Qt 的 nativeEvent
#include <iostream> 


// 取消宏定义防止冲突
#undef FocusIn
#undef FocusOut
#undef Border
#undef Font
#undef None
#undef Status
#endif

static bool isUrl(const QString &cmd)
{
    QUrl url(cmd.trimmed());
    return url.isValid()
        && !url.scheme().isEmpty()
        && (url.scheme() == "http" || url.scheme() == "https");
}


// 获取 Qt 全局的 X11 Display
#ifdef Q_OS_LINUX
Display* getGlobalDisplay() {
    // 确保 QNativeInterface::QX11Application 可用
    // 注意：如果 Qt 版本 < 6.2，这里可能还需要调整，但先假设是新版 Qt6
    if (auto client = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()) {
        return client->display();
    }
    return nullptr;
}
#endif


// -------------------

// ==========================================
// X11ClickFilter 实现
// ==========================================
X11ClickFilter::X11ClickFilter(WindowManager *manager) : m_manager(manager) {}

bool X11ClickFilter::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *)
{
#ifdef Q_OS_LINUX
    const int X11_ButtonPress = 4;
    const int X11_ReplayPointer = 2; 

    if (eventType == "xcb_generic_event_t") {
        xcb_generic_event_t *ev = static_cast<xcb_generic_event_t *>(message);
        int type = ev->response_type & ~0x80;
        
        if (type == X11_ButtonPress) {
            xcb_button_press_event_t *press = reinterpret_cast<xcb_button_press_event_t *>(ev);
            WId winId = press->event;
            WId childId = press->child; // 可能用到
            
            if (m_manager) {
                QString appId = m_manager->findAppIdRecursively(winId);
                // 尝试用 child 找一下
                if (appId.isEmpty() && childId) appId = m_manager->findAppIdRecursively(childId);

                if (!appId.isEmpty()) {
                    // 如果点击的是后台窗口 -> 激活它
                    // 激活函数内部会调用 XUngrabButton(appId)
                    if (m_manager->activeWindowId() != appId) {
                        qInfo() << "🖱️ Click on Background Window -> Activating & Ungrabbing:" << appId;
                        m_manager->activateWindow(appId);
                    }
                }
            }
            
            // 【关键】放行事件
            // 因为 activateWindow 刚刚已经执行了 XUngrabButton
            // 所以这次 Replay 会直接发送给应用程序，不会再次被我们拦截！
            // Display *dpy = m_manager->getGlobalDisplay(); // 需要把 getGlobalDisplay 设为 public 或 friend
            Display *dpy = getGlobalDisplay(); 
            if (dpy) {
                XAllowEvents(dpy, X11_ReplayPointer, 0L);
                XFlush(dpy);
            }
        }
    }
#endif
    return false;
}


WindowManager::WindowManager(QQmlApplicationEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_windowCounter(0)
    , m_lastRaiseTime(0)
{
    // 安装原生事件过滤器
    m_nativeEventFilter = new X11ClickFilter(this);
    QCoreApplication::instance()->installNativeEventFilter(m_nativeEventFilter);
}

WindowManager::~WindowManager()
{
    if (m_nativeEventFilter) {
        QCoreApplication::instance()->removeNativeEventFilter(m_nativeEventFilter);
        delete m_nativeEventFilter;
    }
}


void WindowManager::activateWindow(const QString &windowId)
{
    if (m_activeWindowId == windowId) return;

    QString oldId = m_activeWindowId;
    m_activeWindowId = windowId; // 更新状态
    emit activeWindowChanged();

    // -------------------------------------------------------
    // 1. 处理【旧】窗口 -> 变为后台 -> 开启 Grab (锁住)
    // -------------------------------------------------------
    if (!oldId.isEmpty()) {
        setX11GrabState(oldId, true);
    }

    // -------------------------------------------------------
    // 2. 处理【新】窗口 -> 变为前台 -> 取消 Grab (解锁)
    // -------------------------------------------------------
    if (!windowId.isEmpty()) {
        // 这一步至关重要！必须 Ungrab，否则 Flutter/PyQt 无法接收后续输入
        setX11GrabState(windowId, false); 
        
        // Qt 层面置顶
        if (m_windows.contains(windowId)) {
            QQuickWindow *win = m_windows[windowId];
            if (win) {
                if (win->windowState() == Qt::WindowMinimized) win->showNormal();
                win->raise();
                win->requestActivate();
                
                // X11 层面辅助置顶 & 聚焦
#ifdef Q_OS_LINUX
                Display *dpy = getGlobalDisplay();
                if (dpy) {
                    WId wid = win->winId();
                    XRaiseWindow(dpy, wid);
                    // 注意：如果是点击触发的激活，Filter 里已经 replay 过了
                    // 这里 SetInputFocus 主要是为了从 Taskbar 切换时生效
                    XSetInputFocus(dpy, wid, RevertToParent, CurrentTime);
                    XFlush(dpy);
                }
#endif
            }
        }
    }
}

QString WindowManager::findAppIdRecursively(WId nativeWinId)
{
    if (nativeWinId == 0) return QString();

    // 1. 查缓存 (最快)
    if (m_nativeIdMap.contains(nativeWinId)) return m_nativeIdMap[nativeWinId];
    if (m_childWindowMap.contains(nativeWinId)) return m_childWindowMap[nativeWinId];

#ifdef Q_OS_LINUX
    // 2. 向上回溯
    Display *display = XOpenDisplay(nullptr);
    if (!display) return QString();

    Window root = DefaultRootWindow(display);
    Window currentW = nativeWinId;
    QString foundId;
    
    // 限制回溯层级，避免死循环
    int depth = 0;
    while (currentW != 0 && currentW != root && depth < 10) { // 深度10通常足够
        // 检查当前层级
        if (m_nativeIdMap.contains(currentW)) {
            foundId = m_nativeIdMap[currentW];
            break;
        }
        // 检查子窗口缓存
        if (m_childWindowMap.contains(currentW)) {
            foundId = m_childWindowMap[currentW];
            break;
        }

        // 获取父窗口
        Window rootRet, parentRet;
        Window *childrenRet = nullptr;
        unsigned int nchildrenRet;
        
        if (XQueryTree(display, currentW, &rootRet, &parentRet, &childrenRet, &nchildrenRet) != 0) {
            if (childrenRet) XFree(childrenRet);
            currentW = parentRet;
        } else {
            break;
        }
        depth++;
    }

    XCloseDisplay(display);
    
    // 如果找到了，缓存结果，下次直接命中
    if (!foundId.isEmpty()) {
        m_childWindowMap.insert(nativeWinId, foundId);
    }
    
    return foundId;
#else
    return QString();
#endif
}

// 辅助函数：批量设置某个 App 下所有子窗口的 Grab 状态
// enable = true  : 开启抓取 (用于后台窗口，拦截点击以置顶)
// enable = false : 关闭抓取 (用于前台窗口，允许正常操作)
void WindowManager::setX11GrabState(const QString &windowId, bool enable)
{
#ifdef Q_OS_LINUX
    Display *dpy = getGlobalDisplay();
    if (!dpy) return;

    // 遍历所有已知的子窗口
    QMapIterator<WId, QString> i(m_childWindowMap);
    while (i.hasNext()) {
        i.next();
        if (i.value() == windowId) {
            WId w = i.key();
            if (enable) {
                // 【后台】开启抓取
                XGrabButton(dpy, AnyButton, AnyModifier, w, False, 
                            ButtonPressMask, GrabModeSync, GrabModeAsync, 0, 0);
            } else {
                // 【前台】取消抓取，释放自由
                XUngrabButton(dpy, AnyButton, AnyModifier, w);
            }
        }
    }
    XFlush(dpy); // 提交更改
    
    qInfo() << (enable ? "🔒 [GRAB]" : "🔓 [UNGRAB]") << "Applied to App:" << windowId;
#endif
}

// 【新增函数】递归为所有子窗口应用事件监听
void WindowManager::applyRecursiveEventMask(void *argDisplay, WId window, const QString &windowId)
{
#ifdef Q_OS_LINUX
    Display *display = static_cast<Display*>(argDisplay);
    
    // 防止重复处理
    if (m_childWindowMap.contains(window) && m_childWindowMap[window] == windowId) {
        return;
    }

    // 记录映射
    m_childWindowMap.insert(window, windowId);
    
    // 🔍 日志
    qWarning() << "🪝 [Grab] Applying mask to Window:" << window << "App:" << windowId;
    
    // 1. 抓取点击 (使用 0 代替 None)
    // GrabModeSync 确保我们有机会拦截并置顶
    // 这里的 display 必须是 Qt 的全局 display
    XGrabButton(display, AnyButton, AnyModifier, window, False, 
                ButtonPressMask, GrabModeSync, GrabModeAsync, 0, 0); 

    
    // 2. 监听子结构变化 (如果有新子窗口生成，我们就能收到 CreateNotify，虽然当前 Filter 没处理，但为未来预留)
    XSelectInput(display, window, SubstructureNotifyMask);
    
    // 3. 递归查找子窗口
    Window root, parent;
    Window *children = nullptr;
    unsigned int nchildren;
    
    if (XQueryTree(display, window, &root, &parent, &children, &nchildren)) {
        if (children) {
            // qWarning() << "   -> Found" << nchildren << "children for" << window;
            for (unsigned int i = 0; i < nchildren; i++) {
                applyRecursiveEventMask(display, children[i], windowId);
            }
            XFree(children);
        }
    }
#endif
}

QString WindowManager::generateWindowId()
{
    return QString("window_%1").arg(++m_windowCounter);
}

QQuickWindow* WindowManager::createAppWindow(const QString &appName, const QString &iconPath, const QString &execCmd)
{
    if (!m_engine) {
        qWarning() << "Engine is null";
        return nullptr;
    }
    
    QQmlComponent component(m_engine, QUrl("qrc:/qml/AppWindow.qml"));
    if (component.isError()) {
        qWarning() << "Failed to load AppWindow.qml:" << component.errors();
        return nullptr;
    }
    
    // 使用引擎的根上下文（windowManager 已经在根上下文中注册）
    QQuickWindow *window = qobject_cast<QQuickWindow*>(component.create(m_engine->rootContext()));
    if (!window) {
        qWarning() << "Failed to create AppWindow";
        return nullptr;
    }
    
    // 设置窗口属性
    window->setProperty("appName", appName);
    // 确保 iconPath 是正确的格式（如果已经是 file:// 开头则保持不变，否则添加）
    QString finalIconPath = iconPath;
    if (!iconPath.startsWith("file://") && !iconPath.startsWith("qrc:/") && !iconPath.startsWith(":/")) {
        finalIconPath = "file://" + iconPath;
    }
    window->setProperty("iconPath", finalIconPath);
    window->setProperty("execCmd", execCmd);
    
    // 设置窗口大小和位置（居中）
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int windowWidth = 800;
    int windowHeight = 600;
    int x = (screenGeometry.width() - windowWidth) / 2;
    int y = (screenGeometry.height() - windowHeight) / 2;
    
    window->setX(x);
    window->setY(y);
    window->setWidth(windowWidth);
    window->setHeight(windowHeight);
    
    // 设置窗口标志（无边框，可拖拽）
    window->setFlags(Qt::Window | Qt::FramelessWindowHint);
    
    // 安装事件过滤器，处理窗口点击事件
    // 使用防抖机制，避免频繁调用导致渲染问题
    window->installEventFilter(this);
    
    return window;
}


Q_INVOKABLE void WindowManager::openApp(
    const QString &name,
    const QString &icon,
    const QString &exec,
    bool maximize /* = false */
)
{
    // ⭐ 原始 exec（用于窗口唯一性判断）
    const QString rawExecCmd = exec;

    // ⭐ 实际执行命令
    QString finalExecCmd = exec;

    // ⭐ URL → Firefox kiosk
    if (isUrl(exec)) {
        finalExecCmd = QStringLiteral("firefox --kiosk --no-remote %1").arg(exec);
        qInfo() << "URL detected, launch with Firefox kiosk:" << finalExecCmd;
    }

    // ===== 已存在窗口检测 =====
    QString existingWindowId;
    for (auto it = m_windowInfo.begin(); it != m_windowInfo.end(); ++it) {
        if (it.value()["name"].toString() == name &&
            it.value()["execCmd"].toString() == rawExecCmd) {
            existingWindowId = it.key();
            break;
        }
    }

    if (!existingWindowId.isEmpty()) {
        if (m_windowInfo[existingWindowId]["minimized"].toBool()) {
            restoreWindow(existingWindowId);
        }

        QQuickWindow *existingWindow = m_windows.value(existingWindowId);
        if (existingWindow) {
            existingWindow->requestActivate();
            if (!existingWindow->isVisible()) {
                existingWindow->raise();
            }

            // ⭐ 已存在窗口也支持最大化
            if (maximize &&
                !m_windowInfo[existingWindowId]["maximized"].toBool()) {
                toggleMaximizeWindow(existingWindowId);
            }
        }
        return;
    }

    // ===== 创建新窗口 =====
    QString windowId = generateWindowId();
    QQuickWindow *window = createAppWindow(name, icon, rawExecCmd);

    if (!window) {
        qWarning() << "Failed to create window for app:" << name;
        return;
    }

    connect(window, &QQuickWindow::closing, this, [this, windowId]() {
        closeWindow(windowId);
    });

    // ===== 保存窗口信息 =====
    QVariantMap info;
    info["name"] = name;
    info["icon"] = icon;
    info["execCmd"] = rawExecCmd;
    info["minimized"] = false;
    info["maximized"] = false;

    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();

    int windowWidth = 500;
    int windowHeight = 300;
    int x = (screenGeometry.width() - windowWidth) / 2;
    int y = (screenGeometry.height() - windowHeight) / 2;

    info["normalX"] = x;
    info["normalY"] = y;
    info["normalWidth"] = windowWidth;
    info["normalHeight"] = windowHeight;

    m_windows[windowId] = window;
    m_windowInfo[windowId] = info;

    window->setProperty("windowId", windowId);

    // ===== 显示窗口 =====
    window->show();

    // ⭐ 新窗口最大化（QML ready 后执行）
    if (maximize) {
        QMetaObject::invokeMethod(
            this,
            [this, windowId]() {
                toggleMaximizeWindow(windowId);
            },
            Qt::QueuedConnection
        );
    }

    // ===== 启动外部程序 =====
    startProcess(windowId, finalExecCmd);

    emit windowCountChanged();
    emit windowOpened(windowId, name, icon);
    activateWindow(windowId);

    qDebug() << "Opened window:" << windowId
             << "for app:" << name
             << "maximize:" << maximize;
}

void WindowManager::closeWindow(const QString &windowId)
{
    if (!m_windows.contains(windowId)) {
        return;
    }
    
    // 终止进程
    if (m_processes.contains(windowId)) {
        QProcess *process = m_processes[windowId];
        if (process && process->state() == QProcess::Running) {
            process->terminate();
            if (!process->waitForFinished(2000)) {
                process->kill();
            }
        }
        process->deleteLater();
        m_processes.remove(windowId);
    }
    
    // 【新增】清理 Native ID 映射
    if (m_foundWindowIds.contains(windowId)) {
        WId nativeId = m_foundWindowIds[windowId];
        m_nativeIdMap.remove(nativeId);
    }

    // 清理嵌入的窗口
    if (m_embeddedWindows.contains(windowId)) {
        QWindow *embeddedWindow = m_embeddedWindows[windowId];
        if (embeddedWindow) {
            embeddedWindow->deleteLater();
        }
        m_embeddedWindows.remove(windowId);
    }
    
    // 清理保存的窗口ID
    m_foundWindowIds.remove(windowId);
    
    QQuickWindow *window = m_windows[windowId];
    if (window) {
        window->close();
        window->deleteLater();
    }
    
    m_windows.remove(windowId);
    m_windowInfo.remove(windowId);
    
    emit windowCountChanged();
    emit windowClosed(windowId);

    if (m_activeWindowId == windowId) {
        m_activeWindowId = "";
        emit activeWindowChanged();
    }
    
    qDebug() << "Closed window:" << windowId;
}

void WindowManager::minimizeWindow(const QString &windowId)
{
    if (!m_windows.contains(windowId)) {
        return;
    }
    
    QQuickWindow *window = m_windows[windowId];
    if (window) {
        window->setVisible(false);
        
        // 更新窗口信息
        m_windowInfo[windowId]["minimized"] = true;
        
        emit windowMinimized(windowId);
        qDebug() << "Minimized window:" << windowId;
    }
}

void WindowManager::restoreWindow(const QString &windowId)
{
    if (!m_windows.contains(windowId)) {
        return;
    }
    
    QQuickWindow *window = m_windows[windowId];
    if (window) {
        window->setVisible(true);
        window->requestActivate();
        // 从最小化恢复时需要 raise
        window->raise();
        
        // 更新窗口信息
        m_windowInfo[windowId]["minimized"] = false;
        
        emit windowRestored(windowId);
        qDebug() << "Restored window:" << windowId;
    }
}

void WindowManager::toggleMaximizeWindow(const QString &windowId)
{
    if (!m_windows.contains(windowId)) {
        return;
    }
    
    QQuickWindow *window = m_windows[windowId];
    if (!window) {
        return;
    }
    
    // 【修改】调整最大化逻辑：委托给 QML 处理
    // 之前在 C++ 手动设置 geometry 会导致与 QML 的 isMaximized 状态不同步，
    // 且难以实现“覆盖 Dock”的 FullScreen 效果。
    // 现在直接调用 QML 中的 toggleMaximize() 函数。
    
    QMetaObject::invokeMethod(window, "toggleMaximize");
    
    // 更新 C++ 端的简单的状态记录（可选，仅用于 getWindowInfo）
    // 注意：真正的 source of truth 现在是 QML
    bool wasMaximized = m_windowInfo[windowId]["maximized"].toBool();
    m_windowInfo[windowId]["maximized"] = !wasMaximized;
    
    qDebug() << "Toggled maximize for window:" << windowId << "New state:" << !wasMaximized;
}


// --- 新增：处理 X11 点击事件 ---
void WindowManager::handleX11ButtonPress(WId nativeWinId)
{
    // 1. 递归查找这个 X11 窗口属于哪个 Qt 容器
    QString windowId = findAppIdRecursively(nativeWinId);
    
    if (windowId.isEmpty()) return;
    
    // 2. 找到对应的 Qt 容器窗口
    if (m_windows.contains(windowId)) {
        QQuickWindow *container = m_windows[windowId];
        
        if (container) {
            // 防抖：避免双击导致的疯狂重绘，缩短到 50ms 以保证响应速度
            qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (now - m_lastRaiseTime > 50) {
                m_lastRaiseTime = now;
                
                // qDebug() << "Activate & Raise Window:" << windowId;

                // --- 步骤 A: Qt 层面置顶 ---
                // 这告诉 Qt 内部布局引擎把窗口放到最上面
                if (container->windowState() == Qt::WindowMinimized) {
                    container->showNormal();
                }
                container->requestActivate();
                container->raise(); 

                // --- 步骤 B: X11 层面强制置顶 (关键修复) ---
                // 只有 Qt raise 可能不够，因为 X11 可能认为子窗口拥有焦点，
                // 从而忽略了父窗口的层级请求。我们需要手动操作 X Server。
#ifdef Q_OS_LINUX
                Display *dpy = XOpenDisplay(nullptr);
                if (dpy) {
                    // 1. 强制提升容器窗口 (Parent)
                    XRaiseWindow(dpy, container->winId());
                    
                    // 2. 关键：解决 Firefox/Flutter 点击无法交互的问题
                    // 如果我们仅仅 Raise 容器，焦点可能会跑回容器本身。
                    // 我们需要确保输入焦点依然在用户点击的那个 X11 子窗口上。
                    // 注意：这里传入 nativeWinId (用户实际点击的那个子窗口)
                    XSetInputFocus(dpy, nativeWinId, RevertToParent, CurrentTime);
                    
                    XFlush(dpy);
                    XCloseDisplay(dpy);
                }
#endif
            }
        }
    }
}

QVariantMap WindowManager::getWindowInfo(const QString &windowId)
{
    return m_windowInfo.value(windowId, QVariantMap());
}

// 【新增】关闭所有窗口
void WindowManager::closeAllWindows()
{
    // 获取所有窗口ID的副本，避免在遍历时修改容器导致迭代器失效
    QStringList windowIds = m_windows.keys();
    
    if (windowIds.isEmpty()) {
        return;
    }
    
    qInfo() << "Closing all windows (" << windowIds.size() << ")...";
    
    for (const QString &windowId : windowIds) {
        closeWindow(windowId);
    }
    
    // 确保状态被清理（closeWindow 内部已经处理了，但这里做个兜底日志）
    qInfo() << "All windows closed.";
}

QVariantList WindowManager::getRunningApps()
{
    QVariantList list;
    for (auto it = m_windowInfo.begin(); it != m_windowInfo.end(); ++it) {
        QVariantMap info = it.value();
        info["windowId"] = it.key();
        list.append(info);
    }
    return list;
}

void WindowManager::startProcess(const QString &windowId, const QString &execCmd)
{
    if (execCmd.isEmpty()) {
        return;
    }
    
    QProcess *process = new QProcess(this);
    
    // 设置环境变量，保证 X server 可用
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("DISPLAY", ":0");
    env.insert("QT_QPA_PLATFORM", "xcb");
    process->setProcessEnvironment(env);
    
    QString program;
    QStringList arguments;
    
    // 先分割命令（处理带空格的情况）
    QStringList parts = execCmd.split(' ', Qt::SkipEmptyParts);
    
    if (parts.isEmpty()) {
        qWarning() << "Empty command:" << execCmd;
        process->deleteLater();
        return;
    }
    
    // 判断命令类型
    QString firstPart = parts[0];
    if (firstPart.endsWith(".py") || (parts.size() > 1 && parts[1].endsWith(".py"))) {
        // Python 脚本
        program = "/usr/bin/python3";
        if (firstPart.endsWith(".py")) {
            arguments << firstPart;
        } else {
            arguments << parts;
            arguments.removeFirst(); // 移除 python 路径（如果有）
        }
    } else if (firstPart.endsWith(".sh") || (parts.size() > 1 && parts[1].endsWith(".sh"))) {
        // Shell 脚本
        program = "/bin/sh";
        if (firstPart.endsWith(".sh")) {
            arguments << firstPart;
        } else {
            arguments << parts;
            arguments.removeFirst();
        }
    } else {
        // 直接执行命令
        program = parts[0];
        for (int i = 1; i < parts.size(); i++) {
            arguments << parts[i];
        }
    }
    
    process->start(program, arguments);
    
    if (!process->waitForStarted(3000)) {
        qWarning() << "无法启动应用:" << execCmd;
        process->deleteLater();
        return;
    }
    
    qDebug() << "应用已启动:" << execCmd << "PID:" << process->processId();
    
    // 保存进程
    m_processes[windowId] = process;
    
    // 连接进程错误信号
    connect(process, &QProcess::errorOccurred, this, [this, windowId, process](QProcess::ProcessError error) {
        qWarning() << "Process error for window:" << windowId << "error:" << error;
        QString errorString = process->errorString();
        qWarning() << "Error details:" << errorString;
    });
    
    // 连接进程输出信号（用于调试）
    connect(process, &QProcess::readyReadStandardOutput, this, [process]() {
        QByteArray output = process->readAllStandardOutput();
        qDebug() << "Process stdout:" << output;
    });
    
    connect(process, &QProcess::readyReadStandardError, this, [process]() {
        QByteArray error = process->readAllStandardError();
        qWarning() << "Process stderr:" << error;
    });
    
    // 连接进程结束信号
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, windowId](int exitCode, QProcess::ExitStatus exitStatus) {
        qDebug() << "Process finished for window:" << windowId << "exitCode:" << exitCode << "exitStatus:" << exitStatus;
        
        // 检查窗口是否已经嵌入了外部窗口
        bool hasEmbeddedWindow = m_embeddedWindows.contains(windowId);
        
        if (m_windows.contains(windowId)) {
            if (hasEmbeddedWindow) {
                // 如果窗口已经嵌入，进程结束时不关闭窗口（窗口可能还在显示）
                // 只清理进程引用
                qDebug() << "Window has embedded content, keeping window open";
            } else {
                // 如果窗口还没有嵌入，可能是程序启动失败或立即退出
                // 延迟关闭，给用户一些时间看到错误信息
                qDebug() << "Window has no embedded content, closing window";
                QTimer::singleShot(2000, this, [this, windowId]() {
                    if (m_windows.contains(windowId) && !m_embeddedWindows.contains(windowId)) {
                        closeWindow(windowId);
                    }
                });
            }
        }
    });
    
    // 更频繁地检查窗口创建，一旦发现立即隐藏
    // 使用 QSharedPointer 来安全地管理计数器
    QSharedPointer<int> checkCount(new int(0));
    QTimer *checkTimer = new QTimer(this);
    
    connect(checkTimer, &QTimer::timeout, this, [this, windowId, checkTimer, checkCount]() {
        (*checkCount)++;
        if (!m_windows.contains(windowId) || !m_processes.contains(windowId)) {
            checkTimer->stop();
            checkTimer->deleteLater();
            return;
        }
        
        QProcess *process = m_processes[windowId];
        WId childWinId = findProcessWindow(process);
        
        if (childWinId != 0) {
            // 找到窗口，保存窗口ID
            m_foundWindowIds[windowId] = childWinId;
            qDebug() << "Found window early, hiding immediately:" << childWinId;
            
#ifdef Q_OS_LINUX
            Display *display = XOpenDisplay(nullptr);
            if (display) {
                // 首先检查并清除全屏状态
                Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
                Atom actual_type;
                int actual_format;
                unsigned long nitems, bytes_after;
                unsigned char *wmStateProp = nullptr;
                
                if (XGetWindowProperty(display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                                       &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
                    if (wmStateProp && nitems > 0) {
                        Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
                        Atom *states = (Atom*)wmStateProp;
                        bool foundFullscreen = false;
                        for (unsigned long i = 0; i < nitems; i++) {
                            if (states[i] == fullscreenAtom) {
                                foundFullscreen = true;
                                break;
                            }
                        }
                        
                        if (foundFullscreen) {
                            qDebug() << "Found fullscreen window, clearing fullscreen state immediately";
                            XClientMessageEvent event;
                            event.type = ClientMessage;
                            event.window = childWinId;
                            event.message_type = wmStateAtom;
                            event.format = 32;
                            event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
                            event.data.l[1] = fullscreenAtom;
                            event.data.l[2] = 0;
                            event.data.l[3] = 0;
                            event.data.l[4] = 0;
                            
                            Window root = DefaultRootWindow(display);
                            XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
                            XSync(display, False);
                        }
                    }
                    if (wmStateProp) XFree(wmStateProp);
                }
                
                // 立即隐藏窗口
                XUnmapWindow(display, childWinId);
                // 将窗口移动到屏幕外
                XMoveWindow(display, childWinId, -10000, -10000);
                XSync(display, False);
                XCloseDisplay(display);
            }
#endif
            
            // 停止检查定时器
            checkTimer->stop();
            checkTimer->deleteLater();
            
            // 延迟一点再嵌入，确保窗口已隐藏和容器窗口已完全初始化
            QTimer::singleShot(300, this, [this, windowId]() {
                if (m_windows.contains(windowId) && m_processes.contains(windowId)) {
                    QQuickWindow *containerWindow = m_windows[windowId];
                    // 确保容器窗口已显示且有有效的窗口 ID
                    if (containerWindow && containerWindow->isVisible() && containerWindow->winId() != 0) {
                        embedProcessWindow(windowId, containerWindow);
                    } else {
                        qDebug() << "Container window not ready, retrying in 200ms";
                        QTimer::singleShot(200, this, [this, windowId, containerWindow]() {
                            if (m_windows.contains(windowId) && containerWindow && containerWindow->winId() != 0) {
                                embedProcessWindow(windowId, containerWindow);
                            }
                        });
                    }
                }
            });
        } else if (*checkCount >= 100) {
            // 检查100次后（约10秒），如果还没找到窗口，继续在后台查找
            // 但降低检查频率，每500ms检查一次，继续查找最多30秒
            qDebug() << "Window not found after" << (*checkCount * 100) << "ms, switching to slow search mode";
            checkTimer->stop();
            
            // 创建慢速检查定时器，继续查找窗口
            QTimer *slowCheckTimer = new QTimer(this);
            QSharedPointer<int> slowCheckCount(new int(0));
            
            connect(slowCheckTimer, &QTimer::timeout, this, [this, windowId, slowCheckTimer, slowCheckCount]() {
                (*slowCheckCount)++;
                if (!m_windows.contains(windowId) || !m_processes.contains(windowId)) {
                    slowCheckTimer->stop();
                    slowCheckTimer->deleteLater();
                    return;
                }
                
                // 如果窗口已经嵌入，停止查找
                if (m_embeddedWindows.contains(windowId)) {
                    qDebug() << "Window already embedded, stopping slow search";
                    slowCheckTimer->stop();
                    slowCheckTimer->deleteLater();
                    return;
                }
                
                QProcess *process = m_processes[windowId];
                WId childWinId = findProcessWindow(process);
                
                if (childWinId != 0) {
                    // 找到窗口，保存窗口ID
                    m_foundWindowIds[windowId] = childWinId;
                    qDebug() << "Found window in slow search mode, hiding immediately:" << childWinId;
                    
#ifdef Q_OS_LINUX
                    Display *display = XOpenDisplay(nullptr);
                    if (display) {
                        // 首先检查并清除全屏状态
                        Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
                        Atom actual_type;
                        int actual_format;
                        unsigned long nitems, bytes_after;
                        unsigned char *wmStateProp = nullptr;
                        
                        if (XGetWindowProperty(display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                                               &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
                            if (wmStateProp && nitems > 0) {
                                Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
                                Atom *states = (Atom*)wmStateProp;
                                bool foundFullscreen = false;
                                for (unsigned long i = 0; i < nitems; i++) {
                                    if (states[i] == fullscreenAtom) {
                                        foundFullscreen = true;
                                        break;
                                    }
                                }
                                
                                if (foundFullscreen) {
                                    qDebug() << "Found fullscreen window in slow search, clearing fullscreen state immediately";
                                    XClientMessageEvent event;
                                    event.type = ClientMessage;
                                    event.window = childWinId;
                                    event.message_type = wmStateAtom;
                                    event.format = 32;
                                    event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
                                    event.data.l[1] = fullscreenAtom;
                                    event.data.l[2] = 0;
                                    event.data.l[3] = 0;
                                    event.data.l[4] = 0;
                                    
                                    Window root = DefaultRootWindow(display);
                                    XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
                                    XSync(display, False);
                                }
                            }
                            if (wmStateProp) XFree(wmStateProp);
                        }
                        
                        // 立即隐藏窗口
                        XUnmapWindow(display, childWinId);
                        // 将窗口移动到屏幕外
                        XMoveWindow(display, childWinId, -10000, -10000);
                        XSync(display, False);
                        XCloseDisplay(display);
                    }
#endif
                    
                    // 停止慢速检查定时器
                    slowCheckTimer->stop();
                    slowCheckTimer->deleteLater();
                    
                    // 延迟一点再嵌入，确保窗口已隐藏和容器窗口已完全初始化
                    QTimer::singleShot(300, this, [this, windowId]() {
                        if (m_windows.contains(windowId) && m_processes.contains(windowId)) {
                            QQuickWindow *containerWindow = m_windows[windowId];
                            // 确保容器窗口已显示且有有效的窗口 ID
                            if (containerWindow && containerWindow->isVisible() && containerWindow->winId() != 0) {
                                embedProcessWindow(windowId, containerWindow);
                            } else {
                                qDebug() << "Container window not ready in slow search, retrying in 200ms";
                                QTimer::singleShot(200, this, [this, windowId, containerWindow]() {
                                    if (m_windows.contains(windowId) && containerWindow && containerWindow->winId() != 0) {
                                        embedProcessWindow(windowId, containerWindow);
                                    }
                                });
                            }
                        }
                    });
                } else if (*slowCheckCount >= 60) {
                    // 慢速检查60次后停止（约30秒，总共40秒）
                    qDebug() << "Window not found after slow search (total" << (100 * 100 + 60 * 500) << "ms), stopping search";
                    slowCheckTimer->stop();
                    slowCheckTimer->deleteLater();
                }
            });
            
            // 每500ms检查一次
            slowCheckTimer->start(500);
            
            // 清理快速检查定时器
            checkTimer->deleteLater();
        }
    });
    
    // 立即开始检查，每100ms检查一次
    checkTimer->start(100);
}

void WindowManager::embedProcessWindow(const QString &windowId, QQuickWindow *containerWindow)
{
    if (!containerWindow || !m_processes.contains(windowId)) {
        return;
    }
    
    // 如果窗口已经嵌入，验证 X11 父窗口关系是否正确
    if (m_embeddedWindows.contains(windowId)) {
        QWindow *existingWindow = m_embeddedWindows[windowId];
        if (existingWindow && existingWindow->parent() == containerWindow) {
            // 检查 X11 层面的父窗口关系
            WId existingChildWinId = 0;
            if (m_foundWindowIds.contains(windowId)) {
                existingChildWinId = m_foundWindowIds[windowId];
            } else {
                // 尝试从 QWindow 获取窗口 ID
                existingChildWinId = existingWindow->winId();
            }
            
            if (existingChildWinId != 0) {
#ifdef Q_OS_LINUX
                Display *checkDisplay = XOpenDisplay(nullptr);
                if (checkDisplay) {
                    Window rootCheck, parentCheck;
                    Window *childrenCheck;
                    unsigned int nchildrenCheck;
                    bool needReEmbed = false;
                    
                    if (XQueryTree(checkDisplay, existingChildWinId, &rootCheck, &parentCheck, &childrenCheck, &nchildrenCheck)) {
                        if (childrenCheck) XFree(childrenCheck);
                        
                        // 如果父窗口不是容器窗口，需要重新嵌入
                        if (parentCheck != containerWindow->winId()) {
                            qDebug() << "Window parent mismatch detected, re-embedding. Current parent:" << parentCheck 
                                     << "Expected:" << containerWindow->winId();
                            needReEmbed = true;
                        }
                    }
                    
                    XCloseDisplay(checkDisplay);
                    
                    if (!needReEmbed) {
                        // X11 父窗口关系正确，检查 Qt 层面的位置
                        QQuickItem *contentItem = containerWindow->contentItem();
                        if (contentItem) {
                            QQuickItem *topBar = contentItem->findChild<QQuickItem*>("topBar");
                            int topBarHeight = topBar ? topBar->height() : 28;
                            int containerWidth = containerWindow->width();
                            int containerHeight = containerWindow->height() - topBarHeight;
                            
                            // 检查窗口位置和大小是否正确
                            if (existingWindow->x() == 0 && existingWindow->y() == topBarHeight &&
                                existingWindow->width() == containerWidth && existingWindow->height() == containerHeight) {
                                qDebug() << "Window already embedded correctly, skipping re-embed";
                                return;
                            }
                        }
                    }
                    
                    // 需要重新嵌入
                    qDebug() << "Window needs re-embedding, cleaning up old window";
                    existingWindow->deleteLater();
                    m_embeddedWindows.remove(windowId);
                }
#endif
            }
        } else {
            // Qt 层面的父窗口关系不正确，需要重新嵌入
            qDebug() << "Qt window parent mismatch, re-embedding";
            if (existingWindow) {
                existingWindow->deleteLater();
            }
            m_embeddedWindows.remove(windowId);
        }
    }
    
    QProcess *process = m_processes[windowId];
    WId childWinId = 0;
    
    // 优先使用已保存的窗口ID（如果之前已经找到过）
    if (m_foundWindowIds.contains(windowId)) {
        childWinId = m_foundWindowIds[windowId];
        qDebug() << "Using saved window ID:" << childWinId;
    } else {
        // 如果没有保存的窗口ID，尝试查找
        childWinId = findProcessWindow(process);
        if (childWinId != 0) {
            m_foundWindowIds[windowId] = childWinId;
        }
    }
    
    if (childWinId == 0) {
        qDebug() << "Could not find window for process:" << process->processId() 
                 << "process state:" << process->state();
        // 如果找不到窗口，可能是程序没有创建窗口，或者需要更多时间
        // 可以再次尝试（最多尝试30次，给更多时间，总共最多60秒）
        static QMap<QString, int> retryCountMap;
        int retries = retryCountMap.value(windowId, 0);
        if (retries < 30) {
            retryCountMap[windowId] = retries + 1;
            qDebug() << "Retrying to find window, attempt:" << (retries + 1) << "for window:" << windowId;
            // 前10次每2秒重试一次，之后每3秒重试一次
            int delay = retries < 10 ? 2000 : 3000;
            QTimer::singleShot(delay, this, [this, windowId, containerWindow]() {
                embedProcessWindow(windowId, containerWindow);
            });
        } else {
            qWarning() << "Failed to find window after 30 attempts for window:" << windowId;
            retryCountMap.remove(windowId);
        }
        return;
    }

#ifdef Q_OS_LINUX
    Display *qtDisplay = getGlobalDisplay();

    if (qtDisplay) {
        qWarning() << "🔌 Using Qt Global Display:" << qtDisplay;
        
        // 1. 递归监听所有子窗口的点击
        // 注意：这里不再需要 XOpenDisplay/XCloseDisplay
        applyRecursiveEventMask(qtDisplay, childWinId, windowId);
        
        // 2. 告诉 X Server 关注子结构变化
        XSelectInput(qtDisplay, childWinId, StructureNotifyMask | SubstructureNotifyMask);
        
        // 3. 强制同步，确保 Grab 请求发送给 Server
        XFlush(qtDisplay); 
    } else {
        qWarning() << "❌ Failed to get Qt Global Display!";
    }

    // 记录映射，供 Filter 查找
    m_nativeIdMap.insert(childWinId, windowId);

#endif
    
    // 找到窗口后清除重试计数
    static QMap<QString, int> retryCountMap;
    retryCountMap.remove(windowId);
    
    qDebug() << "Found window ID:" << childWinId << "for process:" << process->processId();
    
    // 保存原始窗口大小（用于居中计算）
    int originalWidth = 0;
    int originalHeight = 0;
    bool windowAlreadyHidden = false;
    bool isFullscreen = false;
    
#ifdef Q_OS_LINUX
    Display *display = XOpenDisplay(nullptr);
    if (display) {
        // 获取窗口属性
        XWindowAttributes attrs;
        if (XGetWindowAttributes(display, childWinId, &attrs)) {
            originalWidth = attrs.width;
            originalHeight = attrs.height;
            windowAlreadyHidden = (attrs.map_state != IsViewable);
            qDebug() << "Original window size:" << originalWidth << "x" << originalHeight 
                     << "already hidden:" << windowAlreadyHidden;
        }
        
        // 检查窗口是否全屏
        Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
        Atom actual_type;
        int actual_format;
        unsigned long nitems, bytes_after;
        unsigned char *wmStateProp = nullptr;
        
        if (XGetWindowProperty(display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                               &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
            if (wmStateProp && nitems > 0) {
                Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
                Atom *states = (Atom*)wmStateProp;
                for (unsigned long i = 0; i < nitems; i++) {
                    if (states[i] == fullscreenAtom) {
                        isFullscreen = true;
                        qDebug() << "Window is fullscreen, will clear fullscreen state";
                        break;
                    }
                }
            }
            if (wmStateProp) XFree(wmStateProp);
        }
        
        // 如果窗口是全屏的，强制清除全屏状态
        if (isFullscreen) {
            qDebug() << "Window is fullscreen, forcefully clearing fullscreen state";
            
            // 方法1: 发送 _NET_WM_STATE 消息清除全屏状态
            Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
            Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
            XClientMessageEvent event;
            event.type = ClientMessage;
            event.window = childWinId;
            event.message_type = wmStateAtom;
            event.format = 32;
            event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
            event.data.l[1] = fullscreenAtom;
            event.data.l[2] = 0;
            event.data.l[3] = 0;
            event.data.l[4] = 0;
            
            Window root = DefaultRootWindow(display);
            XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
            
            // 方法2: 直接设置窗口大小，强制窗口退出全屏
            // 获取屏幕大小
            int screen = DefaultScreen(display);
            int screenWidth = DisplayWidth(display, screen);
            int screenHeight = DisplayHeight(display, screen);
            
            // 如果窗口大小等于屏幕大小，强制设置为较小的大小
            if (originalWidth >= screenWidth - 10 && originalHeight >= screenHeight - 10) {
                qDebug() << "Window size matches screen, forcing resize to break fullscreen";
                XResizeWindow(display, childWinId, screenWidth / 2, screenHeight / 2);
                XSync(display, False);
            }
            
            // 同步并等待
            XSync(display, False);
            qDebug() << "Sent message to remove fullscreen state and resized window";
        }
        
        // 如果窗口还没有被隐藏，现在隐藏它
        if (!windowAlreadyHidden) {
            // 取消映射窗口（隐藏）
            XUnmapWindow(display, childWinId);
            XSync(display, False);
        }
        
        XCloseDisplay(display);
    }
#endif
    
    // 创建 QWindow 来包装外部窗口
    // 注意：即使窗口被隐藏，fromWinId 也应该能工作
    QWindow *embeddedWindow = QWindow::fromWinId(childWinId);
    if (!embeddedWindow) {
        qWarning() << "Failed to create QWindow from WinId:" << childWinId;
        return;
    }
    
    qDebug() << "Created QWindow from WinId:" << childWinId 
             << "initial size:" << embeddedWindow->size()
             << "initial visible:" << embeddedWindow->isVisible();
    
    // 获取外部窗口的原始大小（在设置父窗口之前）
    QSize embeddedSize = embeddedWindow->size();
    int embeddedWidth = embeddedSize.width();
    int embeddedHeight = embeddedSize.height();
    
    // 如果窗口大小为0，尝试使用从X11获取的大小，或使用默认大小
#ifdef Q_OS_LINUX
    if (embeddedWidth <= 0 && originalWidth > 0) embeddedWidth = originalWidth;
    if (embeddedHeight <= 0 && originalHeight > 0) embeddedHeight = originalHeight;
#endif
    if (embeddedWidth <= 0) embeddedWidth = 600;
    if (embeddedHeight <= 0) embeddedHeight = 400;
    
    // 设置父窗口（必须在设置位置和大小之前）
    embeddedWindow->setParent(containerWindow);
    
    // 设置窗口位置和大小（在内容区域内，始终铺满整个区域）
    QQuickItem *contentItem = containerWindow->contentItem();
    // 初始化位置和大小变量（在 if 块外）
    int x = 0;
    int y = 28;
    int width = 800;
    int height = 600;
    
    if (contentItem) {
        // 找到内容区域（topBar下方）
        QQuickItem *topBar = contentItem->findChild<QQuickItem*>("topBar");
        int topBarHeight = topBar ? topBar->height() : 28;
        
        // 计算容器窗口的可用空间
        int containerWidth = containerWindow->width();
        int containerHeight = containerWindow->height() - topBarHeight;
        
        // 始终填充整个内容区域（不居中，直接铺满）
        x = 0;
        y = topBarHeight;
        width = containerWidth;
        height = containerHeight;
        
        qDebug() << "Setting embedded window to fill container, position:" << x << "," << y 
                 << "size:" << width << "x" << height
                 << "container:" << containerWidth << "x" << containerHeight
                 << "topBarHeight:" << topBarHeight;
    }
    
    // 使用 X11 API 重新设置父窗口关系，确保窗口在容器内显示
    // 注意：必须在设置 Qt 窗口属性之前完成 X11 操作
#ifdef Q_OS_LINUX
    Display *x11Display = XOpenDisplay(nullptr);
    if (x11Display) {
        // 1. 确保窗口未映射（避免闪烁）
        XUnmapWindow(x11Display, childWinId);
        XSync(x11Display, False);
        
        // 2. 验证容器窗口 ID 是否有效
        WId containerWinId = containerWindow->winId();
        if (containerWinId == 0) {
            qWarning() << "Container window ID is 0, window may not be visible yet";
            // 等待容器窗口可见
            QTimer::singleShot(100, this, [this, windowId, containerWindow]() {
                embedProcessWindow(windowId, containerWindow);
            });
            XCloseDisplay(x11Display);
            return;
        }
        
        // 3. 重新设置父窗口关系（使用相对于父窗口的坐标）
        int reparentResult = XReparentWindow(x11Display, childWinId, containerWinId, x, y);
        if (reparentResult == BadWindow) {
            qWarning() << "XReparentWindow failed: BadWindow";
        } else {
            qDebug() << "XReparentWindow succeeded, parent:" << containerWinId;
        }
        
        // 4. 调整窗口大小（必须在重新映射之前）
        XResizeWindow(x11Display, childWinId, width, height);
        
        // 5. 设置窗口属性，确保窗口正确显示
        XSetWindowAttributes attrs;
        attrs.override_redirect = False;
        XChangeWindowAttributes(x11Display, childWinId, CWOverrideRedirect, &attrs);
        
        // 6. 设置窗口事件掩码，确保窗口能接收事件
        XSelectInput(x11Display, childWinId, StructureNotifyMask | SubstructureNotifyMask);
        
        // 7. 强制同步，确保所有操作完成
        XSync(x11Display, False);
        
        // 8. 再次检查并清除全屏状态（窗口可能在 reparent 过程中重新变成全屏）
        Atom wmStateAtom = XInternAtom(x11Display, "_NET_WM_STATE", False);
        Atom actual_type;
        int actual_format;
        unsigned long nitems, bytes_after;
        unsigned char *wmStateProp = nullptr;
        
        if (XGetWindowProperty(x11Display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                               &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
            if (wmStateProp && nitems > 0) {
                Atom fullscreenAtom = XInternAtom(x11Display, "_NET_WM_STATE_FULLSCREEN", False);
                Atom *states = (Atom*)wmStateProp;
                bool foundFullscreen = false;
                for (unsigned long i = 0; i < nitems; i++) {
                    if (states[i] == fullscreenAtom) {
                        foundFullscreen = true;
                        break;
                    }
                }
                
                if (foundFullscreen) {
                    qDebug() << "Window became fullscreen again, clearing it";
                    XClientMessageEvent event;
                    event.type = ClientMessage;
                    event.window = childWinId;
                    event.message_type = wmStateAtom;
                    event.format = 32;
                    event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
                    event.data.l[1] = fullscreenAtom;
                    event.data.l[2] = 0;
                    event.data.l[3] = 0;
                    event.data.l[4] = 0;
                    
                    Window root = DefaultRootWindow(x11Display);
                    XSendEvent(x11Display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
                    XSync(x11Display, False);
                }
            }
            if (wmStateProp) XFree(wmStateProp);
        }
        
        // 9. 重新映射窗口（显示）
        XMapWindow(x11Display, childWinId);
        
        // 10. 再次同步，确保窗口映射完成
        XSync(x11Display, False);
        
        // 11. 验证窗口是否成功映射和父窗口关系
        XWindowAttributes winAttrs;
        if (XGetWindowAttributes(x11Display, childWinId, &winAttrs)) {
            Window rootCheck, parentCheck;
            Window *childrenCheck;
            unsigned int nchildrenCheck;
            if (XQueryTree(x11Display, childWinId, &rootCheck, &parentCheck, &childrenCheck, &nchildrenCheck)) {
                if (childrenCheck) XFree(childrenCheck);
                qDebug() << "Window mapped state:" << (winAttrs.map_state == IsViewable ? "IsViewable" : "Not viewable")
                         << "actual parent:" << parentCheck << "expected parent:" << containerWinId;
                if (parentCheck != containerWinId) {
                    qWarning() << "Window parent mismatch after reparent! Re-reparenting...";
                    XUnmapWindow(x11Display, childWinId);
                    XSync(x11Display, False);
                    XReparentWindow(x11Display, childWinId, containerWinId, x, y);
                    XResizeWindow(x11Display, childWinId, width, height);
                    XMapWindow(x11Display, childWinId);
                    XSync(x11Display, False);
                }
            }
        }
        
        XCloseDisplay(x11Display);
        qDebug() << "Reparented window using X11 API, parent:" << containerWinId 
                 << "position:" << x << "," << y << "size:" << width << "x" << height
                 << "container:" << containerWindow->width() << "x" << containerWindow->height();
    } else {
        qWarning() << "Failed to open X display for reparenting";
    }
#endif
    
    // 设置窗口位置和大小（相对于容器窗口，始终铺满）
    // 注意：这些设置必须在 X11 reparent 之后
    embeddedWindow->setX(x);
    embeddedWindow->setY(y);
    embeddedWindow->setWidth(width);
    embeddedWindow->setHeight(height);
    
    // 确保窗口标志正确（无边框，作为子窗口）
    // 注意：不要设置 Qt::Window 标志，因为窗口已经是子窗口
    embeddedWindow->setFlags(Qt::FramelessWindowHint);
    
    // 强制设置可见性
    embeddedWindow->setVisible(true);
    
    // 显示嵌入的窗口
    embeddedWindow->show();
    
    // 注意：不调用 raise()，避免窗口层级混乱
    // 嵌入窗口作为子窗口，会自动跟随父窗口的层级
    
    // 使用 X11 确保窗口可见（但不 raise，避免层级混乱）
#ifdef Q_OS_LINUX
    Display *verifyDisplay = XOpenDisplay(nullptr);
    if (verifyDisplay) {
        XMapWindow(verifyDisplay, childWinId);
        // 不调用 XRaiseWindow，避免窗口层级混乱
        // XMapWindow 已经足够让窗口可见
        XSync(verifyDisplay, False);
        XCloseDisplay(verifyDisplay);
    }
#endif
    
    // 保存嵌入窗口引用
    m_embeddedWindows[windowId] = embeddedWindow;
    
    // ---------------------------------------------------------
    // 【修改点】优化焦点激活逻辑
    // ---------------------------------------------------------
    // 之前这里有 500ms 防抖和 200ms 延时，导致点击响应迟钝
    // 现在改为：只要嵌入窗口激活，且容器窗口未置顶，立即操作
    
    // 获取现有的 embeddedWindow 指针 (如果上方代码未展示，这里通过 map 获取)
    // QWindow* embeddedWindow = m_embeddedWindows.value(windowId); 
    if(!embeddedWindow) return; // 安全检查

    // 连接信号（直接写 connect 即可，不需要重新获取指针）
    connect(embeddedWindow, &QWindow::activeChanged, this, [this, containerWindow, embeddedWindow]() {
        if (embeddedWindow->isActive() && containerWindow) {
            qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (now - m_lastRaiseTime > 50) { 
                m_lastRaiseTime = now;
                containerWindow->requestActivate();
                if (containerWindow->isVisible()) {
                    containerWindow->raise();
                    qDebug() << "Container window raised immediately because embedded window was activated";
                }
            }
        }
    });


    // // 监听嵌入窗口的激活状态变化，使用强防抖机制避免频繁调用
    // // 只在嵌入窗口获得焦点且容器窗口不在最上层时才 raise
    // connect(embeddedWindow, &QWindow::activeChanged, this, [this, containerWindow, embeddedWindow]() {
    //     if (embeddedWindow->isActive() && containerWindow) {
    //         // 强防抖：500ms 内不重复调用
    //         qint64 now = QDateTime::currentMSecsSinceEpoch();
    //         if (now - m_lastRaiseTime > 500) {
    //             m_lastRaiseTime = now;
    //             containerWindow->requestActivate();
    //             // 延迟 raise，避免频繁调用导致渲染问题
    //             QTimer::singleShot(200, containerWindow, [containerWindow]() {
    //                 if (containerWindow && containerWindow->isVisible()) {
    //                     containerWindow->raise();
    //                     qDebug() << "Container window raised (strong debounce) because embedded window was activated";
    //                 }
    //             });
    //         }
    //     }
    // });
    
    // 辅助函数：强制确保窗口在正确位置
    auto ensureWindowPosition = [this, windowId, embeddedWindow, childWinId, containerWindow]() {
        if (!m_embeddedWindows.contains(windowId)) {
            return;
        }
        
        // 验证窗口 ID 是否仍然有效
#ifdef Q_OS_LINUX
        Display *verifyDisplay = XOpenDisplay(nullptr);
        if (verifyDisplay) {
            XWindowAttributes verifyAttrs;
            if (!XGetWindowAttributes(verifyDisplay, childWinId, &verifyAttrs)) {
                qWarning() << "Window ID is no longer valid, may have been destroyed";
                XCloseDisplay(verifyDisplay);
                return;
            }
            XCloseDisplay(verifyDisplay);
        }
#endif
        
        QQuickItem *contentItem = containerWindow->contentItem();
        if (!contentItem) {
            return;
        }
        
        QQuickItem *topBar = contentItem->findChild<QQuickItem*>("topBar");
        int topBarHeight = topBar ? topBar->height() : 28;
        int containerWidth = containerWindow->width();
        int containerHeight = containerWindow->height() - topBarHeight;
        
        // 始终填充整个内容区域
        int x = 0;
        int y = topBarHeight;
        int width = containerWidth;
        int height = containerHeight;
        
        // 设置 Qt 窗口位置和大小
        embeddedWindow->setX(x);
        embeddedWindow->setY(y);
        embeddedWindow->setWidth(width);
        embeddedWindow->setHeight(height);
        embeddedWindow->setVisible(true);
        embeddedWindow->show();
        // 不调用 raise()，避免窗口层级混乱
        
#ifdef Q_OS_LINUX
        // 使用 X11 API 强制确保窗口位置正确
        Display *display = XOpenDisplay(nullptr);
        if (display) {
            // 检查窗口的父窗口是否正确
            Window rootCheck, parentCheck;
            Window *childrenCheck;
            unsigned int nchildrenCheck;
            bool needReparent = false;
            
            if (XQueryTree(display, childWinId, &rootCheck, &parentCheck, &childrenCheck, &nchildrenCheck)) {
                if (childrenCheck) XFree(childrenCheck);
                
                // 如果父窗口不是容器窗口，需要重新设置父窗口
                if (parentCheck != containerWindow->winId()) {
                    qDebug() << "Window parent mismatch in position check, re-parenting. Current parent:" << parentCheck 
                             << "Expected:" << containerWindow->winId();
                    needReparent = true;
                }
            }
            
            // 检查当前窗口位置
            Window root;
            int winX, winY;
            unsigned int winWidth, winHeight, borderWidth, depth;
            
            if (XGetGeometry(display, childWinId, &root, &winX, &winY, &winWidth, &winHeight, &borderWidth, &depth)) {
                // 如果窗口位置或大小不正确，或者需要重新设置父窗口，强制修正
                if (needReparent || winX != x || winY != y || winWidth != width || winHeight != height) {
                    if (needReparent) {
                        XUnmapWindow(display, childWinId);
                        XSync(display, False);
                        XReparentWindow(display, childWinId, containerWindow->winId(), x, y);
                    }
                    if (winX != x || winY != y || winWidth != width || winHeight != height) {
                        qDebug() << "Window position mismatch, correcting. Current:" << winX << "," << winY 
                                 << winWidth << "x" << winHeight << "Expected:" << x << "," << y << width << "x" << height;
                        XMoveResizeWindow(display, childWinId, x, y, width, height);
                    }
                }
            }
            
            // 检查并清除全屏状态（窗口可能在运行过程中重新变成全屏）
            Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
            Atom actual_type;
            int actual_format;
            unsigned long nitems, bytes_after;
            unsigned char *wmStateProp = nullptr;
            
            if (XGetWindowProperty(display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                                   &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
                if (wmStateProp && nitems > 0) {
                    Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
                    Atom *states = (Atom*)wmStateProp;
                    bool foundFullscreen = false;
                    for (unsigned long i = 0; i < nitems; i++) {
                        if (states[i] == fullscreenAtom) {
                            foundFullscreen = true;
                            break;
                        }
                    }
                    
                    if (foundFullscreen) {
                        qDebug() << "Window became fullscreen during position check, clearing it";
                        XClientMessageEvent event;
                        event.type = ClientMessage;
                        event.window = childWinId;
                        event.message_type = wmStateAtom;
                        event.format = 32;
                        event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
                        event.data.l[1] = fullscreenAtom;
                        event.data.l[2] = 0;
                        event.data.l[3] = 0;
                        event.data.l[4] = 0;
                        
                        Window root = DefaultRootWindow(display);
                        XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
                        XSync(display, False);
                    }
                }
                if (wmStateProp) XFree(wmStateProp);
            }
            
            // 确保窗口映射和可见（但不 raise，避免层级混乱）
            XMapWindow(display, childWinId);
            // 不调用 XRaiseWindow，避免窗口层级混乱
            XSync(display, False);
            XCloseDisplay(display);
        }
#endif
    };
    
    // 延迟一点再次确保窗口可见（处理可能的时序问题）
    // 使用多个延迟检查，确保窗口在不同阶段都能正确显示
    QTimer::singleShot(100, this, ensureWindowPosition);
    QTimer::singleShot(300, this, ensureWindowPosition);
    QTimer::singleShot(500, this, ensureWindowPosition);
    QTimer::singleShot(1000, this, ensureWindowPosition);
    QTimer::singleShot(2000, this, ensureWindowPosition);
    
    // 添加定期检查定时器，确保窗口始终在正确位置（每200ms检查一次，更频繁）
    QTimer *positionCheckTimer = new QTimer(this);
    connect(positionCheckTimer, &QTimer::timeout, this, ensureWindowPosition);
    positionCheckTimer->start(200);
    
    // 保存定时器引用，以便在窗口关闭时清理
    m_positionCheckTimers[windowId] = positionCheckTimer;
    
    qDebug() << "Embedded window positioned at:" << embeddedWindow->x() << "," << embeddedWindow->y() 
             << "size:" << embeddedWindow->width() << "x" << embeddedWindow->height()
             << "original size:" << embeddedSize.width() << "x" << embeddedSize.height()
             << "visible:" << embeddedWindow->isVisible()
             << "parent:" << embeddedWindow->parent();
    
    // 隐藏占位符内容（使用之前已声明的 contentItem）
    if (contentItem) {
        QQuickItem *placeholderContent = contentItem->findChild<QQuickItem*>("placeholderContent");
        if (placeholderContent) {
            placeholderContent->setVisible(false);
        }
    }
    
    // 辅助函数：更新嵌入窗口大小和位置（始终铺满整个内容区域）
    auto updateEmbeddedWindowSize = [this, windowId, embeddedWindow, containerWindow, childWinId]() {
        if (!m_embeddedWindows.contains(windowId)) {
            return;
        }
        
        QQuickItem *contentItem = containerWindow->contentItem();
        if (!contentItem) {
            return;
        }
        
        QQuickItem *topBar = contentItem->findChild<QQuickItem*>("topBar");
        int topBarHeight = topBar ? topBar->height() : 28;
        int containerWidth = containerWindow->width();
        int containerHeight = containerWindow->height() - topBarHeight;
        
        // 始终填充整个内容区域（不居中，直接铺满）
        int x = 0;
        int y = topBarHeight;
        int width = containerWidth;
        int height = containerHeight;
        
        embeddedWindow->setX(x);
        embeddedWindow->setY(y);
        embeddedWindow->setWidth(width);
        embeddedWindow->setHeight(height);
        
        // 使用 X11 API 更新窗口位置和大小
#ifdef Q_OS_LINUX
        Display *display = XOpenDisplay(nullptr);
        if (display) {
            // 检查窗口的父窗口是否正确
            Window rootCheck, parentCheck;
            Window *childrenCheck;
            unsigned int nchildrenCheck;
            bool needReparent = false;
            
            if (XQueryTree(display, childWinId, &rootCheck, &parentCheck, &childrenCheck, &nchildrenCheck)) {
                if (childrenCheck) XFree(childrenCheck);
                
                // 如果父窗口不是容器窗口，需要重新设置父窗口
                if (parentCheck != containerWindow->winId()) {
                    qDebug() << "Window parent mismatch in resize handler, re-parenting. Current parent:" << parentCheck 
                             << "Expected:" << containerWindow->winId();
                    needReparent = true;
                }
            }
            
            if (needReparent) {
                XUnmapWindow(display, childWinId);
                XSync(display, False);
                XReparentWindow(display, childWinId, containerWindow->winId(), x, y);
            }
            
            // 检查并清除全屏状态
            Atom wmStateAtom = XInternAtom(display, "_NET_WM_STATE", False);
            Atom actual_type;
            int actual_format;
            unsigned long nitems, bytes_after;
            unsigned char *wmStateProp = nullptr;
            
            if (XGetWindowProperty(display, childWinId, wmStateAtom, 0, 1024, False, XA_ATOM,
                                   &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
                if (wmStateProp && nitems > 0) {
                    Atom fullscreenAtom = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
                    Atom *states = (Atom*)wmStateProp;
                    bool foundFullscreen = false;
                    for (unsigned long i = 0; i < nitems; i++) {
                        if (states[i] == fullscreenAtom) {
                            foundFullscreen = true;
                            break;
                        }
                    }
                    
                    if (foundFullscreen) {
                        qDebug() << "Window became fullscreen during resize, clearing it";
                        XClientMessageEvent event;
                        event.type = ClientMessage;
                        event.window = childWinId;
                        event.message_type = wmStateAtom;
                        event.format = 32;
                        event.data.l[0] = 0; // _NET_WM_STATE_REMOVE
                        event.data.l[1] = fullscreenAtom;
                        event.data.l[2] = 0;
                        event.data.l[3] = 0;
                        event.data.l[4] = 0;
                        
                        Window root = DefaultRootWindow(display);
                        XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*)&event);
                        XSync(display, False);
                    }
                }
                if (wmStateProp) XFree(wmStateProp);
            }
            
            // 使用 XMoveResizeWindow 同时更新位置和大小
            XMoveResizeWindow(display, childWinId, x, y, width, height);
            // 确保窗口可见（但不 raise，避免层级混乱）
            XMapWindow(display, childWinId);
            // 不调用 XRaiseWindow，避免窗口层级混乱
            XSync(display, False);
            XCloseDisplay(display);
            qDebug() << "Updated embedded window to fill container, position:" << x << "," << y 
                     << "size:" << width << "x" << height;
        }
#endif
    };
    
    // 监听容器窗口大小变化，调整嵌入窗口大小（始终铺满整个内容区域）
    connect(containerWindow, &QQuickWindow::widthChanged, this, updateEmbeddedWindowSize);
    connect(containerWindow, &QQuickWindow::heightChanged, this, updateEmbeddedWindowSize);

    // -----------------------------------------------------------
    // 🔍 强化：定时多次重新抓取 (针对 Flutter 动态窗口)
    // -----------------------------------------------------------
    // 创建一个复用的定时器逻辑
    auto refreshGrab = [this, windowId, childWinId](int count) {
        if (!m_windows.contains(windowId)) return;
#ifdef Q_OS_LINUX
        // 获取全局 Display
        Display *d = getGlobalDisplay();
        if (d) {
            qWarning() << "🔄 [Retry Grab] Refreshing X11 masks for" << windowId << "Round:" << count;
            // 重新从顶级窗口开始递归
            applyRecursiveEventMask(d, childWinId, windowId);
            // 即使是全局 Display，也可以 Flush 确保命令发出
            XFlush(d); 
            // ❌ 绝对不要调用 XCloseDisplay(d) !!!
        }
#endif
    };

    // 立即执行一次
    refreshGrab(0);

    // 在 500ms, 1s, 2s, 3s 各执行一次
    QTimer::singleShot(500,  this, [=](){ refreshGrab(1); });
    QTimer::singleShot(1000, this, [=](){ refreshGrab(2); });
    QTimer::singleShot(2000, this, [=](){ refreshGrab(3); });
    QTimer::singleShot(3000, this, [=](){ refreshGrab(4); });

    // 【新增】初始化状态检查
    // 如果这个新窗口就是当前的 Active Window，我们需要立即 Ungrab 它！
    // 否则它一启动就是死锁状态
    QTimer::singleShot(500, this, [this, windowId](){
        if (m_activeWindowId == windowId) {
            qInfo() << "✨ New window is Active, Ungrabbing immediately:" << windowId;
            setX11GrabState(windowId, false);
        }
    });
    
}

WId WindowManager::findProcessWindow(QProcess *process)
{
    if (!process) {
        return 0;
    }
    
    // 检查进程是否还在运行
    if (process->state() != QProcess::Running) {
        return 0;
    }
    
#ifdef Q_OS_LINUX
    // 使用 X11 API 查找进程的窗口
    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        qWarning() << "Failed to open X display";
        return 0;
    }
    
    Window root = DefaultRootWindow(display);
    pid_t targetPid = process->processId();
    Window foundWindow = 0;
    
    // 递归查找窗口的辅助函数
    std::function<Window(Display*, Window, Window, pid_t)> findWindowByPid = 
        [&findWindowByPid](Display *dpy, Window rootWin, Window window, pid_t pid) -> Window {
        // 获取窗口的 PID
        Atom actual_type;
        int actual_format;
        unsigned long nitems, bytes_after;
        unsigned char *prop = nullptr;
        
        Atom pidAtom = XInternAtom(dpy, "_NET_WM_PID", False);
        int result = XGetWindowProperty(dpy, window, pidAtom, 0, 1, False, XA_CARDINAL,
                                        &actual_type, &actual_format, &nitems, &bytes_after, &prop);
        if (result == Success) {
            if (prop && nitems > 0) {
                pid_t windowPid = *((pid_t*)prop);
                XFree(prop);
                
                if (windowPid == pid) {
                    qDebug() << "Found window with matching PID:" << windowPid << "window:" << window;
                    // 返回窗口，不管是否可见（因为可能已经被隐藏）
                    XWindowAttributes attrs;
                    if (XGetWindowAttributes(dpy, window, &attrs)) {
                        qDebug() << "Window attributes - width:" << attrs.width << "height:" << attrs.height 
                                 << "override_redirect:" << attrs.override_redirect;
                        
                        // 检查窗口类型，但放宽条件（Flutter 应用可能没有设置窗口类型）
                        Atom wmTypeAtom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
                        Atom actual_type;
                        int actual_format;
                        unsigned long nitems, bytes_after;
                        unsigned char *wmTypeProp = nullptr;
                        
                        bool isNormalWindow = true;
                        bool hasWmType = false;
                        if (XGetWindowProperty(dpy, window, wmTypeAtom, 0, 1, False, XA_ATOM,
                                               &actual_type, &actual_format, &nitems, &bytes_after, &wmTypeProp) == Success) {
                            if (wmTypeProp && nitems > 0) {
                                hasWmType = true;
                                Atom wmType = *((Atom*)wmTypeProp);
                                Atom normalAtom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_NORMAL", False);
                                Atom dialogAtom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DIALOG", False);
                                Atom utilityAtom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_UTILITY", False);
                                Atom splashAtom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_SPLASH", False);
                                // 接受普通窗口、对话框、工具窗口和启动画面类型
                                // 如果窗口类型未设置（wmType == 0），也接受（Flutter 应用可能没有设置）
                                if (wmType != normalAtom && wmType != dialogAtom && wmType != utilityAtom && 
                                    wmType != splashAtom && wmType != 0) {
                                    isNormalWindow = false;
                                }
                            }
                            if (wmTypeProp) XFree(wmTypeProp);
                        }
                        
                        // 检查窗口状态（是否全屏）
                        Atom wmStateAtom = XInternAtom(dpy, "_NET_WM_STATE", False);
                        unsigned char *wmStateProp = nullptr;
                        bool isFullscreen = false;
                        if (XGetWindowProperty(dpy, window, wmStateAtom, 0, 1024, False, XA_ATOM,
                                               &actual_type, &actual_format, &nitems, &bytes_after, &wmStateProp) == Success) {
                            if (wmStateProp && nitems > 0) {
                                Atom fullscreenAtom = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
                                Atom *states = (Atom*)wmStateProp;
                                for (unsigned long i = 0; i < nitems; i++) {
                                    if (states[i] == fullscreenAtom) {
                                        isFullscreen = true;
                                        qDebug() << "Window is fullscreen";
                                        break;
                                    }
                                }
                            }
                            if (wmStateProp) XFree(wmStateProp);
                        }
                        
                        // 如果窗口类型未设置，也接受（可能是 Flutter 应用）
                        // 或者窗口类型是允许的类型
                        if (isNormalWindow || !hasWmType) {
                            // 检查窗口大小：全屏窗口可能很大，普通窗口应该大于50x50
                            // 如果窗口是全屏的，接受任何大小；否则要求至少50x50
                            bool sizeOK = false;
                            if (isFullscreen) {
                                // 全屏窗口，接受任何大小（可能等于屏幕大小）
                                sizeOK = (attrs.width > 0 && attrs.height > 0);
                                qDebug() << "Fullscreen window detected, accepting size:" << attrs.width << "x" << attrs.height;
                            } else {
                                // 非全屏窗口，要求至少50x50（避免找到装饰窗口）
                                sizeOK = (attrs.width > 50 && attrs.height > 50);
                            }
                            
                            if (sizeOK) {
                                qDebug() << "Accepting window - PID:" << windowPid << "size:" << attrs.width << "x" << attrs.height 
                                         << "fullscreen:" << isFullscreen << "override_redirect:" << attrs.override_redirect;
                                return window;
                            } else {
                                qDebug() << "Rejecting window - size too small:" << attrs.width << "x" << attrs.height;
                            }
                        } else {
                            qDebug() << "Rejecting window - wrong window type";
                        }
                    }
                }
            } else if (prop) {
                XFree(prop);
            }
        }
        
        // 递归查找子窗口
        Window parent;
        Window *children;
        unsigned int nchildren;
        Window rootWindow;
        if (XQueryTree(dpy, window, &rootWindow, &parent, &children, &nchildren)) {
            for (unsigned int i = 0; i < nchildren; i++) {
                Window found = findWindowByPid(dpy, rootWin, children[i], pid);
                if (found != 0) {
                    XFree(children);
                    return found;
                }
            }
            if (children) {
                XFree(children);
            }
        }
        
        return 0;
    };
    
    foundWindow = findWindowByPid(display, root, root, targetPid);
    
    XCloseDisplay(display);
    
    return foundWindow;
#else
    // 其他平台暂不支持
    Q_UNUSED(process);
    return 0;
#endif
}

// --- 重点修改 2：事件过滤器 ---
bool WindowManager::eventFilter(QObject *obj, QEvent *event)
{
    QQuickWindow *window = qobject_cast<QQuickWindow*>(obj);
    
    if (window && m_windows.values().contains(window)) {
        
        // 情况 A: 鼠标点击 (点击 TopBar 或 未被覆盖的 QML 区域)
        if (event->type() == QEvent::MouseButtonPress) {
            // 总是尝试激活和置顶
            window->requestActivate();
            window->raise();
            return QObject::eventFilter(obj, event);
        }
        
        // 情况 B: 窗口激活/获得焦点 (点击了嵌入的 X11 窗口导致焦点转移)
        // 当点击嵌入的 X11 窗口时，Qt 容器窗口通常也会收到 WindowActivate 或 FocusIn 事件
        if (event->type() == QEvent::WindowActivate || event->type() == QEvent::FocusIn) {
             // 简单防抖
            qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (now - m_lastRaiseTime > 100) {
                m_lastRaiseTime = now;
                window->raise();
                qDebug() << "Window raised via Focus/Activate event";
            }
        }
    }
    
    return QObject::eventFilter(obj, event);
}

