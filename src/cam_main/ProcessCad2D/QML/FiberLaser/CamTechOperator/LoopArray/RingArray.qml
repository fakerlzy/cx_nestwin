import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 640
    implicitHeight: 420
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    background: Rectangle//背景层
    {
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
                text: qsTr("环形阵列")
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
            text: qsTr("本功能将图形绕中心点旋转阵列")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15 * 2 - 6
            height: 2
        }

        //阵列方式
        Rectangle
        {
            id: rectType

            color: "#373737"

            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: lineSpace.bottom
            width: parent.width - 2
            height: 100

            Text
            {
                id:textArrayType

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
                text: qsTr("阵列方式")
            }

            CamButton_Radio
            {
                id: radioAngle
                anchors.left: textArrayType.left
                anchors.leftMargin: 6
                anchors.top: textArrayType.bottom
                width: parent.width / 2 - 15 * 2
                height: 30

                strText: qsTr("按角度间距")
            }
            CamButton_Radio
            {
                id: radioRange

                anchors.left: radioAngle.right
                anchors.leftMargin: 12
                anchors.top: radioAngle.top
                width: (parent.width - 1*2 - 15 * 2) / 2 - 12
                height: 30

                strText: qsTr("按阵列范围")
            }

            CamEdit_NumLine
            {
                id: angleSpace

                anchors.left: radioAngle.left
                anchors.top: radioAngle.bottom
                anchors.topMargin: 6
                anchors.leftMargin: 6
                width: parent.width / 2 - 15 * 2
                height: 30

                strDescribe: qsTr("角度间距")
            }
            CamEdit_NumLine
            {
                id: imageCount

                anchors.left: angleSpace.right
                anchors.leftMargin: 12
                anchors.top: angleSpace.top
                width: (parent.width - 1*2 - 15 * 2) / 2 - 12
                height: 30

                strDescribe: qsTr("图形数量")
            }

        }

        Rectangle
        {
            id: rectCenterSet
            color: "#373737"

            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: rectType.bottom
            anchors.topMargin: 6
            anchors.bottom: btnOk.top
            anchors.bottomMargin: 6
            width: parent.width - 2

            //设置中心参数预览
            CamButton_Check
            {
                id: checkCenterSet
                anchors.left: parent.left
                anchors.leftMargin: 15 - 6
                anchors.top: parent.top
                anchors.topMargin: 30
                width: (parent.width - 1*2 - 15*2) / 2
                height: 30

                strText: qsTr("设置阵列中心参数")
            }
            CamEdit_NumLine
            {
                id: arrayRadius

                anchors.left: checkCenterSet.left
                anchors.leftMargin: 6
                anchors.top: checkCenterSet.bottom
                anchors.topMargin: 24
                width: parent.width / 2 - 15
                height: 30

                strDescribe: qsTr("阵列中心圆半径")
            }
            CamEdit_NumLine
            {
                id: startAngle

                anchors.left: arrayRadius.left
                anchors.top: arrayRadius.bottom
                anchors.topMargin: 30
                width: parent.width / 2 - 15
                height: 30

                strDescribe: qsTr("起始角")
            }

            //预览区域
            Rectangle
            {
                id: arrayWatch
                anchors.left: checkCenterSet.right
                anchors.leftMargin: 12 + 6
                anchors.top: parent.top
                anchors.bottom: parent.bottom

                width: (parent.width - 1*2 - 15*2) / 2 - 12 - 2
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
//                cpp_tool.send_cmd("cad_2d","Qml##remove_cad##" + popWindow /*twatch_cad.name*/)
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
                popWindow.close()
            }
        }
    }

}
