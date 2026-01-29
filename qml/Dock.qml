import QtQuick 
import QtQuick.Layouts 
import QtQuick.Controls 
import QtQuick.Window 

// 修改原因：将根组件从 Item 改为 Window。
// 只有独立的 Window 才能配合 WindowStaysOnTopHint 在系统层面真正置顶，避免被其他子窗口遮挡。
Window {
    id: root
    width: Screen.width - 60
    height: 66
    color: "transparent" // 必须透明，否则会有黑色背景

    property string logoutEndpoint: "/auth/logout"

    property string apiBaseUrl: appConfig.getApiBaseUrl()
    property string userInfoSavePath: appConfig.getUserInfoSavePath()


    
    // 【关键修改】
    // Qt.Tool: 告知窗口管理器这是一个工具条，通常浮在主窗口之上
    // Qt.WindowStaysOnTopHint: 强制置顶
    // Qt.X11BypassWindowManagerHint: (备选) 如果依然被遮挡，可以加上这个，但会导致失去部分窗口管理特性
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint


     // --- 【新增】处理网络请求回调 ---
    Connections {
        target: systemUtils
        function onRequestFinished(success, response, requestId) {
            if (requestId === "REQ_LOGOUT") {
                // 无论服务端注销是否成功，客户端都必须执行登出
                if (success) {
                    console.log("服务端注销成功")
                } else {
                    console.warn("服务端注销失败 (可能Token已失效):", response)
                }
                
                // 执行本地登出清理
                if (appManager) {
                    appManager.logout()
                }
            }
        }
    }


    // 监听窗口变化信号，自动更新列表
    Connections {
        target: windowManager
        function onWindowOpened(windowId, appName, iconPath) {
            if (windowManager) {
                runningAppsRepeater.model = windowManager.getRunningApps()
            }
        }
        function onWindowClosed(windowId) {
            if (windowManager) {
                runningAppsRepeater.model = windowManager.getRunningApps()
            }
        }
        function onWindowMinimized(windowId) {
            if (windowManager) {
                runningAppsRepeater.model = windowManager.getRunningApps()
            }
        }
        function onWindowRestored(windowId) {
            if (windowManager) {
                runningAppsRepeater.model = windowManager.getRunningApps()
            }
        }
    }
    
    Component.onCompleted: {
        if (windowManager) {
            runningAppsRepeater.model = windowManager.getRunningApps()
        }
    }

    // ========= Dock 本体 =========
    Rectangle {
        id: dock
        anchors.centerIn: parent
        height: 66
        width: parent.width
        radius: 16
        z: 1

        // 玻璃感
        color: Qt.rgba(0.95, 0.95, 0.97, 0.28)
        border.color: Qt.rgba(1, 1, 1, 0.35)
        border.width: 1

        // 内高光
        Rectangle {
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                margins: 1
            }
            height: parent.height / 2
            radius: parent.radius
            color: Qt.rgba(1, 1, 1, 0.15)
        }

        RowLayout {
            id: dockLayout
            // 【修改点1】填满 Dock 宽度，而不是居中
            anchors.fill: parent
            anchors.leftMargin: 12  // 左侧留白
            anchors.rightMargin: 12 // 右侧留白
            spacing: 12

            // ========= 运行中的应用 =========
            Repeater {
                id: runningAppsRepeater
                model: windowManager ? windowManager.getRunningApps() : []
                
                delegate: Item {
                    width: 50
                    height: 50
                    Layout.alignment: Qt.AlignVCenter
                    
                    property bool isMinimized: modelData.minimized || false

                    Rectangle {
                        anchors.centerIn: parent
                        // [适配] 图标背景缩小
                        width: 50
                        height: 50
                        radius: 12 // 圆角缩小

                        color: mouse.containsMouse
                               ? Qt.rgba(1,1,1,0.95)
                               : Qt.rgba(1,1,1,0.75)

                        scale: mouse.containsMouse ? 1.2 : 1.0
                        y: mouse.containsMouse ? -4 : 0

                        Behavior on scale {
                            SpringAnimation { 
                                spring: 3; 
                                damping: 0.35;
                                duration: 200  
                            }
                        }
                        Behavior on y {
                            SpringAnimation { 
                                spring: 3; 
                                damping: 0.35;
                                duration: 200  
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: parent.radius
                            color: mouse.pressed
                                   ? Qt.rgba(0,0,0,0.15)
                                   : "transparent"
                        }
                        
                        Image {
                            anchors.centerIn: parent
                            width: 50
                            height: 50
                            source: modelData.icon || ""
                            fillMode: Image.PreserveAspectFit
                            visible: modelData.icon && modelData.icon !== ""
                            
                            onStatusChanged: {
                                if (status === Image.Error) {
                                    iconText.visible = true
                                }
                            }
                        }
                        
                        // 文本替补
                        Text {
                            id: iconText
                            anchors.centerIn: parent
                            text: modelData.name ? modelData.name.substring(0, 1) : "?"
                            font.pixelSize: 16; font.bold: true; color: "#1D1D1F"
                            visible: !modelData.icon
                        }
                        
                        // 最小化指示点
                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottomMargin: 3
                            width: 3; height: 3; radius: 1.5; color: "#007AFF"
                            visible: isMinimized
                        }

                        MouseArea {
                            id: mouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (windowManager) {
                                    var winId = modelData.windowId
                                    windowManager.restoreWindow(winId)
                                }
                            }
                        }
                    }
                }
            }

            // 【修改点2】添加占位弹簧，将后续内容挤到右边
            Item {
                Layout.fillWidth: true
            }

            // 分隔线
            Rectangle { 
                width: 1; height: 50; radius: 1 
                color: Qt.rgba(0,0,0,0.18); Layout.alignment: Qt.AlignVCenter 
            }

            // ========= 功能按钮组件 =========
            component DockButton: Item {
                property string iconText
                property color hoverColor: "transparent"
                property color textColor: "white"
                property var clickAction
                
                // [适配] 尺寸缩小
                width: 50; height: 50
                Layout.alignment: Qt.AlignVCenter
                
                Rectangle {
                    anchors.centerIn: parent
                    width: 50; height: 50; radius: 10
                    
                    color: btnMouse.containsMouse && hoverColor != "transparent" ? hoverColor : "transparent"
                    
                    scale: btnMouse.containsMouse ? 1.15 : 1.0
                    Behavior on scale { SpringAnimation { spring: 3; damping: 0.4; duration: 200 } }
                    
                    Rectangle {
                        anchors.fill: parent; radius: parent.radius
                        color: btnMouse.pressed ? Qt.rgba(0,0,0,0.25) : "transparent"
                        visible: hoverColor == "transparent"
                    }
                    
                    Text { 
                        anchors.centerIn: parent
                        text: iconText
                        color: textColor
                        font.pixelSize: 30 // 字体缩小
                        font.bold: true 
                    }
                    
                    MouseArea {
                        id: btnMouse
                        anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (clickAction) clickAction()
                            root.raise()
                        }
                    }
                }
            }
            
            DockButton { iconText: "🏠"; visible: false; clickAction: function(){ console.info("Home Clicked") } }
            DockButton { iconText: "⚙️";  visible: false; clickAction: function(){ console.warn("Settings Clicked") } }
            DockButton { 
                iconText: "➡️"; 
                hoverColor: "#FF453A"; 
                clickAction: function(){ 

                    // 1. 关闭所有应用窗口
                    if (windowManager) {
                        windowManager.closeAllWindows()
                    }

                    // 2. 读取本地 Token 进行 API 注销
                    var token = ""
                    try {
                        var fileContent = systemUtils.readFile(userInfoSavePath)
                        if (fileContent) {
                            var json = JSON.parse(fileContent)
                            if (json && json.data && json.data.token) {
                                token = json.data.token
                            }
                        }
                    } catch(e) {
                        console.error("读取Token失败:", e)
                    }

                    if (token !== "") {
                        // 3a. 有 Token，发送网络请求
                        var url = apiBaseUrl + logoutEndpoint
                        var headers = { "Authorization": "Bearer " + token }
                        console.log("正在发送注销请求...")
                        // 发送 POST 请求，开启 Loading
                        systemUtils.httpPost(url, {}, headers, "REQ_LOGOUT", true)
                    } else {
                        // 3b. 无 Token，直接本地登出
                        console.warn("本地无有效Token，直接执行本地登出")
                        appManager.logout()
                    }
                } 
            }

        }
    }
}