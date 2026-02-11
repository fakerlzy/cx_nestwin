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

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom
        enabled: true
        strText: qsTr("起点")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Start Point.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Start Point.png"
        offset:10
        onBtnClicked: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##ModifyStart");//点
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

        }

    }



    CamButton_Combo
    {
        id: btnMicro

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnStart.left
        anchors.top: btnStart.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("微连")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Micro-connect.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Micro-connect.png"
        offset: 10
        Component.onCompleted:
        {
            //btnMicro.insertItem("手动微连", false)
            btnMicro.insertItem(qsTr("关闭微连"), false)
        }
        onClick: {
            //自动微连
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/AutoMicro.qml").createObject(m_front);
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 1)//手动微连
            {
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ManualMicro.qml").createObject(m_front);//手动微连
            }
            else if(iSelectIndex===0){//关闭微连
                cpp_tool.send_cmd("ProcessCad2D","Qml##micro_connect##close_micro")
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

            btnMicro.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnMicro.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnMicro.enabled = true
                    }
                    else{
                        btnMicro.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnMicro.resetComboStyle()
            }
        }

    }

    CamButton_Combo
    {
        id: btnLeadline

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnMicro.left
        anchors.top: btnMicro.bottom

        bAllowChoose: true
        enabled: false
        strText: qsTr("引线")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Leader.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Leader.png"
        offset: 10
        Component.onCompleted:
        {
            btnLeadline.insertItem(qsTr("关闭引线"), false)
//            btnLeadline.insertItem("检查引线干涉", false)
//            btnLeadline.insertItem("区分内外模", false)
        }
        onClick: {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/AutoLeadLine.qml").createObject(m_front);
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)//关闭引线
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##disable_leader_line")
            }
            else if(iSelectIndex === 1)//检查引线
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##check_leader_line")
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

            btnLeadline.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnLeadline.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnLeadline.enabled = true
                    }
                    else{
                        btnLeadline.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnLeadline.resetComboStyle()
            }
        }

    }

    CamButton_Normal
    {
        id: btnCutIn

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnStart.right
        anchors.top: btnStart.top

        strText: qsTr("阴切")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Negative Cutting.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Negative Cutting.png"
        offset:10
        enabled: false
        onBtnClicked: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##cut_inside")
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnCutIn.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnCutIn.enabled = true
                    }
                    else{
                        btnCutIn.enabled = false
                    }
                }
            }
        }
    }

    CamButton_Normal
    {
        id: btnCutOut

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutIn.left
        anchors.top: btnCutIn.bottom

        strText: qsTr("阳切")
        enabled: false
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Positive Cutting.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Positive Cutting.png"
        offset: 10
        onBtnClicked: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##cut_outside")
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnCutOut.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnCutOut.enabled = true
                    }
                    else{
                        btnCutOut.enabled = false
                    }
                }
            }
        }
    }



    CamButton_Combo
    {
        id: btnRingCut

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutOut.left
        anchors.top: btnCutOut.bottom
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/RingCut.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/RingCut.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("环切")
        enabled: false
        Component.onCompleted:
        {
            btnRingCut.insertItem(qsTr("清除环切"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/RingCut.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##ring_cut##clear_ring_cut")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
        id: btnOverCut

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutIn.right
        anchors.top: btnCutIn.top

        bAllowChoose: true
        strText: qsTr("过切")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Overcutting.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Overcutting.png"
        offset: 10
        enabled: false
        Component.onCompleted:
        {
            btnOverCut.insertItem(qsTr("欠切"), false)
            btnOverCut.insertItem(qsTr("封口"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/OverCut.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
            {
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/GapCut.qml").createObject(m_front)
            }
            else if(iSelectIndex === 1)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##interface_cut##seal_cut")

            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutIn.right
        anchors.top: btnOverCut.bottom

        strText: qsTr("倒角")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Chamfer.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Chamfer.png"
        offset: 10
        onBtnClicked: {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ManualChamfer.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

    }

    CamButton_Combo
    {
        id: btnDirection


        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnChamfer.left
        anchors.top: btnChamfer.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("反向")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Reverse.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Reverse.png"
        offset: 10
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##operator_dir##tran_dir")
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##operator_dir##tran_cw")
            }
            else if(iSelectIndex === 1)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##operator_dir##tran_ccw")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
        id: btnBridge

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnOverCut.right
        anchors.top: btnOverCut.top

        bAllowChoose: true
        strText: qsTr("桥接")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Bridging.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Bridging.png"
        offset: 10
        Component.onCompleted:
        {
            btnBridge.insertItem(qsTr("清除桥接"), false)
        }
        onClick: {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/Bridge.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0){
                cpp_tool.send_cmd("ProcessCad2D","Qml##bridge##clear_bridge")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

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


    CamButton_Normal
    {
        id: btnLocate

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnBridge.left
        anchors.top: btnBridge.bottom

        strText: qsTr("停靠")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Docking.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Docking.png"
        offset: 10
        onBtnClicked:
        {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/Location_laser.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }
    }


    CamButton_Combo
    {
        id: btnCompansent

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnLocate.left
        anchors.top: btnLocate.bottom

        strText: qsTr("补偿")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Compensation.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Compensation.png"
        offset: 10
        Component.onCompleted:
        {
            btnCompansent.insertItem(qsTr("清除补偿"), false)
        }
        onClick:
        {
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/Compensate.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }
        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0){
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##cancle_compensation")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

            btnCompansent.resetComboStyle()

        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnCompansent.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnCompansent.enabled = true
                    }
                    else{
                        btnCompansent.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnCompansent.resetComboStyle()
            }

        }

    }

    CamButton_Normal
    {
        id: btnOnceAllTech

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnLocate.left
        anchors.top: btnLocate.bottom
        visible: false
        strText: qsTr("一键处理")
    }


    CamButton_Combo
    {
        id: btnCoolPt

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnBridge.right
        anchors.top: btnBridge.top
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/cool_point.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/cool_point.png"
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##cool_point##manual_cool")
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            }
            else if(iSelectIndex === 1)
            {
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/AutoCoolPoint.qml").createObject(m_front)
            }
            else if(iSelectIndex === 2)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##cool_point##clear_cool")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
        id: btnClear

        width: parent.width / 5
        height: (parent.height - 20)/3
        anchors.left: btnCoolPt.left
        anchors.top: btnCoolPt.bottom

        bAllowChoose: true
        strText: qsTr("清除")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Clear.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Clear.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnClear.insertItem(qsTr("清除冷却点"), false)
            btnClear.insertItem(qsTr("清除引线"), false)
            btnClear.insertItem(qsTr("清除微连"), false)
            btnClear.insertItem(qsTr("清除环切"), false)
//            btnClear.insertItem("清除补偿", false)
//            btnClear.insertItem("清除桥接", false)
//            btnClear.insertItem("清除共边", false)
        }
        onClick: {
            //清除所有工艺
            //Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ClearTech.qml").createObject(m_front)
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {

            if(iSelectIndex === 0)//清除冷却点
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##cool_point##clear_cool")
            }
            else if(iSelectIndex === 1)//清除引线
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##leader_line##disable_leader_line")
            }
            else if(iSelectIndex===2){//关闭微连
                cpp_tool.send_cmd("ProcessCad2D","Qml##micro_connect##close_micro")
            }
            else if(iSelectIndex===3){//清除环切
                cpp_tool.send_cmd("ProcessCad2D","Qml##ring_cut##clear_ring_cut")
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnClear.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnClear.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnClear.enabled = true
                    }
                    else{
                        btnClear.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnClear.resetComboStyle()
            }
        }

    }


    CamButton_Combo
    {
        id: btnSimulate

        width: parent.width / 5
        height: (parent.height - 20)/3
        anchors.left: btnClear.left
        anchors.top: btnClear.bottom

        bAllowChoose: true
        strText: qsTr("模拟")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Simulate.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Simulate.png"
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
            //Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ClearTech.qml").createObject(m_front)
        }

        onCurrentSelectChange:
        {

            if(iSelectIndex === 0)//启动模拟
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##simulate##start_simulate")
            }
            else if(iSelectIndex === 1)//模拟选中
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##simulate##select_simulate")
            }
            else if(iSelectIndex === 2)//停止模拟
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##simulate##stop_simulate")
            }
            else if(iSelectIndex===3){//模拟设置
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/SimulateSet.qml").createObject(m_front)
            }
            else if(iSelectIndex===4){//生成数据
                cpp_tool.send_cmd("ProcessCad2D","Qml##simulate##creat_data")
            }
            else if(iSelectIndex===5){//清空数据
                cpp_tool.send_cmd("ProcessCad2D","Qml##simulate##clear_data")
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
