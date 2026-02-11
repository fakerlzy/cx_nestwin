import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 400
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    background: Rectangle//背景层
    {
        height: 400
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1

        //标题栏
        Rectangle
        {
            id: title
            x: 1
            y: 1
            width: parent.width - 2
            height: 35
            color: "#272727"

            Text
            {
                id: titleText
                text: qsTr("曲线平滑")
                color: "#FFFFFF"
                font.family: localFont.name
                font.pixelSize: 16
                font.bold: true

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                anchors.fill: parent
                anchors.leftMargin: 5
            }

            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.fill: parent
                property point clickPos: "0,0"

                onPressed:
                {
                    clickPos  = Qt.point(mouse.x,mouse.y)
                    popWindow.forceActiveFocus()
                }
                onPositionChanged: {
                    // 计算新位置
                    var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
                    popWindow.x += delta.x
                    popWindow.y += delta.y
                }

                onWheel: {

                }
            }
        }

        Text
        {
            id:textDescribe

            anchors.left: title.left
            anchors.leftMargin: 15
            anchors.top: title.bottom
            width: parent.width - 15*2
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("设置平滑精度")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15*2
            height: 2
        }

        CamEdit_NumLine
        {
            id: editPrecision

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: lineSpace.bottom
            anchors.topMargin: 10
            height: 30
            para_name: "m_dSmoothPrecision"
            strDescribe: qsTr("平滑精度mm:")
            enable_value_lmt: 1
            min_value_lmt: 0.001
            max_value_lmt: 100
        }
        CamEdit_NumLine
        {
            id: editAngle

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: editPrecision.bottom
            anchors.topMargin: 10
            height: 30
            para_name: "m_dSmoothLmtAngle"
            strDescribe: qsTr("平滑倒角过渡最小角度°:")
            enable_value_lmt: 1
            min_value_lmt: 0
            max_value_lmt: 180
        }
        CamEdit_NumLine
        {
            id: editPolySmoothTimes

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: editAngle.bottom
            anchors.topMargin: 10
            height: 30
            para_name: "m_nPolySmoothTimes"
            strDescribe: qsTr("多线段平滑次数:")
            enable_value_lmt: 1
            min_value_lmt: 0
            max_value_lmt: 100
        }

        Text
        {
            id:textSmoothType

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            width: 80
            anchors.top: editPolySmoothTimes.bottom
            anchors.topMargin: 20

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("输出类型")
        }
        JRadioButton{
            id:radioSmoothType
            anchors.left: textSmoothType.right
            anchors.leftMargin: 3
            anchors.right: lineSpace.right
            anchors.rightMargin: 3
            anchors.top: textSmoothType.top
            cell_width: 75
            cell_height: 40
            tspace: 20
            text_size: 14
            bk_color: "#00000000"
            tag_color: "white"
            radio_border_color:"lightgray"
            radio_sel_color: "white"
            para_name: "m_nSmoothType"
            models: [("圆弧"),("多线段"),("样条")]
        }
        CamButton_Check
        {
            id: checkDisableLongLine
            anchors.left: textSmoothType.left
            anchors.top: textSmoothType.bottom
            anchors.topMargin: 30
            width: 150
            height: 24
            anchors.leftMargin: -6

            strText: qsTr("长直线夹角禁止圆弧过度")
            para_name: "m_nDisableLongLine"
        }
        CamEdit_NumLine
        {
            id: editLongLineLen
            x: 31

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: checkDisableLongLine.top
            anchors.topMargin: 40
            height: 30
            para_name: "m_dLongLineLength"
            strDescribe: qsTr("长线段最小长度:")
            enable_value_lmt: 1
            min_value_lmt: 0.001
            max_value_lmt: 10000
        }

        //确定取消区域
        CamButton_Normal
        {
            id: btnOk

            width: 54
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: "确定"

            onBtnClicked:
            {
                var dSmoothPrecision = cpp_para.try_get_para("m_dSmoothPrecision","0.01")
                var dSmoothLmtAngle = cpp_para.try_get_para("m_dSmoothLmtAngle","90")
                var nPolySmoothTimes = cpp_para.try_get_para("m_nPolySmoothTimes","3")
                var nSmoothType = cpp_para.try_get_para("m_nSmoothType","0")
                var nDisableLongLine = cpp_para.try_get_para("m_nDisableLongLine","0")
                var dLongLineLength = cpp_para.try_get_para("m_dLongLineLength","10")

                cpp_tool.send_cmd("VisionCad2D","Qml##curve_optimize##smooth##"
                                  +dSmoothPrecision+"##"
                                  +dSmoothLmtAngle+"##"
                                  +nPolySmoothTimes+"##"
                                  +nSmoothType+"##"
                                  +nDisableLongLine+"##"
                                  +dLongLineLength)
                popWindow.close()
            }
        }

        CamButton_Normal
        {
            id: btnCancel

            width: 54
            height: 36
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6

            strText: "取消"

            onBtnClicked:
            {
                popWindow.close()
            }
        }
    }

}
