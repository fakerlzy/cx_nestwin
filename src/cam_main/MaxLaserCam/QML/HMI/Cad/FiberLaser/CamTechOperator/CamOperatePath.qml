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
            text: qsTr("路径")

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
        id: btnSort

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: qsTr("排序")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Sort.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Sort.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnSort.insertItem(qsTr("智能排序"), false)
            btnSort.insertItem(qsTr("局部最短空移"), false)
            btnSort.insertItem(qsTr("小图优先"), false)
            btnSort.insertItem(qsTr("由内到外"), false)
            btnSort.insertItem(qsTr("从左到右"), false)
            btnSort.insertItem(qsTr("从右到左"), false)
            btnSort.insertItem(qsTr("从上到下"), false)
            btnSort.insertItem(qsTr("从下到上"), false)
            btnSort.insertItem(qsTr("顺时针"), false)
            btnSort.insertItem(qsTr("逆时针"), false)
            btnSort.insertItem(qsTr("手动排序"), false)
            btnSort.insertItem_with_name(qsTr("禁止改变方向"), true,"m_nDisableChangeCutDir")
            btnSort.insertItem_with_name(qsTr("区分内外模"), true,"m_bUseHierarchy")

//            btnSort.insertItem("网格排序", false)
//            btnSort.insertItem("刀模排序", false)
//            btnSort.insertItem("手动排序", false)
        }
        onCurrentSelectChange:
        {
            var wndArray
            cpp_para.set_para("m_nSortType",iSelectIndex)
            if(iSelectIndex === 0)//智能排序
            {
                wndArray = Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Path/Sort.qml").createObject(m_front)
                //cpp_tool.send_cmd("ProcessCad2D","Qml##sort##smart")
            }
            else if(iSelectIndex === 1)//局部最短空移
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##short_path")
            }
            else if(iSelectIndex === 2)//小图优先
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##thumbnail")
            }
            else if(iSelectIndex === 3)//由内到外
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##inside_to_outside")
            }
            else if(iSelectIndex === 4)//从左到右
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##left_to_right")
            }
            else if(iSelectIndex === 5)//从右到左
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##right_to_left")
            }
            else if(iSelectIndex === 6)//从上到下
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##up_to_down")
            }
            else if(iSelectIndex === 7)//从下到上
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##down_to_up")
            }
            else if(iSelectIndex === 8)//顺时针
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##cw")
            }
            else if(iSelectIndex === 9)//逆时针
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##ccw")
            }
            else if(iSelectIndex === 10)//手动排序
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##manual")
            }
            else if(iSelectIndex === 11)//禁止改变切割方向
            {
                if(cpp_para.get_para("m_nDisableChangeCutDir")==="0"){
                    cpp_para.set_para("m_nDisableChangeCutDir","1")
                }
                else{
                    cpp_para.set_para("m_nDisableChangeCutDir","0")
                }
            }
            else if(iSelectIndex === 12)//区分内外模
            {
                if(cpp_para.get_para("m_bUseHierarchy")==="0"){
                    cpp_para.set_para("m_bUseHierarchy","1")
                }
                else{
                    cpp_para.set_para("m_bUseHierarchy","0")
                }
            }
            else if(iSelectIndex === 13)//网格排序
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##grid")
            }
            else if(iSelectIndex === 14)//刀模排序
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##knife")
            }
            btnSort.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnSort.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnFlyCut

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: btnSort.left
        anchors.top: btnSort.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("飞切")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Flying Cut.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Flying Cut.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnFlyCut.insertItem( qsTr("直线飞行切割"), false)
            btnFlyCut.insertItem( qsTr("圆弧飞行切割"), false)
            btnFlyCut.insertItem( qsTr("清除飞切"), false)
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0)
            {
                wndArray = Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Path/FlyCut_Rect.qml").createObject(m_front)
            }
            else if(iSelectIndex === 1)
            {
                wndArray = Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Path/FlyCut_Circle.qml").createObject(m_front)
//            add_qml("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml", m_front)
//            wndArray.signal_ImportSelectFile.connect(slot_ImportSelectFile)
            }
            else if(iSelectIndex === 2)
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##flycut##clear_flycut")
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
            }
            btnFlyCut.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnFlyCut.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnFlyCut.enabled = true
                    }
                    else{
                        btnFlyCut.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnFlyCut.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnSharpSide

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: btnFlyCut.left
        anchors.top: btnFlyCut.bottom
        enabled: false
        bAllowChoose: true
        strText: qsTr("共边")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Shared Edge.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Shared Edge.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnSharpSide.insertItem(qsTr("手动共边"), false)
            btnSharpSide.insertItem(qsTr("C字型共边"), false)
            btnSharpSide.insertItem(qsTr("清除共边"), false)
        }

        onCurrentSelectChange:
        {
            var wndArray
            if(iSelectIndex === 0){
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Path/ComEdgeRect.qml").createObject(m_front)
            }
            else if(iSelectIndex===1){
                cpp_tool.send_cmd("ProcessCad2D","Qml##coedge##type_c")
            }
            else if(iSelectIndex===2){
                cpp_tool.send_cmd("ProcessCad2D","Qml##coedge##clear")
            }

            btnSharpSide.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnSharpSide.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnSharpSide.enabled = true
                    }
                    else{
                        btnSharpSide.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnSharpSide.resetComboStyle()
            }
        }


    }

}
