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
}