import QtQuick 2.0
//import QtGraphicalEffects 1.0

Rectangle {
    id: tabButton
    implicitWidth:  100*dShowRatio_W
    implicitHeight: 30*dShowRatio_H
    color:checked ? bk_check_color : bk_color
    border.color: "#00000000"
    border.width: checked ? 3*dShowRatio_W : 1*dShowRatio_W
    property var checked_src:   "qrc:/JHQML/Image/none.png"
    property var uncheckde_src: "qrc:/JHQML/Image/none.png"
    property var tag: ""
    property var bk_color: "#0000dd"
    property var text_color: "white"
    property var bk_check_color: "#ffffff"
    property var text_check_color: "blue"
    property var tpixelSize: 20*dShowRatio_Min
    signal click
    signal release
    //默认参数
    property int  index: 0
    property bool checked: false
    property int  offset: 8*dShowRatio_W

//    Image {
//        id:                 image
//        anchors.centerIn:   parent
//        height:             parent.height-10 //-offset
//        width:              parent.width
//        source:             checked ? checked_src : uncheckde_src
//        fillMode:           Image.Pad; //按比列填充，不会变形
//        smooth:             true
//        antialiasing:       true
//    }
//    ColorOverlay {
//        anchors.fill:       image
//        source:             image
//        color:              checked ? "#00000000" : "lightgray"
//    }
    Text {
        text: tag
        anchors.fill: parent
        font.pixelSize: tpixelSize
        color:checked?text_check_color:text_color
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tabButton.parent.check(index)
            click()
        }
        onReleased: {
            release()
        }
    }
}
