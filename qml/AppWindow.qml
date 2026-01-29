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
}