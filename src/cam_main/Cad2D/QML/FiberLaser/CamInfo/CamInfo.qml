import QtQuick 2.0
import QtQuick.Controls 2.0
import JHQML 1.0

Rectangle
{
    id:camInfo
    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var textColor: Qt.rgba(1, 1, 1, 1)

    property var strFileName: "test.dxf"
    property var strCutLen: "10000.000mm"
    property var strMoveLen: "10000.000mm"
    property var strPlanTimes: "10000"
    property var strUseTimes: "10000"
    property var strPlanTime: "00:00:00"
    property var strUseTime: "00:00:00"
    property var strProgressValue: 0.75
    property var strechWidth: parent.width / 8

    color: bkColor

    Label
    {
        id: labelFileName
        text: qsTr("文件名:" + strFileName)
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight//超出用...表示
        font.pixelSize: 14
        anchors.left: parent.left
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelCutLen
        text: qsTr("切割长度:" + strCutLen)
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 14
        anchors.left: labelFileName.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelMoveLen
        text: qsTr("空移长度:" + strMoveLen)
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 14
        anchors.left: labelCutLen.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelPlanTimes
        text: qsTr("计划加工次数:" + strPlanTimes)
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 14
        anchors.left: labelMoveLen.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelUseTimes
        text: qsTr("已加工次数:" + strUseTimes)
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 14
        anchors.left: labelPlanTimes.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelPlanTime
        text: qsTr("预计加工时间:\n" + strPlanTime)
        horizontalAlignment: Text.AlignHCenter
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelUseTimes.right
        color: textColor
        width: strechWidth * 2 / 3
    }

    Label
    {
        id: labelUseTime
        text: qsTr("已加工时间:\n" + strPlanTime)
        horizontalAlignment: Text.AlignHCenter
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelPlanTime.right
        color: textColor
        width: strechWidth * 2 / 3
    }

    property var progressWidth: parent.width - strechWidth * 5 - strechWidth * 2 * 2 / 3
    property var progressHeight: 24
    ProgressBar
    {
        id: workProgress
        value: strProgressValue
        anchors.left: labelUseTime.right
        anchors.verticalCenter: parent.verticalCenter
        width: progressWidth
        height: progressHeight

        background: Rectangle
        {
            height: progressHeight
            width: progressWidth
            color: bkColor
            border.color: "#FFFFFF"
            border.width: 2
            radius: 3
        }
        contentItem: Item
        {
            Rectangle
            {
                height: progressHeight - 4
                width: workProgress.visualPosition * progressWidth - 4
                color: "#00AF3A"
                anchors.left: parent.left
                anchors.leftMargin: 2
                anchors.top: parent.top
                anchors.topMargin: 2
            }

            Label
            {
                id: textProgressValue
                text: qsTr((workProgress.visualPosition * 100).toString() + "%")
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                font.family: "Arial"
                font.pixelSize: 13
                color: "#FFFFFF"
                height: progressHeight
                width: progressWidth
            }
        }

    }
}

