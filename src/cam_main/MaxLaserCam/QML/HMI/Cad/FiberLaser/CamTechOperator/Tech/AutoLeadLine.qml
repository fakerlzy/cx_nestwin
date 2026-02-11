import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 380
    implicitHeight: 662
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    focus: true  // 让Popup可以接收焦点

    property int iLocationTypeIndex: -1
    property int iGraphicalTypeIndex: -1

    background: Rectangle//背景层
    {
        id: backgroundRect
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1
        focus: true

        // 点击背景空白区域时让输入框失去焦点
        MouseArea {
            anchors.fill: parent
            propagateComposedEvents: true
            onPressed: {
                backgroundRect.forceActiveFocus()
                mouse.accepted = false
            }
        }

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
                text: qsTr("引线设置")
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
                    if(popWindow.x+delta.x >0 &&
                            popWindow.y+delta.y>0 &&
                            popWindow.x+delta.x+popWindow.width < popWindow.parent.width &&
                            popWindow.y+delta.y+popWindow.height < popWindow.parent.height){
                        popWindow.x += delta.x
                        popWindow.y += delta.y
                    }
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
            width: parent.width
            height: 45

            font.pixelSize: 13
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能根据指定的参数对图形添加引入引出线\n数值长度单位mm，角度单位°")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15 * 2
            height: 2
        }

        Text
        {
            id: textLeadIn
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("引入线")
        }
        Rectangle
        {
            id: rectLeadIn

            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.right: parent.right
            anchors.rightMargin: 15
            anchors.top: textLeadIn.bottom
            anchors.topMargin: 6
            height: 96
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            Text
            {
                id: textLeadInType
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 4
                width: 32
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("类型")
            }
            CamButton_Combo
            {
                id: combLeadInType

                width: 120
                height: 24
                anchors.left: textLeadInType.right
                anchors.top: textLeadInType.top
                icon_src: ""
                icon_checked_src: ""
                strText: qsTr("无")
                para_name: "m_iLeadInType"

                Component.onCompleted:
                {
                    combLeadInType.insertItem(qsTr("无"), false)
                    combLeadInType.insertItem(qsTr("直线"), false)
                    combLeadInType.insertItem(qsTr("圆弧"), false)
                    combLeadInType.insertItem(qsTr("直线+圆弧"), false)

                    loadParam()
                }

                onCurrentSelectChange:
                {
                    updateCombo()
                    resetComboStyle()
                }
            }
            CamEdit_NumLine
            {
                id: editLeadInLen

                anchors.left: combLeadInType.right
                anchors.top: combLeadInType.top
                anchors.leftMargin: 17
                width: (parent.width - 30) / 2 - 3
                height: 24

                strDescribe: qsTr("长度:")
                para_name: "m_dLeadInLen"
                enable_value_lmt: 1
                max_value_lmt: 1000
                min_value_lmt: 0

            }

            CamEdit_NumLine
            {
                id: editLeadInAngle

                anchors.left: textLeadInType.left
                anchors.top: textLeadInType.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strDescribe: qsTr("角度:")
                para_name: "m_dLeadInAngle"
                enable_value_lmt: 1
                max_value_lmt: 180
                min_value_lmt: 0
            }
            CamEdit_NumLine
            {
                id: editLeadInRadius

                anchors.left: editLeadInAngle.right
                anchors.top: editLeadInAngle.top
                anchors.leftMargin: 12
                width: (parent.width - 30 - 6) / 2
                height: 24

                strDescribe: qsTr("半径:")
                para_name: "m_dLeadInArcRadius"
                enable_value_lmt: 1
                max_value_lmt: 99
                min_value_lmt: 0
            }

            CamButton_Check
            {
                id: checkAddHole

                anchors.left: editLeadInAngle.left
                anchors.top: editLeadInAngle.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("引入线起点添加圆孔")
                para_name: "m_bLeadLineAddHole"
            }
            CamEdit_NumLine
            {
                id: editLeadInHoleRadius

                anchors.left: checkAddHole.right
                anchors.top: checkAddHole.top
                anchors.leftMargin: 12
                width: (parent.width - 30 - 6) / 2
                height: 24

                strDescribe: qsTr("圆孔半径:")
                para_name: "m_dLeadInHoleRadius"
                enable_value_lmt: 1
                max_value_lmt: 99
                min_value_lmt: 0
            }
        }

        Text
        {
            id: textLeadOut
            anchors.left: rectLeadIn.left
            anchors.top: rectLeadIn.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("引出线")
        }
        Rectangle
        {
            id: rectLeadOut

            anchors.left: rectLeadIn.left
            anchors.right: rectLeadIn.right
            anchors.top: textLeadOut.bottom
            anchors.topMargin: 6
            height: 66
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            Text
            {
                id: textLeadOutType

                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 4
                width: 32
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("类型")
            }
            CamButton_Combo
            {
                id: combLeadOutType

                width: 120
                height: 24
                anchors.left: textLeadOutType.right
                anchors.top: textLeadOutType.top

                strText: qsTr("无")
                para_name: "m_iLeadOutType"
                icon_src: ""
                icon_checked_src: ""
                Component.onCompleted:
                {
                    combLeadOutType.insertItem(qsTr("无"), false)
                    combLeadOutType.insertItem(qsTr("直线"), false)
                    combLeadOutType.insertItem(qsTr("圆弧"), false)
                    combLeadOutType.insertItem(qsTr("直线+圆弧"), false)

                    loadParam()
                }

                onCurrentSelectChange:
                {
                    updateCombo()
                    resetComboStyle()
                }
            }
            CamEdit_NumLine
            {
                id: editLeadOutLen

                anchors.left: combLeadOutType.right
                anchors.top: combLeadOutType.top
                anchors.leftMargin: 17
                width: (parent.width - 30) / 2 - 3
                height: 24

                strDescribe: qsTr("长度:")
                para_name: "m_dLeadOutLen"
                enable_value_lmt: 1
                max_value_lmt: 1000
                min_value_lmt: 0
            }

            CamEdit_NumLine
            {
                id: editLeadOutAngle

                anchors.left: textLeadOutType.left
                anchors.top: textLeadOutType.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strDescribe: qsTr("角度:")
                para_name: "m_dLeadOutAngle"
                enable_value_lmt: 1
                max_value_lmt: 180
                min_value_lmt: 0
            }
            CamEdit_NumLine
            {
                id: editLeadOutRadius

                anchors.left: editLeadOutAngle.right
                anchors.top: editLeadOutAngle.top
                anchors.leftMargin: 12
                width: (parent.width - 30 - 6) / 2
                height: 24

                strDescribe: qsTr("半径:")
                para_name: "m_dLeadOutArcRadius"
                enable_value_lmt: 1
                max_value_lmt: 99
                min_value_lmt: 0
            }
        }

        Text
        {
            id: textLeadLocation
            anchors.left: rectLeadOut.left
            anchors.top: rectLeadOut.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("引线位置")
        }
        Rectangle
        {
            id: rectLeadLocation

            anchors.left: rectLeadIn.left
            anchors.right: rectLeadIn.right
            anchors.top: textLeadLocation.bottom
            anchors.topMargin: 6
            height: 126
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            property var para_name: "m_iLeadLineLocationTypeIndex"

            CamButton_Radio
            {
                id: radioVertexFirst

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 6
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("优先从顶点引入")

                onBtnClicked:
                {
                    bChecked = true
                    iLocationTypeIndex = 0
                    cpp_para.set_para(parent.para_name, iLocationTypeIndex) //进行参数永久化存储
                    if(radioSideFirst.bChecked)
                        radioSideFirst.bChecked = false
                    if(radioPercent.bChecked)
                        radioPercent.bChecked = false
                    if(radioNone.bChecked)
                        radioNone.bChecked = false
                }
            }
            CamButton_Check
            {
                id: checkUseAngle

                anchors.right: parent.right
                anchors.top: radioVertexFirst.top
                anchors.rightMargin: 2
                width: (parent.width - 30 - 6) / 3
                height: 24

                strText: qsTr("启用角度")

                para_name: "m_bLeadLineUseAngle"
            }
            CamButton_Radio
            {
                id: radioSideFirst

                anchors.left: radioVertexFirst.left
                anchors.top: radioVertexFirst.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("优先从长边引入")
                onBtnClicked:
                {
                    bChecked = true
                    iLocationTypeIndex = 1
                    cpp_para.set_para(parent.para_name, iLocationTypeIndex) //进行参数永久化存储
                    if(radioVertexFirst.bChecked)
                        radioVertexFirst.bChecked = false
                    if(radioPercent.bChecked)
                        radioPercent.bChecked = false
                    if(radioNone.bChecked)
                        radioNone.bChecked = false
                }
            }
            CamButton_Radio
            {
                id: radioPercent

                anchors.left: radioSideFirst.left
                anchors.top: radioSideFirst.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("在图形总长度百分比位置引入")
                onBtnClicked:
                {
                    bChecked = true
                    iLocationTypeIndex = 2
                    cpp_para.set_para(parent.para_name, iLocationTypeIndex) //进行参数永久化存储
                    if(radioSideFirst.bChecked)
                        radioSideFirst.bChecked = false
                    if(radioVertexFirst.bChecked)
                        radioVertexFirst.bChecked = false
                    if(radioNone.bChecked)
                        radioNone.bChecked = false
                }
            }
            CamEdit_NumLine
            {
                id: editPercent

                anchors.right: parent.right
                anchors.top: radioPercent.top
                anchors.rightMargin: 18
                width: (parent.width - 30 - 6) / 3
                height: 24

                strDescribe: qsTr("(0~1)")
                para_name: "m_dLeadLocationPercent"
                enable_value_lmt: 1
                max_value_lmt: 1
                min_value_lmt: 0
            }
            CamButton_Radio
            {
                id: radioNone

                anchors.left: radioPercent.left
                anchors.top: radioPercent.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("不改变位置，只改变类型")
                onBtnClicked:
                {
                    bChecked = true
                    iLocationTypeIndex = 3
                    cpp_para.set_para(parent.para_name, iLocationTypeIndex) //进行参数永久化存储
                    if(radioSideFirst.bChecked)
                        radioSideFirst.bChecked = false
                    if(radioVertexFirst.bChecked)
                        radioVertexFirst.bChecked = false
                    if(radioPercent.bChecked)
                        radioPercent.bChecked = false
                }
            }

            Component.onCompleted:
            {
                iLocationTypeIndex = cpp_para.try_get_para(para_name,"0")
                if(iLocationTypeIndex === -1 || iLocationTypeIndex === 0)
                    radioVertexFirst.bChecked = true;
                else if(iLocationTypeIndex === 1)
                    radioSideFirst.bChecked = true;
                else if(iLocationTypeIndex === 2)
                    radioPercent.bChecked = true;
                else if(iLocationTypeIndex === 3)
                    radioNone.bChecked = true;
            }
        }

        Text
        {
            id: textOption
            anchors.left: rectLeadLocation.left
            anchors.top: rectLeadLocation.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("选项")
        }
        Rectangle
        {
            id: rectOption

            anchors.left: rectLeadIn.left
            anchors.right: rectLeadIn.right
            anchors.top: textOption.bottom
            anchors.topMargin: 6
            height: 96
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            property var para_name: "m_iLeadLineGraphicalTypeIndex"

            CamButton_Check
            {
                id: checkUseClose

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.topMargin: 6
                anchors.leftMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("仅作用于封闭图形")

                para_name: "m_bLeadLineUseClose"
            }
            CamButton_Radio
            {
                id: radioUseAll

                anchors.left: checkUseClose.right
                anchors.top: checkUseClose.top
                anchors.leftMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("作用于内轮廓和外轮廓")

                onBtnClicked:
                {
                    bChecked = true
                    iGraphicalTypeIndex = 0
                    cpp_para.set_para(parent.para_name, iGraphicalTypeIndex) //进行参数永久化存储
                    if(radioUseOut.bChecked)
                        radioUseOut.bChecked = false
                    if(radioUseIn.bChecked)
                        radioUseIn.bChecked = false
                }
            }
            CamButton_Check
            {
                id: checkCross

                anchors.left: checkUseClose.left
                anchors.top: checkUseClose.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("干涉检查")

                para_name: "m_bLeadLineCheckCross"
            }
            CamButton_Check
            {
                id: checkAuto

                anchors.left: checkUseClose.left
                anchors.top: checkCross.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("自动区分内外模")

                para_name: "m_bLeadLineCheckAuto"
            }

            CamButton_Radio
            {
                id: radioUseOut

                anchors.left: checkCross.right
                anchors.top: checkCross.top
                anchors.leftMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("仅作用于外轮廓")

                onBtnClicked:
                {
                    bChecked = true
                    iGraphicalTypeIndex = 1
                    cpp_para.set_para(parent.para_name, iGraphicalTypeIndex) //进行参数永久化存储
                    if(radioUseAll.bChecked)
                        radioUseAll.bChecked = false
                    if(radioUseIn.bChecked)
                        radioUseIn.bChecked = false
                }
            }
            CamButton_Radio
            {
                id: radioUseIn

                anchors.left: radioUseOut.left
                anchors.top: radioUseOut.bottom
                anchors.topMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("仅作用于内轮廓")

                onBtnClicked:
                {
                    bChecked = true
                    iGraphicalTypeIndex = 2
                    cpp_para.set_para(parent.para_name, iGraphicalTypeIndex) //进行参数永久化存储
                    if(radioUseAll.bChecked)
                        radioUseAll.bChecked = false
                    if(radioUseOut.bChecked)
                        radioUseOut.bChecked = false
                }
            }

            Component.onCompleted:
            {
                iGraphicalTypeIndex = cpp_para.try_get_para(para_name,"0")
                if(iGraphicalTypeIndex === -1)
                    radioUseAll.bChecked = true
                else if(iGraphicalTypeIndex === 0)
                    radioUseAll.bChecked = true
                else if(iGraphicalTypeIndex === 1)
                    radioUseOut.bChecked = true
                else if(iGraphicalTypeIndex === 2)
                    radioUseIn.bChecked = true
            }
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

            strText: qsTr("确定")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##AutoLeadLine##" +
                                   combLeadInType.iComboIndex.toString() + "##" +
                                   editLeadInLen.strValue + "##" +
                                   editLeadInAngle.strValue + "##" +
                                   editLeadInRadius.strValue + "##" +
                                   checkAddHole.bChecked.toString() + "##" +
                                   editLeadInHoleRadius.strValue + "##" +
                                   combLeadOutType.iComboIndex.toString() + "##" +
                                   editLeadOutLen.strValue + "##" +
                                   editLeadOutAngle.strValue + "##" +
                                   editLeadOutRadius.strValue + "##" +
                                   iLocationTypeIndex.toString() + "##" +
                                   checkUseAngle.bChecked.toString() + "##" +
                                   editPercent.strValue + "##" +
                                   checkUseClose.bChecked.toString() + "##" +
                                   checkCross.bChecked.toString() + "##" +
                                   iGraphicalTypeIndex.toString() + "##" +
                                   checkAuto.bChecked.toString())

                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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

            strText: qsTr("取消")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
                popWindow.close()
            }
        }
    }

}
