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
}