import QtQuick 2.8
import QtQuick.Controls 2.2

Popup {
    id: frame_root
//    implicitWidth: 513*dShowRatio_W
//    implicitHeight: 400*dShowRatio_H
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    contentWidth: width
    contentHeight: height
    property string title_text:    "标题"
    property int    title_height:  35*dShowRatio_H
    property int titleSize: 12*dShowRatio_Min
    property int titleOffset: 11*dShowRatio_Min

    property string component_src: "" //记录控件路径，同时用于防止控件多次弹出
    property var    input_para        //传入的参数

    property var mainwin
    property var use_mainwin : false




    signal close
    //拖动窗口
    MouseArea{
        id:mMoveArea
        focus: true
        anchors.fill: /*use_mainwin?mainwin:*/parent
        property point clickPos: "0,0"
        // 更新鼠标按下的点
        onPressed: {
            clickPos  = Qt.point(mouse.x,mouse.y)
            frame_root.forceActiveFocus()
        }
        // 更新鼠标拖动的效果
        onPositionChanged: {
            // 计算新位置
            var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
            frame_root.x += delta.x
            frame_root.y += delta.y
        }
        onWheel: {

        }
    }

    //标题下的线
    Rectangle {
        x: -titleOffset
        y: -titleOffset
        width: parent.width+2*titleOffset
        height: title_height
        color: "#808080"
        Component.onCompleted: {
            var tmp = parent.width
        }
    }

    //关闭按钮
    Image {
        anchors.right: parent.right
        y:-titleOffset
        anchors.rightMargin: -titleOffset
        width: 35*dShowRatio_W
        height: 35*dShowRatio_H
        source: "qrc:/JHQML/Image/close.png"
        focus: true
        MouseArea {
            anchors.fill: parent
            onClicked: {
                close()
                frame_root.destroy()
            }
        }
    }

    //标题
    Text {
        id: title
        x: 5*dShowRatio_W-titleOffset
        y: -titleOffset
//        font.pixelSize: 16
        font.pointSize: titleSize
        font.family: localFont.name
        height: title_height
        verticalAlignment: Text.AlignVCenter
        text: title_text
    }

    //标题下的线
    Rectangle {
        id: segline
        x: -titleOffset
        y: title_height -titleOffset-2
        width: parent.width+2*titleOffset
        height: 1
        color: "lightgray"
    }
}
