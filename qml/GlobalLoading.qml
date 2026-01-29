import QtQuick 
import QtQuick.Controls 

Rectangle {
    id: root
    anchors.fill: parent
    color: Qt.rgba(0, 0, 0, 0.4) // 半透明遮罩
    z: 9999 // 确保它是整个应用的最顶层
    
    // 默认隐藏，由外部逻辑控制
    visible: false

    // 拦截点击事件，防止穿透
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: (wheel) => wheel.accepted = true
    }

    Column {
        anchors.centerIn: parent
        spacing: 20

        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 64; height: 64
            
            contentItem: Item {
                id: indicatorItem
                opacity: root.visible ? 1 : 0
                Behavior on opacity { OpacityAnimator { duration: 250 } }

                RotationAnimator on rotation {
                    running: root.visible
                    from: 0; to: 360; loops: Animation.Infinite; duration: 1500
                }

                Repeater {
                    model: 6
                    Rectangle {
                        x: 32 - width/2
                        y: 32 - height/2
                        implicitWidth: 10; implicitHeight: 10
                        radius: 5
                        color: "#FFFFFF"
                        transform: [
                            Translate { y: -24 },
                            Rotation { angle: index / 6 * 360; origin.x: 5; origin.y: 5 }
                        ]
                    }
                }
            }
        }

        Text {
            text: "Loading..."
            color: "white"
            font.pixelSize: 16
            font.bold: true
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }
}