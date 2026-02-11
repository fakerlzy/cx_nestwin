import QtQuick 2.8
import QtQuick.Controls 2.0
import QtGraphicalEffects 1.0

Item
{
    id:rect
    property var icon_src: ""
    property var icon_checked_src: ""
    property var icon_normal_color:  "white"
    property var icon_checked_color: "white"
    property int offset: 3

    property var iBorderWidth: 2

    property var colorText: "#FFFFFF"
    property var colorText_disable: "gray"
    property var colorImg_disable: "gray"

    property var colorNormal: "#373737"
    property var colorPressed: "#234726"
    property var colorHover: "#537756"
    property var colorBorderNormal: "#00FF00"
    property var colorBorderPress: "#00DD00"

    property bool bChoosed: false
    property bool bPressed: false

    property int iIndex: 0
    property bool bAllowChoose: false
    property var strText: "B"
    property var alignText: 1   //0左,1中
    property var marginText: 5   //0左,1中
    property var para_name: ""
    property var border_width: 0
    property var border_color: "#00000000"
    property alias rectDraw: rectDraw

    signal btnClicked

    Rectangle
    {
        id: rectDraw
        anchors.fill: parent

        border.width: border_width
        border.color: border_color

        color: colorNormal


        Image {
            id:                 image
            //anchors.centerIn:   parent
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: parent.width/2-1.5*offset-parent.height/2
            width:              parent.height-offset
            height:             parent.height-offset
            source:             (bAllowChoose&&bChoosed) ? icon_checked_src : icon_src
            fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
            mipmap:             true
            smooth:             true
            antialiasing:       true
        }

        ColorOverlay {
            id: mask
            anchors.fill:       image
            source:             image
            color:              rect.enabled?((bAllowChoose&&bChoosed) ? icon_checked_color : icon_normal_color) : colorImg_disable
        }
        Text
        {
            text: qsTr(strText)

            anchors.fill: parent
            anchors.left: image.right
            anchors.leftMargin: marginText
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 13
            font.family: "黑体"
//            font.family: "微软雅黑"

            color: rect.enabled? colorText : colorText_disable
        }

        MouseArea
        {
            hoverEnabled: true

            anchors.fill: parent

            onPressed:
            {
                parent.color = colorPressed
                parent.border.color = colorBorderPress
                parent.border.width = iBorderWidth
                bPressed = true
            }

            onReleased:
            {
                bPressed = false

                if(bAllowChoose)
                {
                    if(bChoosed)
                    {
                        bChoosed = false
                    }
                    else
                    {
                        bChoosed = true
                    }
                }

                if(containsMouse)
                {
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth

                    btnClicked()
                }
                else
                {
                    parent.color = colorNormal
                    parent.border.color = colorBorderNormal
                    if(bChoosed)
                    {
                        parent.border.width = iBorderWidth
                    }
                    else
                    {
                        parent.border.width = border_width
                    }
                }
            }

            onEntered:
            {
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth
                }
            }

            onExited:
            {
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    if(bAllowChoose===false){

                        if(bChoosed)
                        {
                            parent.color = colorNormal
                            parent.border.color = colorBorderNormal
                            parent.border.width = iBorderWidth
                        }
                        else
                        {
                            parent.color = colorNormal
                            parent.border.width = border_width
                        }
                    }
                    else{
                        if(bChoosed)
                        {
                            parent.color = colorHover //模态按钮，鼠标离开时，继续保持高亮显示
                            parent.border.color = colorBorderNormal
                            parent.border.width = iBorderWidth
                        }
                        else
                        {
                            parent.color = colorNormal
                            parent.border.width = border_width
                        }
                    }
                }
            }
        }
    }
    Component.onCompleted: {


    }
    function update_std(){
        if(para_name!=""){
            var btnStd = parseInt(cpp_para.try_get_para(para_name,"0"))
            if(btnStd===1){
                resetButtonStyle(true)

            }
            else{
                resetButtonStyle(false)

            }
        }
    }

    function resetButtonStyle(bState)
    {
        bChoosed = bState
        if(!bChoosed)
        {
            rectDraw.color = colorNormal
            rectDraw.border.width = border_width
        }
        else
        {
            rectDraw.color = colorHover
            rectDraw.border.color = colorBorderNormal
            rectDraw.border.width = iBorderWidth
        }
    }

    function setEnable(bEnable)
    {
        enabled = bEnable
    }

    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            update_std()
        }
    }

}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
