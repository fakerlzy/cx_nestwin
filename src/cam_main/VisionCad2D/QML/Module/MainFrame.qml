import QtQuick 2.8
import QtQuick.Controls 2.2
import QtQuick.Window 2.2


import JHQML 1.0
import "../FiberLaser/CAD"
import "../FiberLaser/Design"
import "../FiberLaser/CamInfo"
import "../FiberLaser/CamTechOperator"
import "../FiberLaser/DrawInteraction"
import "../FiberLaser/Layer"
import "../FiberLaser/ManageBar"
import "../FiberLaser/ManageBottomPage"
Popup {
    id:popWindow
    implicitWidth: 1440
    implicitHeight: 900
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    property var iSearchHeight: 20

    signal signal_ImportSelectFile(string strFilePath)
    signal signalQml_PathChanged(string strNewPath)

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var spaceColor1: Qt.rgba(22/255, 22/255, 22/255, 0.8)
    property var spaceColor2: Qt.rgba(224/255, 224/255, 224/255, 0.3)

    property var techWinHeight: 100
    property var infoWinHeight: 0
    property var manageWinWidth: 250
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
                text: qsTr("模板编辑")
                color: "#FFFFFF"
                font.family: localFont.name
                font.pixelSize: 16

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                anchors.fill: parent
                anchors.leftMargin: 5
            }


            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                property point clickPos: "0,0"

                onPressed:
                {
                    //                bPressed = true
                    //                    iPressedX = mouse.x
                    //                    iPressedY = mouse.y
                    //                    console.log(iPressedX)
                    //                    console.log(iPressedY)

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

        CamInfo
        {
            id: camInfo
            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: title.bottom
            anchors.right: parent.right
            anchors.rightMargin: 1
            height: 30
        }

        CamTechOperator
        {
            id: camTech
            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: camInfo.bottom
            anchors.right: parent.right
            anchors.rightMargin: 2
            height: techWinHeight
        }

        //分割线上下间隔6px
        CadContainer {
            id: cadContainer

            //y: 30 + techWinHeight+title.height
            //width: parent.width - 40
            anchors.top: camTech.bottom
            anchors.left: leftbar.right
            anchors.right: camLayer.left
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2
//            height: parent.height - 30 - techWinHeight - infoWinHeight-title.height
            //anchors.bottom: bottom_page.top

        }
        LeftBar{
            id:leftbar
            anchors.left: parent.left
            anchors.leftMargin: 1
            width: 80
            anchors.top: cadContainer.top
            anchors.topMargin: 10
            anchors.bottom: cadContainer.bottom
        }

        // 右侧管理栏
        ManageBar {
            id: manager
            width: manageWinWidth
            anchors.top: cadContainer.top
            anchors.rightMargin: 2
            anchors.right: parent.right
            anchors.bottom: cadContainer.bottom
            visible: true
            Component.onCompleted: {
                propertyvisiable = true
                layerMsgvisiable = true
                toffset = 30
            }

        }
        JColor_Icon{
            id: showProperty
            anchors.top: cadContainer.top
            anchors.right: manager.right
            anchors.rightMargin: 2
            width: 35
            height: 35

            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/left.png"
            icon_checked_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/right.png"
            icon_normal_color: "white"//"#9ac6ff"
            icon_checked_color: "white"
            checkable: true
            enabled_hover:false
            hover_color: "white"
            offset: 16*dShowRatio_W
            tips: qsTr("辅助窗口")
            tips_pos: 1

            onClick: {
                if(checked)
                {
                    manageWinWidth = 250
                    manager.visible = true
                    //cpp_tool.send_cmd("ProcessCad2D","Qml##change_cad_size##-200##0")
                }
                else{
                    manageWinWidth = 0
                    manager.visible = false
                    //cpp_tool.send_cmd("ProcessCad2D","Qml##change_cad_size##200##0")
                }

            }
            Component.onCompleted: {
                showProperty.checked = true
            }

        }

        Layer
        {
            id: camLayer
            anchors.top: showProperty.bottom
            anchors.topMargin: 3
            anchors.right: manager.left
            width: 32
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2
            //height: parent.height - 30
        }
        ManageBottomPage{
            id:bottom_page
            anchors.left: parent.left
            anchors.right: camLayer.left
            anchors.bottom: parent.bottom
            height: infoWinHeight
            anchors.leftMargin: 24
            visible: false
        }

    }

    Component.onCompleted: {
        cadContainer.add_cad()
        m_para.mainwin = mainRect
    }

    function add_cad_with_name(pageName){
        cadContainer.add_cad_with_name(pageName)
    }



}
