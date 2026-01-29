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
}