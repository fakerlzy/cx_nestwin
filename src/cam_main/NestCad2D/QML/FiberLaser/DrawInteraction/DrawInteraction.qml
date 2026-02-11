import QtQuick 2.0

import JHQML 1.0

Rectangle
{
    id:interactionEditor

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    color: bkColor
    Rectangle{
        anchors.fill: parent
        anchors.margins: 2
        color: "black"
    }
}
