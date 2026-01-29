#include "AppManager.h"
#include "AppConfig.h" // 【新增】引入配置头文件以获取路径
#include <QDebug>
#include <QFile>       // 【新增】用于文件操作
#include <QTextStream> // 【新增】用于文本流写入

AppManager::AppManager(QObject *parent)
    : QObject(parent)
    , m_isLoggedIn(false)
    , m_currentPage("login")
{
}

// 【修改】实现保存逻辑
void AppManager::login(const QString &username, const QString &token, const QString &userInfoJson)
{
    // 1. 获取保存路径
    // 由于 get methods 现在是非静态的，我们实例化一个临时的 AppConfig 对象来获取配置
    // 或者如果在 main.cpp 中注册了单例，也可以通过其他方式获取，这里直接实例化最简单
    AppConfig config; 
    QString savePath = config.getUserInfoSavePath();

    // 2. 保存文件逻辑
    if (!userInfoJson.isEmpty()) {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << userInfoJson;
            file.close();
            qInfo() << "AppManager: User info saved to" << savePath;
        } else {
            qWarning() << "AppManager: Failed to save user info to" << savePath;
        }
    }

    // 3. 切换登录状态
    m_isLoggedIn = true;
    m_currentPage = "home";
    
    qDebug() << "AppManager: User set to logged in ->" << username;

    emit isLoggedInChanged();
    emit currentPageChanged();
    emit loginSuccess();
}

void AppManager::logout()
{
    // 1. 清除本地保存的用户信息文件
    AppConfig config;
    QString savePath = config.getUserInfoSavePath();
    QFile file(savePath);
    if (file.exists()) {
        if (file.remove()) {
            qInfo() << "AppManager: User info file deleted:" << savePath;
        } else {
            qWarning() << "AppManager: Failed to delete user info file:" << savePath;
        }
    } else {
        qInfo() << "AppManager: No user info file to delete.";
    }

    // 2. 更新状态
    m_isLoggedIn = false;
    m_currentPage = "login";
    
    emit isLoggedInChanged();
    emit currentPageChanged();
    qDebug() << "User logged out";
}

void AppManager::navigateTo(const QString &page)
{
    if (m_currentPage != page) {
        m_currentPage = page;
        emit currentPageChanged();
    }
}

bool AppManager::validateCredentials(const QString &username, const QString &password)
{
    // Simple validation - in production, this should check against a database or authentication service
    // For demo purposes, accept any non-empty username/password
    return !username.isEmpty() && !password.isEmpty();
}

