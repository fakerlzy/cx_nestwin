import QtQuick 2.0
import JHQML 1.0

Rectangle
{
    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("工艺")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#5A5A5A"
    }


    CamButton_Normal
    {
        id: btnStart

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom
        enabled: true
        strText: qsTr("起点")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Start Point.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Start Point.png"
        offset:10
        onBtnClicked: {
            cpp_main.send_cmd("FileMgeCad2D", "Qml##draw##ModifyStart");//点
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")

        }

    }






    CamButton_Combo
    {
        id: btnRingCut

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnStart.left
        anchors.top: btnStart.bottom
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/RingCut.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/RingCut.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("环切")
        enabled: false
        Component.onCompleted:
        {
            btnRingCut.insertItem(qsTr("清除环切"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/RingCut.qml").createObject(m_front)
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##ring_cut##clear_ring_cut")
            }

            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            btnRingCut.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnRingCut.resetComboStyle()
            }
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnRingCut.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnRingCut.enabled = true
                    }
                    else{
                        btnRingCut.enabled = false
                    }
                }
            }

        }

    }
    CamButton_Combo
    {
        id: btnBridge

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnStart.left
        anchors.top: btnRingCut.bottom

        bAllowChoose: true
        strText: qsTr("桥接")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Bridging.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Bridging.png"
        offset: 10
        Component.onCompleted:
        {
            btnBridge.insertItem(qsTr("清除桥接"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/Bridge.qml").createObject(m_front)
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0){
                cpp_tool.send_cmd("FileMgeCad2D","Qml##bridge##clear_bridge")
            }

            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")

            btnBridge.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
//                if(ttype === "null"){
//                    btnBridge.enabled = false
//                }
//                else {
//                    if(ttype === "vector"){
//                        btnBridge.enabled = true
//                    }
//                    else{
//                        btnBridge.enabled = false
//                    }
//                }
            }
            onQml_FinishDraw:
            {
                btnBridge.resetComboStyle()
            }
        }


    }


    CamButton_Combo
    {
        id: btnOverCut

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnStart.right
        anchors.top: btnStart.top

        bAllowChoose: true
        strText: qsTr("过切")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Overcutting.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Overcutting.png"
        offset: 10
        enabled: false
        Component.onCompleted:
        {
            btnOverCut.insertItem(qsTr("欠切"), false)
            btnOverCut.insertItem(qsTr("封口"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/OverCut.qml").createObject(m_front)
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
            {
                Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/GapCut.qml").createObject(m_front)
            }
            else if(iSelectIndex === 1)
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##interface_cut##seal_cut")

            }
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            btnOverCut.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnOverCut.resetComboStyle()
            }
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnOverCut.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnOverCut.enabled = true
                    }
                    else{
                        btnOverCut.enabled = false
                    }
                }
            }
        }

    }

    CamButton_Normal
    {
        id: btnChamfer

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnStart.right
        anchors.top: btnOverCut.bottom

        strText: qsTr("倒角")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Chamfer.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Chamfer.png"
        offset: 10
        onBtnClicked: {
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/ManualChamfer.qml").createObject(m_front)
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
        }

    }

    CamButton_Combo
    {
        id: btnDirection


        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnChamfer.left
        anchors.top: btnChamfer.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("反向")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Reverse.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Reverse.png"
        offset: 10
        onClick: {
            cpp_tool.send_cmd("FileMgeCad2D","Qml##operator_dir##tran_dir")
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
        }


        Component.onCompleted:
        {
            btnDirection.insertItem(qsTr("顺时针"), false)
            btnDirection.insertItem(qsTr("逆时针"), false)
        }
        onCurrentSelectChange:
        {

            if(iSelectIndex === 0)
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##operator_dir##tran_cw")
            }
            else if(iSelectIndex === 1)
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##operator_dir##tran_ccw")
            }

            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            btnDirection.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnDirection.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnDirection.enabled = true
                    }
                    else{
                        btnDirection.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnDirection.resetComboStyle()
            }
        }

    }







    CamButton_Combo
    {
        id: btnCoolPt

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnOverCut.right
        anchors.top: btnOverCut.top
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/cool_point.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/cool_point.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("  冷却点")
        Component.onCompleted:
        {
            button_width = 0

            btnCoolPt.insertItem(qsTr("手动冷却点"), false)
            btnCoolPt.insertItem(qsTr("自动冷却点"), false)
            btnCoolPt.insertItem(qsTr("清除冷却点"), false)
        }
        onClick: {

        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0){
                cpp_tool.send_cmd("FileMgeCad2D","Qml##cool_point##manual_cool")
                cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            }
            else if(iSelectIndex === 1)
            {
                Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/AutoCoolPoint.qml").createObject(m_front)
            }
            else if(iSelectIndex === 2)
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##cool_point##clear_cool")
            }

            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            btnCoolPt.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnCoolPt.resetComboStyle()
            }
        }

    }



    CamButton_Combo
    {
        id: btnSimulate

        width: parent.width / 3
        height: (parent.height - 20)/3
        anchors.left: btnCoolPt.left
        anchors.top: btnCoolPt.bottom

        bAllowChoose: true
        strText: qsTr("模拟")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Simulate.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Simulate.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnSimulate.insertItem(qsTr("模拟全图"), false)
            btnSimulate.insertItem(qsTr("模拟选中"), false)
            btnSimulate.insertItem(qsTr("停止模拟"), false)
            btnSimulate.insertItem(qsTr("模拟设置"), false)
//            btnSimulate.insertItem("生成数据", false)
//            btnSimulate.insertItem("清空数据", false)
        }
        onClick: {
            //清除所有工艺
            //Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/ClearTech.qml").createObject(m_front)
        }

        onCurrentSelectChange:
        {

            if(iSelectIndex === 0)//启动模拟
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##simulate##start_simulate")
            }
            else if(iSelectIndex === 1)//模拟选中
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##simulate##select_simulate")
            }
            else if(iSelectIndex === 2)//停止模拟
            {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##simulate##stop_simulate")
            }
            else if(iSelectIndex===3){//模拟设置
                Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamTechOperator/Tech/SimulateSet.qml").createObject(m_front)
            }
            else if(iSelectIndex===4){//生成数据
                cpp_tool.send_cmd("FileMgeCad2D","Qml##simulate##creat_data")
            }
            else if(iSelectIndex===5){//清空数据
                cpp_tool.send_cmd("FileMgeCad2D","Qml##simulate##clear_data")
            }
            cpp_tool.send_cmd("FileMgeCad2D","Qml##update_combo")
            btnSimulate.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnSimulate.resetComboStyle()
            }
        }

    }


}
