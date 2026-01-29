#ifndef APPMANAGER_H
#define APPMANAGER_H

#include <QObject>
#include <QString>

class AppManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isLoggedIn READ isLoggedIn NOTIFY isLoggedInChanged)
    Q_PROPERTY(QString currentPage READ currentPage NOTIFY currentPageChanged)
    
public:
    explicit AppManager(QObject *parent = nullptr);
    
    bool isLoggedIn() const { return m_isLoggedIn; }
    QString currentPage() const { return m_currentPage; }
    
public slots:
    // 【修改】增加 userInfoJson 参数，用于保存登录返回的完整数据
    Q_INVOKABLE void login(const QString &username, const QString &token, const QString &userInfoJson);
    

    void logout();
    void navigateTo(const QString &page);
    
signals:
    void isLoggedInChanged();
    void currentPageChanged();
    void loginFailed(const QString &error);
    void loginSuccess();
    
private:
    bool m_isLoggedIn;
    QString m_currentPage;
    
    bool validateCredentials(const QString &username, const QString &password);
};

#endif // APPMANAGER_H



