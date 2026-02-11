import QtQuick 2.0

import JHQML 1.0

Rectangle
{
    id:camLayer

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    property var item_width: 28

    color: bkColor
    //数据部分
    property var pen_color: [
        cpp_para.get_para("Color_0"),
        cpp_para.get_para("Color_1"),
        cpp_para.get_para("Color_2"),
        cpp_para.get_para("Color_3"),
        cpp_para.get_para("Color_4"),
        cpp_para.get_para("Color_5"),
        cpp_para.get_para("Color_6"),
        cpp_para.get_para("Color_7"),
        cpp_para.get_para("Color_8"),
        cpp_para.get_para("Color_9")
    ]
    CamButton_Normal
    {
        id: layerNotWork
        iIndex: 0

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#ABABAB"
        colorHover:   "#CBCBCB"
        colorText:    "#2A2A2A"

        strText: qsTr("非")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerNotWork.iIndex,"white")
                pen_color[layerNotWork.iIndex] = layer_colors
                layerNotWork.colorNormal = layer_colors
                layerNotWork.rectDraw.color = layer_colors
            }
        }

    }

    CamButton_Normal
    {
        id: layerBig
        iIndex: 1

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#45DFDF"
        colorHover:   "#65FFFF"
        colorText:    "#2A2A2A"

        strText: qsTr("大")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerBig.iIndex,"white")
                pen_color[layerBig.iIndex] = layer_colors
                layerBig.colorNormal = layer_colors
                layerBig.rectDraw.color = layer_colors
            }
        }
    }

    CamButton_Normal
    {
        id: layerMid
        iIndex: 2

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#DF45DF"
        colorHover:   "#FF65FF"
        colorText:    "#2A2A2A"

        strText: qsTr("中")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerMid.iIndex,"white")
                pen_color[layerMid.iIndex] = layer_colors
                layerMid.colorNormal = layer_colors
                layerMid.rectDraw.color = layer_colors
            }
        }
    }

    CamButton_Normal
    {
        id: layerSmall
        iIndex: 3

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#00DF00"
        colorHover:   "#10FF10"
        colorText:    "#2A2A2A"

        strText: qsTr("小")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerSmall.iIndex,"white")
                pen_color[layerSmall.iIndex] = layer_colors
                layerSmall.colorNormal = layer_colors
                layerSmall.rectDraw.color = layer_colors
            }
        }
    }

    CamButton_Normal
    {
        id: layerStandard
        iIndex: 4

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#4545DF"
        colorHover:   "#6565FF"
        colorText:    "#2A2A2A"

        strText: qsTr("标")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerStandard.iIndex,"white")
                pen_color[layerStandard.iIndex] = layer_colors
                layerStandard.colorNormal = layer_colors
                layerStandard.rectDraw.color = layer_colors
            }
        }
    }

    CamButton_Normal
    {
        id: layerFocus
        iIndex: 5

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#DF9A00"
        colorHover:   "#FFBA10"
        colorText:    "#2A2A2A"

        strText: qsTr("焦")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerFocus.iIndex,"white")
                pen_color[layerFocus.iIndex] = layer_colors
                layerFocus.colorNormal = layer_colors
                layerFocus.rectDraw.color = layer_colors
            }
        }
    }

    CamButton_Normal
    {
        id: layerNormal
        iIndex: 6

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#DF9A00"
        colorHover:   "#1E99FF"
        colorText:    "#2A2A2A"

        strText: qsTr("普")

        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+colorNormal+"##"+iIndex);
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerNormal.iIndex,"white")
                pen_color[layerNormal.iIndex] = layer_colors
                layerNormal.colorNormal = layer_colors
                layerNormal.rectDraw.color = layer_colors
            }
        }
    }
    CamButton_Normal
    {
        id: layerTest
        iIndex: 7

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#DF9A00"
        colorHover:   "#1E99FF"
        colorText:    "#2A2A2A"

        strText: qsTr("测")
        //visible: false
        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##run");
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerNormal.iIndex,"white")
                pen_color[layerNormal.iIndex] = layer_colors
                layerNormal.colorNormal = layer_colors
                layerNormal.rectDraw.color = layer_colors
            }
        }
    }
    CamButton_Normal
    {
        id: layerTestStop
        iIndex: 8

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: item_width
        height: item_width

        iBorderWidth: 0
        colorNormal:  pen_color[iIndex]
        colorPressed: "#DF9A00"
        colorHover:   "#1E99FF"
        colorText:    "#2A2A2A"

        strText: qsTr("停")
        //visible: false
        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D","Qml##stop");
        }
        Connections {
            target: cpp_signal
            onQml_fresh_parameter:{
                var layer_colors = cpp_para.try_get_para("Color_"+layerNormal.iIndex,"white")
                pen_color[layerNormal.iIndex] = layer_colors
                layerNormal.colorNormal = layer_colors
                layerNormal.rectDraw.color = layer_colors
            }
        }
    }
    JColor_Icon{
        id: showProperty
        width: 35
        height: 35
        //y:300
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.leftMargin: -3
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/up_show.png"
        icon_checked_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/down_show.png"
        icon_normal_color: "white"//"#9ac6ff"
        icon_checked_color: "white"
        checkable: true
        enabled_hover:false
        hover_color: "white"
        offset: 16*dShowRatio_W
        tips: qsTr("")
        tips_pos: 1
        onClick: {
            if(checked)
            {
                infoWinHeight = 200
                bottom_page.visible = true
            }
            else{
                infoWinHeight = 0
                bottom_page.visible = false
            }
        }

    }

}
