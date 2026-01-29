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

