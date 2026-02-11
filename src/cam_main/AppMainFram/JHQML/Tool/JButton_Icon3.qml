import QtQuick 2.8
import QtGraphicalEffects 1.0

Item {
    id:rect
    implicitHeight: 40*dShowRatio_H
    implicitWidth:  40*dShowRatio_W
    focus: true

    property string icon_src: "qrc:/JHQML/Image/none.png"
    property string icon_src_checked: "qrc:/JHQML/Image/none.png"
    property var checkable: false
    property var checked: false
    property var bk_checked_color: "white"
    property var bk_normal_color: "white"
    property var tag_checked_color: "black"
    property var tag_normal_color: "black"
    property var tag_checked: ""
    property var tag: ""
    property var show_bk: false
    property var font_pSize: 20
    property var image_size: 50
    property var topmargin: 7*dShowRatio_H
    property var bottommargin: 7*dShowRatio_H
    property var normal_cmd:    ""
    property var checked_cmd:   normal_cmd
    property var icon_color: "white"
    signal click

    Rectangle{
        id:tbk
        color:(checkable&&checked) ? bk_checked_color : bk_normal_color
        anchors.fill: parent
        visible: show_bk
    }

    Image {
        id: mPic
        anchors.top: parent.top
        anchors.topMargin: topmargin
        anchors.horizontalCenter: parent.horizontalCenter
        fillMode: Image.PreserveAspectFit
        source: (checkable&&checked) ? icon_src_checked : icon_src
        height: image_size
        width: image_size
    }
    ColorOverlay {
        anchors.fill:       mPic
        source:             mPic
        color:              rect.enabled ? icon_color : "lightgray"
    }

    Text {
        id: tname
        color:(checkable&&checked) ? tag_checked_color : tag_normal_color
        anchors.bottom: parent.bottom
        anchors.bottomMargin:bottommargin
        anchors.left: parent.left
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        width: parent.width
        height: font_pSize
        text: (checkable&&checked) ? tag_checked : tag
        font.pixelSize: font_pSize
        font.styleName: "宋体"
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            mPic.focus = true
            mPic.scale = 1.0
            tbk.scale = 1.0

            click()
            if(checkable){
                // 改变状态
                checked = !checked
            }
        }
        onReleased: {
            if(mPic.focus===true){
                mPic.scale = 1.15
                tbk.scale = 1.15
            }
        }

        onEntered: {
            mPic.scale = 1.15
            tbk.scale = 1.15
        }
        onExited:  {
            mPic.scale = 1.0
            tbk.scale = 1.0
            mPic.focus = false
        }
    }

    function resetImage(){

           mPic.source = icon_src
           checked = false

    }

    // 模拟点击
    function triggle_click(){
        // 执行状态变化
        if(checkable){
            // 改变状态
            checked = !checked
            // 配置颜色
            //mask.color = checked ? icon_checked_color : icon_normal_color
            // 执行指令
            var cmd = checked ? checked_cmd : normal_cmd
            exec_cmd(cmd)
        }
        else {
            exec_cmd(normal_cmd)
        }
    }
    // 执行CMD
    function exec_cmd(cmd) {
        try {
            eval(cmd)
        }
        catch(err){
            console.log(err)
        }
    }
}
