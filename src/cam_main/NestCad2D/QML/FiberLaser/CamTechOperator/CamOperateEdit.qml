import QtQuick 2.0
import JHQML 1.0
//import "../CamInfo/WatchModules/"

Rectangle//编辑
{

    property var oldCamName: ""
    property var wndWatch

    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("编辑")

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
        id: btnSaveAs
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        strText: "导出"
        icon_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Export.png"
        icon_checked_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Export.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("MaxLaserCam","Qml##export_file")
        }
    }

    CamButton_Normal
    {
        id: btnNest
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: btnSaveAs.bottom
        strText: "套料参数"
        offset: 10
        onBtnClicked:
        {
           Qt.createComponent("qrc:/NestCad2D/FiberLaser/CamTechOperator/Tech/NestSetting.qml").createObject(m_front)


        }
    }


    CamButton_Normal
    {
        id: btnSave
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnSaveAs.right
        anchors.top: btnSaveAs.top

        strText: "保存"
        icon_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Save.png"
        icon_checked_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Save.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("NestCad2D","Qml##savefile")
        }
    }

    CamButton_Normal
    {
        id: btnUndo
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnSaveAs.right
        anchors.top: btnSave.bottom

        strText: "撤销"
        icon_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Undo.png"
        icon_checked_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Undo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("NestCad2D","key##CZ")
        }
    }

    CamButton_Normal
    {
        id: btnRedo
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnUndo.left
        anchors.top: btnUndo.bottom

        strText: "恢复"
        icon_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Redo.png"
        icon_checked_src: "qrc:/NestCad2D/FiberLaser/Image/cam_btn/Redo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("NestCad2D","key##CY")
        }
    }
    function slot_ImportSelectFile(strFilePath)
    {
        m_para.cur_name_text = oldCamName
        cpp_main.send_cmd("cad_2d","Qml##set_current_sel_cad_name##"+oldCamName+"##item")
        if(strFilePath !== "")
            cpp_main.send_cmd("cad_2d","Qml##openfile##"+strFilePath+"##"+m_para.cur_name_text)
        else
            wndWatch.close()
    }

}
