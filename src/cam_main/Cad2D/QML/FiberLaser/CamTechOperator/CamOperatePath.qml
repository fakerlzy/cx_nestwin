import QtQuick 2.0
import JHQML 1.0

Rectangle
{
    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("路径")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#0F0F0F"
    }

    CamButton_Combo
    {
        id: btnSort

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: "排序"

        Component.onCompleted:
        {
            btnSort.insertItem("自动排序", false)
            btnSort.insertItem("手动排序", false)
        }
    }

    CamButton_Combo
    {
        id: btnFlyCut

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: btnSort.left
        anchors.top: btnSort.bottom

        bAllowChoose: true
        strText: "飞切"

        Component.onCompleted:
        {
            btnFlyCut.insertItem("飞切圆", false)
            btnFlyCut.insertItem("飞切方", false)
            btnFlyCut.insertItem("清除飞切", false)
        }
    }

    CamButton_Normal
    {
        id: btnSharpSide

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: btnFlyCut.left
        anchors.top: btnFlyCut.bottom

        bAllowChoose: true
        strText: "共边"
    }

}
