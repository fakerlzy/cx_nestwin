import QtQuick 2.8
import QtQuick.Controls 2.2

Rectangle {
    id: frame_root
    implicitWidth: 513
    implicitHeight: 400
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    border.width: 1

    property string title_text:    "标题"
    property int    title_height:  35*dShowRatio_H
    property int titleSize: 12*dShowRatio_Min

    property string component_src: "" //记录控件路径，同时用于防止控件多次弹出
    property var    input_para        //传入的参数

    property var mainwin
    property var use_mainwin : false


//    Component.onCompleted: {
//        var i = 0
////        mainwin = input_para["mainwin"]
//    }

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

    //关闭按钮
    Image {
        anchors.right: parent.right
        anchors.rightMargin: 2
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
        x: 5*dShowRatio_W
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
        x: 1
        y: title_height-1
        width: parent.width-2
        height: 1
        color: "lightgray"
    }
}
