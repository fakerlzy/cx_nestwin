import QtQuick 2.0

Item
{
    property var colorLorT: Qt.rgba(22/255, 22/255, 22/255, 0.8)
    property var colorRorB: Qt.rgba(224/255, 224/255, 224/255, 0.3)
    property var bVertical: false

    Rectangle
    {
        id: spaceLine1

        anchors.left: parent.left
        anchors.top: parent.top
        width: bVertical ? 1 : parent.width
        height: bVertical ? parent.height : 1

        color: colorLorT
    }
    Rectangle
    {
        id: spaceLine2

        anchors.left: bVertical ? spaceLine1.right : spaceLine1.left
        anchors.top: bVertical ? spaceLine1.top : spaceLine1.bottom
        width: bVertical ? 1 : parent.width
        height: bVertical ? parent.height : 1

        color: colorRorB
    }
}
