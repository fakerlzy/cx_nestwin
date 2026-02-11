import QtQuick 2.0

Rectangle {
    id: tabButton
    implicitWidth:  100
    implicitHeight: 30
    color: "#00000000"

    property var checked_src:   "qrc:/JHQML/Image/none.png"
    property var uncheckde_src: "qrc:/JHQML/Image/none.png"
    property var tag: ""

    signal click

    //默认参数
    property int  index: 0
    property bool checked: false
    property int  offset: 8

    Image {
        id:                 image
        anchors.centerIn:   parent
        height:             parent.height-offset
        width:              height
        source:             checked ? checked_src : uncheckde_src
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        smooth:             true
        antialiasing:       true
    }

    Text {
        text: tag
        anchors.left: image.right
//        font.pixelSize: 14
        font.pointSize: 10.5
        font.family:localFont.name
        anchors.verticalCenter: image.verticalCenter
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tabButton.parent.check(index)
            click()
        }
    }
}
