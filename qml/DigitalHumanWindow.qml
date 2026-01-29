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
}