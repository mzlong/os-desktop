import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts 

Page {
    id: homePage
    
    // 背景透明
    background: Rectangle { color: "transparent" }

    property string appListStr: "" // 标题用的字符串

    property string userInfoSavePath: appConfig.getUserInfoSavePath()

    ListModel { id: appsModel }

    // --- 【修改】新的加载函数 ---
    function loadAppsConfig() {
        console.log("开始加载 App 配置...");
        
        // 1. 获取 App Config 实例 (假设已注入且名为 appConfig)
        // 通过 AppConfig 获取 apps 目录路径
        // 注意：这里我们假设 AppConfig 有一个方法可以获取 apps 目录，或者我们通过拼凑路径
        // 根据需求描述：/usr/share/intaios/apps/
        // 我们可以复用 appConfig.getSystemShareDir() + "/apps"
        
        var appsDir = appConfig.getSystemAppsDir()
        console.info("扫描 App 目录:", appsDir)
        
        // 1. 【新增】启动监控 (多次调用无副作用)
        systemUtils.startFileWatcher(appsDir)

        // 2. 使用 SystemUtils 列出目录下的所有 .json 文件
        // SystemUtils 需要新增一个 listFiles 方法，或者我们在 loadAppsConfig 逻辑中让 C++ 传递文件列表
        // 为了遵循通用要求"保持代码结构清晰"，我们推荐在 SystemUtils 中增加 listFiles
        // 但根据上下文 SystemUtils 暂无此方法，我们可以通过 appConfig 扩展一个 getAppList 方法，或者在这里直接用 C++ 暴露的接口
        
        // 鉴于 SystemUtils 是工具类，我们在 SystemUtils 中增加一个 listFiles 方法是最佳实践
        // 这里先假设 SystemUtils 有 listFiles 方法 (下文会实现)
        var files = systemUtils.listFiles(appsDir, ["*.json"])

        console.info("files:", files)
        
        // 临时数据
        var newAppList = [];
        var tempNames = [];

        // 3. 遍历解析
        for (var i = 0; i < files.length; i++) {
            var filePath = appsDir + "/" + files[i];
            var jsonContent = systemUtils.readTextFile(filePath);
            
            if (jsonContent) {
                try {
                    var app = JSON.parse(jsonContent);
                    
                    if (app.name && app.exec) {
                        // 兼容拼写
                        var isEnabled = true;
                        if (app.enlable !== undefined) isEnabled = app.enlable;
                        if (app.enable !== undefined) isEnabled = app.enable;

                        if (isEnabled) {
                            newAppList.push({
                                "name": app.name,
                                "iconPath": "file://" + app.icon, 
                                "execCmd": app.exec,
                                "type": app.type || "app",
                                "fileName": files[i] 
                            });
                        }
                    }
                } catch (e) {
                    console.error("解析 App JSON 失败:", filePath, e);
                }
            }
        }
        
        // 4. 排序
        newAppList.sort(function(a, b) {
            return a.fileName.localeCompare(b.fileName);
        });
        
        // 5. 【优化】更新 Model (为了减少闪烁，先清空再添加)
        appsModel.clear();
        for (var j = 0; j < newAppList.length; j++) {
            appsModel.append(newAppList[j]);
            tempNames.push(newAppList[j].name);
        }
        
        console.info("appsModel:", appsModel)

        // 更新标题
        if (tempNames.length > 0) {
            appListStr = tempNames.join(", ");
        } else {
            appListStr = "(无可用应用)";
        }
    }

    // 页面加载时调用
    Component.onCompleted: loadAppsConfig()

    // ==========================================
    // 【新增】监听目录变化信号 (自动刷新)
    // ==========================================
    Connections {
        target: systemUtils
        
        function onDirContentChanged(path) {
            console.log("♻️ 检测到 App 目录变更，准备刷新...", path)
            // 启动防抖计时器，避免频繁 IO 导致界面卡顿
            refreshTimer.restart()
        }
    }

    // 防抖计时器
    Timer {
        id: refreshTimer
        interval: 200 // 200ms 内只刷新一次
        repeat: false
        onTriggered: {
            console.log("🚀 执行 App 列表刷新")
            loadAppsConfig()
        }
    }

    // ==========================================
    // 标题文本
    // ==========================================
    Text {
        id: titleText
        text: "应用程序"
        color: "white"
        font.pixelSize: 20
        font.bold: true
        font.family: "Helvetica Neue"
        
        anchors.top: parent.top
        anchors.topMargin: 50 
        anchors.left: parent.left
        anchors.leftMargin: 40
        anchors.right: parent.right
        anchors.rightMargin: 40
        
        elide: Text.ElideRight 
        style: Text.Outline; styleColor: Qt.rgba(0,0,0,0.6) 
    }

    


    // ==========================================
    // GridView
    // ==========================================
    GridView {
        id: appGrid
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.top: titleText.bottom
        anchors.topMargin: 20
        anchors.leftMargin: 40
        anchors.rightMargin: 40
        anchors.bottomMargin: 80

        cellWidth: 120; cellHeight: 140
        clip: true
        model: appsModel

        // 添加/移动动画，让自动刷新更平滑
        add: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1.0; duration: 400 } }
        displaced: Transition { NumberAnimation { properties: "x,y"; duration: 400; easing.type: Easing.OutQuad } }


        delegate: Item {
            width: appGrid.cellWidth; height: appGrid.cellHeight

            MouseArea {
                id: mouseArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (execCmd && windowManager) {
                        var finalCmd = execCmd
                        
                        // 1. 判断是否为 URL (http 或 https 开头)
                        if (finalCmd.indexOf("http://") === 0 || finalCmd.indexOf("https://") === 0) {
                            console.log("🌐 检测到 URL 应用，准备注入 Token...")
                            
                            var token = ""
                            try {
                                // 2. 读取本地 Token 文件 (复用 systemUtils)
                                var fileContent = systemUtils.readFile(userInfoSavePath)
                                if (fileContent) {
                                    var json = JSON.parse(fileContent)
                                    if (json && json.data && json.data.token) {
                                        token = json.data.token
                                    }
                                }
                            } catch(e) {
                                console.error("❌ 读取/解析 Token 失败:", e)
                            }
                            
                            // 3. 拼接 Token 参数
                            if (token !== "") {
                                // 判断是用 ? 还是 & 连接
                                var separator = finalCmd.indexOf("?") !== -1 ? "&" : "?"
                                finalCmd = finalCmd + separator + "token=" + token
                                console.log("✅ Token 注入成功")
                            } else {
                                console.warn("⚠️ 未找到有效 Token，将直接打开原始 URL")
                            }
                        }

                        // 4. 调用 C++ 打开应用 (传入处理后的 cmd)
                        console.info("正在打开应用:", name, "命令:", finalCmd, "最大化: true");
                        windowManager.openApp(name, iconPath, finalCmd, true);
                    }
                }
            }

            Rectangle {
                id: iconBg
                width: 70; height: 70
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                radius: 14
                
                color: mouseArea.containsMouse ? Qt.rgba(1, 1, 1, 0.2) : Qt.rgba(1, 1, 1, 0.1)
                border.color: Qt.rgba(1, 1, 1, 0.3); border.width: 1
                scale: mouseArea.containsMouse ? 1.05 : 1.0
                Behavior on scale { 
                    NumberAnimation { 
                        duration: 100;
                        easing.type: Easing.OutCubic  // Qt6优化：使用更平滑的缓动函数
                    } 
                }

                Image {
                    anchors.centerIn: parent
                    width: 50; height: 50
                    source: iconPath
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    // 如果图片加载失败，隐藏图片，显示下面的文字
                    onStatusChanged: { if (status === Image.Error) visible = false }
                }

                // 占位文字 (当图片失败时显示首字)
                Text {
                    anchors.centerIn: parent
                    text: name ? name.substring(0, 1) : "?"
                    color: "white"
                    font.pixelSize: 30
                    font.bold: true
                    visible: parent.children[0].status !== Image.Ready
                }
            }

            Text {
                anchors.top: iconBg.bottom
                anchors.topMargin: 8
                anchors.left: parent.left
                anchors.right: parent.right
                text: name
                color: "white"
                font.pixelSize: 13
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                wrapMode: Text.Wrap
                maximumLineCount: 2
                style: Text.Outline; styleColor: "black" 
            }
        }
    }
    
}