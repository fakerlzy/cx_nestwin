import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

// 只遮挡按钮区域，不遮挡画布
Rectangle
{
    id: buttonLockMask

    // 覆盖顶部信息栏和按钮区域 (CamInfo + CamTechOperator)
    x: 0
    y: 0
    width: parent.width
    height: 130  // 30(CamInfo) + 100(CamTechOperator)
    color: "#80000000"  // 半透明黑色蒙版
    z: 15  // 在 m_front 层级之上，但在 m_dialog 之下
    visible: true

    property var progressWidth: parent.width * 0.3  // 进度条宽度
    property var progressHeight: 24

    // 阻止鼠标事件穿透到下层按钮
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        // 阻止所有鼠标事件
        onClicked: {}
        onPressed: {}
        onReleased: {}
    }

    // 显示进度信息的容器，居中显示
    Rectangle {
        id: infoBox
        width: 300
        height: 100
        anchors.centerIn: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1
        radius: 4

        Text {
            id: textDescribe
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 15
            width: parent.width - 30
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            color: "#FFFFFF"
            text: qsTr("加工中, 请勿操作")
        }

        CamProgressBar {
            id: workProgress
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 15
            width: progressWidth
            height: progressHeight
    
            Connections {
                target: cpp_signal
                
                // 监听算法运行进度(排序、优化等算法)
                onUpdate_function_progress: {
                    workProgress.progress_value = value
                    if(value>=1.0) {
                        // 进度完成，但不关闭蒙版，等待 update_button_lock(0) 信号
                    }
                }
                
                // 监听加工进度(切割、雕刻等加工过程)
                onUpdate_file_process_progress: {
                    workProgress.progress_value = value
                    if(value>=1.0) {
                        // 进度完成，但不关闭蒙版，等待 update_button_lock(0) 信号
                    }
                }
                
                // 监听解锁信号
                onUpdate_button_lock: {
                    if(nLock===0) {
                        buttonLockMask.destroy()  // 销毁蒙版
                    }
                }
            }
        }
    }
}
