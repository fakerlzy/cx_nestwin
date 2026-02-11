import QtQuick 2.0
import JHQML 1.0

Rectangle
{
    property var nSwitch_btnPoint:1
    property var nSwitch_btnLine:1
    property var nSwitch_btnText:1
    property var nSwitch_btnRectangle:1
    property var nSwitch_btnCircle:1
    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("绘图")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#5A5A5A"
    }
    CamButton_Combo
    {
        id: mouseType

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom
        icon_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/mouse_sel.png"
        icon_checked_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/mouse_sel.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("选择")

        Component.onCompleted:
        {
            mouseType.insertItem(qsTr("移动画布"), false)
            mouseType.insertItem(qsTr("节点编辑"), false)
        }
        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##mouse##0");//选择
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##mouse##2");//移动画布
            }
            else if(iSelectIndex === 1)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##mouse##3");//节点编辑
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            mouseType.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                mouseType.resetComboStyle()
            }
        }
    }
    CamButton_Combo
    {
        id: selType

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: mouseType.bottom
        icon_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Reverse_Sel.png"
        icon_checked_src:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Reverse_Sel.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("反选")

        Component.onCompleted:
        {
            selType.insertItem(qsTr("全选"), false)
            selType.insertItem(qsTr("选择相似"), false)
            selType.insertItem(qsTr("选不封闭图形"), false)
            selType.insertItem(qsTr("取消选择"), false)
        }
        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_invert");//反选
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_all");//全选
            }
            else if(iSelectIndex === 1)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_similar");//选择相似
            }
            else if(iSelectIndex === 2)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_unclose");//选择相似
            }
            else if(iSelectIndex === 3)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_null");//取消选择
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            selType.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                selType.resetComboStyle()
            }
        }
    }


    CamButton_Combo
    {
        id: btnCopy

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: selType.bottom
        offset: 10
        bAllowChoose: true
        strText: qsTr("复制")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/copy.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/copy.png"

        Component.onCompleted:
        {
            btnCopy.insertItem(qsTr("剪切"), false)
        }
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            cpp_main.send_cmd("ProcessCad2D", "key##CV");//复制
        }
        onCurrentSelectChange:
        {
            if(iSelectIndex === 0){
                cpp_main.send_cmd("ProcessCad2D", "key##CX");//剪切
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

            btnCopy.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnCopy.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnCopy.enabled = true
                    }
                    else{
                        btnCopy.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnCopy.resetComboStyle()
            }
        }
    }

    CamButton_Normal
    {
        id: btnPoint

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: mouseType.right
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: qsTr("点")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Point.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Point.png"
        offset: 10
        onBtnClicked:
        {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Point");//点
            nSwitch_btnPoint = 0
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                if(nSwitch_btnPoint===1){
                    btnPoint.resetButtonStyle(false)
                }else{
                    nSwitch_btnPoint = 1
                }
            }
        }
    }

    CamButton_Combo
    {
        id: btnLine

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnPoint.left
        anchors.top: btnPoint.bottom
        offset: 10
        bAllowChoose: true
        strText: qsTr("线段")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Line.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Line.png"
        Component.onCompleted:
        {
            btnLine.insertItem(qsTr("直线"), false)
            btnLine.insertItem("曲线", false)
        }
        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Polyline");//多段线
            nSwitch_btnLine = 0
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Singleline");//线
            else if(iSelectIndex === 1)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Spline");//曲线

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnLine.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                if(nSwitch_btnLine===1){
                    btnLine.resetComboStyle()
                }else{
                    nSwitch_btnLine = 1
                }
            }
        }
    }

    CamButton_Combo
    {
        id: btnText

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnLine.left
        anchors.top: btnLine.bottom

        bAllowChoose: true
        strText: qsTr("文字")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Text.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Text.png"
        offset: 10
        Component.onCompleted:
        {
            btnText.insertItem(qsTr("打散为曲线"), false)
        }

        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw_Text_tmp");//点
//            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Draw/Text_tmp.qml").createObject(m_front)
            nSwitch_btnText = 0
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            var wndPop
            if(iSelectIndex === 0)
            {
                cpp_main.send_cmd("ProcessCad2D", "Qml##text##textToGroup");//点
            }
            else if(iSelectIndex === 1)
            {

            }
            else if(iSelectIndex === 2)
            {

            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnText.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                if(nSwitch_btnText===1){
                    btnText.resetComboStyle()
                }else{
                    nSwitch_btnText = 1
                }
            }
        }

    }

    CamButton_Combo
    {
        id: btnRectangle

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnPoint.right
        anchors.top: btnPoint.top

        bAllowChoose: true
        strText: qsTr("矩形")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Rectangle.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Rectangle.png"
        offset: 10
        Component.onCompleted:
        {
            btnRectangle.insertItem(qsTr("正方形"), false)
            btnRectangle.insertItem(qsTr("多边形"), false)
            btnRectangle.insertItem("圆角矩形", false)
            btnRectangle.insertItem("跑道矩形", false)
        }

        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Rectangle");//矩形
            nSwitch_btnRectangle = 0
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Square");//正方形
            else if(iSelectIndex === 1)
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Draw/Polygon.qml").createObject(m_front);//多边形
            else if(iSelectIndex === 2)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##ArcRectangle");//圆角矩形
            else if(iSelectIndex === 3)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##RunwayRectangle");//跑道矩形

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnRectangle.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                if(nSwitch_btnRectangle===1){
                    btnRectangle.resetComboStyle()
                }else{
                    nSwitch_btnRectangle = 1
                }
            }
        }
    }

    CamButton_Combo
    {
        id: btnCircle

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnRectangle.left
        anchors.top: btnRectangle.bottom

        bAllowChoose: true
        strText: qsTr("圆形")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Circle.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Circle.png"
        offset: 10
        Component.onCompleted:
        {
            btnCircle.insertItem(qsTr("椭圆"), false)
            btnCircle.insertItem(qsTr("三点圆弧"), false)
            btnCircle.insertItem(qsTr("扫描圆弧"), false)
            btnCircle.insertItem(qsTr("小圆替换为点"), false)
        }

        onClick: {
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Circle");//圆形
            nSwitch_btnCircle = 0
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##Ellipse");//椭圆
            else if(iSelectIndex === 1)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##3PtArc");//三点圆弧
            else if(iSelectIndex === 2)
                cpp_main.send_cmd("ProcessCad2D", "Qml##draw##ScanArc");//扫描圆弧
            else if(iSelectIndex === 3)
            {
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Draw/CircleToPoint.qml").createObject(m_front);//多边形

            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnCircle.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                if(nSwitch_btnCircle===1){
                    btnCircle.resetComboStyle()
                }else{
                    nSwitch_btnCircle = 1
                }
            }
        }
    }

    CamButton_Normal
    {
        id: btnStandardImage

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnCircle.left
        anchors.top: btnCircle.bottom
        marginText: 18
        visible: false
        strText: qsTr("标准图")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Standard Drawing.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Standard Drawing.png"
        offset: 10

        onBtnClicked: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

        }
    }


    CamButton_Combo
    {
        id: btnSize

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnRectangle.right
        anchors.top: btnRectangle.top
        enabled: false
        bAllowChoose: true
        strText: qsTr("尺寸")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Dimension.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Dimension.png"
        offset: 10
        Component.onCompleted:
        {
            btnSize.insertItem(qsTr("位置"), false)
        }
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Draw/SizeModify.qml").createObject(m_front)
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Draw/PosModify.qml").createObject(m_front)
            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnSize.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnSize.enabled = false
                }
                else {
                    if(ttype === "vector" || ttype == "text"){
                        btnSize.enabled = true
                    }
                    else{
                        btnSize.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnSize.resetComboStyle()
            }
        }
    }
    CamButton_Combo
    {
        id: btnModify

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnSize.left
        anchors.top: btnSize.bottom
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Modify.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Modify.png"
        offset: 10
        bAllowChoose: true
        strText: qsTr("修改")

        Component.onCompleted:
        {
            button_width = 0
            btnModify.insertItem(qsTr("裁剪多余"), false)
            btnModify.insertItem(qsTr("延伸线条"), false)
            btnModify.insertItem(qsTr("单点打断"), false)
            btnModify.insertItem(qsTr("画线分割"), false)
        }
        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##modify##cut_surplus")
            }
            else if(iSelectIndex === 1){
                cpp_tool.send_cmd("ProcessCad2D","Qml##modify##extend_curve")
            }
            else if(iSelectIndex === 2){
                cpp_tool.send_cmd("ProcessCad2D","Qml##modify##point_break")
            }
            else if(iSelectIndex === 3){
                cpp_tool.send_cmd("ProcessCad2D","Qml##modify##line_break")
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnModify.resetComboStyle()
        }
        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnModify.enabled = true
                }
                else {
                    if(ttype === "vector"){
                        btnModify.enabled = true
                    }
                    else if(ttype == "text"){
                        btnModify.enabled = false
                    }
                    else{
                        btnModify.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnModify.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnArray

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnModify.left
        anchors.top: btnModify.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("阵列")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Array.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Array.png"
        offset: 10
        Component.onCompleted:
        {
//            btnArray.insertItem("布满阵列", false)
//            btnArray.insertItem("环形阵列", false)
//            btnArray.insertItem("交互阵列", false)
        }

        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/LoopArray/RectangleArray.qml", m_front)
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/LoopArray/FullArray.qml", m_front)
            }
            else if(iSelectIndex === 1)
            {
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/LoopArray/RingArray.qml", m_front)
            }
            else if(iSelectIndex === 2)
            {
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/LoopArray/InteractiveArray.qml", m_front)
            }

            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            btnArray.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnArray.enabled = false
                }
                else {
                    if(ttype === "vector" || ttype === "text"){
                        btnArray.enabled = true
                    }
                    else{
                        btnArray.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnArray.resetComboStyle()
            }
        }
    }
}
