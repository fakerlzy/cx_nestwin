import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 540
    implicitHeight: 350
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    focus: true  // 让Popup可以接收焦点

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
                text: qsTr("圆弧飞行切割")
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
            width: parent.width
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("本功能实现对圆按顺序进行飞行切割")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width
            height: 2
        }

        Item
        {
            id: rectCircleSet
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            width: parent.width / 2
            height: 240

            CamEdit_NumLine
            {
                id: connectLen

                anchors.left: rectCircleSet.left
                anchors.leftMargin: 30
                anchors.top: rectCircleSet.top
                anchors.topMargin: 20

                anchors.right: rectCircleSet.right
                anchors.rightMargin: -50
                height: 30
                para_name: "m_dFlycutCircleMaxDist"
                strDescribe: qsTr("飞行连接两圆最大距离(mm)")
                enable_value_lmt: 1
                min_value_lmt: 10
                max_value_lmt: 999
            }

            JCheckBox
            {
                id: sortFirst
                anchors.left: connectLen.left
                anchors.top: connectLen.bottom
                anchors.topMargin: 6
                width: 180
                height: 24
                tag_color: "white"
                para_name: "m_nSortCircleBeforeFlycut"
                tag: qsTr("圆弧先排序再飞切")
            }
            CamButton_Combo_Radio
            {
                id: btnSort

                width: 115
                height: 30
                anchors.left: sortFirst.right
                anchors.leftMargin: -6
                anchors.top: sortFirst.top
                para_name: "m_nFlycutCircleSortType"
                bAllowChoose: true
                border_width: 1
                colorBorderNormal: "white"
                strText: "飞行圆排序"
                Component.onCompleted:
                {
                    btnSort.insertItem(qsTr("局部最短空移"), false)
                    btnSort.insertItem(("从内到外"), false)
                    btnSort.insertItem(("从左到右"), false)
                    btnSort.insertItem(("从右到左"), false)
                    btnSort.insertItem(("从上到下"), false)
                    btnSort.insertItem(("从下到上"), false)
                    btnSort.insertItem(("顺时针"), false)
                    btnSort.insertItem(("逆时针"), false)

                    var tindex = cpp_para.try_get_para("m_nFlycutCircleSortType","0")
                    update_com_text(tindex)
                }

                onCurrentSelectChange:
                {
                    cpp_para.set_para("m_nFlycutCircleSortType",iSelectIndex)
                    update_com_text(iSelectIndex)

                    btnSort.resetComboStyle()

                }


            }

            JCheckBox
            {
                id: pieceCut
                anchors.left: sortFirst.left
                anchors.top: sortFirst.bottom
                anchors.topMargin: 6
                width: 150
                height: 24
                tag_color: "white"
                para_name: "m_nFlycutPiece"
                tag: qsTr("按零件飞切")
            }
            JCheckBox
            {
                id: checkCircle
                anchors.left: pieceCut.left
                anchors.top: pieceCut.bottom
                anchors.topMargin: 6
                width: 150
                height: 24
                tag_color: "white"
                para_name: "m_nFuzzyRecogniteCircle"
                tag: qsTr("模糊识别整圆")
            }
            CamEdit_NumLine
            {
                id: checkRange
                anchors.left: checkCircle.left
                anchors.leftMargin: 24
                anchors.top: checkCircle.bottom
                anchors.topMargin: 6
                width: 200
                height: 24
                para_name: "m_dRecogniteOffset"
                strDescribe: qsTr("识别偏差(mm)")
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 100
            }
            CamEdit_NumLine
            {
                id: checkSink
                anchors.left: checkCircle.left
                anchors.leftMargin: 24
                anchors.top: checkRange.bottom
                anchors.topMargin: 6
                width: 200
                height: 24
                para_name: "m_dFlycutCircleSinkHeight"
                strDescribe: qsTr("微调轮廓(mm)")
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 100
            }

            JCheckBox
            {
                id: safeCut
                anchors.left: checkCircle.left
                anchors.top: checkSink.bottom
                anchors.topMargin: 6
                tag_color: "white"
                width: 150
                height: 24
                para_name: "m_nFlycutCircleSafe"
                tag: qsTr("安全飞切")
            }
        }

        Rectangle
        {
            anchors.top: rectCircleSet.top
            anchors.right: parent.right
            anchors.topMargin: 30
            width: 180
            height: 180
            anchors.rightMargin: 10

            Image {
                id: mPic
                anchors.centerIn: parent
                anchors.fill: parent
                fillMode: Image.Stretch
                source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/flycut/circle_type.png"
                mipmap:             true
                smooth:             true
                antialiasing:       true

            }
        }

        JCheckBox
        {
            id: holdMicro
            anchors.left: rectCircleSet.left
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 16
            tag_color: "white"

            width: 150
            height: 24
            para_name: "m_nSrcImgMicroLink"
            tag: qsTr("保留原图微连")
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

                cpp_tool.send_cmd("ProcessCad2D","Qml##flycut##circle")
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

            strText: "取消"

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
                popWindow.close()
            }
        }
    }


}
