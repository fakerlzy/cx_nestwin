import QtQuick 2.8
import QtGraphicalEffects 1.0

Rectangle {
    id:rect
    implicitWidth: 40*dShowRatio_W
    implicitHeight: 40*dShowRatio_H
    border.color: "white"
    border.width: 1
    color: "#00000000"
    radius: 5*dShowRatio_W

    // 常用参数

    signal click
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_color: "#7c7e80"
    property var tag: qsTr("")
    property var textheight: 16
    // 可以默认的参数
    property int offset: 4*dShowRatio_W

    Image {
        id:                 image
        x:offset
        y:offset
//        anchors.centerIn:   parent
        width:              parent.height-2*offset
        height:             parent.height-2*offset
        source:             icon_src
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        mipmap:             true
        smooth:             true
        antialiasing:       true
    }

    ColorOverlay {
        anchors.fill:       image
        source:             image
        color:              rect.enabled ? icon_color : "lightgray"
    }
    Text {
        x: parent.height+offset
        y: (parent.height-textheight)/2
        text: tag
//        font.pixelSize: textheight
        font.pointSize: 12*dShowRatio_Min
        font.family:localFont.name
    }

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: {
            click()
            mouse.accepted = true
            rect.forceActiveFocus()

            parent.color = "#00c6ff"
            parent.border.color= "blue"
        }
        onContainsMouseChanged: {
            parent.color = "#00c6ff"
            parent.border.color= "blue"
        }

        hoverEnabled: true
        onEntered: {
            parent.color = "#559ac6ff"
            parent.border.color= "white"

        }
        onExited: {parent.color = "#00000000"
        parent.border.color= "#00000000"
        }

    }

//    MouseArea {
//        anchors.fill: parent
//        onPressed: click()
//    }
}
