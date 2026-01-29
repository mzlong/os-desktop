#include "SystemUtils.h"
#include <QDebug>

static QString variantMapToString(const QVariantMap &map)
{
    QStringList list;
    for (auto it = map.begin(); it != map.end(); ++it) {
        list << QString("%1=%2").arg(it.key(), it.value().toString());
    }
    return list.join(", ");
}

SystemUtils::SystemUtils(QObject *parent) : QObject(parent), m_loadingCount(0)
{
    m_networkManager = new QNetworkAccessManager(this);
    connect(m_networkManager, &QNetworkAccessManager::finished, this, &SystemUtils::onReplyFinished);

    // 【新增】初始化文件监视器
    m_fileWatcher = new QFileSystemWatcher(this);
    connect(m_fileWatcher, &QFileSystemWatcher::directoryChanged, this, &SystemUtils::onDirectoryChanged);
}

// ... (文件操作部分的实现保持不变) ...

bool SystemUtils::ensureDir(const QString &path)
{
    QDir dir(path);
    if (dir.exists()) return true;


    bool ok = dir.mkpath(".");
    qInfo() << "utils ensureDir " << path << " => " << ok;
    return ok;
}



QString SystemUtils::getAppDataPath()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/AIOS_Data";
    QDir dir(path);
    if (!dir.exists()) dir.mkpath(".");
    return path;
}

QString SystemUtils::readTextFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "readTextFile failed: " << path;
        return "";
    }
    return QString::fromUtf8(file.readAll());
}


bool SystemUtils::saveFile(const QString &fileName, const QString &content, bool append)
{
    QString fullPath = fileName.contains("/") ? fileName : getAppDataPath() + "/" + fileName;
    QFile file(fullPath);
    QIODevice::OpenMode mode = QIODevice::WriteOnly | QIODevice::Text;
    if (append) mode |= QIODevice::Append;

    if (!file.open(mode)) {
        emit errorOccurred("Cannot open file for writing: " + fullPath);
        return false;
    }
    QTextStream out(&file);
    out << content;
    file.close();
    return true;
}

QString SystemUtils::readFile(const QString &fileName)
{
    QString fullPath = fileName.contains("/") ? fileName : getAppDataPath() + "/" + fileName;
    QFile file(fullPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Cannot open file for reading:" << fullPath;
        return QString();
    }
    QTextStream in(&file);
    return in.readAll();
}

// 【新增】实现列出文件方法
QStringList SystemUtils::listFiles(const QString &path, const QStringList &filters)
{
    QDir dir(path);
    if (!dir.exists()) {
        qWarning() << "listFiles: directory does not exist:" << path;
        return QStringList();
    }
    
    return dir.entryList(filters, QDir::Files | QDir::NoDotAndDotDot);
}

// 【新增】启动监控实现
void SystemUtils::startFileWatcher(const QString &path)
{
    if (path.isEmpty()) return;

    // 确保目录存在
    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // 添加监控路径 (addPath 会自动处理重复添加)
    if (m_fileWatcher->addPath(path)) {
        qInfo() << "👀 Started watching directory:" << path;
    } else {
        // 如果已经存在或添加失败
        // qInfo() << "Directory already watched or failed to add:" << path;
    }
}

// 【新增】响应目录变化
void SystemUtils::onDirectoryChanged(const QString &path)
{
    qInfo() << "📂 Directory changed:" << path;
    emit dirContentChanged(path);
}

// --- 网络请求实现 (修改部分) ---

void SystemUtils::addHeaders(QNetworkRequest &request, const QVariantMap &headers)
{
    for (auto it = headers.begin(); it != headers.end(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toString().toUtf8());
    }
}

// 【新增】处理 Loading 计数
void SystemUtils::updateLoading(bool start)
{
    if (start) {
        m_loadingCount++;
    } else {
        m_loadingCount--;
        if (m_loadingCount < 0) m_loadingCount = 0;
    }
    
    // 发送信号通知 UI
    emit isLoadingChanged();
}

void SystemUtils::httpGet(const QString &url, const QVariantMap &headers, const QVariant &requestId, bool hasLoading)
{
    qInfo().noquote() << "➡️ [HTTP GET] URL:" << url << "| ID:" << requestId.toString();
    if (!headers.isEmpty()) {
        qInfo().noquote() << "   Headers:" << headers;
    }

    QNetworkRequest request((QUrl(url)));
    // ... (Header 设置逻辑保持不变) ...
    if (!headers.contains("User-Agent")) {
        request.setHeader(QNetworkRequest::UserAgentHeader, "AIOS-SystemUtils/1.0");
    }
    addHeaders(request, headers);
    
    // 【修改】如果有 loading，增加计数
    if (hasLoading) {
        updateLoading(true);
    }
    
    QNetworkReply *reply = m_networkManager->get(request);
    
    if (requestId.isValid()) reply->setProperty("requestId", requestId);
    // 【关键】将 hasLoading 标记绑定到 reply 对象上，以便回调时判断是否需要减少计数
    reply->setProperty("hasLoading", hasLoading);
}


void SystemUtils::httpPost(const QString &url, const QVariantMap &data, const QVariantMap &headers, const QVariant &requestId, bool hasLoading)
{
    QNetworkRequest request((QUrl(url)));
    // ... (Header 设置逻辑保持不变) ...
    if (!headers.contains("Content-Type")) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    }
    addHeaders(request, headers);

    QJsonDocument doc = QJsonDocument::fromVariant(data);
    QByteArray jsonData = doc.toJson();

    qInfo().noquote() << "➡️ [HTTP POST] URL:" << url << "| ID:" << requestId.toString();
    if (!headers.isEmpty()) {
        qInfo().noquote() << "   Headers:" << headers;
    }

    // 【修改】如果有 loading，增加计数
    if (hasLoading) {
        updateLoading(true);
    }

    QNetworkReply *reply = m_networkManager->post(request, jsonData);
    
    if (requestId.isValid()) reply->setProperty("requestId", requestId);
    // 【关键】绑定标记
    reply->setProperty("hasLoading", hasLoading);
}

void SystemUtils::showNotification(int type, const QString &title, const QString &message, int duration)
{
    qInfo() << "🔔 Notification [" << type << "]:" << title << "-" << message;
    emit notificationRequested(type, title, message, duration);
}


void SystemUtils::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->property("hasLoading").toBool()) {
        updateLoading(false);
    }

    QVariant requestId = reply->property("requestId");
    // 获取 HTTP 状态码
    int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QString url = reply->url().toString();

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray responseData = reply->readAll();
        QString responseStr = QString::fromUtf8(responseData);
        
        // 【新增】打印成功响应日志
        qInfo().noquote() << "⬅️ [HTTP RESP] [" << statusCode << "] Success | ID:" << requestId.toString();
        // 如果响应内容太长（比如下载文件），可以限制打印长度，这里默认打印全部
        if (responseStr.length() > 2000) {
             qInfo().noquote() << "   Body (Truncated):" << responseStr.left(2000) << "...";
        } else {
             qInfo().noquote() << "   Body:" << responseStr;
        }

        emit requestFinished(true, responseStr, requestId);
    } else {
        // 【新增】打印错误响应日志
        qWarning().noquote() << "⬅️ [HTTP RESP] [" << statusCode << "] Failed | ID:" << requestId.toString();
        qWarning().noquote() << "   Error:" << reply->errorString();
        
        emit requestFinished(false, reply->errorString(), requestId);
    }
}