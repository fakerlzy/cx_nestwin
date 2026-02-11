import QtQuick 2.8
import QtGraphicalEffects 1.0

Rectangle {
    id: titem
    implicitWidth:  40*dShowRatio_W  //40
    implicitHeight: 40*dShowRatio_W  //40

    color: "#00000000"

    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_checked_src: "qrc:/JHQML/Image/none.png"
    property var tips: ""
    property var tips_color: "black"
    property var tips_pos: 0
    property var tips_show: true
    property var tipsfontsize: 9*dShowRatio_Min

    property var enabled_hover: true

    property var checkable:   false
    property var checked:     false

    property var icon_normal_color:  "#80BAFF" //"#7c7e80"
    property var icon_checked_color: "#80BAFF" //"#9AC6FF"

    property var normal_color:  "#00000000"//"#F0F0F0"
    property var hover_color:   "#A0A0A0"
    property var border_color:  "#00000000"
    property alias tImage : image
    // 对外的信号
    signal click
    signal doubleclick
    signal release
    signal press
    signal enter
    signal exit
    // 可以默认的参数
    property int offset: 16*dShowRatio_W

    Image {
        id:                 image
        anchors.centerIn:   parent
        width:              parent.width-offset
        height:             parent.height-offset
        source:             (checkable&&checked) ? icon_checked_src : icon_src
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        mipmap:             true
        smooth:             true
        antialiasing:       true
    }

    ColorOverlay {
        id: mask
        anchors.fill:       image
        source:             image
//        color:              titem.enabled ? ((checkable&&checked) ? icon_checked_color : icon_normal_color) : "lightgray"
        color:               (checkable&&checked) ? icon_checked_color : icon_normal_color
    }

    Rectangle {
        id: tip_rect
        visible: false
//        y: {
//            if(tips_pos===0){
//                y=titem.height+2
//            }
//            else if(tips_pos===1){
//                y=titem.y-15
//            }
//        }
        anchors.top: tips_pos===0? parent.bottom : parent.top
        //anchors.right: tips_pos===0? undefined : parent.left
        anchors.left: tips_pos===0? parent.left : parent.right
//        anchors.horizontalCenter: titem.horizontalCenter
        width: tip_text.width+10*dShowRatio_W
        height: tip_text.height+2*dShowRatio_H
        border.width: 1
        border.color: "lightgray"
        color: "white"
        opacity: 1   //透明度 1不透明
        Component.onCompleted: {
            if(tips_pos===0){
                tip_rect.anchors.top =   parent.bottom
                tip_rect.anchors.left =  parent.left
            }
            else if(tips_pos===1){
                tip_rect.anchors.top =   parent.top
                tip_rect.anchors.left =  parent.right
            }
            else if(tips_pos===2){
                tip_rect.anchors.top =   parent.top
                tip_rect.anchors.right =  parent.left
            }
        }

        Text {
            id: tip_text
//            font.pixelSize: 12
            font.pointSize: tipsfontsize
            font.family: localFont.name
            text: tips
            anchors.centerIn: parent
            color: tips_color
        }
    }

    Component.onCompleted: {
        if(icon_checked_src==="qrc:/JHQML/Image/none.png")
        {
            icon_checked_src = icon_src
        }

    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true

        onPressed: {
            press()
            if(checkable===false){
                checked = true
                mask.color = checked ? icon_checked_color : icon_normal_color
            }

            image.scale = 1.2
        }
        onReleased: {
            release()
            if(checkable===false){
                checked = false
                mask.color = checked ? icon_checked_color : icon_normal_color
            }
            image.scale = 1.0
        }

        onClicked: {

            if(checkable){
                // 改变状态
                checked = !checked
                // 配置颜色
                mask.color = checked ? icon_checked_color : icon_normal_color
//                var ts = checked? icon_checked_src: icon_src
//                image.source = ts
            }
            else {
                mouse.accepted = true
                titem.forceActiveFocus()
            }
            click()

        }
        onDoubleClicked: {
            doubleclick()
        }

        onEntered: {
            parent.color = hover_color
            if(tips !== "" && enabled_hover){
                image.source = icon_checked_src
                if(checkable===false){
                    checked = true
                }
                mask.color = checked ? icon_checked_color : icon_normal_color

                if(tips_show){
                    tip_rect.visible = true
                }
            }
            enter()
        }
        onExited: {
            parent.color = "#00000000"
            tip_rect.visible = false
            if(checkable===false){
                image.source = icon_src
                checked = false
            }
            mask.color = checked ? icon_checked_color : icon_normal_color

            exit()
        }
    }
    function update_btn_color(value){
        checked = value
        mask.color = checked ? icon_checked_color : icon_normal_color
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
