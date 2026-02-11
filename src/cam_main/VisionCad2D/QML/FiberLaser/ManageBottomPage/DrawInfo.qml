import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


Rectangle {
    id: layer_root

    property bool isCtrlKey: false
    property bool isShiftKey: false
    color: "white"

    ScrollView {
        id: scView
        anchors.fill: parent
        background: Rectangle {
            anchors.fill: parent
            border.color: "white"
            border.width: 1
            radius: 1
            color: "#00000000"
        }
        ScrollBar.vertical:ScrollBar {
            anchors.right: parent.right
            anchors.rightMargin: 7


            height: parent.height
            width:20
            policy: ScrollBar.AlwaysOn
            background: Rectangle{
                anchors.right: parent.right
                anchors.rightMargin: -10
                width: 25
                color: "#fefefe"
                radius: 2
            }
        }
        TextArea {
            id: textEdit
            property int preContentHeight: 0
            x: 0
            y:0
            width: 280
            height: 220
            color: "black"
            font.pointSize: 14
            font.family: localFont.name
            wrapMode: TextArea.Wrap; selectByMouse: true;
            onContentHeightChanged: {
                //每一行为高度为14， 当输入大于3行的时候自动滚动
                //                    if(contentHeight > 14 && contentHeight < 56) {
                //                        if(contentHeight != preContentHeight) {
                //                            preContentHeight = contentHeight;
                //                            scView.height += 14;
                //                        }
                //                    }
            }
            onEditingFinished: {


            }
        }
    }

}

