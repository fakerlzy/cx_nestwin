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
import "../FiberLaser/MenuPart"
Rectangle {
    id:mainRect
    anchors.fill: parent
    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var spaceColor1: Qt.rgba(22/255, 22/255, 22/255, 0.8)
    property var spaceColor2: Qt.rgba(224/255, 224/255, 224/255, 0.3)

    property var techWinHeight: 100
    property var infoWinHeight: 0
    property var manageWinWidth: 0
    property var serialPanelWidth: 0    // 串口通讯面板宽度
    property bool serialPanelVisible: false  // 串口通讯面板可见性

    color: bkColor
    CamInfo
    {
        id: camInfo
        x: 0
        y: 0
        width: parent.width
        height: 30
    }

    CamTechOperator
    {
        id: camTech
        x: 0
        y: 30
        width: parent.width
        height: techWinHeight
    }

    //分割线上下间隔6px
    CadContainer {
        id: cadContainer
        //x: 0
        y: 30 + techWinHeight
        //width: parent.width - 40
        anchors.left: parent.left
        anchors.right: serialPanel.visible ? serialPanel.left : camLayer.left
        height: parent.height - 30 - techWinHeight - infoWinHeight
        //anchors.bottom: bottom_page.top

    }

    // 右侧管理栏
    ManageBar {
        id: manager
        width: manageWinWidth
        anchors.top: cadContainer.top
        anchors.rightMargin: 0
        anchors.right: parent.right
        anchors.bottom: parent.bottom//bottom_bar.top
        visible: false
        Component.onCompleted: {
            propertyvisiable = true
            layerMsgvisiable = true
            toffset = 30
        }

    }
    JColor_Icon{
        id: showProperty
        anchors.top: cadContainer.top
        anchors.right: parent.right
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

    }
    
    // 串口通讯按钮
    JColor_Icon{
        id: showSerialPanel
        anchors.top: showProperty.bottom
        anchors.topMargin: 3
        anchors.right: parent.right
        anchors.rightMargin: 2
        width: 35
        height: 35

        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Settings.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Settings.png"
        icon_normal_color: "#00ff00"  // 使用绿色使按钮更醒目
        icon_checked_color: "#1e88e5"
        checkable: true
        enabled_hover: false
        hover_color: "#00ff00"
        offset: 16*dShowRatio_W
        tips: qsTr("串口通讯")
        tips_pos: 1
        onClick: {
            if(checked)
            {
                serialPanelWidth = 320
                serialPanelVisible = true
                serialPanel.visible = true
            }
            else{
                serialPanelWidth = 0
                serialPanelVisible = false
                serialPanel.visible = false
            }
        }
    }

    Layer
    {
        id: camLayer
        anchors.top: showSerialPanel.bottom
        anchors.topMargin: 3
        anchors.right: serialPanel.visible ? serialPanel.left : manager.left
        width: 32
        anchors.bottom: parent.bottom
        //height: parent.height - 30
    }
    
    // 串口通讯面板 - 使用Loader动态加载
    Loader {
        id: serialPanel
        width: serialPanelWidth > 0 ? serialPanelWidth : 320
        anchors.top: cadContainer.top
        anchors.right: manager.left
        anchors.rightMargin: serialPanelVisible ? 0 : -width
        anchors.bottom: parent.bottom
        visible: serialPanelVisible
        active: serialPanelVisible
        source: "qrc:/Communication/QML/SerialPortPanel.qml"
        
        Behavior on anchors.rightMargin {
            NumberAnimation { duration: 200; easing.type: Easing.OutQuad }
        }
        
        Connections {
            target: serialPanel.item
            ignoreUnknownSignals: true
            onPanelClosed: {
                showSerialPanel.checked = false
                serialPanelWidth = 0
                serialPanelVisible = false
            }
            onPanelWidthChanged: {
                // 更新主界面的serialPanelWidth以保持同步
                serialPanelWidth = newWidth
            }
        }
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



    Component.onCompleted: {
        cadContainer.add_cad()
        m_para.mainwin = mainRect
    }

    function add_cad_with_name(pageName){
        cadContainer.add_cad_with_name(pageName)
    }


    function closemenubtn(){
        checkclose("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/MenuPart.qml",m_front)
        checkclose("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/VisionPart.qml",m_front)
        checkclose("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/ViewPart.qml",m_front)
        checkclose("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/PagePart.qml",m_front)
        checkclose("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/HelpPart.qml",m_front)
    }

    function showpart(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
        // 创建对象
        var input_para = arguments[2] ? arguments[2] : {};
        Qt.createComponent(qml).createObject(frame, {"component_src": qml, "input_para": input_para})
    }
    function checkclose(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
    }
    Connections{
        target: cpp_signal
        onMouse_right_btn_click:{
            var newY = nYpos + 40 + techWinHeight
            showpart("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/MenuPart.qml",m_front,
                     {
                         "tcoorX": nXpos,
                         "tcoorY": newY,
                         "nType" : nType
                     })
            //checkclose("qrc:/GlassLaser_linux/MenuPart/VisionPart.qml",m_front)

        }
        onMouse_left_btn_click:{
            closemenubtn()
        }
        onEdit_point_tech:{
            add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/EditLaserType.qml",m_front,
                     {
                         "nValue": nValue,
                         "nIndex": nIndex
                     })


        }
    }

}
