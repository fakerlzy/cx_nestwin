import QtQuick 2.0

import JHQML 1.0

Rectangle
{
    id:camLayer

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    color: bkColor

    CamButton_Normal
    {
        id: layerNotWork
        iIndex: 0

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#BBBBBB"
        colorPressed: "#ABABAB"
        colorHover:   "#CBCBCB"
        colorText:    "#2A2A2A"

        strText: qsTr("非")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }

    CamButton_Normal
    {
        id: layerBig
        iIndex: 1

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#55EFEF"
        colorPressed: "#45DFDF"
        colorHover:   "#65FFFF"
        colorText:    "#2A2A2A"

        strText: qsTr("大")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }

    CamButton_Normal
    {
        id: layerMid
        iIndex: 2

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#EF55EF"
        colorPressed: "#DF45DF"
        colorHover:   "#FF65FF"
        colorText:    "#2A2A2A"

        strText: qsTr("中")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }

    CamButton_Normal
    {
        id: layerSmall
        iIndex: 3

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#00EF00"
        colorPressed: "#00DF00"
        colorHover:   "#10FF10"
        colorText:    "#2A2A2A"

        strText: qsTr("小")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }

    CamButton_Normal
    {
        id: layerStandard
        iIndex: 4

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#5555EF"
        colorPressed: "#4545DF"
        colorHover:   "#6565FF"
        colorText:    "#2A2A2A"

        strText: qsTr("标")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }

    CamButton_Normal
    {
        id: layerFocus
        iIndex: 5

        x: 2
        y: 2 + (10 + 36) * iIndex
        width: 36
        height: 36

        iBorderWidth: 0
        colorNormal:  "#EFAA00"
        colorPressed: "#DF9A00"
        colorHover:   "#FFBA10"
        colorText:    "#2A2A2A"

        strText: qsTr("焦")

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d","Qml##pen#"+colorNormal+"##");
        }
    }
}
