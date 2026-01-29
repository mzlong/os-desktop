import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts 

Page {
    id: loginPage
    
    // --- 配置项 ---
    property string loginEndpoint: "/auth/login"

    // 动态获取配置
    property string apiBaseUrl: appConfig.getApiBaseUrl()
    property string userInfoSavePath: appConfig.getUserInfoSavePath()

    // 背景透明，透出 main.qml 的壁纸
    background: Rectangle { color: "transparent" }

    // 处理网络请求回调
    Connections {
        target: systemUtils
        function onRequestFinished(success, response, requestId) {
            // 过滤 requestId，确保处理的是登录请求
            if (requestId === "REQ_LOGIN") {
                if (success) {
                    try {
                        // 【修改】解析 JSON 返回结果
                        var jsonResponse = JSON.parse(response)
                        
                        // 根据返回结构判断逻辑
                        // 示例返回: {"status":"success", "message":"...", "data":{...}}
                        if (jsonResponse.status === "success") {
                            console.log("登录接口调用成功:", jsonResponse.message)
                            
                            // 1. 显示通知 (如果有 message 则显示 message，否则显示默认)
                            // 注意：虽然返回了 NEED_DEVELOPER，但 status 是 success 且有 token，视为登录成功
                            var msg = jsonResponse.message || "登录成功"
                            systemUtils.showNotification(0, "登录成功", msg)

                            // 3. 调用 AppManager 切换状态
                            // 传入 API 返回的用户名，如果没有则用输入的邮箱
                            var displayName = jsonResponse.data && jsonResponse.data.user ? jsonResponse.data.user.name : emailField.text

                             // 【修改】调用 login，传入 response (原始 JSON 字符串)
                            // 参数: username, token(占位), jsonContent
                            appManager.login(displayName, "API_LOGIN_SUCCESS", response) 

                        } else {
                            // 业务逻辑失败 (如 status: "error")
                            console.error("业务逻辑报错:", jsonResponse.message)
                            systemUtils.showNotification(2, "登录失败", jsonResponse.message || "请求失败，请稍后重试或联系管理员。")
                        }
                    } catch (e) {
                        console.error("JSON 解析失败:", e)
                        systemUtils.showNotification(2, "登录失败", "请求失败，请稍后重试或联系管理员。")
                    }
                } else {
                    // 网络层面失败 (如 404, 500, 网络超时)
                    console.error("网络请求失败:", response)
                    systemUtils.showNotification(2, "登录失败", "请求失败，请稍后重试或联系管理员。")
                }
                
                // 恢复按钮状态
                loginBtn.enabled = true
                loginBtn.opacity = 1.0
            }
        }
    }

    // --- 水晶玻璃面板 (主容器) ---
    Rectangle {
        id: glassPanel
        width: 440
        height: 250
        anchors.centerIn: parent
        
        // ... (背景样式保持不变) ...
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(255, 255, 255, 0.15) }
            GradientStop { position: 0.4; color: Qt.rgba(255, 255, 255, 0.25) }
            GradientStop { position: 0.6; color: Qt.rgba(255, 255, 255, 0.15) }
            GradientStop { position: 1.0; color: Qt.rgba(255, 255, 255, 0.10) }
        }
        radius: 4
        border.color: Qt.rgba(255, 255, 255, 0.4)
        border.width: 1

        Rectangle {
            y: 70
            width: parent.width
            height: 100
            color: Qt.rgba(255, 255, 255, 0.1)
        }

        // --- 内部内容 ---
        Text {
            x: 15; y: 15
            text: "INT AIOS"
            color: Qt.rgba(0, 74, 114, 1.0)
            font.bold: true
            font.pixelSize: 14
        }

        RowLayout {
            anchors.centerIn: parent
            spacing: 15

            // 左侧：两个输入框
            ColumnLayout {
                spacing: 15 
                
                // --- 邮箱输入框 (原用户名输入框) ---
                Rectangle {
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 36 
                    color: "white"
                    radius: 2
                    
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        
                        Item {
                            Layout.preferredWidth: 36
                            Layout.fillHeight: true
                            Text {
                                anchors.centerIn: parent
                                text: "📧" // 【修改】图标改为信封
                                color: "#666"
                                font.pixelSize: 16
                            }
                        }
                        
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            
                            // 【修改】提示文字改为 Email
                            Text {
                                text: "Email" 
                                color: "#999"
                                font.pixelSize: 13
                                focus: true
                                Component.onCompleted: {
                                    forceActiveFocus()
                                    Qt.inputMethod.show()
                                }
                                onActiveFocusChanged: {
                                    if (activeFocus) Qt.inputMethod.show()
                                }
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !emailField.text && !emailField.activeFocus 
                                x: 2 
                            }

                            // 【修改】ID 改为 emailField
                            TextField {
                                id: emailField 
                                anchors.fill: parent
                                focus: true
                                font.pixelSize: 14
                                color: "#333"
                                verticalAlignment: TextInput.AlignVCenter
                                
                                // 【新增】设置输入法模式为 Email，键盘可能会优化
                                inputMethodHints: Qt.ImhEmailCharactersOnly 
                                
                                background: Item {}
                                
                                Connections {
                                    target: systemManager
                                    function onCurrentInputMethodChanged() {
                                        if (emailField.activeFocus) {
                                            var hadFocus = emailField.activeFocus
                                            emailField.focus = false
                                            Qt.callLater(function() {
                                                if (hadFocus) {
                                                    emailField.forceActiveFocus()
                                                    if (Qt.inputMethod) Qt.inputMethod.update(Qt.ImQueryInput)
                                                }
                                            })
                                        }
                                    }
                                }
                                
                                Component.onCompleted: forceActiveFocus()
                                KeyNavigation.tab: passwordField
                            }
                        }
                    }
                }

                // --- 密码输入框 ---
                Rectangle {
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 36
                    color: "white"
                    radius: 2
                    
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        
                        Item {
                            Layout.preferredWidth: 36
                            Layout.fillHeight: true
                            Text {
                                anchors.centerIn: parent
                                text: "🔒" 
                                color: "#FFC107"
                                font.pixelSize: 16
                            }
                        }
                        
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            
                            Text {
                                text: "Password"
                                color: "#999"
                                font.pixelSize: 13
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !passwordField.text && !passwordField.activeFocus
                                x: 2
                            }

                            TextField {
                                id: passwordField
                                anchors.fill: parent
                                echoMode: TextField.Password
                                font.pixelSize: 14
                                color: "#333"
                                verticalAlignment: TextInput.AlignVCenter
                                background: Item {}
                                inputMethodHints: Qt.ImhHiddenText // 密码模式
                                
                                Connections {
                                    target: systemManager
                                    function onCurrentInputMethodChanged() {
                                        if (passwordField.activeFocus) {
                                            var hadFocus = passwordField.activeFocus
                                            passwordField.focus = false
                                            Qt.callLater(function() {
                                                if (hadFocus) {
                                                    passwordField.forceActiveFocus()
                                                    if (Qt.inputMethod) Qt.inputMethod.update(Qt.ImQueryInput)
                                                }
                                            })
                                        }
                                    }
                                }
                                onAccepted: loginBtn.clicked()
                            }
                        }
                    }
                }
            }

            // 右侧：圆形登录按钮
            Button {
                id: loginBtn
                Layout.preferredWidth: 54
                Layout.preferredHeight: 54
                
                background: Rectangle {
                    radius: 27
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#FFFFFF" }
                        GradientStop { position: 1.0; color: "#D0D0D0" }
                    }
                    border.color: "white"
                    border.width: 2
                    layer.enabled: true 
                }
                
                contentItem: Text {
                    text: "▶"
                    color: "#666"
                    font.pixelSize: 24
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 4
                }
                
                opacity: hovered ? 0.9 : 1.0
                scale: pressed ? 0.95 : 1.0
                Behavior on scale { 
                    NumberAnimation { 
                        duration: 100;
                        easing.type: Easing.OutCubic
                    } 
                }

                // 【关键修改】点击事件构建 JSON 数据
                onClicked: {
                    if (emailField.text === "" || passwordField.text === "") {
                        // 使用通用弹窗提示
                        systemUtils.showNotification(1, "提示", "Email或密码不能为空")
                        return
                    }

                    // 禁用按钮防止重复提交
                    enabled = false
                    opacity = 0.6

                    var url = apiBaseUrl + loginEndpoint
                    
                    // 【修改】构建符合 API 要求的 JSON 数据
                    var data = {
                        "email": emailField.text,
                        "password": passwordField.text
                    }
                    
                    // 发送请求，开启 Loading
                    systemUtils.httpPost(url, data, {}, "REQ_LOGIN", true)
                }
            }
        }
    }
}