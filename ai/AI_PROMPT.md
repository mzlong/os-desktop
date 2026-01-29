# 🤖 AI Code Generation Prompt

## 🧠 角色设定
你是一名资深 Qt / C++ / QML 架构师，擅长 Linux 桌面系统、Qt5/Qt6、QML UI 与系统级应用开发。

## 🎯 需求描述
 分析下面项目，细化所有功能点和技术实现

## 📌 通用要求
通用要求：
1. 保持代码结构清晰、可维护
2. 遵循 Qt / QML 官方最佳实践
3. 不要省略关键实现
4. 修改代码时请说明原因
5. 若涉及多个文件，请分别给出完整代码

## 📂 当前代码上下文

### /Users/leo/Documents/aios/os-desktop/qml/AppWindow.qml
```qml
import QtQuick 
import QtQuick.Window 
import QtQuick.Controls 
import QtQuick.Layouts 

Window {
    id: appWindow
    
    // 外部传入参数
    property string windowId: ""
    property string appName: ""
    property string iconPath: ""
    property string execCmd: ""
    
    // 布局配置
    property int systemTopBarHeight: 32  
    property int systemDockHeight: 66   
    
    property bool isMaximized: false
    property rect restoreRect: Qt.rect(0, 0, 800, 600)
    
    visible: true
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"

    property bool isActiveWindow: windowManager.activeWindowId === windowId

    onIsActiveWindowChanged: {
        if (isActiveWindow) {
            appWindow.raise()
        }
    }
    
    // ============================================================
    // 【关键修改】窗口激活状态监听
    // ============================================================
    // 当点击窗口任意部分（包括嵌入的X11内容）时，系统通常会将窗口设为 Active。
    // 此时我们需要强制提升层级 (Raise)。
    onActiveChanged: {
        if (active) {
            // 仅在非全屏模式下自动 Raise (全屏模式由 toggleMaximize 控制层级)
            if (!isMaximized) {
                appWindow.raise()
                // console.log("Window activated, raising:", appName)
            }
        }
    }

    // 主容器
    Rectangle {
        id: mainContainer
        anchors.fill: parent
        color: "#E5E5E5"
        radius: appWindow.isMaximized ? 0 : 12
        border.color: Qt.rgba(0, 0, 0, 0.1)
        border.width: 1
        clip: true 
        
        layer.enabled: true
        layer.smooth: true
        
        // 阴影
        Rectangle {
            anchors.fill: parent; anchors.margins: -2
            color: "#E5E5E5"
            border.color: Qt.rgba(0, 0, 0, 0.05); border.width: 2
            radius: parent.radius + 2; z: -1
            layer.enabled: true; layer.smooth: true
            visible: !appWindow.isMaximized 
        }
        
        // 标题栏 (TopBar)
        Rectangle {
            id: topBar
            objectName: "topBar"
            anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
            height: 28; color: "#E8E8E8"
            radius: appWindow.isMaximized ? 0 : 12
            
            // 补角
            Rectangle {
                anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right
                height: 10; color: parent.color; visible: !appWindow.isMaximized; z: -1
            }

            // 拖拽逻辑
            MouseArea {
                id: topBarDragArea
                anchors.fill: parent
                property int startX: 0; property int startY: 0; property bool dragging: false
                
                onPressed: {
                    appWindow.requestActivate()
                    appWindow.raise()

                    if (!appWindow.isMaximized) {
                        startX = mouse.x; startY = mouse.y; dragging = true
                    }
                }
                onPositionChanged: {
                    if (dragging && !appWindow.isMaximized && mouse.buttons === Qt.LeftButton) {
                        var newX = appWindow.x + mouse.x - startX
                        var newY = appWindow.y + mouse.y - startY
                        var minY = systemTopBarHeight
                        var maxY = Screen.height - systemDockHeight - appWindow.height
                        if (maxY < minY) maxY = minY
                        if (newY < minY) newY = minY
                        if (newY > maxY) newY = maxY
                        appWindow.x = newX; appWindow.y = newY
                    }
                }
                onReleased: dragging = false
                onDoubleClicked: appWindow.toggleMaximize()
                 onClicked: {
                    console.info("TopBar clicked")
                    // systemUtils.showNotification(0, "hahah", "hahah")
                    
                }
            }
            
            // 按钮组
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 6

                // --- 窗口控制按钮组 ---
                // =========================================================
                // 【修复版】窗口控制按钮组
                // =========================================================
                Item {
                    Layout.preferredWidth: 48 
                    Layout.preferredHeight: 12
                    Layout.alignment: Qt.AlignVCenter

                    // 【核心修复】逻辑改为 "或 (||)" 关系
                    // 只要鼠标在背景区域，或者在任意一个具体按钮上，都算作 "Show Icons"
                    property bool showIcons: groupHoverArea.containsMouse || closeBtn.containsMouse || minimizeBtn.containsMouse || maximizeBtn.containsMouse

                    // 背景检测区域 (z: -1 放在最底下)
                    MouseArea {
                        id: groupHoverArea
                        anchors.fill: parent
                        anchors.margins: -5 // 扩大感应范围
                        hoverEnabled: true
                        acceptedButtons: Qt.NoButton // 允许点击穿透
                        z: -1 
                    }

                    RowLayout {
                        anchors.fill: parent
                        spacing: 6

                        // --- 关闭按钮 (红) ---
                        Rectangle {
                            width: 12; height: 12; radius: 6
                            color: closeBtn.containsMouse ? "#C42D1F" : "#FF5F57"
                            
                            Text {
                                anchors.centerIn: parent
                                text: "✕"
                                font.pixelSize: 9
                                font.bold: true
                                color: "#4D0000"
                                visible: parent.parent.parent.showIcons 
                            }

                            MouseArea { 
                                id: closeBtn
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: windowManager.closeWindow(windowId) 
                            }
                        }

                        // --- 最小化按钮 (橙) ---
                        Rectangle {
                            width: 12; height: 12; radius: 6
                            color: minimizeBtn.containsMouse ? "#C4A429" : "#FFBD2E"

                            Text {
                                anchors.centerIn: parent
                                text: "−"
                                font.pixelSize: 10
                                font.bold: true
                                color: "#995700"
                                anchors.verticalCenterOffset: -0.5
                                visible: parent.parent.parent.showIcons
                            }

                            MouseArea { 
                                id: minimizeBtn
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: windowManager.minimizeWindow(windowId) 
                            }
                        }

                        // --- 最大化按钮 (绿) ---
                        Rectangle {
                            width: 12; height: 12; radius: 6
                            color: maximizeBtn.containsMouse ? "#28A740" : "#28C940"

                            Text {
                                anchors.centerIn: parent
                                text: "＋"
                                font.pixelSize: 9
                                font.bold: true
                                color: "#006500"
                                visible: parent.parent.parent.showIcons
                            }

                            MouseArea { 
                                id: maximizeBtn
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: appWindow.toggleMaximize() 
                            }
                        }
                    }
                }
                // =========================================================

                Item { Layout.fillWidth: true }
                Text { text: appName; font.pixelSize: 12; color: "#1D1D1F"; Layout.alignment: Qt.AlignVCenter }
                Item { Layout.fillWidth: true }
            }

            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Qt.rgba(0,0,0,0.08) }
        }
        
        // 内容区域
        Rectangle {
            id: contentArea
            anchors.top: topBar.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            color: "#E5E5E5"
            radius: appWindow.isMaximized ? 0 : 12
            
            // 这个 MouseArea 位于嵌入窗口之下 (z:-1)。
            // 它处理“加载中”状态的点击，或者当嵌入窗口未完全覆盖时的点击。
            MouseArea {
                id: contentClickArea
                anchors.fill: parent
                z: -1 
                onPressed: function(mouse) {
                    appWindow.requestActivate()
                    appWindow.raise()
                    mouse.accepted = false 
                }
            }
            
            ColumnLayout {
                id: placeholderContent
                objectName: "placeholderContent"
                anchors.centerIn: parent
                spacing: 20
                visible: true 
                Text { text: "启动中..."; font.pixelSize: 14; color: "#666"; Layout.alignment: Qt.AlignHCenter }
            }
        }
    }
    
    // 最大化逻辑保持不变
    function toggleMaximize() {
        if (isMaximized) {
            isMaximized = false
            appWindow.visibility = Window.Windowed
            appWindow.x = restoreRect.x
            appWindow.y = restoreRect.y
            appWindow.width = restoreRect.width
            appWindow.height = restoreRect.height
            if (windowManager) windowManager.restoreWindow(windowId)
        } else {
            restoreRect = Qt.rect(appWindow.x, appWindow.y, appWindow.width, appWindow.height)
            isMaximized = true
            appWindow.x = 0; appWindow.y = 0; appWindow.width = Screen.width; appWindow.height = Screen.height
            appWindow.visibility = Window.FullScreen
            appWindow.raise()
            appWindow.requestActivate()
        }
    }
    
    Component.onCompleted: restoreRect = Qt.rect(x, y, width, height)
}```

### /Users/leo/Documents/aios/os-desktop/qml/DigitalHumanWindow.qml
```qml
import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtWebEngine 

// 桌面数字人组件
Window {
    id: root
    
    // 【关键设置】无边框、置顶、作为工具窗口（不在任务栏显示）、背景透明
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    
    // 默认尺寸，根据数字人实际比例调整
    width: 600
    height: 800
    
    // 默认位置：屏幕右下角
    x: Screen.width - width - 40
    y: Screen.height - height - 100
    
    // 暴露 URL 属性供外部设置
    property alias url: webView.url
    
    // 拖拽区域：允许用户移动桌宠
    MouseArea {
        id: dragArea
        anchors.fill: parent
        // 允许点击穿透给 Web 页面（如果数字人需要交互，这里需要调整策略，比如只按住 Ctrl 拖动）
        // 这里为了体验，默认按住任意位置可拖动，但可能会拦截 Web 点击
        // 如果 Web 需要交互，建议设置一个专门的“把手”区域，或者仅在边缘拖动
        propagateComposedEvents: true 
        
        property point lastMousePos
        
        onPressed: (mouse) => {
            lastMousePos = Qt.point(mouse.x, mouse.y)
        }
        
        onPositionChanged: (mouse) => {
            if (pressed) {
                var dx = mouse.x - lastMousePos.x
                var dy = mouse.y - lastMousePos.y
                root.x += dx
                root.y += dy
            }
        }
    }

    // Web 视图容器
    WebEngineView {
        id: webView
        anchors.fill: parent
        
        // 【关键设置】设置 WebView 背景透明
        backgroundColor: "transparent"
        
        // WebRTC 通常需要允许媒体播放
        settings.playbackRequiresUserGesture: false
        settings.autoLoadImages: true
        settings.javascriptEnabled: true
        
        // 处理 WebRTC 权限请求 (摄像头/麦克风)
        onFeaturePermissionRequested: function(securityOrigin, feature) {
            console.log("WebRTC Permission requested for:", feature)
            // 自动授权媒体捕获和音频输入，保证流媒体正常播放
            if (feature === WebEngineView.MediaAudioCapture || 
                feature === WebEngineView.MediaVideoCapture || 
                feature === WebEngineView.MediaAudioVideoCapture) {
                grantFeaturePermission(securityOrigin, feature, true)
            } else {
                grantFeaturePermission(securityOrigin, feature, true)
            }
        }
        
        // 监控加载状态
        onLoadingChanged: function(loadRequest) {
            if (loadRequest.status === WebEngineView.LoadSucceededStatus) {
                console.log("Digital Human loaded successfully.")
                // 可以在这里执行 JS 脚本让背景变透明 (作为双重保险)
                runJavaScript("document.body.style.background = 'transparent';")
            } else if (loadRequest.status === WebEngineView.LoadFailedStatus) {
                console.error("Digital Human load failed:", loadRequest.errorString)
            }
        }
        
        // 处理新的窗口请求 (防止跳出桌宠容器)
        onNewWindowRequested: function(request) {
            request.openIn(webView)
        }
    }
    
    // 简单的关闭按钮 (仅鼠标悬停时显示)
    Rectangle {
        width: 24
        height: 24
        radius: 12
        color: "#FF3B30"
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 10
        visible: dragArea.containsMouse // 只有鼠标移上去才显示关闭按钮
        
        Text {
            anchors.centerIn: parent
            text: "×"
            color: "white"
            font.bold: true
        }
        
        MouseArea {
            anchors.fill: parent
            onClicked: root.close()
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/Dock.qml
```qml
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
}```

### /Users/leo/Documents/aios/os-desktop/qml/GlobalLoading.qml
```qml
import QtQuick 
import QtQuick.Controls 

Rectangle {
    id: root
    anchors.fill: parent
    color: Qt.rgba(0, 0, 0, 0.4) // 半透明遮罩
    z: 9999 // 确保它是整个应用的最顶层
    
    // 默认隐藏，由外部逻辑控制
    visible: false

    // 拦截点击事件，防止穿透
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: (wheel) => wheel.accepted = true
    }

    Column {
        anchors.centerIn: parent
        spacing: 20

        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 64; height: 64
            
            contentItem: Item {
                id: indicatorItem
                opacity: root.visible ? 1 : 0
                Behavior on opacity { OpacityAnimator { duration: 250 } }

                RotationAnimator on rotation {
                    running: root.visible
                    from: 0; to: 360; loops: Animation.Infinite; duration: 1500
                }

                Repeater {
                    model: 6
                    Rectangle {
                        x: 32 - width/2
                        y: 32 - height/2
                        implicitWidth: 10; implicitHeight: 10
                        radius: 5
                        color: "#FFFFFF"
                        transform: [
                            Translate { y: -24 },
                            Rotation { angle: index / 6 * 360; origin.x: 5; origin.y: 5 }
                        ]
                    }
                }
            }
        }

        Text {
            text: "Loading..."
            color: "white"
            font.pixelSize: 16
            font.bold: true
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/HomePage.qml
```qml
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
    
}```

### /Users/leo/Documents/aios/os-desktop/qml/LoginPage.qml
```qml
import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts 

Page {
    id: loginPage
    
    // --- 配置项 ---
    property string loginEndpoint: "/auth/login"

    // 动态获取配置
    property string apiBaseUrl: appConfig.getApiBaseUrl()
    property string userInfoSavePath: appConfig.getUserInfoSavePath()

    // 背景透明，透出 main.qml 的壁纸
    background: Rectangle { color: "transparent" }

    // 处理网络请求回调
    Connections {
        target: systemUtils
        function onRequestFinished(success, response, requestId) {
            // 过滤 requestId，确保处理的是登录请求
            if (requestId === "REQ_LOGIN") {
                if (success) {
                    try {
                        // 【修改】解析 JSON 返回结果
                        var jsonResponse = JSON.parse(response)
                        
                        // 根据返回结构判断逻辑
                        // 示例返回: {"status":"success", "message":"...", "data":{...}}
                        if (jsonResponse.status === "success") {
                            console.log("登录接口调用成功:", jsonResponse.message)
                            
                            // 1. 显示通知 (如果有 message 则显示 message，否则显示默认)
                            // 注意：虽然返回了 NEED_DEVELOPER，但 status 是 success 且有 token，视为登录成功
                            var msg = jsonResponse.message || "登录成功"
                            systemUtils.showNotification(0, "登录成功", msg)

                            // 3. 调用 AppManager 切换状态
                            // 传入 API 返回的用户名，如果没有则用输入的邮箱
                            var displayName = jsonResponse.data && jsonResponse.data.user ? jsonResponse.data.user.name : emailField.text

                             // 【修改】调用 login，传入 response (原始 JSON 字符串)
                            // 参数: username, token(占位), jsonContent
                            appManager.login(displayName, "API_LOGIN_SUCCESS", response) 

                        } else {
                            // 业务逻辑失败 (如 status: "error")
                            console.error("业务逻辑报错:", jsonResponse.message)
                            systemUtils.showNotification(2, "登录失败", jsonResponse.message || "请求失败，请稍后重试或联系管理员。")
                        }
                    } catch (e) {
                        console.error("JSON 解析失败:", e)
                        systemUtils.showNotification(2, "登录失败", "请求失败，请稍后重试或联系管理员。")
                    }
                } else {
                    // 网络层面失败 (如 404, 500, 网络超时)
                    console.error("网络请求失败:", response)
                    systemUtils.showNotification(2, "登录失败", "请求失败，请稍后重试或联系管理员。")
                }
                
                // 恢复按钮状态
                loginBtn.enabled = true
                loginBtn.opacity = 1.0
            }
        }
    }

    // --- 水晶玻璃面板 (主容器) ---
    Rectangle {
        id: glassPanel
        width: 440
        height: 250
        anchors.centerIn: parent
        
        // ... (背景样式保持不变) ...
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(255, 255, 255, 0.15) }
            GradientStop { position: 0.4; color: Qt.rgba(255, 255, 255, 0.25) }
            GradientStop { position: 0.6; color: Qt.rgba(255, 255, 255, 0.15) }
            GradientStop { position: 1.0; color: Qt.rgba(255, 255, 255, 0.10) }
        }
        radius: 4
        border.color: Qt.rgba(255, 255, 255, 0.4)
        border.width: 1

        Rectangle {
            y: 70
            width: parent.width
            height: 100
            color: Qt.rgba(255, 255, 255, 0.1)
        }

        // --- 内部内容 ---
        Text {
            x: 15; y: 15
            text: "INT AIOS"
            color: Qt.rgba(0, 74, 114, 1.0)
            font.bold: true
            font.pixelSize: 14
        }

        RowLayout {
            anchors.centerIn: parent
            spacing: 15

            // 左侧：两个输入框
            ColumnLayout {
                spacing: 15 
                
                // --- 邮箱输入框 (原用户名输入框) ---
                Rectangle {
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 36 
                    color: "white"
                    radius: 2
                    
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        
                        Item {
                            Layout.preferredWidth: 36
                            Layout.fillHeight: true
                            Text {
                                anchors.centerIn: parent
                                text: "📧" // 【修改】图标改为信封
                                color: "#666"
                                font.pixelSize: 16
                            }
                        }
                        
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            
                            // 【修改】提示文字改为 Email
                            Text {
                                text: "Email" 
                                color: "#999"
                                font.pixelSize: 13
                                focus: true
                                Component.onCompleted: {
                                    forceActiveFocus()
                                    Qt.inputMethod.show()
                                }
                                onActiveFocusChanged: {
                                    if (activeFocus) Qt.inputMethod.show()
                                }
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !emailField.text && !emailField.activeFocus 
                                x: 2 
                            }

                            // 【修改】ID 改为 emailField
                            TextField {
                                id: emailField 
                                anchors.fill: parent
                                focus: true
                                font.pixelSize: 14
                                color: "#333"
                                verticalAlignment: TextInput.AlignVCenter
                                
                                // 【新增】设置输入法模式为 Email，键盘可能会优化
                                inputMethodHints: Qt.ImhEmailCharactersOnly 
                                
                                background: Item {}
                                
                                Connections {
                                    target: systemManager
                                    function onCurrentInputMethodChanged() {
                                        if (emailField.activeFocus) {
                                            var hadFocus = emailField.activeFocus
                                            emailField.focus = false
                                            Qt.callLater(function() {
                                                if (hadFocus) {
                                                    emailField.forceActiveFocus()
                                                    if (Qt.inputMethod) Qt.inputMethod.update(Qt.ImQueryInput)
                                                }
                                            })
                                        }
                                    }
                                }
                                
                                Component.onCompleted: forceActiveFocus()
                                KeyNavigation.tab: passwordField
                            }
                        }
                    }
                }

                // --- 密码输入框 ---
                Rectangle {
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 36
                    color: "white"
                    radius: 2
                    
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        
                        Item {
                            Layout.preferredWidth: 36
                            Layout.fillHeight: true
                            Text {
                                anchors.centerIn: parent
                                text: "🔒" 
                                color: "#FFC107"
                                font.pixelSize: 16
                            }
                        }
                        
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            
                            Text {
                                text: "Password"
                                color: "#999"
                                font.pixelSize: 13
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !passwordField.text && !passwordField.activeFocus
                                x: 2
                            }

                            TextField {
                                id: passwordField
                                anchors.fill: parent
                                echoMode: TextField.Password
                                font.pixelSize: 14
                                color: "#333"
                                verticalAlignment: TextInput.AlignVCenter
                                background: Item {}
                                inputMethodHints: Qt.ImhHiddenText // 密码模式
                                
                                Connections {
                                    target: systemManager
                                    function onCurrentInputMethodChanged() {
                                        if (passwordField.activeFocus) {
                                            var hadFocus = passwordField.activeFocus
                                            passwordField.focus = false
                                            Qt.callLater(function() {
                                                if (hadFocus) {
                                                    passwordField.forceActiveFocus()
                                                    if (Qt.inputMethod) Qt.inputMethod.update(Qt.ImQueryInput)
                                                }
                                            })
                                        }
                                    }
                                }
                                onAccepted: loginBtn.clicked()
                            }
                        }
                    }
                }
            }

            // 右侧：圆形登录按钮
            Button {
                id: loginBtn
                Layout.preferredWidth: 54
                Layout.preferredHeight: 54
                
                background: Rectangle {
                    radius: 27
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#FFFFFF" }
                        GradientStop { position: 1.0; color: "#D0D0D0" }
                    }
                    border.color: "white"
                    border.width: 2
                    layer.enabled: true 
                }
                
                contentItem: Text {
                    text: "▶"
                    color: "#666"
                    font.pixelSize: 24
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 4
                }
                
                opacity: hovered ? 0.9 : 1.0
                scale: pressed ? 0.95 : 1.0
                Behavior on scale { 
                    NumberAnimation { 
                        duration: 100;
                        easing.type: Easing.OutCubic
                    } 
                }

                // 【关键修改】点击事件构建 JSON 数据
                onClicked: {
                    if (emailField.text === "" || passwordField.text === "") {
                        // 使用通用弹窗提示
                        systemUtils.showNotification(1, "提示", "Email或密码不能为空")
                        return
                    }

                    // 禁用按钮防止重复提交
                    enabled = false
                    opacity = 0.6

                    var url = apiBaseUrl + loginEndpoint
                    
                    // 【修改】构建符合 API 要求的 JSON 数据
                    var data = {
                        "email": emailField.text,
                        "password": passwordField.text
                    }
                    
                    // 发送请求，开启 Loading
                    systemUtils.httpPost(url, data, {}, "REQ_LOGIN", true)
                }
            }
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/main.qml
```qml
import QtQuick 
import QtQuick.Window 
import QtQuick.Controls 
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects 

ApplicationWindow {
    id: window
    visible: true
    width: Screen.width
    height: Screen.height
    title: "INT AIOS"
    
    // 全屏设置
    // flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    flags: Qt.Window | Qt.FramelessWindowHint 
    
    // 【全局设置】
    // 这将影响应用内所有输入框的光标颜色，以及按钮的高亮颜色等
    palette {
        accent: "#0066CC"  // 设置强调色（光标通常跟随这个）
        text: "#333333"    // 某些风格下，光标跟随文本颜色
    }
    
    // --- Mac OS 风格全局变量 ---
    QtObject {
        id: macStyle
        property color glassBackground: Qt.rgba(1.0, 1.0, 1.0, 0.65) 
        property color glassBorder: Qt.rgba(1.0, 1.0, 1.0, 0.4)
        property color textColor: "#1D1D1F"
        property color accentColor: "#007AFF"
        property string fontFamily: "Helvetica Neue"
        property int radius: 14
    }

    // --- 1. 全局背景壁纸 ---
    Image {
        id: wallpaper
        anchors.fill: parent
        // 请确保 qrc:/assets/back.png 路径正确，或者使用相对路径
        source: "qrc:/assets/background.png" 
        fillMode: Image.PreserveAspectCrop
        mipmap: true
        
        // 点击窗口任意位置获得焦点并置顶，并关闭所有下拉菜单
        MouseArea {
            id: windowClickArea
            anchors.fill: parent
            z: -1
            onClicked: {
                window.requestActivate()
                // window.raise()
                // 【关键修改 2】千万不要调用 window.raise()
                // window.raise() 会把背景提到最前，盖住所有其他应用和 Dock。
                // 相反，我们可以防御性地确保 Dock 在最前：
                if (bottomDock.visible) {
                    bottomDock.raise()
                }

            }
        }
    }

    function appInit() {
        console.log("开始加载配置...");
        
        // 1. 直接调用 C++ 读取文件 (同步操作，简单粗暴)
        // 使用配置类提供的路径
        // var jsonString = systemManager.readAppsConfigFile();

        // windowManager.openApp("AI", "/home/zack/kde/assets/os.jpg", "/usr/bin/python /usr/share/intaios/pyqt_app.py");
        
        // notificationManager.loadNotifications()

        // 启动时确保系统是英文输入法（默认状态）
        // 用户之后可以通过系统快捷键切换到中文
        systemManager.setInputMethod("English")
        
        // 【新增】启动时加载数字人桌宠
        // 这里替换为您实际的 WebRTC 推流地址
        desktopPetWindow.url = "https://www.modelscope.cn/studios/HumanAIGC-Engineering/open-avatar-chat" 
        desktopPetWindow.visible = true
    }


    Component.onCompleted: appInit()

    // --- 2. 页面内容容器 (层级：中间) ---
    // 放在这里是为了让它位于壁纸之上，但位于 TopBar/Dock 之下
    StackView {
        id: stackView
        anchors.fill: parent 
        z: 1 
        
        initialItem: loginPage
        
        Component {
            id: loginPage
            LoginPage { objectName: "loginPage" }
        }
        
        Component {
            id: homePage
            HomePage { 
                objectName: "homePage" 
                // 提示：HomePage 内部如果有内容，建议设置 topMargin: 32 (避开TopBar)
                // 和 bottomMargin: 80 (避开Dock)，以免内容被遮挡
            }
        }
        
        // 页面切换动画 (淡入淡出) - Qt6优化：使用更平滑的缓动函数
        pushEnter: Transition { 
            NumberAnimation { 
                property: "opacity"; 
                from: 0; 
                to: 1; 
                duration: 500;
                easing.type: Easing.InOutQuad  // Qt6优化：更平滑的过渡
            } 
        }
        pushExit: Transition { 
            NumberAnimation { 
                property: "opacity"; 
                from: 1; 
                to: 0; 
                duration: 500;
                easing.type: Easing.InOutQuad
            } 
        }
        replaceEnter: Transition { 
            NumberAnimation { 
                property: "opacity"; 
                from: 0; 
                to: 1; 
                duration: 500;
                easing.type: Easing.InOutQuad
            } 
        }
        replaceExit: Transition { 
            NumberAnimation { 
                property: "opacity"; 
                from: 1; 
                to: 0; 
                duration: 500;
                easing.type: Easing.InOutQuad
            } 
        }
    }

    // ------------------------------------------------------------------
    // 【修复】全局菜单关闭遮罩
    // 原理：当菜单打开时，覆盖一层透明点击区域在内容之上，TopBar 之下
    // ------------------------------------------------------------------
    MouseArea {
        id: menuCloserOverlay
        anchors.fill: parent
        // Z轴关键：必须高于 StackView(z:1)，低于 TopBar(z:100)
        z: 99 
        
        // 只有当任意一个菜单处于打开状态时，才启用此遮罩
        enabled: wifiMenuWindow.visible || systemMenuWindow.visible || notificationMenuWindow.visible
        
        // 调试技巧：如果想看到遮罩范围，可以把 color 设为 "#22FF0000"
        // cursorShape: Qt.ArrowCursor 
        
        onClicked: {
            console.log("检测到外部点击，关闭所有菜单")
            // 1. 关闭所有菜单
            wifiMenuWindow.close()
            systemMenuWindow.close()
            notificationMenuWindow.close()
            
            // 2. 恢复焦点到主窗口 (解决 Linux 下焦点可能卡在 Tool 窗口的问题)
            window.requestActivate()
        }
        
        // 这一行很重要：防止点击穿透。
        // 当菜单打开时，用户点击背景是为了关闭菜单，不应该触发下面 App 的按钮。
        propagateComposedEvents: false 
    }

    // --- 3. 顶部状态栏 (层级：顶层) ---
    TopBar {
        id: topBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 100 // 确保始终在最上层
        
        onOpenWifiDialog: function(ssid) {
            wifiConnectDialog.selectedSsid = ssid
            wifiConnectDialog.open()
        }
        
        onOpenShutdownDialog: {
            shutdownConfirmDialog.open()
        }
        
        onOpenRebootDialog: {
            rebootConfirmDialog.open()
        }
        
        onOpenWifiMenu: {
            if (wifiMenuWindow.visible) {
                // 如果菜单已经显示，则隐藏它
                wifiMenuWindow.close()
            } else {
                // 关闭其他菜单
                systemMenuWindow.close()
                notificationMenuWindow.close()
                // 如果菜单没有显示，则显示它
                wifiMenuWindow.y = topBar.height + 5
                wifiMenuWindow.x = window.width - wifiMenuWindow.width - 80
                wifiMenuWindow.open()
                wifiMenuWindow.raise()
            }
        }
        
        onOpenSystemMenu: {
            if (systemMenuWindow.visible) {
                // 如果菜单已经显示，则隐藏它
                systemMenuWindow.close()
            } else {
                // 关闭其他菜单
                wifiMenuWindow.close()
                notificationMenuWindow.close()
                // 如果菜单没有显示，则显示它
                systemMenuWindow.y = topBar.height + 5
                systemMenuWindow.x = 5  // 左侧对齐
                systemMenuWindow.open()
                systemMenuWindow.raise()
            }
        }
        
        onOpenNotificationMenu: {
            if (notificationMenuWindow.visible) {
                // 如果菜单已经显示，则隐藏它
                notificationMenuWindow.close()
            } else {
                // 关闭其他菜单
                wifiMenuWindow.close()
                systemMenuWindow.close()
                // 【关键修复】打开通知中心时，立即清除所有新消息弹窗
                bannerModel.clear()

                // 如果菜单没有显示，则显示它
                notificationMenuWindow.y = topBar.height + 5
                notificationMenuWindow.x = window.width - notificationMenuWindow.width - 5
                notificationMenuWindow.open()
                notificationMenuWindow.raise()
            }
        }
        
        // 处理关闭所有菜单的信号
        onCloseAllMenus: {
            wifiMenuWindow.close()
            systemMenuWindow.close()
            notificationMenuWindow.close()
        }
        
        // 输入法菜单功能已移除，只保留显示功能
        // 用户可以通过系统快捷键切换输入法
    }
    
    // 连接输入法错误信号
    Connections {
        target: systemManager
        function onInputMethodError(errorMessage) {
            inputMethodErrorDialog.showError(errorMessage)
        }
    }
    
    // --- 系统菜单 (使用 Window，确保显示在所有窗口之上) ---
    Window {
        id: systemMenuWindow
        // 1. Flags: 移除 Dialog，保持浮动工具窗口属性
        flags: Qt.Window | Qt.WindowStaysOnTopHint | Qt.FramelessWindowHint | Qt.Tool
        
        // 2. 尺寸: 宽度加宽给阴影，高度动态计算
        width: 240
        height: systemMenuContent.implicitHeight
        visible: false
        
        // 3. 透明背景 (Picom 核心)
        color: "transparent"
        
        // 外层容器 (内缩布局)
        Item {
            anchors.fill: parent
            // anchors.margins: 20 // 留出阴影空间
            
            // --- 4. 阴影层 ---
            Rectangle {
                anchors.fill: bgRect
                anchors.topMargin: 2
                anchors.bottomMargin: 5
                color: Qt.rgba(0,0,0,0.15)
                radius: 10
            }

            // --- 5. 菜单实体背景 ---
            Rectangle {
                id: bgRect
                anchors.fill: parent
                color: "#FFFFFF"
                radius: 8 // Mac 菜单圆角通常较小
                
                // 极细描边
                border.color: Qt.rgba(0,0,0,0.1)
                border.width: 1
                
                clip: true // 裁切内容

                ColumnLayout {
                    id: systemMenuContent
                    width: parent.width
                    spacing: 4 // 菜单项之间留一点点间隙
                    
                    // 顶部留白
                    Item { Layout.fillWidth: true; Layout.preferredHeight: 4 }

                    // ==========================
                    // 菜单项列表 (使用组件复用)
                    // ==========================
                    SystemMenuItem {
                        text: "关于本机..."
                        onTriggered: {
                            console.info("点击了关于本机")
                            systemMenuWindow.close()
                            aboutWindow.open() // 打开关于本机窗口
                        }
                    }

                    
                    // 分割线
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        color: "#F5F5F5"
                    }

                    SystemMenuItem {
                        text: "重新启动..."
                        onTriggered: {
                            systemMenuWindow.close()
                            topBar.openRebootDialog()
                        }
                    }

                    SystemMenuItem {
                        text: "关机..."
                        onTriggered: {
                            systemMenuWindow.close()
                            topBar.openShutdownDialog()
                        }
                    }
                    
                    // 底部留白
                    Item { Layout.fillWidth: true; Layout.preferredHeight: 4 }
                }
            }
        }
        
        // 按 ESC 键关闭菜单
        Keys.onEscapePressed: systemMenuWindow.close()
        
        function open() {
            visible = true
            raise()
        }
        
        function close() {
            visible = false
        }

        // ==========================================
        // 组件: 系统菜单项 (高度复用)
        // ==========================================
        component SystemMenuItem: MenuItem {
            id: menuItem
            
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            Layout.leftMargin: 5
            Layout.rightMargin: 5 // 左右留一点边距，让蓝色高亮块不要贴边
            
            // 自定义背景 (Hover 时变蓝)
            background: Rectangle {
                radius: 4
                color: menuItem.hovered ? "#007AFF" : "transparent"
            }
            
            contentItem: RowLayout {
                spacing: 0
                anchors.fill: parent
                anchors.leftMargin: 10 // 文字左边距
                
                Text {
                    id: menuText
                    text: menuItem.text  // 使用 MenuItem 的 text 属性
                    font.pixelSize: 13
                    font.family: "Helvetica Neue"
                    // Hover 时文字变白
                    color: menuItem.hovered ? "white" : "#000000"
                    Layout.fillWidth: true
                }
            }
        }
    }
    
    // =========================================================
    // 【新增】Banner 消息通知层
    // =========================================================
    
    // 1. 临时 Banner 数据模型
    ListModel {
        id: bannerModel
    }
    
    // 2. 接收 C++ 的新消息信号
    Connections {
        target: notificationManager
        
        // 当 C++ 检测到新消息时触发
        function onNewNotification(notification) {
            console.info("QML received new notification:", notification.title)
            // 如果通知中心窗口是开着的，就不需要弹窗了
            if (notificationMenuWindow.visible) return;

            // 添加到 Banner 模型首部，显示在最上面？或者 append 显示在下面
            // 需求：卡片在上一个消息卡片下面出来 -> append
            bannerModel.append({
                "id": notification.id,
                "type": notification.type,
                "title": notification.title,
                "message": notification.message
            })
        }
    }
    
    // 3. Banner 显示列表
    ListView {
        id: bannerLayer
        // 位置：屏幕右上角，避开 TopBar
        x: Screen.width - 360
        y: 40 
        width: 360
        height: Screen.height - 40
        
        // 层级极高，显示在所有内容之上
        z: 9999 
        
        model: bannerModel
        spacing: 10
        interactive: false // 禁止滚动，只做展示
        
        // 从下往上添加，或者从上往下
        verticalLayoutDirection: ListView.TopToBottom
        
        delegate: NotificationItem {
            width: 340 // 稍微留点边距
            anchors.right: parent.right
            anchors.rightMargin: 10
            
            mode: "banner"
            
            // 数据绑定
            notificationId: model.id || ""
            type: model.type !== undefined ? model.type : 0
            title: model.title || ""
            message: model.message || ""
            
            // Banner 关闭信号处理
            onRequestClose: {
                // 从 Banner 模型中移除，不影响历史记录
                bannerModel.remove(index)
            }
            
            // 确保 Banner 不会被错误地当做删除操作处理
            onRequestDelete: {
                bannerModel.remove(index)
            }
        }
    }

    // --- 通知菜单 (使用独立的 QML 组件) ---
    NotificationWindow {
        id: notificationMenuWindow
    }
    
    // --- WebBrowser 窗口 (使用 QML WebEngine) ---
    WebBrowserWindow {
        id: webBrowserWindow
    }
    
    // 【新增】桌宠数字人窗口
    // 通过 DigitalHumanWindow 组件实现，支持透明WebRTC流
    DigitalHumanWindow {
        id: desktopPetWindow
        // 初始不可见，等待 appInit 初始化
        visible: false 
    }
    
    // 连接通知管理器的URL打开信号
    Connections {
        target: notificationManager
        function onOpenUrlRequested(url) {
            webBrowserWindow.openUrl(url)
        }
    }
    
    // --- WiFi 菜单 (使用 Window，确保显示在所有窗口之上) ---
    Window {
        id: wifiMenuWindow
        flags: Qt.Window | Qt.WindowStaysOnTopHint | Qt.FramelessWindowHint | Qt.Tool
        width: 300
        height: Math.min(wifiMenuContent.implicitHeight, 500)
        visible: false
        
        color: "transparent"
        
        Rectangle {
            anchors.fill: parent
            color: "#FFFFFF"
            radius: 10
            border.color: "#D1D1D6"
            border.width: 1
            layer.enabled: true
            layer.smooth: true
            
            ScrollView {
                id: scrollView
                anchors.fill: parent
                clip: true 
                
                ColumnLayout {
                    id: wifiMenuContent
                    width: scrollView.availableWidth
                    spacing: 0 
                    
                    // ============================================================
                    // 1. 顶部开关区域
                    // ============================================================
                    MenuItem {
                        Layout.fillWidth: true
                        height: 38
                        hoverEnabled: false
                        background: Item {}
                        contentItem: RowLayout {
                            spacing: 10
                            Text {
                                text: "Wi-Fi"
                                font.bold: true
                                font.pixelSize: 15
                                font.family: "Helvetica Neue"
                                Layout.leftMargin: 12
                                Layout.fillWidth: true
                            }
                            Switch {
                                checked: systemManager.wifiEnabled
                                Layout.rightMargin: 8
                                onClicked: systemManager.toggleWifi()
                                indicator: Rectangle {
                                    implicitWidth: 38
                                    implicitHeight: 22
                                    radius: 11
                                    color: parent.checked ? "#007AFF" : "#E5E5E5"
                                    Rectangle {
                                        x: parent.parent.checked ? 18 : 2
                                        y: 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: "white"
                                        Behavior on x { 
                                            NumberAnimation { 
                                                duration: 150;
                                                easing.type: Easing.InOutQuad  // Qt6优化：更平滑的开关动画
                                            } 
                                        }
                                        border.color: Qt.rgba(0,0,0,0.1)
                                        border.width: 1
                                    }
                                }
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: "#E5E5EA"; visible: systemManager.wifiEnabled }

                    // ============================================================
                    // 2. 当前已连接 (置顶，蓝色图标)
                    // ============================================================
                    
                    // 标题：已知网络
                    MenuItem {
                        visible: systemManager.wifiEnabled
                        Layout.fillWidth: true
                        height: 26
                        enabled: false
                        background: Item{}
                        contentItem: Text { 
                            text: "已知网络"
                            font.pixelSize: 11
                            color: "#8E8E93"
                            font.bold: true
                            verticalAlignment: Text.AlignBottom
                            bottomPadding: 4
                            leftPadding: 12 
                        }
                    }

                    // 当前连接的 WiFi
                    MenuItem {
                        visible: systemManager.wifiEnabled && systemManager.currentSsid !== ""
                        Layout.fillWidth: true
                        height: 32 
                        
                        background: Rectangle {
                            color: parent.hovered ? "#007AFF" : "transparent"
                            radius: 4
                            anchors.fill: parent
                            anchors.margins: 4
                        }
                        
                        contentItem: RowLayout {
                            spacing: 10
                            Layout.leftMargin: 12 
                            
                            Rectangle {
                                width: 20
                                height: 20
                                radius: 10
                                color: "#007AFF"
                                
                                Image {
                                    anchors.centerIn: parent
                                    source: "qrc:/assets/wified.svg"
                                    width: 12
                                    height: 12
                                    sourceSize: Qt.size(24,24)
                                }
                            }

                            Text { 
                                text: systemManager.currentSsid
                                font.bold: true
                                font.pixelSize: 13
                                color: parent.parent.hovered ? "white" : "black" 
                                Layout.fillWidth: true 
                            }
                            
                            Text { 
                                text: "🔒"
                                font.pixelSize: 11
                                color: parent.parent.hovered ? "white" : "#8E8E93"
                                Layout.rightMargin: 12 
                            }
                        }
                    }

                    // ============================================================
                    // 3. 其他已知网络 (排除当前连接)
                    // ============================================================
                    Repeater {
                        model: systemManager.knownNetworks
                        MenuItem {
                            id: knownItem
                            visible: systemManager.wifiEnabled && modelData !== systemManager.currentSsid
                            Layout.fillWidth: true
                            height: visible ? 28 : 0 
                            
                            background: Rectangle { 
                                color: knownItem.hovered ? "#007AFF" : "transparent"
                                radius: 4
                                anchors.fill: parent
                                anchors.margins: 4
                            }
                            
                            contentItem: RowLayout {
                                spacing: 10
                                Layout.leftMargin: 12
                                
                                Rectangle {
                                    width: 20
                                    height: 20
                                    radius: 10
                                    color: knownItem.hovered ? "transparent" : "#E5E5EA"
                                    
                                    Image {
                                        anchors.centerIn: parent
                                        source: "qrc:/assets/wifi.svg"
                                        width: 12
                                        height: 12
                                        sourceSize: Qt.size(24,24)
                                        opacity: knownItem.hovered ? 1.0 : 0.6
                                    }
                                }
                                
                                Text { 
                                    text: modelData
                                    font.pixelSize: 13
                                    Layout.fillWidth: true 
                                    color: knownItem.hovered ? "white" : "black"
                                }
                                
                                Text { 
                                    text: "🔒"
                                    font.pixelSize: 11
                                    Layout.rightMargin: 12 
                                    color: knownItem.hovered ? "white" : "#8E8E93"
                                }
                            }
                            onTriggered: { 
                                var savedPwd = systemManager.getSavedPassword(modelData)
                                if (savedPwd) {
                                    systemManager.connectToWifi(modelData, savedPwd)
                                    wifiMenuWindow.close()
                                }
                            }
                        }
                    }

                    // ============================================================
                    // 4. 其他网络 (Others)
                    // ============================================================
                    
                    Rectangle {
                        visible: systemManager.wifiEnabled
                        Layout.fillWidth: true
                        height: 24
                        color: "#F2F2F7"
                        
                        Text { 
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            text: "其他网络"
                            font.pixelSize: 11
                            color: "#8E8E93"
                            font.bold: true
                            verticalAlignment: Text.AlignVCenter 
                        }
                    }
                    
                    Repeater {
                        model: {
                            var list = []
                            if (!systemManager.wifiNetworks) return list
                            for (var i = 0; i < systemManager.wifiNetworks.length; i++) {
                                var ssid = systemManager.wifiNetworks[i]
                                if (ssid !== systemManager.currentSsid && 
                                    systemManager.knownNetworks.indexOf(ssid) === -1) {
                                    list.push(ssid)
                                }
                            }
                            return list
                        }
                        
                        MenuItem {
                            id: otherItem
                            visible: systemManager.wifiEnabled
                            Layout.fillWidth: true
                            height: 28
                            
                            background: Rectangle { 
                                color: otherItem.hovered ? "#007AFF" : "transparent"
                                radius: 4
                                anchors.fill: parent
                                anchors.margins: 4
                            }
                            
                            contentItem: RowLayout {
                            spacing: 10
                            Layout.leftMargin: 12
                            
                            Rectangle {
                                width: 20
                                height: 20
                                radius: 10
                                color: otherItem.hovered ? "transparent" : "#E5E5EA"
                                
                                Image {
                                    anchors.centerIn: parent
                                    source: "qrc:/assets/wifi.svg"
                                    width: 12
                                    height: 12
                                    sourceSize: Qt.size(24,24)
                                    opacity: otherItem.hovered ? 1.0 : 0.6
                                }
                            }
                            
                            Text { 
                                text: modelData
                                font.pixelSize: 13
                                Layout.fillWidth: true 
                                color: otherItem.hovered ? "white" : "black"
                            }
                            
                            Text { 
                                text: "🔒"
                                font.pixelSize: 11
                                Layout.rightMargin: 12 
                                color: otherItem.hovered ? "white" : "#8E8E93"
                            }
                            }
                            onTriggered: {
                                topBar.selectedWifiSsid = modelData
                                wifiMenuWindow.close()
                                topBar.openWifiDialog(modelData)
                            }
                        }
                    }
                }
            } 
        }
        
        // 按 ESC 键关闭菜单
        Keys.onEscapePressed: {
            wifiMenuWindow.close()
        }
        
        function open() {
            visible = true
            raise()
        }
        
        function close() {
            visible = false
        }
    }
    
    // --- WiFi 密码输入对话框 (顶层窗口) ---
    Window {
        id: wifiConnectDialog
        
        // 1. 修改 Flags: 移除 Qt.Dialog，确保无系统边框干扰
        flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        
        // 2. 增加尺寸: 内容(450x210) + 40px (给阴影留空间)
        width: 450
        height: 210
        
        // 3. 核心: 设置透明背景 (Picom 会处理它)
        color: "transparent"
        
        visible: false
        modality: Qt.ApplicationModal
        
        property string selectedSsid: ""
        
        // 居中显示
        x: (Screen.width - width) / 2
        y: (Screen.height - height) / 2
        
        // 外层容器
        Item {
            anchors.fill: parent
            
            // --- 4. 模拟阴影层 ---
            Rectangle {
                width: 450
                height: 210
                anchors.centerIn: parent
                anchors.verticalCenterOffset: 4 // 向下偏移
                
                color: Qt.rgba(0, 0, 0, 0.2) // 20% 透明度的黑色阴影
                radius: 16 // 阴影圆角比主卡片稍大
                
                // 第二层淡阴影 (可选，增加柔和度)
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width + 2
                    height: parent.height + 2
                    color: Qt.rgba(0, 0, 0, 0.05)
                    radius: 16
                    z: -1
                }
            }

            // --- 5. 实体背景层 (Mac 风格灰白底) ---
            Rectangle {
                id: dialogRectWifi
                width: 450
                height: 210
                anchors.centerIn: parent // 居中悬浮
                
                color: "#ECECEC" // Mac 弹窗经典底色
                radius: 12
                
                // 极细描边
                border.color: "#C0C0C0"
                border.width: 1
                
                // 抗锯齿
                antialiasing: true
                layer.enabled: true
                layer.smooth: true
                
                // --- 原始内容布局 ---
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 12
                    
                    RowLayout {
                        spacing: 20
                        Layout.fillWidth: true
                        
                        // WiFi 图标
                        Item {
                            Layout.preferredWidth: 64
                            Layout.preferredHeight: 64
                            Image {
                                anchors.centerIn: parent
                                source: "qrc:/assets/wifi.svg"
                                width: 56
                                height: 56
                                sourceSize.width: 56
                                sourceSize.height: 56
                            }
                        }
                        
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            
                            Text {
                                text: "The Wi-Fi network <b>\"" + wifiConnectDialog.selectedSsid + "\"</b> requires a WPA2 password."
                                font.pixelSize: 13
                                font.family: "Helvetica Neue"
                                color: "black"
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                                textFormat: Text.RichText
                            }
                            
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                
                                Text {
                                    text: "Password:"
                                    font.bold: true
                                    font.pixelSize: 13
                                    color: "black"
                                    Layout.alignment: Qt.AlignVCenter
                                }
                                
                                TextField {
                                    id: wifiPasswordField
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 34
                                    echoMode: TextField.Password
                                    font.pixelSize: 13
                                    color: "black"
                                    selectByMouse: true
                                    verticalAlignment: TextInput.AlignVCenter
                                    // 修正 padding，让光标垂直居中
                                    topPadding: 6 
                                    bottomPadding: 6
                                    leftPadding: 8
                                    
                                    inputMethodHints: Qt.ImhNone
                                    
                                    // 输入法焦点修正逻辑
                                    Connections {
                                        target: systemManager
                                        function onCurrentInputMethodChanged() {
                                            if (wifiPasswordField.activeFocus) {
                                                var hadFocus = wifiPasswordField.activeFocus
                                                wifiPasswordField.focus = false
                                                Qt.callLater(function() {
                                                    if (hadFocus) {
                                                        wifiPasswordField.forceActiveFocus()
                                                        if (Qt.inputMethod) {
                                                            Qt.inputMethod.update(Qt.ImQueryInput)
                                                        }
                                                    }
                                                })
                                            }
                                        }
                                    }
                                    
                                    background: Rectangle {
                                        color: "#FFFFFF"
                                        border.color: parent.activeFocus ? "#007AFF" : "#C0C0C0"
                                        radius: 4
                                    }
                                    
                                    onAccepted: {
                                        if (text.length > 0) {
                                            systemManager.connectToWifi(wifiConnectDialog.selectedSsid, wifiPasswordField.text)
                                            wifiConnectDialog.visible = false
                                        }
                                    }
                                }
                            }
                            
                            CheckBox {
                                id: showPasswordCheck
                                text: "Show password"
                                font.pixelSize: 12
                                Layout.leftMargin: 70
                                
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    color: "black"
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: parent.indicator.width + parent.spacing
                                }
                                
                                onCheckedChanged: {
                                    wifiPasswordField.echoMode = checked ? TextField.Normal : TextField.Password
                                }
                            }
                        }
                    }
                    
                    // 底部按钮区域
                    Rectangle {
                        Layout.fillWidth: true
                        height: 50
                        color: "transparent"
                        
                        RowLayout {
                            anchors.right: parent.right
                            anchors.rightMargin: 20
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 12
                            
                            Button {
                                text: "Cancel"
                                Layout.preferredHeight: 28
                                Layout.preferredWidth: 70
                                
                                background: Rectangle {
                                    color: "white"
                                    radius: 5
                                    border.color: parent.down ? "#999" : "#C0C0C0"
                                }
                                
                                contentItem: Text {
                                    text: parent.text
                                    color: "black"
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 13
                                }
                                
                                onClicked: {
                                    wifiConnectDialog.visible = false
                                    wifiPasswordField.text = ""
                                }
                            }
                            
                            Button {
                                text: "Join"
                                Layout.preferredHeight: 28
                                Layout.preferredWidth: 70
                                enabled: wifiPasswordField.text.length > 0
                                
                                background: Rectangle {
                                    color: parent.enabled ? "#007AFF" : "#A0A0A0"
                                    radius: 5
                                }
                                
                                contentItem: Text {
                                    text: parent.text
                                    color: "white"
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.bold: true
                                    font.pixelSize: 13
                                }
                                
                                onClicked: {
                                    systemManager.connectToWifi(wifiConnectDialog.selectedSsid, wifiPasswordField.text)
                                    wifiConnectDialog.visible = false
                                    wifiPasswordField.text = ""
                                }
                            }
                        }
                    }
                }
            }
        }
        
        function open() {
            wifiPasswordField.text = ""
            wifiPasswordField.forceActiveFocus()
            visible = true
            raise()
        }
    }

    // --- 关机确认对话框 (顶层窗口) ---
    Window {
        id: shutdownConfirmDialog
        
        // 1. 修改 Flags: 移除 Qt.Dialog，只保留 Window 和无边框
        flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        
        // 2. 增加尺寸: 内容(380x160) + 40px (给阴影和透明边缘留空间)
        width: 380
        height: 160
        
        // 3. 核心: 窗口设为透明，Picom 会处理它
        color: "transparent"
        
        visible: false
        modality: Qt.ApplicationModal
        
        // 居中显示
        x: (Screen.width - width) / 2
        y: (Screen.height - height) / 2
            
        // 外层容器
        Item {
            anchors.fill: parent
            
            // --- 4. 模拟 macOS 阴影层 ---
            // 虽然 Picom 自带阴影，但手动画一个可以控制得更细腻
            Rectangle {
                width: 380
                height: 160
                anchors.centerIn: parent
                anchors.verticalCenterOffset: 4 // 向下偏移
                
                color: Qt.rgba(0, 0, 0, 0.2) // 20% 黑色
                radius: 16 // 阴影圆角稍大
                
                // 第二层淡阴影，增加模糊感
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width + 4
                    height: parent.height + 4
                    color: Qt.rgba(0, 0, 0, 0.1)
                    radius: 16
                    z: -1
                }
            }

            // --- 5. 实体白色背景 ---
            Rectangle {
                id: mainCard
                width: 380
                height: 160
                anchors.centerIn: parent // 居中悬浮
                
                color: "#FFFFFF"
                radius: 12
                antialiasing: true
                
                // 极细描边
                border.color: Qt.rgba(0, 0, 0, 0.1)
                border.width: 1
                
                // --- 原始内容保持不变 ---
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 20

                    // 左侧图标
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        width: 64
                        height: 64
                        color: "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: "⏻"
                            font.pixelSize: 56
                            color: "#FF3B30"
                        }
                    }

                    // 右侧内容
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 8

                        Text {
                            text: "确定要关闭系统吗？"
                            font.pixelSize: 15
                            font.bold: true
                            color: "#1D1D1F"
                            font.family: "Helvetica Neue"
                            Layout.fillWidth: true
                            Layout.topMargin: 5
                        }

                        Text {
                            text: "如果您现在关机，所有未保存的文档和工作将会丢失。"
                            font.pixelSize: 13
                            color: "#666666"
                            font.family: "Helvetica Neue"
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            lineHeight: 1.2
                        }
                        
                        Item { Layout.fillHeight: true }

                        RowLayout {
                            Layout.alignment: Qt.AlignRight
                            spacing: 12

                            Button {
                                id: btnCancelShutdown
                                text: "取消"
                                Layout.preferredHeight: 32
                                Layout.preferredWidth: 80
                                
                                background: Rectangle {
                                    radius: 5
                                    color: btnCancelShutdown.down ? "#E5E5E5" : "#FFFFFF"
                                    border.color: "#D1D1D6"
                                    border.width: 1
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: "#1D1D1F"
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 13
                                    font.weight: Font.Medium
                                }
                                onClicked: {
                                    shutdownConfirmDialog.visible = false
                                }
                            }

                            Button {
                                id: btnConfirmShutdown
                                text: "关机"
                                Layout.preferredHeight: 32
                                Layout.preferredWidth: 80
                                
                                background: Rectangle {
                                    radius: 5
                                    color: btnConfirmShutdown.down ? "#D73A2F" : "#FF3B30"
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: "white"
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 13
                                    font.bold: true
                                }
                                onClicked: {
                                    systemManager.shutdown()
                                    shutdownConfirmDialog.visible = false
                                }
                            }
                        }
                    }
                }
            }
        }
        
        function open() {
            visible = true
            raise()
        }
    }

    // --- 重启确认对话框 (顶层窗口) ---
    Window {
        id: rebootConfirmDialog
        
        // 1. 标志位：只保留 Window 和 无边框
        // 注意：有些系统上 Qt.Dialog 会导致强制黑色背景，务必去掉
        flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        
        // 2. 窗口尺寸：内容(380x160) + 四周阴影区域(40)
        width: 380
        height: 160
        
        // 3. 必须显式设置为透明
        color: "transparent"
        
        visible: false
        modality: Qt.ApplicationModal
        
        // 屏幕居中
        x: (Screen.width - width) / 2
        y: (Screen.height - height) / 2

        // 4. 背景容器
        Item {
            id: container
            // 让容器填满窗口
            anchors.fill: parent
            
            // --- 阴影层 ---
            Rectangle {
                id: shadow
                // 阴影大小等于白色卡片大小
                width: 380
                height: 160
                anchors.centerIn: parent
                // 向下偏移一点点，模拟光照
                anchors.verticalCenterOffset: 4
                
                radius: 14
                color: Qt.rgba(0, 0, 0, 0.25) // 黑色半透明
                
                // 简单的模糊模拟：让阴影层稍微比白色背景大一点点，透明度低一点
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width + 4
                    height: parent.height + 4
                    radius: 16
                    color: Qt.rgba(0, 0, 0, 0.1)
                    z: -1
                }
            }

            // --- 实体白色背景 ---
            Rectangle {
                id: rebootMainCard
                width: 380
                height: 160
                anchors.centerIn: parent // 绝对居中，四周留出透明空隙
                
                color: "#FFFFFF"
                radius: 12
                antialiasing: true
                
                // 极细的灰色描边，增强质感
                border.color: Qt.rgba(0,0,0,0.1)
                border.width: 1

                // --- 内容区域 ---
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 20

                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        width: 64; height: 64
                        color: "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: "↺"
                            font.pixelSize: 56; font.bold: true; color: "#FF9F0A"
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; spacing: 8
                        Text {
                            text: "确定要重启系统吗？"
                            font.pixelSize: 15; font.bold: true; color: "#1D1D1F"
                            font.family: "Helvetica Neue"
                            Layout.fillWidth: true; Layout.topMargin: 5
                        }
                        Text {
                            text: "系统将立即重新启动。请确保您已保存所有正在进行的工作。"
                            font.pixelSize: 13; color: "#666666"; font.family: "Helvetica Neue"
                            Layout.fillWidth: true; wrapMode: Text.Wrap; lineHeight: 1.2
                        }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Layout.alignment: Qt.AlignRight; spacing: 12
                            Button {
                                text: "取消"
                                Layout.preferredHeight: 32; Layout.preferredWidth: 80
                                background: Rectangle { radius: 5; color: "#FFFFFF"; border.color: "#D1D1D6"; border.width: 1 }
                                contentItem: Text { text: parent.text; color: "#1D1D1F"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.pixelSize: 13 }
                                onClicked: rebootConfirmDialog.visible = false
                            }
                            Button {
                                text: "重启"
                                Layout.preferredHeight: 32; Layout.preferredWidth: 80
                                background: Rectangle { color: "#FF9F0A"; radius: 5 }
                                contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true; font.pixelSize: 13 }
                                onClicked: { systemManager.reboot(); rebootConfirmDialog.visible = false }
                            }
                        }
                    }
                }
            }
        }
        
        function open() {
            visible = true
            raise()
        }
    }

    // --- 【新增】关于本机窗口 (About This Mac 风格) ---
    Window {
        id: aboutWindow
        // 无边框，浮动，置顶
        flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        
        // 尺寸 (包含阴影区域)
        width: 300
        height: 380
        
        color: "transparent"
        visible: false
        
        // 屏幕居中
        x: (Screen.width - width) / 2
        y: (Screen.height - height) / 2
        
        Item {
            anchors.fill: parent
            
            // 1. 阴影层
            Rectangle {
                width: 300
                height: 380
                anchors.centerIn: parent
                anchors.verticalCenterOffset: 4
                color: Qt.rgba(0,0,0,0.2)
                radius: 16
                // 第二层模糊
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width + 4
                    height: parent.height + 4
                    color: Qt.rgba(0,0,0,0.05)
                    radius: 16
                    z: -1
                }
            }
            
            // 2. 主体卡片 (Mac 风格灰底)
            Rectangle {
                width: 300
                height: 380
                anchors.centerIn: parent
                color: "#F5F5F7" // 经典的浅灰背景
                radius: 12
                border.color: Qt.rgba(0,0,0,0.1)
                border.width: 1
                antialiasing: true
                clip: true

                // 3. 红绿灯关闭按钮 (左上角 - 符合 Mac 规范)
                Row {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: 12
                    spacing: 8
                    
                    // --- [修改点] 关闭按钮 (红色) ---
                    Rectangle {
                        width: 12; height: 12; radius: 6
                        color: "#FF5F57"
                        border.color: "#E0443E"; border.width: 1
                        
                        // 【新增】悬停时显示的 X
                        Text {
                            anchors.centerIn: parent
                            // 稍微上移一点点以视觉居中
                            anchors.verticalCenterOffset: -0.5 
                            text: "×" // 乘号符号比 x 更像关闭图标
                            color: "#4D0000" // 深红色或黑色
                            font.pixelSize: 10
                            font.bold: true
                            visible: closeMouseArea.containsMouse // 仅悬停时显示
                        }

                        MouseArea {
                            id: closeMouseArea
                            anchors.fill: parent
                            hoverEnabled: true // 开启悬停检测
                            cursorShape: Qt.PointingHandCursor
                            onClicked: aboutWindow.close()
                        }
                    }
                }

                // 4. 内容布局 (保持不变)
                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 16
                    width: parent.width
                    
                    // 系统图标
                    Item {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 100
                        Layout.preferredHeight: 100
                        
                        Image {
                            id: osImg
                            anchors.fill: parent
                            source: "qrc:/assets/os.jpg"
                            fillMode: Image.PreserveAspectCrop
                            smooth: true
                            mipmap: true
                            visible: false // 隐藏原始图，使用遮罩
                        }
                        
                        // 圆角遮罩
                        Rectangle {
                            id: mask
                            anchors.fill: parent
                            radius: 50 // 圆形图标
                            visible: false
                        }
                        
                        OpacityMask {
                            anchors.fill: osImg
                            source: osImg
                            maskSource: mask
                        }
                    }

                    // 系统名称
                    Text {
                        text: "INT AIOS"
                        font.pixelSize: 24
                        font.bold: true
                        font.family: "Helvetica Neue"
                        color: "#1D1D1F"
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 5
                    }
                    
                    // 版本信息
                    Text {
                        text: "系统版本：v1.0.0"
                        font.pixelSize: 13
                        color: "#86868b" // 次级文本灰色
                        font.family: "Helvetica Neue"
                        Layout.alignment: Qt.AlignHCenter
                    }
                    
                    // 分割线
                    Rectangle {
                        Layout.preferredWidth: 240
                        Layout.preferredHeight: 1
                        color: "#D1D1D6"
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 10
                        Layout.bottomMargin: 10
                    }
                    
                    // 设备号等详细信息
                    Column {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 4
                        
                        Row {
                            spacing: 5
                            anchors.horizontalCenter: parent.horizontalCenter
                            Text { 
                                text: "设备号："
                                font.pixelSize: 12; font.bold: true; color: "#1D1D1F" 
                            }
                            Text { 
                                text: "xxxxxx" 
                                font.pixelSize: 12; color: "#1D1D1F" 
                            }
                        }
                    }
                    
                    // 底部版权
                    Text {
                        text: "© 2025 INT AIOS Inc."
                        font.pixelSize: 10
                        color: "#999999"
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 20
                    }
                }
            }
        }
        
        function open() {
            visible = true
            raise()
            requestActivate()
        }
        
        function close() {
            visible = false
        }
    }
    
    // --- 输入法错误对话框 ---
    Window {
        id: inputMethodErrorDialog
        flags: Qt.Window | Qt.Dialog | Qt.WindowStaysOnTopHint | Qt.FramelessWindowHint
        width: 500
        height: errorDialogContent.implicitHeight + 80
        visible: false
        modality: Qt.ApplicationModal
        
        property string errorMessage: ""
        
        color: "#FFFFFF"
        
        // 居中显示
        x: (Screen.width - width) / 2
        y: (Screen.height - height) / 2
        
        Rectangle {
            anchors.fill: parent
            color: "#FFFFFF"
            radius: 12
            border.color: Qt.rgba(0, 0, 0, 0.1)
            border.width: 1
            layer.enabled: true
            layer.smooth: true
            
            ColumnLayout {
                id: errorDialogContent
                anchors.fill: parent
                anchors.margins: 20
                spacing: 16
                
                Text {
                    text: "输入法错误"
                    font.pixelSize: 18
                    font.bold: true
                    color: "#FF3B30"
                    font.family: "Helvetica Neue"
                }
                
                Text {
                    text: inputMethodErrorDialog.errorMessage
                    font.pixelSize: 13
                    color: "#1D1D1F"
                    font.family: "Helvetica Neue"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                
                RowLayout {
                    Layout.alignment: Qt.AlignRight
                    spacing: 12
                    
                    Button {
                        text: "打开配置工具"
                        Layout.preferredHeight: 32
                        Layout.preferredWidth: 120
                        
                        background: Rectangle {
                            radius: 5
                            color: parent.down ? "#E5E5E5" : "#FFFFFF"
                            border.color: "#D1D1D6"
                            border.width: 1
                        }
                        
                        contentItem: Text {
                            text: parent.text
                            color: "#1D1D1F"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 13
                        }
                        
                        onClicked: {
                            systemManager.openInputMethodConfig()
                            inputMethodErrorDialog.visible = false
                        }
                    }
                    
                    Button {
                        text: "确定"
                        Layout.preferredHeight: 32
                        Layout.preferredWidth: 80
                        
                        background: Rectangle {
                            radius: 5
                            color: parent.down ? "#D73A2F" : "#FF3B30"
                        }
                        
                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 13
                            font.bold: true
                        }
                        
                        onClicked: {
                            inputMethodErrorDialog.visible = false
                        }
                    }
                }
            }
        }
        
        function showError(message) {
            errorMessage = message
            visible = true
            raise()
        }
    }
    
    // 输入法菜单已移除
    // 用户可以通过系统快捷键切换输入法，TopBar 会实时显示当前输入法状态

    // --- 4. 底部 Dock 栏 (修改：现已成为独立顶层窗口) ---
    // 修改原因：为了确保 Dock 处于“最顶层”，我们必须通过坐标而非 anchors 来定位独立窗口。
    // 同时通过控制 visible 来响应登录状态。
    Dock {
        id: bottomDock
        
        // 坐标定位：屏幕底部水平居中
        x: (Screen.width - width) / 2
        // y 坐标逻辑：屏幕高度 - Dock高度 - 底部留白(15px)
        // y: Screen.height - height - 15
        y: Screen.height - height
        
        // 只有登录后且主窗口可见时才显示
        visible: appManager.isLoggedIn && window.visible
        
        // 【关键修改 3】确保 Dock 生成后立即置顶
        Component.onCompleted: {
            if (visible) raise()
        }
    }
    
    // 逻辑连接
    Connections {
        target: appManager
        function onIsLoggedInChanged() {
            if (appManager.isLoggedIn) {
                stackView.replace(homePage)
            } else {
                stackView.replace(loginPage)
            }
        }
    }

    // 【新增】系统级通知层 (放在最上层，但在 Loading 之下)
    NotificationManager {
        id: notificationLayer
    }
    
    // 【新增】将通用 Loading 组件放在 main 的最底层，使其覆盖所有页面
    GlobalLoading {
        id: globalLoading
        // 直接绑定 C++ 的 isLoading 属性
        // 只要 systemUtils 里的计数器 > 0，这里就会显示
        visible: systemUtils.isLoading
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/NotificationCenter.qml
```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects 

Item {
    id: root
    visible: false
    
    // --- 布局属性 ---
    width: 360
    // 高度跟随父容器，减去 TopBar(32) 和底部 Dock 区域的预留
    height: parent.height - 40 
    
    // 初始位置：屏幕右侧外 (隐藏状态)
    x: parent.width 
    y: 32 // TopBar 高度
    
    z: 9000 // 确保在壁纸之上，Loading 之下
    
    // --- 状态控制 ---
    property bool isOpen: false
    // 堆叠状态：默认 false (折叠/堆叠)，true (展开列表)
    property bool isExpanded: false 

    // --- 核心 API ---
    function open() {
        isOpen = true
        // 每次打开时，如果消息多于1条，默认折叠
        if (notifList.count > 1) isExpanded = false
        else isExpanded = true
    }
    
    function close() {
        isOpen = false
    }
    
    function toggle() {
        if (isOpen) close()
        else open()
    }

    // --- 滑入滑出动画 ---
    states: [
        State {
            name: "OPEN"
            when: isOpen
            PropertyChanges { target: root; x: parent.width - width - 10 } // 滑入屏幕
        },
        State {
            name: "CLOSED"
            when: !isOpen
            PropertyChanges { target: root; x: parent.width } // 滑出屏幕
        }
    ]

    transitions: Transition {
        NumberAnimation { 
            properties: "x"
            duration: 350
            easing.type: Easing.OutQuart
        }
    }

    // --- 界面内容 ---
    ListView {
        id: notifList
        anchors.fill: parent
        
        // 边距
        anchors.margins: 10
        anchors.topMargin: 20
        
        // 【关键】允许堆叠的卡片阴影溢出
        clip: false 
        
        // --- 【核心逻辑】堆叠效果 ---
        // 展开时：正间距 15
        // 折叠时：负间距 -90 (卡片大部分重叠)
        spacing: isExpanded ? 15 : -90 
        
        // 间距变化动画
        Behavior on spacing { NumberAnimation { duration: 400; easing.type: Easing.OutQuart } }
        
        // 折叠时禁止滚动
        interactive: isExpanded

        // 数据源
        model: notificationManager ? notificationManager.getAllNotifications() : []
        
        // --- 卡片代理 ---
        delegate: Item {
            // 占位容器
            width: notifList.width
            height: 110 // 固定高度占位，确保堆叠计算准确
            
            // --- 【核心逻辑】层级控制 ---
            // 最新的消息 (index 0) 在最上面
            z: 1000 - index 
            
            // 折叠时，只显示前 3 张，其他的隐藏优化性能
            visible: root.isExpanded || index < 3

            NotificationItem {
                id: itemCard
                anchors.centerIn: parent
                // 宽度占满
                width: parent.width 
                
                mode: "center" 
                
                // --- 【核心逻辑】视觉差缩放 ---
                // 折叠时：后面的卡片依次变小
                scale: (!root.isExpanded && index > 0) ? (1.0 - index * 0.05) : 1.0
                // 缩放动画
                Behavior on scale { NumberAnimation { duration: 400; easing.type: Easing.OutQuart } }
                
                // 数据绑定
                notificationId: modelData.id || ""
                type: modelData.type !== undefined ? modelData.type : 0
                title: modelData.title || ""
                message: modelData.message || ""
                
                // --- 点击交互 ---
                MouseArea {
                    anchors.fill: parent
                    // 如果处于折叠状态，拦截点击用于展开
                    enabled: !root.isExpanded
                    onClicked: {
                        root.isExpanded = true
                    }
                }
                
                // 删除回调
                onRequestDelete: {
                    if (notificationManager) notificationManager.removeNotification(notificationId)
                }
            }
        }
        
        // --- 底部清除按钮 ---
        footer: Item {
            // 只有有消息时才显示
            visible: notifList.count > 0
            
            width: notifList.width
            height: 60
            
            // 按钮容器
            Rectangle {
                id: clearBtn
                width: 100; height: 32
                radius: 16
                anchors.centerIn: parent
                
                // 动态位置调整：折叠时离上面近一点
                y: root.isExpanded ? 0 : -20 
                Behavior on y { NumberAnimation { duration: 400; easing.type: Easing.OutQuart } }

                // Mac 风格灰色按钮
                color: clearMouse.pressed ? "#D1D1D6" : "#FFFFFF"
                border.color: Qt.rgba(0,0,0,0.1)
                border.width: 1
                
                // 按钮阴影
                layer.enabled: true
                layer.effect: DropShadow {
                    radius: 4; samples: 8; color: Qt.rgba(0,0,0,0.1); verticalOffset: 1
                }
                
                Text {
                    anchors.centerIn: parent
                    text: "Clear"
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: "#1D1D1F"
                }
                
                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (notificationManager) notificationManager.clearAllNotifications()
                    }
                }
            }
        }
    }
    
    // 空状态提示 (可选)
    Item {
        anchors.fill: parent
        visible: notifList.count === 0 && !root.isExpanded // 只在静止时显示
        z: -1
        
        Column {
            anchors.centerIn: parent
            spacing: 10
            Text { 
                text: "没有新通知"
                color: "white" // 假设壁纸较深
                font.pixelSize: 16
                font.bold: true
                opacity: 0.8
                style: Text.Outline; styleColor: Qt.rgba(0,0,0,0.5)
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/NotificationItem.qml
```qml
import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts 

Item {
    id: rootItem
    
    property string notificationId: ""
    property int type: 0 
    property string title: ""
    property string message: ""
    property int duration: 10000 // 10秒倒计时
    property string mode: "banner" 

    property bool isExpanded: false
    property bool isStacked: false

    signal requestClose()
    signal requestDelete()

    height: bgRect.height 
    opacity: 1 
    
    // 进入动画
    transform: Translate { id: trans; x: 0 }
    Component.onCompleted: {
        if (mode === "banner") {
            trans.x = 400 
            slideInAnim.start()
            // 启动进度条动画
            progressAnim.start()
        }
    }

    NumberAnimation {
        id: slideInAnim
        target: trans; property: "x"; to: 0; duration: 450; easing.type: Easing.OutQuart
    }

    // 退出动画
    SequentialAnimation {
        id: fadeOutAnim
        NumberAnimation { target: rootItem; property: "opacity"; to: 0; duration: 300 }
        ScriptAction { script: rootItem.requestClose() }
    }

    clip: false 

    Rectangle {
        id: bgRect
        width: parent.width
        
        // 注意：这里需要把 clip 设为 true，否则进度条圆角部分会溢出
        // 但如果 clip=true，阴影可能会被切。
        // 最佳方案是让进度条处于一个独立的容器内，或者自己处理圆角。
        // 这里为了简单，我们把进度条放在最底层，且让 bgRect clip=true (仅当有进度条时)
        clip: isStacked || mode === "banner"
        
        height: isStacked ? 110 : (contentCol.implicitHeight + 24)
        Behavior on height { NumberAnimation { duration: 450; easing.type: Easing.OutQuart } }
        
        radius: 18
        color: Qt.rgba(0.95, 0.95, 0.95, 0.95)
        border.color: Qt.rgba(0.6, 0.6, 0.6, 0.3) 
        border.width: 1

        // 【新增】倒计时进度条
        Rectangle {
            id: progressBar
            visible: mode === "banner"
            height: 4
            color: "#007AFF" // 进度条颜色
            opacity: 0.8
            
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            
            // 初始宽度填满
            width: parent.width 
        }

        // 【新增】进度条动画 (代替 Timer)
        NumberAnimation {
            id: progressAnim
            target: progressBar
            property: "width"
            from: bgRect.width // 从满
            to: 0              // 到空
            duration: rootItem.duration
            running: false // 手动启动
            
            onFinished: {
                // 动画走完，关闭 Banner
                fadeOutAnim.start()
            }
        }

        MouseArea {
            id: hoverArea
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton 
            
            // 【关键】鼠标悬停暂停倒计时
            onEntered: {
                if (mode === "banner") progressAnim.pause()
            }
            onExited: {
                if (mode === "banner") progressAnim.resume()
            }
            
            onClicked: {
                if (mode === "center" && !isStacked) {
                    rootItem.isExpanded = !rootItem.isExpanded
                } else if (mode === "banner") {
                    fadeOutAnim.start()
                }
            }
        }

        ColumnLayout {
            id: contentCol
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 12
            // 如果是 banner 模式，底部留点空间给进度条
            anchors.bottomMargin: mode === "banner" ? 16 : 12
            spacing: 8

            // ... [头部和内容代码保持不变] ...
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                Rectangle {
                    width: 20; height: 20; radius: 5
                    color: type === 1 ? "#FF9F0A" : (type === 2 ? "#FF3B30" : "#007AFF")
                    Text { anchors.centerIn: parent; text: type === 1 ? "!" : (type === 2 ? "×" : "i"); color: "white"; font.bold: true; font.pixelSize: 12 }
                }
                Text { text: title; color: "#1D1D1F"; font.pixelSize: 13; font.bold: true; font.family: "Helvetica Neue"; Layout.fillWidth: true; elide: Text.ElideRight }
                Text { text: "刚刚"; color: "#8E8E93"; font.pixelSize: 11 }
            }

            Text {
                id: msgText
                Layout.fillWidth: true; Layout.topMargin: -2
                text: message; color: "#1D1D1F"; font.pixelSize: 13; font.family: "Helvetica Neue"; wrapMode: Text.Wrap; lineHeight: 1.2
                maximumLineCount: (isStacked || !rootItem.isExpanded) ? 2 : 65535; elide: Text.ElideRight
            }
        }
    }

    // ... [关闭按钮代码保持不变] ...
    Rectangle {
        id: closeBtn
        width: 20; height: 20; radius: 10
        color: "#8E8E93"
        anchors.top: bgRect.top; anchors.left: bgRect.left; anchors.margins: -6 
        z: 999 
        visible: !isStacked && (hoverArea.containsMouse || closeMouse.containsMouse)
        Text { anchors.centerIn: parent; text: "×"; font.pixelSize: 14; color: "white"; anchors.verticalCenterOffset: -1 }
        MouseArea {
            id: closeMouse
            anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
            onEntered: parent.color = "#1D1D1F"
            onExited: parent.color = "#8E8E93"
            onClicked: {
                if (mode === "banner") fadeOutAnim.start()
                else rootItem.requestDelete()
            }
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/NotificationManager.qml
```qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15 // 【新增】引入 Window 模块

/**
 * 修改说明：
 * 1. 将根节点改为 Window，实现桌面级悬浮通知。
 * 2. 设置 flags 去除边框并置顶。
 * 3. 背景设置为透明，仅显示列表内容。
 * 4. 坐标系改为基于 Screen 的绝对定位。
 */
Window {
    id: notificationWindow
    
    // --- 窗口基础配置 ---
    visible: true
    // 宽度与 Item 保持一致
    width: 360 
    // 高度占满屏幕垂向空间 (减去顶部留白)
    height: Screen.height - y
    
    // 【关键】定位到屏幕右上角
    x: Screen.width - width - 10
    y: 50
    
    // 【关键】透明背景 + 无边框 + 置顶 + 工具窗口(不占任务栏)
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    
    // 列表模型 (保持不变)
    ListModel {
        id: notificationModel
    }

    ListView {
        id: listView
        anchors.fill: parent
        // 增加边距，防止阴影/动画被窗口边缘裁切
        anchors.margins: 10
        anchors.rightMargin: 20 // 右侧多留点空隙给阴影
        
        model: notificationModel
        spacing: 15 
        verticalLayoutDirection: ListView.TopToBottom
        
        // 禁止由于拖拽导致的窗口事件冲突，通知通常不需要滚动或仅需滚轮
        interactive: contentHeight > height 
        clip: false 
        
        delegate: NotificationTipItem {
            // 数据传递
            type: model.type
            title: model.title
            message: model.message
            duration: model.duration
            
            // 宽度适配 ListView (减去 margins)
            width: ListView.view.width - ListView.view.anchors.rightMargin - ListView.view.anchors.leftMargin
            
            // 监听关闭请求
            onRequestClose: {
                if (index >= 0 && index < notificationModel.count) {
                    notificationModel.remove(index)
                }
            }
        }

        // --- 动画配置 (保持不变) ---

        // 1. 进场
        add: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1.0; duration: 400; easing.type: Easing.OutCubic }
            NumberAnimation { property: "x"; from: 50; to: 0; duration: 400; easing.type: Easing.OutBack }
        }

        // 2. 离场
        remove: Transition {
            ParallelAnimation {
                NumberAnimation { property: "opacity"; to: 0; duration: 300 }
                NumberAnimation { property: "height"; to: 0; duration: 300; easing.type: Easing.InOutQuad }
            }
        }

        // 3. 位移
        displaced: Transition {
            NumberAnimation { property: "y"; duration: 400; easing.type: Easing.OutCubic }
        }
    }

    // 接收 C++ 信号 (保持不变)
    Connections {
        target: systemUtils
        function onNotificationRequested(type, title, message, duration) {
            if (notificationModel.count >= 5) {
                notificationModel.remove(0) 
            }
            
            notificationModel.append({
                "type": type,
                "title": title,
                "message": message,
                "duration": duration
            })
            
            // 【可选】收到通知时确保窗口显示并置顶 (防止被意外最小化)
            notificationWindow.raise()
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/NotificationTipItem.qml
```qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: rootItem
    
    // --- 外部数据 ---
    property int type: 0 
    property string title: ""
    property string message: ""
    property int duration: 3000
    
    signal requestClose()

    // 【修改】宽度不再固定为 340，而是默认跟随父级或由外部指定
    // 这样在 Manager 中调整 Window 宽度时，Item 能自适应
    width: 340 
    height: bgRect.height 
    
    opacity: 1 

    // --- 配色系统 (保持不变) ---
    readonly property var config: {
        switch(type) {
            case 1: return { "main": "#F59E0B", "bg": "#FFF7ED", "icon": "!" };
            case 2: return { "main": "#EF4444", "bg": "#FEF2F2", "icon": "✕" };
            default: return { "main": "#3B82F6", "bg": "#EFF6FF", "icon": "i" };
        }
    }

    // --- 卡片背景 ---
    Rectangle {
        id: bgRect
        // 【修改】确保背景宽度填满 Item 宽度，允许留出微小边距供阴影显示
        width: parent.width - 6 
        anchors.centerIn: parent
        
        height: contentLayout.height + 36 
        
        radius: 8
        color: "#FFFFFF"
        
        border.color: "#E5E7EB" 
        border.width: 1
        
        // 模拟阴影
        Rectangle {
            z: -1
            width: parent.width
            height: parent.height
            radius: 8
            color: Qt.rgba(0,0,0,0.05)
            x: 3; y: 3
        }

        // --- 进度条 ---
        Rectangle {
            id: progressBar
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            height: 3
            color: config.main
            width: parent.width 
            radius: 0
            clip: true 
        }
        
        // 倒计时动画
        NumberAnimation {
            id: timerAnim
            target: progressBar
            property: "width"
            from: bgRect.width
            to: 0
            duration: rootItem.duration
            easing.type: Easing.Linear
            running: true
            onFinished: rootItem.requestClose()
        }

        // --- 内容布局 ---
        RowLayout {
            id: contentLayout
            width: parent.width - 32 
            anchors.centerIn: parent
            spacing: 16

            // 图标
            Rectangle {
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                Layout.alignment: Qt.AlignTop
                radius: 20
                color: config.bg 
                
                Text {
                    anchors.centerIn: parent
                    text: config.icon
                    color: config.main
                    font.pixelSize: 22
                    font.bold: true
                }
            }

            // 文字
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                
                Text {
                    text: title
                    color: "#111827"
                    font.pixelSize: 15
                    font.bold: true
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                
                Text {
                    text: message
                    color: "#6B7280"
                    font.pixelSize: 13
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    elide: Text.ElideRight
                    // 【建议】限制最大行数，防止通知过高
                    maximumLineCount: 3 
                }
            }
            
            // 关闭按钮
            MouseArea {
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                Layout.alignment: Qt.AlignTop
                cursorShape: Qt.PointingHandCursor
                
                Text {
                    anchors.centerIn: parent
                    text: "✕"
                    color: parent.containsMouse ? "#4B5563" : "#9CA3AF"
                    font.pixelSize: 14
                }
                onClicked: rootItem.requestClose()
            }
        }
        
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            z: -1
            onEntered: timerAnim.pause()
            onExited: timerAnim.resume()
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/NotificationWindow.qml
```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import Qt5Compat.GraphicalEffects

Window {
    id: notificationWindow
    width: 360 
    x: Screen.width - width 
    y: 32 
    height: Screen.height - 40
    color: "transparent"
    
    flags: Qt.Window | 
           Qt.FramelessWindowHint | 
           Qt.WindowStaysOnTopHint | 
           Qt.X11BypassWindowManagerHint
           
    visible: false
    property bool isStacked: true
    
    function open() {
        if (notifList.count == 0) return
        
        visible = true
        if (notifList.count > 1) isStacked = true
        raise()
        requestActivate()
    }
    
    function close() { visible = false }

    MouseArea {
        anchors.fill: parent
        z: -1
        onClicked: { if (notifList.count > 1) isStacked = true }
    }

    ListView {
        id: notifList
        anchors.fill: parent
        anchors.leftMargin: 20 
        anchors.rightMargin: 8 
        anchors.topMargin: 10
        anchors.bottomMargin: 20
        clip: false 
        spacing: (isStacked && count > 1) ? -100 : 15
        Behavior on spacing { NumberAnimation { duration: 450; easing.type: Easing.OutQuart } }

        // 【关键修改】使用属性绑定，而不是函数调用。
        // 这样当 C++ 发出 notificationsChanged 信号时，列表会自动刷新。
        model: notificationManager ? notificationManager.notifications : []
        
        add: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
            NumberAnimation { property: "x"; from: 100; to: 0; duration: 300; easing.type: Easing.OutQuart }
        }
        
        remove: Transition {
            NumberAnimation { property: "opacity"; to: 0; duration: 200 }
            NumberAnimation { property: "height"; to: 0; duration: 200 }
        }
        
        delegate: Item {
            id: delegateItem
            width: notifList.width 
            height: itemCard.height
            z: notifList.count - index 
            
            property real stackScale: (notificationWindow.isStacked && index > 0) ? Math.max(0.85, 1.0 - (index * 0.05)) : 1.0
            scale: stackScale
            transformOrigin: Item.Right
            Behavior on scale { NumberAnimation { duration: 400; easing.type: Easing.OutQuart } }

            NotificationItem {
                id: itemCard
                anchors.right: parent.right
                width: parent.width
                
                mode: "center" 
                isStacked: notificationWindow.isStacked && notifList.count > 1
                
                notificationId: modelData.id || ""
                // 【关键修复】显式使用 parseInt() 将 QString 转换为 int
                // 解决错误: Unable to assign QString to int
                type: modelData.type !== undefined ? parseInt(modelData.type) : 0

                title: modelData.title || ""
                message: modelData.message || ""
                
                // 【确认修复】这里调用 C++ 删除接口
                onRequestDelete: {
                    console.log("QML requesting delete for ID:", notificationId)
                    if (notificationManager) notificationManager.removeNotification(notificationId)
                }
            }
            
            MouseArea {
                anchors.fill: parent
                enabled: notificationWindow.isStacked && notifList.count > 1
                onClicked: notificationWindow.isStacked = false
            }
        }
        
        footer: Item {
            visible: (!notificationWindow.isStacked || notifList.count <= 1) && notifList.count > 0
            width: notifList.width
            height: 60 
            Rectangle {
                id: clearBtn
                width: 60; height: 32; radius: 16
                anchors.top: parent.top; anchors.topMargin: 5
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#FFFFFF"
                scale: clearMouse.pressed ? 0.95 : 1.0
                Behavior on scale { NumberAnimation { duration: 100 } }
                layer.enabled: true
                layer.effect: DropShadow {
                    transparentBorder: true; radius: 8; samples: 16
                    color: Qt.rgba(0,0,0,0.12); verticalOffset: 3
                }
                Row {
                    anchors.centerIn: parent; spacing: 6
                    Text { text: "清除"; font.pixelSize: 13; font.weight: Font.Medium; color: "#1D1D1F" }
                }
                MouseArea {
                    id: clearMouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: if (notificationManager) notificationManager.clearAllNotifications()
                }
            }
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/TopBar.qml
```qml
import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts 
import QtQuick.Window 

Rectangle {
    id: topBar
    height: 32
    color: Qt.rgba(1, 1, 1, 0.45)

    property string selectedWifiSsid: ""
    property string currentTime: Qt.formatDateTime(new Date(), "yyyy/MM/dd HH:mm")

    // ===================== 时间更新定时器 =====================
    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: currentTime = Qt.formatDateTime(new Date(), "yyyy/MM/dd HH:mm")
    }

    // 底部分割线
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.rgba(0, 0, 0, 0.12)
    }

    // ===================== 主布局 =====================
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16 // 保持最右边距，或者改为 8 让时间更靠边
        spacing: 12

        // ... [左侧系统菜单按钮代码保持不变] ...
        Button {
            id: systemMenuBtn
            Layout.preferredWidth: 24 
            Layout.preferredHeight: 24
            Layout.alignment: Qt.AlignVCenter
            leftPadding: 4; rightPadding: 4
            background: Item {} 
            contentItem: Text {
                text: "引态"
                font.bold: true
                font.pixelSize: 15
                font.family: "Helvetica Neue"
                color: "#000000"
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
            }
            onClicked: topBar.openSystemMenu()
        }

        // 中间占位符
        Item { Layout.fillWidth: true }

        // 右侧 Wi-Fi 按钮
        Button {
            flat: true
            Layout.preferredWidth: 28
            Layout.preferredHeight: 24
            background: Item {}
            contentItem: Item {
                width: 22; height: 22
                Image {
                    anchors.centerIn: parent
                    source: "qrc:/assets/wifi.svg"
                    width: 22; height: 22
                    opacity: systemManager.wifiEnabled ? 1.0 : 0.35
                }
            }
            onClicked: {
                topBar.openWifiMenu()
                if (systemManager.wifiEnabled) systemManager.scanWifiNetworks()
            }
        }

        // 【已删除】原通知按钮 notificationBtn

        // =================================================
        // 时间 (修改为可点击区域)
        // =================================================
        Item {
            Layout.fillHeight: true
            // 宽度根据内容自适应，并未交互留出一点空间
            Layout.preferredWidth: timeRow.implicitWidth + 10 
            
            Row {
                id: timeRow
                anchors.centerIn: parent
                spacing: 6

                // 时间文本
                Text {
                    text: (typeof currentTime !== "undefined" && currentTime) ? currentTime : Qt.formatTime(new Date(), "h:mm AP")
                    font.pixelSize: 13
                    font.bold: true
                    color: "#000000"
                    font.family: "Helvetica Neue"
                    verticalAlignment: Text.AlignVCenter
                }
                
                // 【新增】未读红点（替代铃铛功能，提示有新消息）
                Rectangle {
                    // visible: notificationManager.unreadCount > 0
                    visible: false
                    width: 8; height: 8
                    radius: 4
                    color: "#FF3B30"
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            // 点击区域
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                hoverEnabled: true
                
                // 简单的按下效果
                onPressed: parent.opacity = 0.5
                onReleased: parent.opacity = 1.0
                
                onClicked: {
                    topBar.openNotificationMenu()
                }
            }
        }
    }

    // 信号定义保持不变
    signal openWifiMenu()
    signal openSystemMenu()
    signal openNotificationMenu()
    signal openWifiDialog(string ssid)
    signal openShutdownDialog()
    signal openRebootDialog()
    signal closeAllMenus()

    MouseArea {
        anchors.fill: parent
        z: -1
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        propagateComposedEvents: true
        onClicked: function(mouse) {
            topBar.closeAllMenus()
            mouse.accepted = false
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/qml/WebBrowserWindow.qml
```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

Window {
    id: webBrowserWindow
    width: 1200
    height: 800
    title: "通知链接"
    visible: false
    
    flags: Qt.Window | Qt.WindowStaysOnTopHint
    
    Rectangle {
        anchors.fill: parent
        color: "#FFFFFF"
        
        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            
            // 工具栏
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                color: "#F5F5F5"
                border.color: "#E5E5EA"
                border.width: 1
                
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 10
                    
                    Button {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        text: "←"
                        
                        background: Rectangle {
                            color: parent.hovered ? "#F0F0F0" : "#FFFFFF"
                            border.color: "#E5E5EA"
                            border.width: 1
                            radius: 6
                        }
                        
                        onClicked: webView.goBack()
                    }
                    
                    Button {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        text: "→"
                        
                        background: Rectangle {
                            color: parent.hovered ? "#F0F0F0" : "#FFFFFF"
                            border.color: "#E5E5EA"
                            border.width: 1
                            radius: 6
                        }
                        
                        onClicked: webView.goForward()
                    }
                    
                    Button {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        text: "↻"
                        
                        background: Rectangle {
                            color: parent.hovered ? "#F0F0F0" : "#FFFFFF"
                            border.color: "#E5E5EA"
                            border.width: 1
                            radius: 6
                        }
                        
                        onClicked: webView.reload()
                    }
                    
                    TextField {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        text: webView.url.toString()
                        placeholderText: "输入网址..."
                        
                        background: Rectangle {
                            color: "#FFFFFF"
                            border.color: "#E5E5EA"
                            border.width: 1
                            radius: 6
                        }
                        
                        onAccepted: {
                            var urlText = text
                            if (!urlText.startsWith("http://") && !urlText.startsWith("https://")) {
                                urlText = "http://" + urlText
                            }
                            webView.url = urlText
                        }
                    }
                    
                    Button {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        text: "✕"
                        
                        background: Rectangle {
                            color: parent.hovered ? "#FF3B30" : "#FFFFFF"
                            border.color: "#E5E5EA"
                            border.width: 1
                            radius: 6
                        }
                        
                        contentItem: Text {
                            text: parent.text
                            color: parent.hovered ? "white" : "#8E8E93"
                            font.pixelSize: 18
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        
                        onClicked: webBrowserWindow.close()
                    }
                }
            }
            
            // WebEngine 视图
            WebEngineView {
                id: webView
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }
    
    function openUrl(url) {
        if (url && url !== "") {
            var qurl = url
            if (!qurl.startsWith("http://") && !qurl.startsWith("https://")) {
                qurl = "http://" + qurl
            }
            webView.url = qurl
            webBrowserWindow.show()
            webBrowserWindow.raise()
            webBrowserWindow.requestActivate()
        }
    }
}

```

### /Users/leo/Documents/aios/os-desktop/src/AppConfig.cpp
```cpp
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
```

### /Users/leo/Documents/aios/os-desktop/src/AppConfig.h
```h
#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QObject>
#include <QString>

/**
 * @brief 应用程序配置常量类
 * 
 * 统一管理应用程序中使用的文件路径和配置常量
 */
class AppConfig: public QObject
{
    Q_OBJECT
public:
    // 【修改】添加构造函数，允许传入父对象
    explicit AppConfig(QObject *parent = nullptr);

    // ==================== 系统共享目录路径 ====================
    // 系统共享目录（需要 root 权限）
    static const QString SYSTEM_SHARE_DIR;
    
    // ==================== 通知相关文件路径 ====================
    // 未读通知文件路径
    static const QString NOTIFICATION_UNREAD_FILE;
    // 已读通知文件路径
    static const QString NOTIFICATION_READ_FILE;
    
    // ==================== 应用配置相关文件路径 ====================
    // 应用列表配置文件路径
    static const QString APPS_CONFIG_FILE;
    
    // ==================== 辅助方法 ====================
    /**
     * @brief 获取系统共享目录路径
     * @return 系统共享目录路径（/usr/local/share 或用户配置目录）
     */
    static QString getSystemShareDir();
    
    /**
     * @brief 获取通知未读文件路径
     * @return 通知未读文件完整路径
     */
    static QString getNotificationUnreadFile();
    
    /**
     * @brief 获取通知已读文件路径
     * @return 通知已读文件完整路径
     */
    static QString getNotificationReadFile();
    
    /**
     * @brief 获取应用列表配置文件路径
     * @return 应用列表配置文件完整路径
     */
    static QString getAppsConfigFile();

    // --- 【新增】获取 API 和 用户数据路径配置 ---
    Q_INVOKABLE QString getApiBaseUrl();
    Q_INVOKABLE QString getUserInfoSavePath();

    Q_INVOKABLE QString getSystemAppsDir();
    
private:
    // 缓存用户配置目录（避免重复计算）
    static QString s_userConfigDir;
    static bool s_userConfigDirInitialized;
    
    /**
     * @brief 初始化用户配置目录
     */
    static void initializeUserConfigDir();
};

#endif // APPCONFIG_H

```

### /Users/leo/Documents/aios/os-desktop/src/AppManager.cpp
```cpp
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

```

### /Users/leo/Documents/aios/os-desktop/src/AppManager.h
```h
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



```

### /Users/leo/Documents/aios/os-desktop/src/JobScheduler.cpp
```cpp
#include "JobScheduler.h"
#include <QDebug>

Q_GLOBAL_STATIC(JobScheduler, g_scheduler)

JobScheduler* JobScheduler::instance()
{
    return g_scheduler;
}

JobScheduler::JobScheduler(QObject *parent) : QObject(parent)
{
    m_heartbeat = new QTimer(this);
    // 1秒检查一次 (根据需要可以调整精度，100ms或1000ms)
    // CoarseTimer 允许系统合并定时器，省电
    m_heartbeat->setInterval(1000); 
    m_heartbeat->setTimerType(Qt::CoarseTimer); 
    
    connect(m_heartbeat, &QTimer::timeout, this, &JobScheduler::onTick);
}

void JobScheduler::start()
{
    if (!m_heartbeat->isActive()) {
        m_heartbeat->start();
        qInfo() << "⏰ JobScheduler started.";
    }
}

void JobScheduler::stop()
{
    m_heartbeat->stop();
    qInfo() << "⏰ JobScheduler stopped.";
}

void JobScheduler::registerJob(const QString &jobId, int intervalMs)
{
    QMutexLocker locker(&m_mutex);
    // 注册时，将 lastRunTime 设为当前，这样任务会等待一个周期后执行
    // 如果希望立即执行一次，设为 0 即可
    m_jobs[jobId] = { intervalMs, QDateTime::currentMSecsSinceEpoch() };
    qInfo() << "⏰ Job Registered:" << jobId << "Interval:" << intervalMs << "ms";
}

void JobScheduler::unregisterJob(const QString &jobId)
{
    QMutexLocker locker(&m_mutex);
    m_jobs.remove(jobId);
}

void JobScheduler::onTick()
{
    QMutexLocker locker(&m_mutex);
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (auto it = m_jobs.begin(); it != m_jobs.end(); ++it) {
        QString jobId = it.key();
        JobData &data = it.value();

        // 检查时间差
        if ((now - data.lastRunTime) >= data.interval) {
            // 更新时间戳
            data.lastRunTime = now;
            
            // 🔥 发送信号！(谁订阅谁执行)
            // qDebug() << "⏰ Triggering Job:" << jobId;
            emit jobTriggered(jobId);
        }
    }
}```

### /Users/leo/Documents/aios/os-desktop/src/JobScheduler.h
```h
#ifndef JOBSCHEDULER_H
#define JOBSCHEDULER_H

#include <QObject>
#include <QMap>
#include <QTimer>
#include <QMutex>
#include <QDateTime>

class JobScheduler : public QObject
{
    Q_OBJECT
public:
    static JobScheduler* instance();

    // 【修改】构造函数必须是 public，否则 Q_GLOBAL_STATIC 宏无法创建实例
    explicit JobScheduler(QObject *parent = nullptr);

    // 注册任务
    // jobId: 任务唯一标识 (如 "CHECK_VERSION", "REFRESH_TOKEN")
    // intervalMs: 执行间隔 (毫秒)
    void registerJob(const QString &jobId, int intervalMs);

    // 移除任务
    void unregisterJob(const QString &jobId);

    // 启动/停止调度器
    void start();
    void stop();

signals:
    // 【核心】只发送事件，不传参，接收方根据 ID 认领
    void jobTriggered(QString jobId);

private:
    // 禁止拷贝和赋值 (可选，为了单例严谨性)
    JobScheduler(const JobScheduler&) = delete;
    JobScheduler& operator=(const JobScheduler&) = delete;
    
    struct JobData {
        int interval;           // 设定的间隔
        qint64 lastRunTime;     // 上次执行的时间戳 (毫秒)
    };

    QTimer *m_heartbeat;        // 心跳定时器
    QMap<QString, JobData> m_jobs;
    QMutex m_mutex;             // 保证线程安全

private slots:
    void onTick();
};

#endif // JOBSCHEDULER_H```

### /Users/leo/Documents/aios/os-desktop/src/JobWorker.cpp
```cpp
#include "JobWorker.h"
#include <QDebug>
#include <QThread>
#include <QProcess>

JobWorker::JobWorker(QObject *parent) : QObject(parent)
{
}

void JobWorker::onJobTriggered(const QString &jobId)
{
    // 这里的代码是在【后台线程】执行的
    qDebug() << "🔧 Worker processing:" << jobId << "Thread:" << QThread::currentThread();

    if (jobId == "CHECK_VERSION") {
        checkAppVersion();
    } 
    else if (jobId == "CLEANUP_TEMP") {
        cleanupTempFiles();
    }
    else if (jobId == "REFRESH_TOKEN") {
        refreshToken();
    }
    // 【新增】
    else if (jobId == "CHECK_SYSTEM_STATUS") {
        checkWifiStatus();
    }
}

void JobWorker::checkWifiStatus()
{
    // 1. 检查开关状态
    QString output = executeCommand("nmcli", {"radio", "wifi"});
    bool enabled = (output.trimmed() == "enabled");
    QString currentSsid = "";
    QStringList networks;

    if (enabled) {
        // 2. 获取当前 SSID (简化逻辑，只用最可靠的一种)
        QString connOutput = executeCommand("nmcli", {"-t", "-f", "name,type", "connection", "show", "--active"});
        QStringList connLines = connOutput.split('\n', Qt::SkipEmptyParts);
        for (const QString &line : connLines) {
            QString trimmed = line.trimmed();
            if (trimmed.contains(":802-11-wireless") || trimmed.contains(":wifi")) {
                QStringList parts = trimmed.split(':');
                if (parts.size() > 0) {
                    currentSsid = parts[0];
                    currentSsid.replace("\\:", ":");
                    break;
                }
            }
        }
        
        // 3. (可选) 扫描列表，如果需要后台静默扫描的话
        // 这里暂时不扫描列表，因为扫描比较耗时且会断流，列表扫描通常由用户由于打开菜单触发
    }

    // 发送结果回主线程
    emit wifiStatusUpdated(enabled, currentSsid, networks);
}

QString JobWorker::executeCommand(const QString &program, const QStringList &arguments)
{
    QProcess process;
    process.start(program, arguments);
    process.waitForFinished(2000); // 后台线程可以等待
    return QString::fromUtf8(process.readAllStandardOutput());
}

void JobWorker::checkAppVersion() { QThread::sleep(2); qInfo() << "✅ [Worker] App version checked."; }
void JobWorker::cleanupTempFiles() { qInfo() << "🧹 [Worker] Temp files cleaned."; }
void JobWorker::refreshToken() { qInfo() << "🔄 [Worker] Token refreshed."; }```

### /Users/leo/Documents/aios/os-desktop/src/JobWorker.h
```h
#ifndef JOBWORKER_H
#define JOBWORKER_H

#include <QObject>

class JobWorker : public QObject
{
    Q_OBJECT
public:
    explicit JobWorker(QObject *parent = nullptr);

public slots:
    // 响应调度器的信号
    void onJobTriggered(const QString &jobId);

signals:
    // 【新增】通知 SystemManager 更新状态
    void wifiStatusUpdated(bool enabled, QString ssid, QStringList networks);

private:
    void checkAppVersion();
    void cleanupTempFiles();
    void refreshToken();
    
    // 【新增】后台执行 WiFi 检查
    void checkWifiStatus();
    
    // 辅助函数
    QString executeCommand(const QString &program, const QStringList &arguments);
};

#endif // JOBWORKER_H```

### /Users/leo/Documents/aios/os-desktop/src/main.cpp
```cpp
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
}```

### /Users/leo/Documents/aios/os-desktop/src/NotificationManager.cpp
```cpp
#include "NotificationManager.h"
#include "AppConfig.h"
#include "JobScheduler.h"
#include <QStandardPaths>
#include <QSet>
#include <QUrl>

NotificationManager::NotificationManager(QObject *parent)
    : QObject(parent)
    , m_unreadCount(0)
    , m_readCount(0)
{
    // 使用配置常量设置文件路径
    m_unreadFilePath = AppConfig::getNotificationUnreadFile();
    m_readFilePath = AppConfig::getNotificationReadFile();
    
    qInfo() << "Unread file path:" << m_unreadFilePath;
    qInfo() << "Read file path:" << m_readFilePath;

    // 确保目录存在
    ensureDirectoryExists();
    
    // 创建文件监控器
    m_fileWatcher = new QFileSystemWatcher(this);
    
    // 如果文件存在，添加到监控
    if (QFile::exists(m_unreadFilePath)) {
        m_fileWatcher->addPath(m_unreadFilePath);
        connect(m_fileWatcher, &QFileSystemWatcher::fileChanged,
                this, &NotificationManager::onFileChanged);
    }
    

    // ✅ 【新增】订阅 JobScheduler
    // 注意：这里 checkNotifications 是在主线程执行的，这没问题，因为它只是检查文件存在性，很快
    connect(JobScheduler::instance(), &JobScheduler::jobTriggered, this, [this](const QString &jobId){
        if (jobId == "CHECK_NOTIFICATIONS") {
            this->checkNotifications();
        }
    });
    
    // 初始化时加载一次
    loadNotifications();

    // 初始化时，将当前所有的 ID 标记为已知，防止启动时弹出大量 Banner
    for (const QJsonValue &val : m_notifications) {
        m_knownIds.insert(val.toObject()["id"].toString());
    }

}

void NotificationManager::ensureDirectoryExists()
{
    // 使用配置类获取目录路径，已经处理了目录创建和权限问题
    QString baseDir = AppConfig::getSystemShareDir();
    QDir dir(baseDir);
    if (!dir.exists()) {
        if (!dir.mkpath(baseDir)) {
            qWarning() << "Failed to create directory:" << baseDir;
        }
    }
    
    // 更新文件路径（确保使用正确的路径）
    m_unreadFilePath = AppConfig::getNotificationUnreadFile();
    m_readFilePath = AppConfig::getNotificationReadFile();
}

QJsonArray NotificationManager::readJsonArrayFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.exists()) {
        qDebug() << "File does not exist:" << filePath;
        return QJsonArray();
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for reading:" << filePath;
        return QJsonArray();
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "Invalid JSON in file:" << filePath;
        return QJsonArray();
    }
    
    QJsonObject root = doc.object();
    if (root.contains("notifications")) {
        return root["notifications"].toArray();
    } else if (root.contains("read_notifications")) {
        return root["read_notifications"].toArray();
    }
    
    return QJsonArray();
}

void NotificationManager::writeJsonArrayToFile(const QString &filePath, const QJsonArray &array)
{
    QFile file(filePath);
    
    // 确保目录存在
    QFileInfo fileInfo(filePath);
    QDir dir = fileInfo.dir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for writing:" << filePath;
        return;
    }
    
    QJsonObject root;
    if (filePath.contains("read_tips")) {
        root["read_notifications"] = array;
    } else {
        root["notifications"] = array;
    }
    
    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}

QJsonArray NotificationManager::loadReadNotificationsFromFile()
{
    return readJsonArrayFromFile(m_readFilePath);
}

QJsonArray NotificationManager::getReadNotifications()
{
    return m_readNotifications;
}

void NotificationManager::addToReadNotifications(const QJsonObject &notification)
{
    QJsonArray readArray = loadReadNotificationsFromFile();
    
    // 检查是否已存在
    QString id = notification["id"].toString();
    bool exists = false;
    for (int i = 0; i < readArray.size(); ++i) {
        if (readArray[i].toObject()["id"].toString() == id) {
            exists = true;
            break;
        }
    }
    
    if (!exists) {
        QJsonObject readNotification = notification;
        readNotification["read"] = true;
        readArray.append(readNotification);
        writeJsonArrayToFile(m_readFilePath, readArray);
        m_readNotifications = readArray;
        updateReadCount();
        // 发出信号通知已读列表更新
        emit readCountChanged();
    }
}

void NotificationManager::updateReadCount()
{
    int newCount = m_readNotifications.size();
    if (m_readCount != newCount) {
        m_readCount = newCount;
        emit readCountChanged();
    }
}

void NotificationManager::loadNotifications()
{
    QJsonArray unreadArray = readJsonArrayFromFile(m_unreadFilePath);
    // qInfo() << "m_unreadFilePath " << m_unreadFilePath << ", unreadArray, " << unreadArray;

    QJsonArray readArray = loadReadNotificationsFromFile();
    
    // qInfo() << "m_readFilePath " << m_readFilePath << ", readArray, " << readArray;

    // 更新已读通知列表
    bool readNotificationsChanged = (m_readNotifications != readArray);
    m_readNotifications = readArray;
    updateReadCount();
    
    // 如果已读列表有变化，发出信号
    if (readNotificationsChanged) {
        emit readCountChanged();
    }
    
    // 获取已读消息的ID列表
    QSet<QString> readIds;
    for (const QJsonValue &value : readArray) {
        QJsonObject obj = value.toObject();
        readIds.insert(obj["id"].toString());
    }
    
    // 过滤出未读消息
    QJsonArray filteredArray;
    QStringList titles;
    
    for (const QJsonValue &value : unreadArray) {
        QJsonObject obj = value.toObject();
        QString id = obj["id"].toString();
        
        if (!readIds.contains(id) && !obj["read"].toBool()) {
            filteredArray.append(obj);
            titles.append(obj["title"].toString());
            
            // 【关键修改】检测新消息
            // 如果这个ID不在我们之前的已知列表中，说明是新来的
            if (!m_knownIds.contains(id)) {
                qDebug() << "New notification detected:" << obj["title"].toString();
                emit newNotification(obj); // 发射信号给 QML
                m_knownIds.insert(id);     // 标记为已知
            }
        }
    }

    
    m_notifications = filteredArray;
    m_unreadCount = filteredArray.size();
    m_notificationTitles = titles;
    
    emit unreadCountChanged();
    emit notificationsChanged();
    
    qDebug() << "Loaded" << m_unreadCount << "unread notifications, " << m_readCount << "read notifications";
}

void NotificationManager::checkNotifications()
{
    // 检查文件是否存在，如果不存在则创建
    if (!QFile::exists(m_unreadFilePath)) {
        // 文件不存在，清空通知
        if (m_unreadCount > 0) {
            m_unreadCount = 0;
            m_notificationTitles.clear();
            m_notifications = QJsonArray();
            emit unreadCountChanged();
            emit notificationsChanged();
        }
        return;
    }
    
    // 如果文件不在监控列表中，添加它
    if (!m_fileWatcher->files().contains(m_unreadFilePath)) {
        m_fileWatcher->addPath(m_unreadFilePath);
    }
    
    // 重新加载通知
    loadNotifications();
}

void NotificationManager::onFileChanged(const QString &path)
{
    qDebug() << "File changed:" << path;
    
    // 延迟一下再读取，确保文件写入完成
    QTimer::singleShot(100, this, &NotificationManager::loadNotifications);
    
    // 如果文件被删除后重新创建，需要重新添加到监控
    if (!m_fileWatcher->files().contains(path)) {
        m_fileWatcher->addPath(path);
    }
}

void NotificationManager::markAsRead(const QString &id)
{
    // 从未读列表中移除
    QJsonArray newUnreadArray;
    QJsonObject targetNotification;
    bool found = false;
    
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        if (obj["id"].toString() == id) {
            targetNotification = obj;
            found = true;
        } else {
            newUnreadArray.append(obj);
        }
    }
    
    if (found) {
        // 立即更新内存中的数据
        m_notifications = newUnreadArray;
        m_unreadCount = newUnreadArray.size();
        
        // 更新标题列表
        m_notificationTitles.clear();
        for (const QJsonValue &value : newUnreadArray) {
            QJsonObject obj = value.toObject();
            m_notificationTitles.append(obj["title"].toString());
        }
        
        // 添加到已读列表
        addToReadNotifications(targetNotification);
        
        // 更新未读文件（移除已读消息）
        writeJsonArrayToFile(m_unreadFilePath, newUnreadArray);
        
        // 发出信号通知界面更新（立即更新，不等待文件操作）
        emit unreadCountChanged();
        emit notificationsChanged();
        
        qDebug() << "Marked notification as read:" << id;
    }
}

void NotificationManager::markAllAsRead()
{
    if (m_unreadCount == 0) {
        qDebug() << "No unread notifications to mark";
        return;
    }
    
    // 将所有未读消息添加到已读列表
    QJsonArray readArray = loadReadNotificationsFromFile();
    QSet<QString> existingIds;
    
    // 获取已存在的ID集合
    for (const QJsonValue &value : readArray) {
        existingIds.insert(value.toObject()["id"].toString());
    }
    
    // 添加所有未读消息到已读列表
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        QString id = obj["id"].toString();
        
        if (!existingIds.contains(id)) {
            QJsonObject readNotification = obj;
            readNotification["read"] = true;
            readArray.append(readNotification);
            existingIds.insert(id);
        }
    }
    
    // 保存已读列表
    writeJsonArrayToFile(m_readFilePath, readArray);
    
    // 清空未读文件
    QJsonArray emptyArray;
    writeJsonArrayToFile(m_unreadFilePath, emptyArray);
    
    // 重新加载
    loadNotifications();
    
    qDebug() << "Marked all notifications as read";
}

void NotificationManager::openNotificationUrl(const QString &url)
{
    if (url.isEmpty()) {
        qDebug() << "Empty URL, nothing to open";
        return;
    }
    
    qDebug() << "Opening URL:" << url;
    // 发出信号，让QML处理打开URL
    emit openUrlRequested(url);
}

QJsonObject NotificationManager::getNotification(int index)
{
    if (index >= 0 && index < m_notifications.size()) {
        return m_notifications[index].toObject();
    }
    return QJsonObject();
}

QJsonArray NotificationManager::getAllNotifications()
{
    return m_notifications;
}

void NotificationManager::refreshNotifications()
{
    loadNotifications();
}



void NotificationManager::removeNotification(const QString &id)
{
    // 从未读列表中移除
    QJsonArray newUnreadArray;
    bool changed = false;
    
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        if (obj["id"].toString() == id) {
            changed = true; 
            // 【修复】同步移除已知 ID，以便下次再出现时能识别为新消息
            m_knownIds.remove(id);
        } else {
            newUnreadArray.append(obj);
        }
    }

    if (changed) {
        m_notifications = newUnreadArray;
        m_unreadCount = newUnreadArray.size();
        
        // 立即写入文件
        writeJsonArrayToFile(m_unreadFilePath, newUnreadArray);
        
        // 立即刷新 UI，不需要等待 FileWatcher
        emit unreadCountChanged();
        emit notificationsChanged();
        
        qInfo() << "Notification removed successfully:" << id;
    } else {
        qWarning() << "Notification ID not found for removal:" << id;
    }

}

void NotificationManager::clearAllNotifications()
{
    // 1. 清空内存
    m_notifications = QJsonArray();
    m_unreadCount = 0;
    m_notificationTitles.clear();
    
    // 清空已知列表
    m_knownIds.clear();

    // 2. 清空文件
    writeJsonArrayToFile(m_unreadFilePath, QJsonArray());
    
    // 3. 发出信号
    emit unreadCountChanged();
    emit notificationsChanged();
    
    qDebug() << "All notifications cleared.";
}
```

### /Users/leo/Documents/aios/os-desktop/src/NotificationManager.h
```h
#ifndef NOTIFICATIONMANAGER_H
#define NOTIFICATIONMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QFileSystemWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QProcess>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSet> // 【新增】引入 QSet

class NotificationManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY unreadCountChanged)
    Q_PROPERTY(int readCount READ readCount NOTIFY readCountChanged)
    Q_PROPERTY(QStringList notificationTitles READ notificationTitles NOTIFY notificationsChanged)
    Q_PROPERTY(QJsonArray notifications READ getAllNotifications NOTIFY notificationsChanged)
    Q_PROPERTY(QJsonArray readNotifications READ getReadNotifications NOTIFY readCountChanged)
    
public:
    explicit NotificationManager(QObject *parent = nullptr);
    
    int unreadCount() const { return m_unreadCount; }
    int readCount() const { return m_readCount; }
    QStringList notificationTitles() const { return m_notificationTitles; }
    
    // 获取通知详情
    Q_INVOKABLE QJsonObject getNotification(int index);
    Q_INVOKABLE QJsonArray getAllNotifications();
    Q_INVOKABLE QJsonArray getReadNotifications(); // 获取已读通知列表

    // 【新增】清除所有通知
    Q_INVOKABLE void clearAllNotifications();
    
    // 【新增】移除单条通知 (不仅仅是标记已读，而是物理删除)
    Q_INVOKABLE void removeNotification(const QString &id);
    
    
public slots:
    void loadNotifications();                    // 加载未读消息
    void markAsRead(const QString &id);         // 标记为已读
    void markAllAsRead();                       // 全部标记为已读
    void openNotificationUrl(const QString &url); // 打开通知链接
    void refreshNotifications();                // 刷新通知列表
    
signals:
    void unreadCountChanged();
    void readCountChanged();
    void notificationsChanged();
    void notificationClicked(const QString &id, const QString &url);
    void openUrlRequested(const QString &url); // 请求打开URL（由QML处理）

    // 【新增】新消息信号，发送给 QML 显示 Banner
    void newNotification(const QJsonObject &notification);
    
private slots:
    void onFileChanged(const QString &path);
    void checkNotifications();
    
private:
    int m_unreadCount;
    int m_readCount;
    QStringList m_notificationTitles;
    QJsonArray m_notifications;
    QJsonArray m_readNotifications;
    QTimer *m_checkTimer;
    QFileSystemWatcher *m_fileWatcher;
    
    QString m_unreadFilePath;
    QString m_readFilePath;

    // 【新增】记录已知的消息ID，用于检测新消息
    QSet<QString> m_knownIds;
    
    void ensureDirectoryExists();
    QJsonArray readJsonArrayFromFile(const QString &filePath);
    void writeJsonArrayToFile(const QString &filePath, const QJsonArray &array);
    QJsonArray loadReadNotificationsFromFile();
    void addToReadNotifications(const QJsonObject &notification);
    void updateReadCount();
};

#endif // NOTIFICATIONMANAGER_H

```

### /Users/leo/Documents/aios/os-desktop/src/SystemManager.cpp
```cpp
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
}```

### /Users/leo/Documents/aios/os-desktop/src/SystemManager.h
```h
#ifndef SYSTEMMANAGER_H
#define SYSTEMMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>
#include <QTimer>
#include <QDebug>
#include <QMap>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariantMap> 

class SystemManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY wifiEnabledChanged)
    Q_PROPERTY(QString currentSsid READ currentSsid NOTIFY currentSsidChanged)
    Q_PROPERTY(QStringList wifiNetworks READ wifiNetworks NOTIFY wifiNetworksChanged)
    Q_PROPERTY(QStringList knownNetworks READ knownNetworks NOTIFY knownNetworksChanged)
    Q_PROPERTY(QString currentInputMethod READ currentInputMethod NOTIFY currentInputMethodChanged)

public:
    explicit SystemManager(QObject *parent = nullptr);

    bool wifiEnabled() const { return m_wifiEnabled; }
    QString currentSsid() const { return m_currentSsid; }
    QStringList wifiNetworks() const { return m_wifiNetworks; }
    QStringList knownNetworks() const { return m_knownNetworks; }
    QString currentInputMethod() const { return m_currentInputMethod; }

public slots:
    void toggleWifi();                                      // 开关 WiFi
    void scanWifiNetworks();                                // 扫描网络
    void connectToWifi(const QString &ssid, const QString &password = ""); // 连接
    
    QString getSavedPassword(const QString &ssid);         // 获取保存的密码
    void shutdown();
    void reboot();
    void logout();
    // 添加这个函数，供 QML 调用
    Q_INVOKABLE void launchApp(const QString &command);
    // 输入法切换
    Q_INVOKABLE void switchInputMethod();
    Q_INVOKABLE void refreshInputMethod();
    Q_INVOKABLE void setInputMethod(const QString &method);  // 设置指定输入法："中文" 或 "English"
    Q_INVOKABLE void openInputMethodConfig();  // 打开输入法配置工具 

    // 【新增】读取文件内容
    Q_INVOKABLE QString readFile(const QString &filePath);
    
    // 【新增】读取应用配置文件
    Q_INVOKABLE QString readAppsConfigFile();

    // 【新增】接收后台线程的状态更新
    void updateWifiStatus(bool enabled, QString ssid, QStringList networks);

signals:
    void wifiEnabledChanged();
    void currentSsidChanged();
    void wifiNetworksChanged();
    void knownNetworksChanged();
    void currentInputMethodChanged();
    void operationCompleted(const QString &message);
    void operationFailed(const QString &error);
    void inputMethodError(const QString &error);  // 输入法相关错误

private slots:
    void onScanFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    bool m_wifiEnabled;
    QString m_currentSsid;
    QStringList m_wifiNetworks;
    QStringList m_knownNetworks;
    QMap<QString, QString> m_savedPasswords;  // SSID -> Password
    QString m_currentInputMethod;  // "中文" or "English"

    QString executeCommandSync(const QString &program, const QStringList &arguments);
    void loadKnownNetworks();                               // 从文件加载已知网络
    void saveKnownNetworks();                               // 保存已知网络到文件
    void addKnownNetwork(const QString &ssid, const QString &password); // 添加已知网络
    void refreshWifiStatus();                               // 刷新状态
};

#endif // SYSTEMMANAGER_H```

### /Users/leo/Documents/aios/os-desktop/src/SystemUtils.cpp
```cpp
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
}```

### /Users/leo/Documents/aios/os-desktop/src/SystemUtils.h
```h
#ifndef SYSTEMUTILS_H
#define SYSTEMUTILS_H

#include <QObject>
#include <QString>
#include <QFile>
#include <QTextStream>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QVariantMap>
#include <QFileSystemWatcher> // 【新增】


class SystemUtils : public QObject
{
    Q_OBJECT
    // 【新增】暴露全局 loading 状态给 QML
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)

public:
    explicit SystemUtils(QObject *parent = nullptr);

    // --- 文件操作 ---
    Q_INVOKABLE bool ensureDir(const QString &path);
    Q_INVOKABLE bool saveFile(const QString &fileName, const QString &content, bool append = false);
    Q_INVOKABLE QString readFile(const QString &fileName);
    Q_INVOKABLE QString readTextFile(const QString &path);
    Q_INVOKABLE QString getAppDataPath();

    // 【新增】列出目录下文件
    Q_INVOKABLE QStringList listFiles(const QString &path, const QStringList &filters);

    // 【新增】启动目录监控
    Q_INVOKABLE void startFileWatcher(const QString &path);


    // --- API 调研/网络请求 ---
    
    // 【修改】增加 hasLoading 参数，默认为 false
    Q_INVOKABLE void httpGet(const QString &url, const QVariantMap &headers = {}, const QVariant &requestId = QVariant(), bool hasLoading = false);
    
    // 【修改】增加 hasLoading 参数，默认为 false
    Q_INVOKABLE void httpPost(const QString &url, const QVariantMap &data, const QVariantMap &headers = {}, const QVariant &requestId = QVariant(), bool hasLoading = false);

    // 【新增】获取当前是否正在加载
    bool isLoading() const { return m_loadingCount > 0; }

    // 【新增】定义通知类型枚举 (可选，这里为了QML简单直接传字符串或int)
    enum NotificationType {
        Info = 0,
        Warning = 1,
        Error = 2
    };
    Q_ENUM(NotificationType)

    // 【新增】发送系统通知
    // type: 0=Info, 1=Warning, 2=Error
    Q_INVOKABLE void showNotification(int type, const QString &title, const QString &message, int duration = 3000);

signals:
    // 【修改】增加 requestId 参数
    void requestFinished(bool success, QString response, QVariant requestId);
    void errorOccurred(QString message);

    // 【新增】Loading 状态改变信号
    void isLoadingChanged();

    // 【新增】通知请求信号
    void notificationRequested(int type, QString title, QString message, int duration);

    // 【新增】目录内容变化信号
    void dirContentChanged(QString path);

private slots:
    void onReplyFinished(QNetworkReply *reply);

    // 【新增】内部槽函数处理变化
    void onDirectoryChanged(const QString &path);

private:
    QNetworkAccessManager *m_networkManager;
    
    // 辅助函数：设置请求头
    void addHeaders(QNetworkRequest &request, const QVariantMap &headers);

    // 【新增】Loading 引用计数器
    int m_loadingCount = 0;
    
    // 【新增】更新 Loading 状态辅助函数
    void updateLoading(bool start);

    // 【新增】文件监视器
    QFileSystemWatcher *m_fileWatcher;
    
};

#endif // SYSTEMUTILS_H```

### /Users/leo/Documents/aios/os-desktop/src/WindowManager.cpp
```cpp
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

```

### /Users/leo/Documents/aios/os-desktop/src/WindowManager.h
```h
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

#endif // WINDOWMANAGER_H```

## ✅ 输出约束
输出规则（必须遵守）：
- 只输出最终可用代码
- 不要输出教程或基础解释
- 不要输出与代码无关的内容
- 修改点请用注释标明

请严格遵循以上规则生成代码。
