import QtQuick 2.0

Rectangle {
    id: tabButton
    implicitWidth:  100
    implicitHeight: 30

    property string icon_src: "qrc:/JHQML/Image/none.png"
    property var checked_color:   "#00000000"//"#9ac6ff"
    property var uncheckde_color: "lightgray"

    signal click

    //默认参数
    property int  index: 0
    property bool checked: false
    color: checked ? checked_color : uncheckde_color
    property int offset: 8

    Image {
        id:                 image
        anchors.centerIn:   parent
        width:              parent.width-offset
        height:             parent.height-offset
        source:             icon_src
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        smooth:             true
        antialiasing:       true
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
