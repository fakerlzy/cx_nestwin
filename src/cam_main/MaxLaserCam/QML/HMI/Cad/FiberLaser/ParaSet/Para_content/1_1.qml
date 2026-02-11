import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Dialogs 1.2
import JHQML 1.0
import "../Tool"
Page {
    id:rect
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height
    property var item_width: 40
    property var nCtrlIndex: 0

    JRadioButton{
        x:10
        y:0
        width:300
        height:30
        cell_width: 150
        cell_height: 30
        text_size: 16
        //tag: qsTr("画布网格:")
        para_name: "m_nCursorType"
        models: [qsTr("浅色图标"),qsTr("深色图标")]
        onClick: {

        }
    }


    ScrollView {
        x:0
        y:40
        anchors.margins: 3
        anchors.topMargin: 35
        height: 600
        anchors.rightMargin: 0
        contentHeight: 2700
        contentWidth: parent.width-6
        //visible: false
        clip: true

        ScrollBar.vertical:ScrollBar {
            anchors.right: parent.right
            anchors.rightMargin: 5
            height: parent.height
            width:20
            policy: ScrollBar.AlwaysOn
        }
        Rectangle {
            id: leaderline_item
            x:0
            y:0
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("引线颜色")
            }
            JButton_Text
            {
                id: leaderline
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 0
                    colorDialog.tColor = bkcolor

                    colorDialog.open()
//                    add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/ParaSet/Tool/TColorDialog.qml",rect.parent)
                }
                Component.onCompleted: {
                    leaderline.bkcolor = cpp_para.try_get_para("m_strLeaderLine","#e6e6e6")
                    leaderline.hover_color = leaderline.bkcolor
                }
            }

            JInput_Autoset {
                id:leaderline_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("引线颜色")

                para_name: "m_strLeaderLine"

            }
        }
        Rectangle {
            id: microConnect_item
            x:0
            y:108
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("微连颜色")
            }
            JButton_Text
            {
                id: microConnect
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 1
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    microConnect.bkcolor = cpp_para.try_get_para("m_strMicroConnectClr","#e6e6e6")
                    microConnect.hover_color = microConnect.bkcolor
                }
            }

            JInput_Autoset {
                id:microConnect_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("微连颜色")

                para_name: "m_strMicroConnectClr"

            }
        }
        Rectangle {
            id: overcut_item
            x:0
            y:208
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("过切颜色")
            }
            JButton_Text
            {
                id: overcut
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 2
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    overcut.bkcolor = cpp_para.try_get_para("m_strOvercutClr","#c8c8c8")
                    overcut.hover_color = overcut.bkcolor
                }
            }

            JInput_Autoset {
                id:overcut_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("过切颜色")

                para_name: "m_strOvercutClr"

            }
        }
        Rectangle {
            id: gapcut_item
            x:0
            y:308
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("欠切颜色")
            }
            JButton_Text
            {
                id: gapcut
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 3
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    gapcut.bkcolor = cpp_para.try_get_para("m_strGapcutClr","#000000")
                    gapcut.hover_color = gapcut.bkcolor
                }
            }

            JInput_Autoset {
                id:gapcut_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("欠切颜色")

                para_name: "m_strGapcutClr"

            }
        }
        Rectangle {
            id: unclose_item
            x:0
            y:408
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("未闭合曲线加亮颜色")
            }
            JButton_Text
            {
                id: unclose
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 4
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    unclose.bkcolor = cpp_para.try_get_para("m_strUncloseClr","#ff0000")
                    unclose.hover_color = unclose.bkcolor
                }
            }

            JInput_Autoset {
                id:unclose_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("未闭合颜色")

                para_name: "m_strUncloseClr"

            }
        }
        Rectangle {
            id: startPoint_item
            x:0
            y:508
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("起点加亮显示颜色")
            }
            JButton_Text
            {
                id: startPoint
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 5
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    startPoint.bkcolor = cpp_para.try_get_para("m_strStartPointClr","#ffffff")
                    startPoint.hover_color = startPoint.bkcolor
                }
            }

            JInput_Autoset {
                id:startPoint_input
                x: 76
                y: 54
                height: 40
                width: 250
                tag: qsTr("起点加亮显示颜色")

                para_name: "m_strStartPointClr"

            }
        }
        Rectangle {
            id: ringCut_item
            x:0
            y:608
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("环切线颜色")
            }
            JButton_Text
            {
                id: ringCut
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 6
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    ringCut.bkcolor = cpp_para.try_get_para("m_strRingCutClr","#ffffff")
                    ringCut.hover_color = ringCut.bkcolor
                }
            }

            JInput_Autoset {
                id:ringCut_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("环切线颜色")

                para_name: "m_strRingCutClr"

            }
        }
        Rectangle {
            id: fastMove_item
            x:0
            y:708
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("空走线颜色")
            }
            JButton_Text
            {
                id: fastMove
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 7
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    fastMove.bkcolor = cpp_para.try_get_para("m_strFastMoveClr","#ffffff")
                    fastMove.hover_color = fastMove.bkcolor
                }
            }

            JInput_Autoset {
                id:fastMove_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("空走线颜色")

                para_name: "m_strFastMoveClr"

            }
        }
        Rectangle {
            id: temporary_item
            x:0
            y:808
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("临时线颜色")
            }
            JButton_Text
            {
                id: temporary
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 8
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    temporary.bkcolor = cpp_para.try_get_para("m_strTemporaryClr","#ffffff")
                    temporary.hover_color = temporary.bkcolor
                }
            }

            JInput_Autoset {
                id:temporary_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("临时线颜色")

                para_name: "m_strTemporaryClr"

            }
        }
        Rectangle {
            id: measureDist_item
            x:0
            y:908
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("测量直线颜色")
            }
            JButton_Text
            {
                id: measureDist
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 9
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    measureDist.bkcolor = cpp_para.try_get_para("m_strMeasureDistClr","#ffffff")
                    measureDist.hover_color = measureDist.bkcolor
                }
            }

            JInput_Autoset {
                id:measureDist_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("测量直线颜色")

                para_name: "m_strMeasureDistClr"

            }
        }
        Rectangle {
            id: measureCurve_item
            x:0
            y:1008
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("测量曲线颜色")
            }
            JButton_Text
            {
                id: measureCurve
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 10
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    measureCurve.bkcolor = cpp_para.try_get_para("m_strMeasureCurveClr","#ffffff")
                    measureCurve.hover_color = measureCurve.bkcolor
                }
            }

            JInput_Autoset {
                id:measureCurve_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("测量曲线颜色")

                para_name: "m_strMeasureCurveClr"

            }
        }
        Rectangle {
            id: cadBk_item
            x:0
            y:1108
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("CAD背景颜色")
            }
            JButton_Text
            {
                id: cadBk
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 11
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    cadBk.bkcolor = cpp_para.try_get_para("m_strCadBkClr","#ffffff")
                    cadBk.hover_color = cadBk.bkcolor
                }
            }

            JInput_Autoset {
                id:cadBk_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("CAD背景颜色")

                para_name: "m_strCadBkClr"

            }
        }
        Rectangle {
            id: cadGrid_item
            x:0
            y:1208
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("CAD网格颜色")
            }
            JButton_Text
            {
                id: cadGrid
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 12
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    cadGrid.bkcolor = cpp_para.try_get_para("m_strCadGridClr","#ffffff")
                    cadGrid.hover_color = cadGrid.bkcolor
                }
            }

            JInput_Autoset {
                id:cadGrid_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("CAD网格颜色")

                para_name: "m_strCadGridClr"

            }
        }
        Rectangle {
            id: rulerBk_item
            x:0
            y:1308
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("刻度尺背景颜色")
            }
            JButton_Text
            {
                id: rulerBk
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 13
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    rulerBk.bkcolor = cpp_para.try_get_para("m_strRulerBkClr","#ffffff")
                    rulerBk.hover_color = rulerBk.bkcolor
                }
            }

            JInput_Autoset {
                id:rulerBk_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("刻度尺背景颜色")

                para_name: "m_strRulerBkClr"

            }
        }
        Rectangle {
            id: rulerText_item
            x:0
            y:1408
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("刻度尺字体颜色")
            }
            JButton_Text
            {
                id: rulerText
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 14
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    rulerText.bkcolor = cpp_para.try_get_para("m_strRulerTextClr","#ffffff")
                    rulerText.hover_color = rulerText.bkcolor
                }
            }

            JInput_Autoset {
                id:rulerText_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("刻度尺字体颜色")

                para_name: "m_strRulerTextClr"

            }
        }
        Rectangle {
            id: finishProcess_item
            x:0
            y:1508
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("曲线加工完成颜色")
            }
            JButton_Text
            {
                id: finishProcess
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 15
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    finishProcess.bkcolor = cpp_para.try_get_para("m_strFinishProcessClr","#ffffff")
                    finishProcess.hover_color = finishProcess.bkcolor
                }
            }

            JInput_Autoset {
                id:finishProcess_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("加工完成颜色")

                para_name: "m_strFinishProcessClr"

            }
        }
        Rectangle {
            id: simulateProcess_item
            x:0
            y:1608
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("模拟过程线颜色")
            }
            JButton_Text
            {
                id: simulateProcess
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 16
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    simulateProcess.bkcolor = cpp_para.try_get_para("m_strSimulateProcessClr","#ffffff")
                    simulateProcess.hover_color = simulateProcess.bkcolor
                }
            }

            JInput_Autoset {
                id:simulateProcess_input
                x: 76
                y: 54
                height: 40
                width: 200
                tag: qsTr("模拟线颜色")

                para_name: "m_strSimulateProcessClr"

            }
        }

        Rectangle {
            id: gridCatch_item
            x:0
            y:1708
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("网格节点捕捉框颜色")
            }
            JButton_Text
            {
                id: gridCatch
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 17
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    gridCatch.bkcolor = cpp_para.try_get_para("m_strGridCatchClr","#ffffff")
                    gridCatch.hover_color = gridCatch.bkcolor
                }
            }

            JInput_Autoset {
                id:gridCatch_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("网格节点捕捉框颜色")

                para_name: "m_strGridCatchClr"

            }
        }
        Rectangle {
            id: drawCatch_item
            x:0
            y:1808
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("图形节点捕捉框颜色")
            }
            JButton_Text
            {
                id: drawCatch
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 18
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    drawCatch.bkcolor = cpp_para.try_get_para("m_strDrawCatchClr","#ffffff")
                    drawCatch.hover_color = drawCatch.bkcolor
                }
            }

            JInput_Autoset {
                id:drawCatch_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("图形节点捕捉框颜色")

                para_name: "m_strDrawCatchClr"

            }
        }
        Rectangle {
            id: flycutOff_item
            x:0
            y:1908
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("飞切关光线颜色")
            }
            JButton_Text
            {
                id: flycutOff
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 19
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    flycutOff.bkcolor = cpp_para.try_get_para("m_strFlycutOffClr","#ffffff")
                    flycutOff.hover_color = flycutOff.bkcolor
                }
            }

            JInput_Autoset {
                id:flycutOff_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("飞切关光线颜色")

                para_name: "m_strFlycutOffClr"

            }
        }
        Rectangle {
            id: cadBkFram_item
            x:0
            y:2008
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("Cad工作区外围背景色")
            }
            JButton_Text
            {
                id: cadBkFram
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 20
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    cadBkFram.bkcolor = cpp_para.try_get_para("m_strCadBkFramClr","#ffffff")
                    cadBkFram.hover_color = cadBkFram.bkcolor
                }
            }

            JInput_Autoset {
                id:cadBkFram_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("Cad工作区外围背景色")

                para_name: "m_strCadBkFramClr"

            }
        }
        Rectangle {
            id: rulerBkFram_item
            x:0
            y:2108
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("刻度尺边框颜色")
            }
            JButton_Text
            {
                id: rulerBkFram
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 21
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    rulerBkFram.bkcolor = cpp_para.try_get_para("m_strRulerBkFramClr","#ffffff")
                    rulerBkFram.hover_color = rulerBkFram.bkcolor
                }
            }

            JInput_Autoset {
                id:rulerBkFram_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("刻度尺边框颜色")

                para_name: "m_strRulerBkFramClr"

            }
        }
        Rectangle {
            id: axisLine_item
            x:0
            y:2208
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("极轴提示线颜色")
            }
            JButton_Text
            {
                id: axisLine
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 22
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    axisLine.bkcolor = cpp_para.try_get_para("m_strAxisLineClr","#ffffff")
                    axisLine.hover_color = axisLine.bkcolor
                }
            }

            JInput_Autoset {
                id:axisLine_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("极轴提示线颜色")

                para_name: "m_strAxisLineClr"

            }
        }
        Rectangle {
            id: cadInfo_item
            x:0
            y:2308
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("cad页面提示字体颜色")
            }
            JButton_Text
            {
                id: cadInfo
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 23
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    cadInfo.bkcolor = cpp_para.try_get_para("m_strCadInfoClr","#ffffff")
                    cadInfo.hover_color = cadInfo.bkcolor
                }
            }

            JInput_Autoset {
                id:cadInfo_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("cad页面提示字体颜色")

                para_name: "m_strCadInfoClr"

            }
        }
        Rectangle {
            id: cadWorkFrame_item
            x:0
            y:2408
            width: 350
            height: 107
            color: "#00000000"
            JTitleLine{
                x:8
                y:8
                width: 500
                height: 30
                title: qsTr("cad工作幅面外框颜色")
            }
            JButton_Text
            {
                id: cadWorkFrame
                x: 10
                y: 56
                width: item_width
                height: item_width
                btn_text: ""
                radius: 0
                border_width: 1
                border_color: "black"
                onClick:
                {
                    nCtrlIndex = 24
                    colorDialog.tColor = bkcolor
                    colorDialog.open()
                }
                Component.onCompleted: {
                    cadWorkFrame.bkcolor = cpp_para.try_get_para("m_strCadWorkFrameClr","#ffffff")
                    cadWorkFrame.hover_color = cadWorkFrame.bkcolor
                }
            }

            JInput_Autoset {
                id:cadWorkFrame_input
                x: 76
                y: 54
                height: 40
                width: 300
                tag: qsTr("cad工作幅面外框颜色")

                para_name: "m_strCadWorkFrameClr"

            }
        }

    }

    TColorDialog{
        id:colorDialog
        x:10
        y:10
        width: 460
        height: 460
        rect_title:qsTr("选择颜色")
        visible: false

        onColorChange: {
            if(nCtrlIndex===0){//引线
                leaderline.bkcolor = colorDialog.tColor.toString()
                leaderline.btnRect.color = leaderline.bkcolor
                leaderline.hover_color = leaderline.bkcolor
                leaderline_input.textInput.text = leaderline.bkcolor
                cpp_para.set_para("m_strLeaderLine",leaderline.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##set_line_color##" +leaderline.bkcolor)

            }
            else if(nCtrlIndex===1){//微连
                microConnect.bkcolor = colorDialog.tColor.toString()
                microConnect.btnRect.color = microConnect.bkcolor
                microConnect.hover_color = microConnect.bkcolor
                microConnect_input.textInput.text = microConnect.bkcolor
                cpp_para.set_para("m_strMicroConnectClr",microConnect.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##micro_connect##set_line_color##" +microConnect.bkcolor)

            }
            else if(nCtrlIndex===2){//过切
                overcut.bkcolor = colorDialog.tColor.toString()
                overcut.btnRect.color = overcut.bkcolor
                overcut.hover_color = overcut.bkcolor
                overcut_input.textInput.text = overcut.bkcolor
                cpp_para.set_para("m_strOvercutClr",overcut.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##interface_cut##set_overcut_color##" +overcut.bkcolor)

            }
            else if(nCtrlIndex===3){//欠切
                gapcut.bkcolor = colorDialog.tColor.toString()
                gapcut.btnRect.color = gapcut.bkcolor
                gapcut.hover_color = gapcut.bkcolor
                gapcut_input.textInput.text = gapcut.bkcolor
                cpp_para.set_para("m_strGapcutClr",gapcut.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##interface_cut##set_gapcut_color##" +gapcut.bkcolor)

            }
            else if(nCtrlIndex===4){//未闭合曲线加亮显示
                unclose.bkcolor = colorDialog.tColor.toString()
                unclose.btnRect.color = unclose.bkcolor
                unclose.hover_color = unclose.bkcolor
                unclose_input.textInput.text = unclose.bkcolor
                cpp_para.set_para("m_strUncloseClr",unclose.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_unclose_color##" +unclose.bkcolor)

            }
            else if(nCtrlIndex===5){//起点加亮显示颜色
                startPoint.bkcolor = colorDialog.tColor.toString()
                startPoint.btnRect.color = startPoint.bkcolor
                startPoint.hover_color = startPoint.bkcolor
                startPoint_input.textInput.text = startPoint.bkcolor
                cpp_para.set_para("m_strStartPointClr",startPoint.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_startpoint_color##" +startPoint.bkcolor)

            }
            else if(nCtrlIndex===6){//环切线颜色
                ringCut.bkcolor = colorDialog.tColor.toString()
                ringCut.btnRect.color = ringCut.bkcolor
                ringCut.hover_color = ringCut.bkcolor
                ringCut_input.textInput.text = ringCut.bkcolor
                cpp_para.set_para("m_strRingCutClr",ringCut.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##ring_cut##set_line_color##" +ringCut.bkcolor)

            }
            else if(nCtrlIndex===7){//空走线颜色
                fastMove.bkcolor = colorDialog.tColor.toString()
                fastMove.btnRect.color = fastMove.bkcolor
                fastMove.hover_color = fastMove.bkcolor
                fastMove_input.textInput.text = fastMove.bkcolor
                cpp_para.set_para("m_strFastMoveClr",fastMove.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_fastmove_color##" +fastMove.bkcolor)

            }
            else if(nCtrlIndex===8){//临时线颜色
                temporary.bkcolor = colorDialog.tColor.toString()
                temporary.btnRect.color = temporary.bkcolor
                temporary.hover_color = temporary.bkcolor
                temporary_input.textInput.text = temporary.bkcolor
                cpp_para.set_para("m_strTemporaryClr",temporary.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_temporary_color##" +temporary.bkcolor)

            }
            else if(nCtrlIndex===9){//测量直线
                measureDist.bkcolor = colorDialog.tColor.toString()
                measureDist.btnRect.color = measureDist.bkcolor
                measureDist.hover_color = measureDist.bkcolor
                measureDist_input.textInput.text = measureDist.bkcolor
                cpp_para.set_para("m_strMeasureDistClr",measureDist.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_messdist_color##" +measureDist.bkcolor)

            }
            else if(nCtrlIndex===10){//测量曲线
                measureCurve.bkcolor = colorDialog.tColor.toString()
                measureCurve.btnRect.color = measureCurve.bkcolor
                measureCurve.hover_color = measureCurve.bkcolor
                measureCurve_input.textInput.text = measureCurve.bkcolor
                cpp_para.set_para("m_strMeasureCurveClr",measureCurve.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_messcurve_color##" +measureCurve.bkcolor)

            }
            else if(nCtrlIndex===11){//CAD背景颜色
                cadBk.bkcolor = colorDialog.tColor.toString()
                cadBk.btnRect.color = cadBk.bkcolor
                cadBk.hover_color = cadBk.bkcolor
                cadBk_input.textInput.text = cadBk.bkcolor
                cpp_para.set_para("m_strCadBkClr",cadBk.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_cadbk_color##" +cadBk.bkcolor)

            }
            else if(nCtrlIndex===12){//CAD网格颜色
                cadGrid.bkcolor = colorDialog.tColor.toString()
                cadGrid.btnRect.color = cadGrid.bkcolor
                cadGrid.hover_color = cadGrid.bkcolor
                cadGrid_input.textInput.text = cadGrid.bkcolor
                cpp_para.set_para("m_strCadGridClr",cadGrid.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_cadgrid_color##" +cadGrid.bkcolor)

            }
            else if(nCtrlIndex===13){//刻度尺背景颜色
                rulerBk.bkcolor = colorDialog.tColor.toString()
                rulerBk.btnRect.color = rulerBk.bkcolor
                rulerBk.hover_color = rulerBk.bkcolor
                rulerBk_input.textInput.text = rulerBk.bkcolor
                cpp_para.set_para("m_strRulerBkClr",rulerBk.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_rulerbk_color##" +rulerBk.bkcolor)

            }
            else if(nCtrlIndex===14){//刻度尺字体颜色
                rulerText.bkcolor = colorDialog.tColor.toString()
                rulerText.btnRect.color = rulerText.bkcolor
                rulerText.hover_color = rulerText.bkcolor
                rulerText_input.textInput.text = rulerText.bkcolor
                cpp_para.set_para("m_strRulerTextClr",rulerText.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_rulertext_color##" +rulerText.bkcolor)

            }
            else if(nCtrlIndex===15){//曲线加工完成颜色
                finishProcess.bkcolor = colorDialog.tColor.toString()
                finishProcess.btnRect.color = finishProcess.bkcolor
                finishProcess.hover_color = finishProcess.bkcolor
                finishProcess_input.textInput.text = finishProcess.bkcolor
                cpp_para.set_para("m_strFinishProcessClr",finishProcess.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_finish_process_color##" +finishProcess.bkcolor)

            }
            else if(nCtrlIndex===16){//模拟过程线颜色
                simulateProcess.bkcolor = colorDialog.tColor.toString()
                simulateProcess.btnRect.color = simulateProcess.bkcolor
                simulateProcess.hover_color = simulateProcess.bkcolor
                simulateProcess_input.textInput.text = simulateProcess.bkcolor
                cpp_para.set_para("m_strSimulateProcessClr",simulateProcess.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_simulate_process_color##" +simulateProcess.bkcolor)

            }
            else if(nCtrlIndex===17){//网格节点捕捉框颜色
                gridCatch.bkcolor = colorDialog.tColor.toString()
                gridCatch.btnRect.color = gridCatch.bkcolor
                gridCatch.hover_color = gridCatch.bkcolor
                gridCatch_input.textInput.text = gridCatch.bkcolor
                cpp_para.set_para("m_strGridCatchClr",gridCatch.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_grid_catch_color##" +gridCatch.bkcolor)

            }
            else if(nCtrlIndex===18){//图形节点捕捉框颜色
                drawCatch.bkcolor = colorDialog.tColor.toString()
                drawCatch.btnRect.color = drawCatch.bkcolor
                drawCatch.hover_color = drawCatch.bkcolor
                drawCatch_input.textInput.text = drawCatch.bkcolor
                cpp_para.set_para("m_strDrawCatchClr",drawCatch.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_draw_catch_color##" +drawCatch.bkcolor)

            }
            else if(nCtrlIndex===19){//飞切关光线颜色
                flycutOff.bkcolor = colorDialog.tColor.toString()
                flycutOff.btnRect.color = flycutOff.bkcolor
                flycutOff.hover_color = flycutOff.bkcolor
                flycutOff_input.textInput.text = flycutOff.bkcolor
                cpp_para.set_para("m_strFlycutOffClr",flycutOff.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##flycut##set_flycut_off_color##" +flycutOff.bkcolor)

            }
            else if(nCtrlIndex===20){//CAD工作区外围背景色
                cadBkFram.bkcolor = colorDialog.tColor.toString()
                cadBkFram.btnRect.color = cadBkFram.bkcolor
                cadBkFram.hover_color = cadBkFram.bkcolor
                cadBkFram_input.textInput.text = cadBkFram.bkcolor
                cpp_para.set_para("m_strCadBkFramClr",cadBkFram.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_cadbkfram_color##" +cadBkFram.bkcolor)

            }
            else if(nCtrlIndex===21){//刻度尺边框颜色
                rulerBkFram.bkcolor = colorDialog.tColor.toString()
                rulerBkFram.btnRect.color = rulerBkFram.bkcolor
                rulerBkFram.hover_color = rulerBkFram.bkcolor
                rulerBkFram_input.textInput.text = rulerBkFram.bkcolor
                cpp_para.set_para("m_strRulerBkFramClr",rulerBkFram.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_rulerbkfram_color##" +rulerBkFram.bkcolor)

            }
            else if(nCtrlIndex===22){//极轴颜色
                axisLine.bkcolor = colorDialog.tColor.toString()
                axisLine.btnRect.color = axisLine.bkcolor
                axisLine.hover_color = axisLine.bkcolor
                axisLine_input.textInput.text = axisLine.bkcolor
                cpp_para.set_para("m_strAxisLineClr",axisLine.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_axisline_color##" +axisLine.bkcolor)

            }
            else if(nCtrlIndex===23){//CAD页面提示字体颜色
                cadInfo.bkcolor = colorDialog.tColor.toString()
                cadInfo.btnRect.color = cadInfo.bkcolor
                cadInfo.hover_color = cadInfo.bkcolor
                cadInfo_input.textInput.text = cadInfo.bkcolor
                cpp_para.set_para("m_strCadInfoClr",cadInfo.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_cadinfo_color##" +cadInfo.bkcolor)

            }
            else if(nCtrlIndex===24){//CAD幅面外框颜色
                cadWorkFrame.bkcolor = colorDialog.tColor.toString()
                cadWorkFrame.btnRect.color = cadWorkFrame.bkcolor
                cadWorkFrame.hover_color = cadWorkFrame.bkcolor
                cadWorkFrame_input.textInput.text = cadWorkFrame.bkcolor
                cpp_para.set_para("m_strCadWorkFrameClr",cadWorkFrame.bkcolor)
                cpp_tool.send_cmd("ProcessCad2D","Qml##show##set_cad_work_frame_color##" +cadWorkFrame.bkcolor)

            }

        }

        Component.onCompleted: {
            hide()
        }
    }

}
