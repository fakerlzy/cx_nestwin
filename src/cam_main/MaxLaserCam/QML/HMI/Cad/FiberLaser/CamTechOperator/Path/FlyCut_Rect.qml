import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 540
    implicitHeight: 320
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
                text: qsTr("矩形飞切")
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
            text: qsTr("本功能实现对规则的阵列图形进行飞行切割")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width -30
            height: 2
        }
        //起刀位置
        Item
        {
            id: rectStartSelect
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            width: parent.width / 2
            height: 120

            Text
            {
                id: textStart
                anchors.left: parent.left
                anchors.leftMargin: 15
                anchors.top: parent.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("起刀位置")
            }

            JRadioButton{
                id:radioSmoothType
                anchors.left: textStart.left
                anchors.leftMargin: 0
                width: parent.width/2
                anchors.top: textStart.bottom
                anchors.topMargin: 6
                height: 90
                cell_width: parent.width / 2 / 2
                cell_height: 36
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nFlyCutRectType"
                models: [qsTr("左上"),qsTr("右上"),qsTr("左下"),qsTr("右下")]
            }


        }

        CamEdit_NumLine
        {
            id: deviation

            anchors.left: rectStartSelect.left
            anchors.leftMargin: 30
            anchors.top: rectStartSelect.bottom
            anchors.right: rectStartSelect.right
            height: 30
            para_name: "m_dFlyCutRectMaxOffset"
            strDescribe: qsTr("允许距离偏差(mm)")
            enable_value_lmt: 1
            min_value_lmt: 0.01
            max_value_lmt: 20
        }
        CamEdit_NumLine
        {
            id: connectLen

            anchors.left: rectStartSelect.left
            anchors.top: deviation.bottom
            anchors.topMargin: 10
            anchors.right: rectStartSelect.right
            height: 30
            para_name: "m_dFlyCutRectMaxDist"
            strDescribe: qsTr("光滑连接最大距离(mm)")
            enable_value_lmt: 1
            min_value_lmt: 0.01
            max_value_lmt: 999
        }

        Rectangle
        {
            anchors.left: rectStartSelect.right
            anchors.top: rectStartSelect.top
            anchors.right: parent.right
            anchors.bottom: connectLen.bottom
            anchors.margins: 10

            Image {
                id: mPic
                anchors.centerIn: parent
                anchors.fill: parent
                fillMode: Image.PreserveAspectCrop
                source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/flycut/rect_type.png"
                mipmap:             true
                smooth:             true
                antialiasing:       true

            }

        }

        JCheckBox
        {
            id: checkSelect
            anchors.left: rectStartSelect.left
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

            strText: qsTr("确定")

            onBtnClicked:
            {

                var nFlyCutRectType = cpp_para.try_get_para("m_nFlyCutRectType","1")
                var dFlyCutRectMaxOffset = cpp_para.try_get_para("m_dFlyCutRectMaxOffset","10")
                var dFlyCutRectMaxDist = cpp_para.try_get_para("m_dFlyCutRectMaxDist","50")
                var nSrcImgMicroLink = cpp_para.try_get_para("m_nSrcImgMicroLink","0")

                cpp_tool.send_cmd("ProcessCad2D","Qml##flycut##rect##"+nFlyCutRectType+"##"+dFlyCutRectMaxOffset+"##"+dFlyCutRectMaxDist+"##"+nSrcImgMicroLink)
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
