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
    property var strCutLen: "0.000mm"
    property var strMoveLen: "0.000mm"
    property var strPlanTimes: "1"
    property var strUseTimes: "0"
    property var strPlanTime: "00:00:00"
    property var strUseTime: "00:00:00"
    property var strProgressValue: 0.75
    property var strechWidth: parent.width / 9

    color: bkColor

    JColor_Icon{
        id: showProperty
        width: 30
        height: 30
        anchors.left: parent.left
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
                techWinHeight = 0
                camTech.visible = false
            }
            else{
                techWinHeight = 100
                camTech.visible = true
            }
        }

    }

//    Label
//    {
//        id: labelFileName
//        text: qsTr("文件名:" + strFileName)
//        font.family: "Arial"
//        verticalAlignment: Text.AlignVCenter
//        elide: Text.ElideRight//超出用...表示
//        font.pixelSize: 12
//        anchors.left: showProperty.right
//        anchors.leftMargin: 5
//        color: textColor
//        width: strechWidth
//        height: 30
//    }
    JInput_Autoset{
        id: labelFileName
        anchors.left: showProperty.right
        anchors.leftMargin: 5
        anchors.top: parent.top
        anchors.topMargin: 2
        width: strechWidth*1.5
        height: 26
        tag_color: textColor
        value_color: textColor
        text_width: 35
        fontheight: 12
        tag: qsTr("文件名:")
        para_name: "m_strCurFileName"
        onEdit_finished: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##auto_save_yzt")
        }
    }

    Label
    {
        id: labelCutLen
        text: qsTr("切割长度:") + strCutLen
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelFileName.right
        anchors.leftMargin: 10
        color: textColor
        width: strechWidth*1.25
        height: 30
        Connections {
            target: cpp_signal
            onUpdate_work_path_len:{
                strCutLen = dLen.toFixed(3)
                strCutLen += " mm"
            }
        }
    }

    Label
    {
        id: labelMoveLen
        text: qsTr("空移长度:") + strMoveLen
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelCutLen.right
        color: textColor
        width: strechWidth*1.25
        height: 30
        Connections {
            target: cpp_signal
            onUpdate_fastmove_path_len:{
                strMoveLen = dLen.toFixed(3)
                strMoveLen += " mm"
            }
        }
    }

    Label
    {
        id: labelPlanTimes
        text: qsTr("计划加工次数:") + strPlanTimes
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelMoveLen.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelUseTimes
        text: qsTr("已加工次数:") + strUseTimes
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelPlanTimes.right
        color: textColor
        width: strechWidth
        height: 30
    }

    Label
    {
        id: labelPlanTime
        text: qsTr("预计加工时间:\n") + strPlanTime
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
        text: qsTr("已加工时间:\n") + strUseTime
        horizontalAlignment: Text.AlignHCenter
        font.family: "Arial"
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 12
        anchors.left: labelPlanTime.right
        color: textColor
        width: strechWidth * 2 / 3
    }

    // 时间更新的信号连接
    Connections {
        target: cpp_signal
        onUpdata_cur_time:{
            // 判断 tlist 有值则取出第一个字段转成 QString 给 strUseTime
            if(tlist && tlist.length > 0) {
                strUseTime = tlist[0].toString()
                // 刷新已加工时间显示
                labelUseTime.text = qsTr("已加工时间:\n") + strUseTime
            }
        }
    }

    property var progressWidth: parent.width - strechWidth * 6 - strechWidth * 2 * 2 / 3 - 10 - 40
    property var progressHeight: 24
    CamProgressBar
    {
        id: workProgress
        anchors.left: labelUseTime.right
        anchors.verticalCenter: parent.verticalCenter
        width: progressWidth
        height: progressHeight

        Connections {
            target: cpp_signal
            onUpdate_function_progress:{
                workProgress.progress_value = value
                if(value>=1.0){
                    //cpp_tool.send_cmd("ProcessCad2D","Qml##update")

                }
            }
        }
    }
}

