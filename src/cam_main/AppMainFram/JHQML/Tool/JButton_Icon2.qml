import QtQuick 2.8

Rectangle {
    implicitHeight: 40
    implicitWidth:  height*1.3
    focus: true
    color: "red"
    radius: 5

    property string icon_src: "qrc:/JHQML/Image/none.png"
    signal click

    Image {
        id: mPic
        anchors.centerIn: parent
        fillMode: Image.PreserveAspectFit
        source: icon_src
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            mPic.focus = true
            click()
        }
        onEntered: mPic.scale = 1.15
        onExited:  mPic.scale = 1.0
    }
}
