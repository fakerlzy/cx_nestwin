import QtQuick 2.8
import QtQuick.Controls 2.2

Rectangle {
    id: frame_root
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    implicitWidth: 513
    implicitHeight: 400
    color: Qt.rgba(0.412, 0.412, 0.412, 0.95)
    clip: true

    property string title_text: "标题"
    property var background_color: "lightgray"

    // 内部使用为主的参数
    property int title_height: 34

    // 内容显示窗口
    //正常允许看到的界面
    Rectangle {
        id: basic_area
        anchors.fill: parent
        anchors.margins: 3
        anchors.topMargin: title_height+3
        color: background_color
    }

    //吸收focus
    FocusScope {
        anchors.fill: parent

        //拖动窗口
        MouseArea{
            id:mMoveArea
            focus: true
            width: parent.width
            height: title_height
            anchors.top: parent.top
            property point clickPos: "0,0"
            // 更新鼠标按下的点
            onPressed: clickPos  = Qt.point(mouse.x,mouse.y)
            // 更新鼠标拖动的效果
            onPositionChanged: {
                // 计算新位置
                var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
                frame_root.x += delta.x
                frame_root.y += delta.y
            }
        }

        //关闭按钮
        Image {
            y: 2
            anchors.right: parent.right
            anchors.rightMargin: 2
            width: title_height-4
            height: width
            source: "qrc:/JHQML/Image/close.png"
            focus: true
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    parent.focus = true
                    frame_root.visible = false
                }
            }
        }

        //标题
        Text {
            id: title
            y: 4
            color: "white"
//            font.pixelSize: title_height-10
            font.pointSize: 18
            height: title_height-2
            anchors.horizontalCenter: parent.horizontalCenter
            text: title_text
        }

        //标题下的线
        Rectangle {
            id: segline
            y: title_height-2
            width: parent.width-6
            height: 2
            color: "#EEEEEE"
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }

    function frame_show() {
        // 如果框被拖没了，就显示在父控件的正中间
        if(frame_root.x < 50-frame_root.width ||
           frame_root.x > frame_root.parent.width-50 ||
           frame_root.y < -50 ||
           frame_root.y > frame_root.parent.height-50){
            frame_root.x = (frame_root.parent.width-frame_root.width)*0.5
            frame_root.y = (frame_root.parent.height-frame_root.height)*0.5
        }
        // 将Frame显示出来
        frame_root.visible = true
    }
}
