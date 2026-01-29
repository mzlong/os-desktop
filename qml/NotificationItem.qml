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
}