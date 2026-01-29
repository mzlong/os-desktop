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
}