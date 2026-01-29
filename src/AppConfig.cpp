#include "AppConfig.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDebug>

// 静态成员变量初始化
QString AppConfig::s_userConfigDir;
bool AppConfig::s_userConfigDirInitialized = false;

// 常量定义
const QString AppConfig::SYSTEM_SHARE_DIR = "/usr/share/intaios";
// const QString AppConfig::SYSTEM_SHARE_DIR = "/Users/leo/Documents/aios/os-desktop/mock";


const QString AppConfig::NOTIFICATION_UNREAD_FILE = "noread_tips.json";
const QString AppConfig::NOTIFICATION_READ_FILE = "read_tips.json";
const QString AppConfig::APPS_CONFIG_FILE = "intaios_apps.json";

// 【新增】构造函数实现
AppConfig::AppConfig(QObject *parent) : QObject(parent)
{
}

void AppConfig::initializeUserConfigDir()
{
    if (!s_userConfigDirInitialized) {
        s_userConfigDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        s_userConfigDirInitialized = true;
        qDebug() << "User config directory initialized:" << s_userConfigDir;
    }
}

QString AppConfig::getSystemShareDir()
{
    QByteArray envVar = qgetenv("OS_SYSTEM_SHARE_PATH");
    
    if (!envVar.isEmpty()) {
        QString path = QString::fromUtf8(envVar);
        qInfo() << "Using User Info Path from Environment:" << path;
        return path;
    }
    
    return SYSTEM_SHARE_DIR;
}

QString AppConfig::getNotificationUnreadFile()
{
    QString baseDir = getSystemShareDir();
    QString filePath = baseDir + "/" + NOTIFICATION_UNREAD_FILE;
    
    // 确保目录存在
    QDir dir(baseDir);
    if (!dir.exists()) {
        dir.mkpath(baseDir);
    }
    
    return filePath;
}

QString AppConfig::getNotificationReadFile()
{
    QString baseDir = getSystemShareDir();
    QString filePath = baseDir + "/" + NOTIFICATION_READ_FILE;
    
    // 确保目录存在
    QDir dir(baseDir);
    if (!dir.exists()) {
        dir.mkpath(baseDir);
    }
    
    return filePath;
}

QString AppConfig::getAppsConfigFile()
{
    QString baseDir = getSystemShareDir();
    QString filePath = baseDir + "/" + APPS_CONFIG_FILE;
    
    // 确保目录存在
    QDir dir(baseDir);
    if (!dir.exists()) {
        dir.mkpath(baseDir);
    }
    
    return filePath;
}


// =========================================================
// 获取 API Base URL (非静态成员函数)
// =========================================================
QString AppConfig::getApiBaseUrl()
{
    QByteArray envVar = qgetenv("OS_API_BASE_URL");
    
    if (!envVar.isEmpty()) {
        QString url = QString::fromUtf8(envVar);
        qInfo() << "Using API Base URL from Environment:" << url;
        return url;
    }
    
    return "https://sit-api.int-os.com/api/v1";
}

// =========================================================
// 获取用户信息保存路径 (非静态成员函数)
// =========================================================
QString AppConfig::getUserInfoSavePath()
{
    QByteArray envVar = qgetenv("OS_USER_DATA_FILE");
    
    if (!envVar.isEmpty()) {
        QString path = QString::fromUtf8(envVar);
        qInfo() << "Using User Info Path from Environment:" << path;
        return path;
    }
    
    return "/tmp/userinfo.json";
}

QString AppConfig::getSystemAppsDir()
{
    QByteArray envVar = qgetenv("OS_SYSTEM_APPS_PATH");
    
    if (!envVar.isEmpty()) {
        QString path = QString::fromUtf8(envVar);
        qInfo() << "Using User Info Path from Environment:" << path;
        return path;
    }
    
    return "/usr/share/intaios/apps";
}
