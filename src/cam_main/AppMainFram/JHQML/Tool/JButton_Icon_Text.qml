import QtQuick 2.8

Rectangle {
    implicitHeight: 40*dShowRatio_H
    implicitWidth:  height*1.3
    focus: true
    color: "#004488aa"

    //radius: 5
    property var checkable: false
    property var checked:   false
    property var hoverenable: true
    property var tag_posi_type:   0
    property string tag: qsTr("")
    property string tag_checked: qsTr("")
    property var tag_normal_color:  "#000000"
    property var tag_checked_color: "#000000"

    property var font_pSize: 20*dShowRatio_Min
    property string icon_src: "qrc:/JHQML/Image/none.png"
    property string icon_src_checked: "qrc:/JHQML/Image/none.png"
    property var image: mPic
    property bool bvisible: true
    property var leftpad: 0
    signal click
    signal click_checked
    signal press
    signal release
    //    Image.Stretch：默认值。缩放图像以适合项目
    //    Image.PreserveAspectFit：图像均匀缩放以适应而不裁剪
    //    Image.PreserveAspectCrop：图像均匀缩放以填充，必要时进行裁剪
    //    Image.Tile：水平和垂直复制图像
    //    Image.TileVertically：图像水平拉伸并垂直平铺
    //    Image.TileHorizontally：图像被垂直拉伸并水平平铺
    //    Image.Pad：图像未转换
    visible: bvisible
    Image {
        id: mPic
        width: parent.width
        height: parent.height
        anchors.centerIn: parent
        fillMode: tag_posi_type===0?Image.PreserveAspectFit : Image.Stretch
        source: (checkable&&checked) ? icon_src_checked : icon_src

    }
    Text {
        id: tname
//        color:(checkable&&checked) ? tag_checked_color : tag_normal_color
        anchors.top: tag_posi_type===0? mPic.bottom : mPic.top
        anchors.topMargin: tag_posi_type===0? 2*dShowRatio_W:10*dShowRatio_W    //5:25
//        anchors.left: parent.left

        leftPadding:leftpad//tag_posi_type===0? 0:100   //0:100  //padding内部距离
        width: mPic.width
        height: font_pSize
        text: (checkable&&checked) ? tag_checked : tag
//        font.pixelSize: font_pSize
        font.pointSize: font_pSize
        font.family: localFont.name
        Component.onCompleted: {
            if(tag_posi_type===0){
                tname.anchors.horizontalCenter= parent.horizontalCenter
            }
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: hoverenable
        onPressed: {
            mPic.focus = true
            mPic.scale = 0.9
            if(checkable){
                click_checked()
            }
            else{
                click()
            }
            press()
        }
        onReleased: {
            mPic.scale = 1.0
            if(checkable){
                // 改变状态
                checked = !checked
            }
            else{
                checked = false
            }
            release()
        }

        onEntered: {
            mPic.scale = 1.10
            mPic.source= icon_src_checked
        }
        onExited:{
            mPic.scale = 1.0
            mPic.source= icon_src
        }
    }

}
