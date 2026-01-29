#ifndef WINDOWMANAGER_H
#define WINDOWMANAGER_H

#include <QObject>
#include <QQuickWindow>
#include <QMap>
#include <QQmlApplicationEngine>
#include <QProcess>
#include <QWindow>
#include <QTimer>
#include <QAbstractNativeEventFilter> // 新增

// --- 新增：X11 事件过滤器类定义 ---
class X11ClickFilter : public QAbstractNativeEventFilter {
public:
    explicit X11ClickFilter(class WindowManager *manager);
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *) override;
private:
    WindowManager *m_manager;
};
// ------------------------------------

class WindowManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int windowCount READ windowCount NOTIFY windowCountChanged)
    // 2. 确保 friend 类声明存在，以便过滤器访问私有成员
    friend class X11ClickFilter;

     // 新增：当前激活的窗口ID
    Q_PROPERTY(QString activeWindowId READ activeWindowId NOTIFY activeWindowChanged)
    
public:
    explicit WindowManager(QQmlApplicationEngine *engine, QObject *parent = nullptr);
    ~WindowManager(); // 新增析构函数，用于卸载过滤器
    
    // ... (中间原有的 eventFilter 等函数保持不变) ...
    bool eventFilter(QObject *obj, QEvent *event) override;
    int windowCount() const { return m_windows.size(); }

    // 【新增】递归应用事件掩码
    void applyRecursiveEventMask(void *display, WId window, const QString &windowId);
    // 【新增】向上查找所属的应用ID
    QString findAppIdRecursively(WId nativeWinId);

    QString activeWindowId() const { return m_activeWindowId; }

    

public slots:
    // ... (原有的 openApp, closeWindow 等函数保持不变) ...
     /**
     * @brief 打开应用
     * @param name 应用名称
     * @param icon 图标路径
     * @param exec 执行命令
     * @param maximize 是否最大化启动 (默认 false)
     */
    Q_INVOKABLE void openApp(const QString &name, const QString &icon, const QString &exec, bool maximize = false);

    Q_INVOKABLE void closeWindow(const QString &windowId);
    Q_INVOKABLE void minimizeWindow(const QString &windowId);
    Q_INVOKABLE void restoreWindow(const QString &windowId);
    Q_INVOKABLE void toggleMaximizeWindow(const QString &windowId);
    Q_INVOKABLE QVariantMap getWindowInfo(const QString &windowId);
    Q_INVOKABLE QVariantList getRunningApps();

    // 【新增】关闭所有窗口（用于退出登录时）
    Q_INVOKABLE void closeAllWindows(); 


    // 新增：激活指定窗口
    Q_INVOKABLE void activateWindow(const QString &windowId);
    
    
    // --- 新增：处理 X11 点击的回调 ---
    void handleX11ButtonPress(WId nativeWinId);
    
signals:
    // ... (原有的信号保持不变) ...
    void windowCountChanged();
    void windowOpened(const QString &windowId, const QString &appName, const QString &iconPath);
    void windowClosed(const QString &windowId);
    void windowMinimized(const QString &windowId);
    void windowRestored(const QString &windowId);

    

    // 【关键修复】必须在这里声明 activeWindowChanged 信号！
    void activeWindowChanged();

    
private:
    QQmlApplicationEngine *m_engine;
    QMap<QString, QQuickWindow*> m_windows;
    QMap<QString, QVariantMap> m_windowInfo;
    QMap<QString, QProcess*> m_processes;
    QMap<QString, QWindow*> m_embeddedWindows;
    QMap<QString, WId> m_foundWindowIds;
    QMap<QString, QTimer*> m_positionCheckTimers;
    int m_windowCounter;
    qint64 m_lastRaiseTime;
    
    // --- 新增：保存过滤器指针 ---
    X11ClickFilter *m_nativeEventFilter = nullptr;
    // 反向查找表：WId -> WindowId (字符串)，用于快速查找
    QMap<WId, QString> m_nativeIdMap;

    // 【新增】反向查找表：保存所有子窗口ID到父窗口ID的映射
    // Key: 子窗口ID (点击的那个), Value: 我们管理的窗口ID (windowId字符串)
    QMap<WId, QString> m_childWindowMap; 
    
    QString m_activeWindowId;
    
    
    QString generateWindowId();
    QQuickWindow* createAppWindow(const QString &appName, const QString &iconPath, const QString &execCmd);
    void startProcess(const QString &windowId, const QString &execCmd);
    void embedProcessWindow(const QString &windowId, QQuickWindow *containerWindow);
    WId findProcessWindow(QProcess *process);
    void setX11GrabState(const QString &windowId, bool enable);

};

#endif // WINDOWMANAGER_H