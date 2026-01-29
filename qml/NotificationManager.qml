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
}