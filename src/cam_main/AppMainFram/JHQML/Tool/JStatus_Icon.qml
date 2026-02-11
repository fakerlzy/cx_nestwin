import QtQuick 2.8
import QtGraphicalEffects 1.0

Rectangle {
    //id: item
    implicitWidth:  30*dShowRatio_W
    implicitHeight: 30*dShowRatio_W

    color: "#00000000"
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_src_1: "qrc:/JHQML/Image/none.png"

    property bool isConnect: false

    Image {
        id:                 image
//        x:                  parent.x
//        y:                  parent.y
        anchors.centerIn:   parent
        width:              parent.width
        height:             parent.height
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        source:             isConnect? icon_src:icon_src_1

    }
}
