import QtQuick 2.8

Rectangle {
    implicitHeight: 40
    implicitWidth:  height*1.3
    focus: true
    color: "#004488aa"
    //radius: 5
    property var checkable: false
    property var checked:   false
    property var hoverenable: true
    property string tag: qsTr("")
    property string tag_checked: qsTr("")
    property var tag_normal_color:  "#000000"
    property var tag_checked_color: "#000000"

    property var font_pSize: 20
    property string icon_src: "qrc:/JHQML/Image/none.png"
    property string icon_src_checked: "qrc:/JHQML/Image/none.png"
    signal click
    signal click_checked
    signal press
    signal release
//    Image {
//        id: mPic
//        anchors.centerIn: parent
//        fillMode: Image.PreserveAspectFit
//        source: (checkable&&checked) ? icon_src_checked : icon_src

//    }
    Text {
        id: tname
        color:(checkable&&checked) ? tag_checked_color : tag_normal_color
//        anchors.top: mPic.bottom
//        anchors.topMargin: 5
//        anchors.left: parent.left
        anchors.centerIn: parent
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
//        width: mPic.width
        height: font_pSize
        text: (checkable&&checked) ? tag_checked : tag
        font.pixelSize: font_pSize
        font.family: localFont.name
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: hoverenable
        onPressed: {
//            mPic.focus = true
//            mPic.scale = 0.9
            if(checkable){
                click_checked()
            }
            else{
                click()

            }
            press()
        }
        onReleased: {
//            mPic.scale = 1.0
            if(checkable){
                // 改变状态
                //checked = !checked
            }
            else{
                //checked = false
            }
            release()
        }

//        onEntered: mPic.scale = 1.15
//        onExited:  mPic.scale = 1.0
    }
}
