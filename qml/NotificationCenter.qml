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
}