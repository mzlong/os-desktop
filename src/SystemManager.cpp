#include "SystemManager.h"
#include "AppConfig.h"
#include <QCoreApplication>
#include <QSet>

SystemManager::SystemManager(QObject *parent)
    : QObject(parent), m_wifiEnabled(false), m_currentSsid(""), m_currentInputMethod("English")
{
    // 加载已知网络
    loadKnownNetworks();

    // 初始化时获取真实状态
    refreshWifiStatus();
    // refreshInputMethod();  // 初始化时读取一次输入法状态

    // 定时器：每 5 秒同步一次系统状态
    // m_statusTimer = new QTimer(this);
    // connect(m_statusTimer, &QTimer::timeout, this, &SystemManager::refreshWifiStatus);
    // m_statusTimer->start(5000);
    
    // 定时器：每 1 秒刷新一次输入法状态，确保 TopBar 显示正确
    // 注意：这个定时器只读取状态并更新显示，不会触发自动切换
    // QTimer *inputMethodTimer = new QTimer(this);
    // connect(inputMethodTimer, &QTimer::timeout, this, &SystemManager::refreshInputMethod);
    // inputMethodTimer->start(1000);

    // 启动 1 秒后尝试扫描
    QTimer::singleShot(1000, this, [this](){
        if(m_wifiEnabled) scanWifiNetworks();
    });
}

// 【新增】响应后台更新
void SystemManager::updateWifiStatus(bool enabled, QString ssid, QStringList networks)
{
    // 在主线程更新 UI 属性
    if (m_wifiEnabled != enabled) {
        m_wifiEnabled = enabled;
        emit wifiEnabledChanged();
    }

    if (m_wifiEnabled) {
        if (m_currentSsid != ssid) {
            m_currentSsid = ssid;
            emit currentSsidChanged();
            qDebug() << "WiFi Status Sync (Background):" << ssid;
        }
    } else {
        if (m_currentSsid != "") {
            m_currentSsid = "";
            emit currentSsidChanged();
        }
    }
}


void SystemManager::refreshWifiStatus()
{
    // 获取 WiFi 物理开关状态
    QString output = executeCommandSync("nmcli", {"radio", "wifi"});
    bool systemEnabled = (output.trimmed() == "enabled");
    
    // 如果系统状态和 UI 状态不一致，同步它们
    if (m_wifiEnabled != systemEnabled) {
        m_wifiEnabled = systemEnabled;
        emit wifiEnabledChanged();
        
        // 如果变成了关闭状态，清空列表
        if (!m_wifiEnabled) {
            m_currentSsid = "";
            emit currentSsidChanged();
            m_wifiNetworks.clear();
            emit wifiNetworksChanged();
        }
    }

    // 如果 WiFi 是开启的，获取当前连接的 SSID
    if (m_wifiEnabled) {
        QString activeSsid = "";
        
        // 方法1: 尝试从 device wifi 获取
        QString deviceOutput = executeCommandSync("nmcli", {"-t", "-f", "active,ssid", "dev", "wifi"});
        QStringList deviceLines = deviceOutput.split('\n', Qt::SkipEmptyParts);
        for (const QString &line : deviceLines) {
            QString trimmed = line.trimmed();
            if (trimmed.startsWith("yes:")) {
                activeSsid = trimmed.mid(4);
                activeSsid.replace("\\:", ":"); // 处理转义
                break;
            } else if (trimmed.startsWith("*:")) {
                // 有些版本的 nmcli 使用 * 表示活动连接
                activeSsid = trimmed.mid(2);
                activeSsid.replace("\\:", ":");
                break;
            }
        }
        
        // 方法2: 如果方法1失败，尝试从 connection show 获取
        if (activeSsid.isEmpty()) {
            QString connOutput = executeCommandSync("nmcli", {"-t", "-f", "name,type", "connection", "show", "--active"});
            QStringList connLines = connOutput.split('\n', Qt::SkipEmptyParts);
            for (const QString &line : connLines) {
                QString trimmed = line.trimmed();
                if (trimmed.contains(":802-11-wireless") || trimmed.contains(":wifi")) {
                    QStringList parts = trimmed.split(':');
                    if (parts.size() > 0) {
                        activeSsid = parts[0];
                        activeSsid.replace("\\:", ":");
                        break;
                    }
                }
            }
        }
        
        // 方法3: 如果前两种方法都失败，从 device status 获取 WiFi 设备的连接名称
        if (activeSsid.isEmpty()) {
            QString devStatus = executeCommandSync("nmcli", {"-t", "-f", "name,type,connection", "device", "status"});
            QStringList statusLines = devStatus.split('\n', Qt::SkipEmptyParts);
            for (const QString &line : statusLines) {
                QString trimmed = line.trimmed();
                // 查找类型为 wifi 且已连接的设备 (格式: device-name:wifi:connection-name)
                if (trimmed.contains(":wifi:")) {
                    QStringList parts = trimmed.split(':');
                    if (parts.size() >= 3) {
                        QString connName = parts[2].trimmed();
                        if (!connName.isEmpty() && connName != "--") {
                            activeSsid = connName;
                            activeSsid.replace("\\:", ":");
                            break;
                        }
                    }
                }
            }
        }
        
        // 更新 SSID
        if (m_currentSsid != activeSsid) {
            m_currentSsid = activeSsid;
            emit currentSsidChanged();
            qDebug() << "Current SSID updated to:" << m_currentSsid;
        }
    }
}

void SystemManager::toggleWifi()
{
    // 1. 计算目标状态
    bool targetState = !m_wifiEnabled;
    qDebug() << "User toggled WiFi. Current state:" << m_wifiEnabled << "Target state:" << targetState;

    // 2. 执行系统命令并等待完成（使用同步方式确保状态正确）
    QProcess process;
    process.start("nmcli", {"radio", "wifi", targetState ? "on" : "off"});
    bool finished = process.waitForFinished(3000); // 等待最多3秒
    
    if (finished && process.exitCode() == 0) {
        qDebug() << "WiFi toggle command executed successfully";
    } else {
        qWarning() << "WiFi toggle command failed or timed out";
    }
    
    // 3. 验证并更新 UI 状态
    QString output = executeCommandSync("nmcli", {"radio", "wifi"});
    bool systemEnabled = (output.trimmed() == "enabled");
    
    if (m_wifiEnabled != systemEnabled) {
        m_wifiEnabled = systemEnabled;
        emit wifiEnabledChanged();
        qDebug() << "WiFi state updated to:" << m_wifiEnabled;
    }
    
    // 4. 根据状态处理后续逻辑
    if (!m_wifiEnabled) {
        // 关闭：清空数据
        m_currentSsid = "";
        emit currentSsidChanged();
        m_wifiNetworks.clear();
        emit wifiNetworksChanged();
    } else {
        // 开启：稍等片刻（等硬件就绪）后自动扫描
        QTimer::singleShot(2000, this, &SystemManager::scanWifiNetworks);
    }
}

void SystemManager::scanWifiNetworks()
{
    if (!m_wifiEnabled) return;
    qDebug() << "Scanning WiFi networks...";

    QProcess *process = new QProcess(this);
    process->start("nmcli", {"-t", "-f", "SSID", "device", "wifi", "list", "--rescan", "yes"});
    
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &SystemManager::onScanFinished);
}

void SystemManager::onScanFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (!process) return;

    if (exitCode == 0) {
        QString output = process->readAllStandardOutput();
        QStringList lines = output.split('\n', Qt::SkipEmptyParts);
        
        QSet<QString> uniqueSsids;
        for (const QString &ssid : lines) {
            QString trimmed = ssid.trimmed();
            if (!trimmed.isEmpty() && trimmed != "--" && trimmed != m_currentSsid) {
                trimmed.replace("\\:", ":");
                uniqueSsids.insert(trimmed);
            }
        }
        
        m_wifiNetworks = uniqueSsids.values();
        m_wifiNetworks.sort();
        
        emit wifiNetworksChanged();
        refreshWifiStatus(); // 刷新一下连接状态
        qDebug() << "Scan finished. Found" << m_wifiNetworks.size() << "networks.";
    }
    process->deleteLater();
}

void SystemManager::connectToWifi(const QString &ssid, const QString &password)
{
    qDebug() << "Connecting to:" << ssid;
    
    QString actualPassword = password;
    // 如果密码为空，尝试从保存的密码中获取
    if (actualPassword.isEmpty()) {
        actualPassword = getSavedPassword(ssid);
    }
    
    // 先删除旧配置
    QProcess deleteProcess;
    deleteProcess.start("nmcli", {"connection", "delete", ssid});
    deleteProcess.waitForFinished(2000);

    QProcess *process = new QProcess(this);
    QStringList args;
    args << "device" << "wifi" << "connect" << ssid;
    if (!actualPassword.isEmpty()) args << "password" << actualPassword;
    args << "name" << ssid;
    
    process->start("nmcli", args);
    
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            [this, process, ssid, password](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            // 连接成功，保存密码到已知网络
            if (!password.isEmpty()) {
                addKnownNetwork(ssid, password);
            }
            // 延迟一下再刷新状态，确保系统已识别连接
            QTimer::singleShot(500, this, [this, ssid]() {
                refreshWifiStatus();
                // 如果 refreshWifiStatus 没有获取到 SSID，直接设置
                if (m_currentSsid.isEmpty() || m_currentSsid != ssid) {
                    m_currentSsid = ssid;
                    emit currentSsidChanged();
                    qDebug() << "Current SSID set to:" << ssid;
                }
                scanWifiNetworks(); // 重新扫描以移除当前连接项
            });
            emit operationCompleted("Connected to " + ssid);
        } else {
            QString error = process->readAllStandardError().trimmed();
            if (error.isEmpty()) error = process->readAllStandardOutput().trimmed();
            qWarning() << "Connection Failed:" << error;
            emit operationFailed("Failed: " + error);
        }
        process->deleteLater();
    });
}

void SystemManager::shutdown() { QProcess::startDetached("systemctl", {"poweroff"}); }
void SystemManager::reboot() { QProcess::startDetached("systemctl", {"reboot"}); }
void SystemManager::logout() { QCoreApplication::quit(); }

QString SystemManager::executeCommandSync(const QString &program, const QStringList &arguments)
{
    QProcess process;
    process.start(program, arguments);
    process.waitForFinished(1000);
    return QString::fromUtf8(process.readAllStandardOutput());
}

QString SystemManager::getSavedPassword(const QString &ssid)
{
    return m_savedPasswords.value(ssid, "");
}

void SystemManager::launchApp(const QString &command)
{
    if (command.isEmpty()) return;

    QProcess *process = new QProcess(this);

    // 设置环境变量，保证 X server 可用
    qputenv("DISPLAY", QByteArray(":0"));
    qputenv("QT_QPA_PLATFORM", QByteArray("xcb"));

    QString program;
    QStringList arguments;

    // 判断命令类型
    if (command.endsWith(".py")) {
        // Python 脚本
        program = "/usr/bin/python";        // 可改为 /usr/bin/python
        arguments << command;
    } else if (command.endsWith(".sh")) {
        // Shell 脚本
        program = "/bin/sh";
        arguments << command;
    } else {
        // 可执行二进制
        program = command;
    }

    process->start(program, arguments);

    if (!process->waitForStarted(3000)) {
        qWarning() << "无法启动应用:" << command;
    } else {
        qDebug() << "应用已启动:" << command;
    }
}

// 【新增】读取文件实现
QString SystemManager::readFile(const QString &filePath) {
    QFile file(filePath);
    
    // 如果文件不存在，这是正常情况，不打印错误
    if (!file.exists()) {
        qDebug() << "文件不存在（这是正常的）:" << filePath;
        return "";
    }
    
    // 如果文件存在但打不开，才打印警告
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "无法读取文件:" << filePath << "错误:" << file.errorString();
        return "";
    }

    QTextStream in(&file);

    // --- 修复开始 ---
    // Qt 6 默认使用 UTF-8，setCodec 已移除
    // 使用宏来自动判断 Qt 版本
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    in.setCodec("UTF-8"); 
#else
    in.setEncoding(QStringConverter::Utf8); 
#endif
    // --- 修复结束 ---

    QString content = in.readAll();
    file.close();
    
    qDebug() << "成功读取文件，长度:" << content.length();
    return content;
}

// 【新增】读取应用配置文件
QString SystemManager::readAppsConfigFile() {
    QString filePath = AppConfig::getAppsConfigFile();
    qDebug() << "Reading apps config file:" << filePath;
    return readFile(filePath);
}

void SystemManager::loadKnownNetworks()
{
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir dir;
    if (!dir.exists(configPath)) {
        dir.mkpath(configPath);
    }
    
    QString filePath = configPath + "/known_wifi.json";
    QFile file(filePath);
    
    if (!file.exists()) {
        qDebug() << "Known WiFi file does not exist, starting fresh";
        m_knownNetworks.clear();
        m_savedPasswords.clear();
        return;
    }
    
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open known WiFi file for reading";
        return;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "Invalid JSON in known WiFi file";
        return;
    }
    
    QJsonObject root = doc.object();
    QJsonArray networks = root["networks"].toArray();
    
    m_knownNetworks.clear();
    m_savedPasswords.clear();
    
    for (const QJsonValue &value : networks) {
        QJsonObject network = value.toObject();
        QString ssid = network["ssid"].toString();
        QString password = network["password"].toString();
        
        if (!ssid.isEmpty()) {
            m_knownNetworks.append(ssid);
            if (!password.isEmpty()) {
                m_savedPasswords[ssid] = password;
            }
        }
    }
    
    emit knownNetworksChanged();
    qDebug() << "Loaded" << m_knownNetworks.size() << "known networks";
}

void SystemManager::saveKnownNetworks()
{
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir dir;
    if (!dir.exists(configPath)) {
        dir.mkpath(configPath);
    }
    
    QString filePath = configPath + "/known_wifi.json";
    QFile file(filePath);
    
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to open known WiFi file for writing";
        return;
    }
    
    QJsonObject root;
    QJsonArray networks;
    
    for (const QString &ssid : m_knownNetworks) {
        QJsonObject network;
        network["ssid"] = ssid;
        network["password"] = m_savedPasswords.value(ssid, "");
        networks.append(network);
    }
    
    root["networks"] = networks;
    
    QJsonDocument doc(root);
    file.write(doc.toJson());
    file.close();
    
    qDebug() << "Saved" << m_knownNetworks.size() << "known networks";
}

void SystemManager::addKnownNetwork(const QString &ssid, const QString &password)
{
    if (ssid.isEmpty()) return;
    
    // 如果不在已知网络中，添加它
    if (!m_knownNetworks.contains(ssid)) {
        m_knownNetworks.append(ssid);
        emit knownNetworksChanged();
    }
    
    // 保存密码
    if (!password.isEmpty()) {
        m_savedPasswords[ssid] = password;
    }
    
    // 保存到文件
    saveKnownNetworks();
}

void SystemManager::refreshInputMethod()
{
    // 【重要】这个函数只读取当前输入法状态并更新显示
    // 不会触发任何自动切换操作，确保用户手动切换后不会被覆盖
    qDebug() << "refreshInputMethod: Reading current input method status (read-only)";
    
#ifdef Q_OS_MACOS
    // macOS: 尝试使用 im-select 工具（如果已安装）
    QProcess imSelectProcess;
    imSelectProcess.start("im-select");
    imSelectProcess.waitForFinished(1000);
    
    if (imSelectProcess.exitCode() == 0) {
        QString output = QString::fromUtf8(imSelectProcess.readAllStandardOutput()).trimmed();
        QString newMethod = (output.contains("com.apple.inputmethod") && 
                            (output.contains("SCIM") || output.contains("Pinyin") || 
                             output.contains("Wubi") || output.contains("Chinese"))) ? "中文" : "English";
        if (m_currentInputMethod != newMethod) {
            m_currentInputMethod = newMethod;
            emit currentInputMethodChanged();
        }
        return;
    }
    
    // 如果 im-select 不可用，使用 AppleScript（需要辅助功能权限）
    QString script = R"(
        tell application "System Events"
            tell process "SystemUIServer"
                try
                    set frontmost to true
                    tell (menu bar item 1 of menu bar 1 whose description is "text input")
                        set currentInput to value of attribute "AXTitle"
                    end tell
                    return currentInput
                on error
                    return "English"
                end try
            end tell
        end tell
    )";
    
    QProcess process;
    process.start("osascript", {"-e", script});
    process.waitForFinished(2000);
    
    QString output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    
    // 判断是否为中文输入法（常见的中文输入法名称包含中文或特定关键词）
    QString newMethod = "English";
    if (output.contains("中文") || output.contains("Chinese") || 
        output.contains("拼音") || output.contains("Pinyin") ||
        output.contains("五笔") || output.contains("Wubi") ||
        output.contains("简体") || output.contains("繁体") ||
        output.contains("SCIM") || output.contains("Sogou")) {
        newMethod = "中文";
    }
    
    if (m_currentInputMethod != newMethod) {
        m_currentInputMethod = newMethod;
        emit currentInputMethodChanged();
    }
#elif defined(Q_OS_LINUX)
    // Linux: 尝试使用 fcitx5、fcitx 或 ibus
    QString output;
    
    // 优先尝试 fcitx5 (Arch Linux 默认)
    QProcess fcitx5CheckProcess;
    fcitx5CheckProcess.start("which", {"fcitx5-remote"});
    fcitx5CheckProcess.waitForFinished(500);
    
    if (fcitx5CheckProcess.exitCode() == 0) {
        // 检查 fcitx5 是否在运行
        QProcess fcitx5StatusProcess;
        fcitx5StatusProcess.start("fcitx5-remote", {"-c"});
        fcitx5StatusProcess.waitForFinished(500);
        
        if (fcitx5StatusProcess.exitCode() == 0) {
            // fcitx5 正在运行，尝试获取输入法名称
            QString name;
            
            // 方法1: 使用 fcitx5-remote -n
            QProcess fcitx5Process;
            fcitx5Process.start("fcitx5-remote", {"-n"});
            fcitx5Process.waitForFinished(1000);
            
            if (fcitx5Process.exitCode() == 0) {
                name = QString::fromUtf8(fcitx5Process.readAllStandardOutput()).trimmed();
                qDebug() << "Fcitx5-remote -n output:" << name;
            }
            
            // 方法2: 如果 -n 返回空，尝试使用 D-Bus
            if (name.isEmpty()) {
                QProcess dbusProcess;
                dbusProcess.start("qdbus", {"org.fcitx.Fcitx5", "/controller", 
                                          "org.fcitx.Fcitx.Controller1.CurrentInputMethod"});
                dbusProcess.waitForFinished(1000);
                
                if (dbusProcess.exitCode() == 0) {
                    name = QString::fromUtf8(dbusProcess.readAllStandardOutput()).trimmed();
                    qDebug() << "D-Bus query output:" << name;
                }
            }
            
            // 方法3: 如果还是空，尝试使用 fcitx5-remote -l 列出所有输入法（仅用于调试）
            // 注意：-l 返回的列表顺序不一定代表当前激活的输入法，所以不能用来推断
            if (name.isEmpty()) {
                QProcess fcitx5ListProcess;
                fcitx5ListProcess.start("fcitx5-remote", {"-l"});
                fcitx5ListProcess.waitForFinished(500);
                if (fcitx5ListProcess.exitCode() == 0) {
                    QString listOutput = QString::fromUtf8(fcitx5ListProcess.readAllStandardOutput());
                    qDebug() << "Fcitx5 input methods list (for debug only):" << listOutput;
                    // 注意：不能使用列表的第一个来推断当前输入法，因为顺序不确定
                }
            }
            
            // 如果无法获取名称，保持当前状态不变，避免误判
            if (name.isEmpty()) {
                qDebug() << "Cannot detect input method name via -n or D-Bus";
                qDebug() << "Keeping current state to avoid misjudgment:" << m_currentInputMethod;
                // 直接返回，不更新状态，避免误判导致自动切换
                return;
            }
            
            // 判断是否为中文输入法
            QString newMethod = "English";
            
            if (!name.isEmpty()) {
                QString nameLower = name.toLower();
                qDebug() << "Analyzing input method name:" << name << "(lowercase:" << nameLower << ")";
                
                // 检查常见的中文输入法标识（扩展关键词列表）
                bool isChinese = (name.contains("中文") || name.contains("Chinese") || 
                                 name.contains("拼音") || name.contains("Pinyin") ||
                                 name.contains("pinyin", Qt::CaseInsensitive) ||
                                 name.contains("汉语") || name.contains("han") ||
                                 name.contains("mozc", Qt::CaseInsensitive) ||
                                 name.contains("rime", Qt::CaseInsensitive) ||
                                 name.contains("libpinyin", Qt::CaseInsensitive) ||
                                 nameLower.contains("chinese") ||
                                 nameLower.contains("pinyin") ||
                                 nameLower.contains("han") ||
                                 nameLower.contains("zh") ||
                                 name == "pinyin" || name == "libpinyin" || name == "rime");
                
                bool isEnglish = (nameLower.contains("keyboard") || 
                                 nameLower.contains("us") || 
                                 nameLower.contains("english") ||
                                 nameLower.contains("en"));
                
                if (isChinese) {
                    newMethod = "中文";
                    qDebug() << "✓ Detected Chinese input method:" << name;
                } else if (isEnglish) {
                    newMethod = "English";
                    qDebug() << "✓ Detected English input method:" << name;
                } else {
                    // 如果无法确定类型，但名称不为空，可能是未知的输入法
                    // 【关键修复】保守处理：保持当前状态，避免误判导致自动切换
                    qDebug() << "⚠ Cannot determine input method type from name:" << name;
                    qDebug() << "  Keeping current state to avoid misjudgment:" << m_currentInputMethod;
                    return;
                }
            } else {
                // 如果无法获取名称，检查 fcitx5 是否在运行
                // 如果运行但无法获取名称，保持当前状态，避免错误更新
                qDebug() << "⚠ Cannot detect input method name, keeping current state:" << m_currentInputMethod;
                return;
            }
            
            // 【关键修复】只有当检测到的状态与当前状态不同时才更新
            // 这确保用户手动切换后，状态能正确反映
            if (m_currentInputMethod != newMethod) {
                qDebug() << "🔄 Input method changed from" << m_currentInputMethod << "to" << newMethod;
                m_currentInputMethod = newMethod;
                emit currentInputMethodChanged();
            } else {
                qDebug() << "✓ Input method unchanged:" << m_currentInputMethod;
            }
            return;
        } else {
            qDebug() << "Fcitx5 is not running or not accessible";
        }
    }
    
    // 尝试 fcitx (旧版本)
    QProcess fcitxProcess;
    fcitxProcess.start("fcitx-remote", {"-n"});
    fcitxProcess.waitForFinished(1000);
    if (fcitxProcess.exitCode() == 0) {
        QString name = QString::fromUtf8(fcitxProcess.readAllStandardOutput()).trimmed();
        QString newMethod = (name.contains("中文") || name.contains("Chinese") || 
                            name.contains("拼音") || name.contains("Pinyin")) ? "中文" : "English";
        if (m_currentInputMethod != newMethod) {
            m_currentInputMethod = newMethod;
            emit currentInputMethodChanged();
        }
        return;
    }
    
    // 尝试 ibus
    QProcess ibusProcess;
    ibusProcess.start("ibus", {"engine"});
    ibusProcess.waitForFinished(1000);
    if (ibusProcess.exitCode() == 0) {
        QString engine = QString::fromUtf8(ibusProcess.readAllStandardOutput()).trimmed();
        // 更准确地判断是否为中文输入法
        bool isChinese = engine.contains("pinyin", Qt::CaseInsensitive) || 
                        engine.contains("zh", Qt::CaseInsensitive) ||
                        engine.contains("rime", Qt::CaseInsensitive) ||
                        engine.contains("chinese", Qt::CaseInsensitive);
        QString newMethod = isChinese ? "中文" : "English";
        if (m_currentInputMethod != newMethod) {
            m_currentInputMethod = newMethod;
            emit currentInputMethodChanged();
        }
        return;
    }
#else
    // 其他系统，默认英文
    if (m_currentInputMethod != "English") {
        m_currentInputMethod = "English";
        emit currentInputMethodChanged();
    }
#endif
}

void SystemManager::switchInputMethod()
{
#ifdef Q_OS_MACOS
    // macOS: 优先尝试使用 im-select 工具
    QProcess imSelectProcess;
    imSelectProcess.start("which", {"im-select"});
    imSelectProcess.waitForFinished(500);
    
    if (imSelectProcess.exitCode() == 0) {
        // 如果 im-select 可用，切换输入法
        QString currentMethod = m_currentInputMethod;
        if (currentMethod == "中文") {
            QProcess::startDetached("im-select", {"com.apple.keylayout.ABC"});
        } else {
            // 尝试切换到中文输入法（常见的中文输入法ID）
            QProcess::startDetached("im-select", {"com.apple.inputmethod.SCIM.ITABC"});
        }
        // 不再自动刷新，避免干扰用户手动切换
        return;
    }
    
    // 如果 im-select 不可用，使用 AppleScript 发送快捷键
    QString script = R"(
        tell application "System Events"
            key code 49 using {command down}
        end tell
    )";
    
    QProcess::startDetached("osascript", {"-e", script});
    
    // 不再自动刷新，避免干扰用户手动切换
#elif defined(Q_OS_LINUX)
    // Linux: 使用 fcitx5、fcitx 或 ibus 切换
    // 优先尝试 fcitx5
    QProcess fcitx5Process;
    fcitx5Process.start("fcitx5-remote", {"-t"});
    fcitx5Process.waitForFinished(500);
    
    if (fcitx5Process.exitCode() == 0) {
        // 不再自动刷新，避免干扰用户手动切换
        return;
    }
    
    // 尝试 fcitx
    QProcess fcitxProcess;
    fcitxProcess.start("fcitx-remote", {"-t"});
    fcitxProcess.waitForFinished(500);
    
    if (fcitxProcess.exitCode() == 0) {
        // 不再自动刷新，避免干扰用户手动切换
        return;
    }
    
    // 如果 fcitx5 和 fcitx 都失败，尝试 ibus
    QProcess ibusProcess;
    ibusProcess.start("ibus", {"engine"});
    ibusProcess.waitForFinished(500);
    if (ibusProcess.exitCode() == 0) {
        QString currentEngine = QString::fromUtf8(ibusProcess.readAllStandardOutput()).trimmed();
        // 切换到下一个输入法（简单实现：如果当前是中文，切换到英文，反之亦然）
        if (currentEngine.contains("pinyin") || currentEngine.contains("zh")) {
            QProcess::startDetached("ibus", {"engine", "xkb:us::eng"});
        } else {
            QProcess::startDetached("ibus", {"engine", "pinyin"});
        }
    }
    
    // 不再自动刷新，避免干扰用户手动切换
#else
    // 其他系统：简单切换显示状态（实际切换需要系统支持）
    m_currentInputMethod = (m_currentInputMethod == "中文") ? "English" : "中文";
    emit currentInputMethodChanged();
#endif
}

void SystemManager::setInputMethod(const QString &method)
{
    if (method != "中文" && method != "English") {
        qWarning() << "Invalid input method:" << method;
        return;
    }
    
    qDebug() << "setInputMethod called with:" << method;
    qDebug() << "Current internal state:" << m_currentInputMethod;
    qDebug() << "Executing switch command to ensure system state matches target...";
    
    // 移除早期返回检查，总是执行切换命令
    // 这样可以确保系统实际状态与目标一致，即使内部状态已经匹配
    
#ifdef Q_OS_MACOS
    // macOS: 优先尝试使用 im-select 工具
    QProcess imSelectProcess;
    imSelectProcess.start("which", {"im-select"});
    imSelectProcess.waitForFinished(500);
    
    if (imSelectProcess.exitCode() == 0) {
        // 如果 im-select 可用，设置输入法
        if (method == "中文") {
            // 尝试切换到中文输入法（常见的中文输入法ID）
            // 先尝试系统自带的中文输入法
            QProcess::startDetached("im-select", {"com.apple.inputmethod.SCIM.ITABC"});
        } else {
            QProcess::startDetached("im-select", {"com.apple.keylayout.ABC"});
        }
        // 直接更新显示状态，不再自动刷新
        m_currentInputMethod = method;
        emit currentInputMethodChanged();
        return;
    }
    
    // 如果 im-select 不可用，使用 AppleScript 发送快捷键切换输入法
    qDebug() << "im-select not available, using AppleScript to switch input method";
    
    // 使用 AppleScript 发送 Command+Space 快捷键来切换输入法
    QString script = R"(
        tell application "System Events"
            key code 49 using {command down}
        end tell
    )";
    
    QProcess *process = new QProcess(this);
    process->start("osascript", {"-e", script});
    
    // 等待命令执行完成
    bool finished = process->waitForFinished(3000);
    if (finished) {
        if (process->exitCode() == 0) {
            qDebug() << "AppleScript command executed successfully";
        } else {
            QString error = QString::fromUtf8(process->readAllStandardError());
            QString output = QString::fromUtf8(process->readAllStandardOutput());
            qWarning() << "AppleScript failed. Exit code:" << process->exitCode();
            qWarning() << "Error output:" << error;
            qWarning() << "Standard output:" << output;
            qWarning() << "Note: macOS may require Accessibility permissions for this to work.";
        }
    } else {
        qWarning() << "AppleScript command timed out";
    }
    process->deleteLater();
    
    // 不再自动刷新和重试，避免干扰用户手动切换
    // 直接更新显示状态
    m_currentInputMethod = method;
    emit currentInputMethodChanged();
#elif defined(Q_OS_LINUX)
    // =========================================================
    // Linux Fcitx5 修复版逻辑
    // =========================================================

    qDebug() << "Linux: Requesting switch input method to:" << method;

    // 1. 确定目标输入法的内部名称
    // 这些名称来自 ~/.config/fcitx5/profile
    // 如果你的配置里中文叫 "rime" 或 "libpinyin"，请修改这里
    QString targetInternalName;
    
    if (method == "中文") {
        targetInternalName = "pinyin"; 
    } else {
        targetInternalName = "keyboard-us";
    }

    qDebug() << "Target internal name:" << targetInternalName;

    // 2. 直接执行切换命令 (-s)
    // 这一步不需要循环查找，直接告诉 fcitx5 "我要用这个"
    QProcess process;
    process.start("fcitx5-remote", {"-s", targetInternalName});
    process.waitForFinished(1000);

    // 3. 检查结果
    if (process.exitCode() == 0) {
        qDebug() << "Switch command executed successfully.";
        
        // 【关键修复】直接更新状态
        // 不在这里做自动切换，只更新显示状态
        m_currentInputMethod = method;
        emit currentInputMethodChanged();
        qDebug() << "Input method state updated to:" << method;
        
        // 不再自动刷新，避免干扰用户手动切换
        
    } else {
        QString error = QString::fromUtf8(process.readAllStandardError());
        qWarning() << "Failed to switch input method.";
        qWarning() << "Error:" << error;
        
        // 如果失败，通常是因为 fcitx5 没启动
        // 尝试自动启动它 (作为最后手段)
        QProcess::startDetached("fcitx5", {"-d"});
    }

#endif
}

void SystemManager::openInputMethodConfig()
{
#ifdef Q_OS_LINUX
    qDebug() << "Opening input method configuration tool...";
    
    // 优先尝试 fcitx5-configtool
    QProcess fcitx5ConfigProcess;
    fcitx5ConfigProcess.start("which", {"fcitx5-configtool"});
    fcitx5ConfigProcess.waitForFinished(500);
    
    if (fcitx5ConfigProcess.exitCode() == 0) {
        qDebug() << "Launching fcitx5-configtool";
        bool started = QProcess::startDetached("fcitx5-configtool");
        if (!started) {
            QString errorMsg = "Failed to launch fcitx5-configtool. Please check if it is installed.";
            qWarning() << errorMsg;
            emit inputMethodError(errorMsg);
        }
        return;
    }
    
    // 尝试 fcitx-configtool (旧版本)
    QProcess fcitxConfigProcess;
    fcitxConfigProcess.start("which", {"fcitx-configtool"});
    fcitxConfigProcess.waitForFinished(500);
    
    if (fcitxConfigProcess.exitCode() == 0) {
        qDebug() << "Launching fcitx-configtool";
        bool started = QProcess::startDetached("fcitx-configtool");
        if (!started) {
            QString errorMsg = "Failed to launch fcitx-configtool. Please check if it is installed.";
            qWarning() << errorMsg;
            emit inputMethodError(errorMsg);
        }
        return;
    }
    
    // 尝试 ibus-setup
    QProcess ibusSetupProcess;
    ibusSetupProcess.start("which", {"ibus-setup"});
    ibusSetupProcess.waitForFinished(500);
    
    if (ibusSetupProcess.exitCode() == 0) {
        qDebug() << "Launching ibus-setup";
        bool started = QProcess::startDetached("ibus-setup");
        if (!started) {
            QString errorMsg = "Failed to launch ibus-setup. Please check if it is installed.";
            qWarning() << errorMsg;
            emit inputMethodError(errorMsg);
        }
        return;
    }
    
    QString errorMsg = "No input method configuration tool found!\n\n"
                       "Please install one of:\n"
                       "- fcitx5-configtool (for fcitx5)\n"
                       "- fcitx-configtool (for fcitx)\n"
                       "- ibus-setup (for ibus)";
    qWarning() << errorMsg;
    emit inputMethodError(errorMsg);
#else
    QString errorMsg = "Input method configuration is only available on Linux.";
    qWarning() << errorMsg;
    emit inputMethodError(errorMsg);
#endif
}