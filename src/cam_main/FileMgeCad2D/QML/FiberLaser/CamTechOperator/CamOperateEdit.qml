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

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: parent.left
        anchors.top: moduleTitle.bottom

        strText: qsTr("导出")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Export.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Export.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("MaxLaserCam","Qml##export_file##1")
        }
    }



    CamButton_Normal
    {
        id: btnUndo
        iIndex: 0

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: parent.left
        anchors.top: btnSaveAs.bottom

        strText: qsTr("撤销")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Undo.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Undo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("FileMgeCad2D","key##CZ")
        }
    }

    CamButton_Normal
    {
        id: btnRedo
        iIndex: 0

        width: parent.width
        height: (parent.height - 20) / 3
        anchors.left: btnUndo.left
        anchors.top: btnUndo.bottom

        strText: qsTr("重做")
        icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Redo.png"
        icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Redo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("FileMgeCad2D","key##CY")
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
