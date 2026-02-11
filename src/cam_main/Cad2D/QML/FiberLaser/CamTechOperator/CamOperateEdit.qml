import QtQuick 2.0
import JHQML 1.0
import "../CamInfo/WatchModules/"

Rectangle//编辑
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
            text: qsTr("编辑")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#0F0F0F"
    }

    CamButton_Normal
    {
        id: btnNew
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        strText: "新建"

        onBtnClicked:
        {
            add_qml("qrc:/Cad2D/FiberLaser/CAD/AddNewCad.qml", m_front)
        }
    }

    CamButton_Normal
    {
        id: btnImport
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnNew.left
        anchors.top: btnNew.bottom

        strText: "导入"

        onBtnClicked:
        {
            add_qml("qrc:/Cad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml", m_front)
//            var filepath = cpp_main.get_filename("导入文件", "D:/Files/dxf", "DXF Files (*.dxf)")
//            if(filepath){
//                cad_2d.simple_cmd("openfile##" + filepath + "##" + "cadqml_" + m_para.cur_name_text)
//            }
        }
    }

    CamButton_Normal
    {
        id: btnSave
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnImport.left
        anchors.top: btnImport.bottom

        strText: "保存"

        onBtnClicked:
        {
            cpp_tool.send_cmd("cad_2d","Qml##saveas")
//            cpp_tool.send_cmd("cad_2d","Qml##savefile")
        }
    }

    CamButton_Normal
    {
        id: btnUndo
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 2
        anchors.left: btnNew.right
        anchors.top: btnNew.top

        strText: "撤销"

        onBtnClicked:
        {
            cpp_tool.send_cmd("CadMgr2D","key#CZ")
        }
    }

    CamButton_Normal
    {
        id: btnRedo
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 2
        anchors.left: btnUndo.left
        anchors.top: btnUndo.bottom

        strText: "恢复"

        onBtnClicked:
        {
            cpp_tool.send_cmd("CadMgr2D","key#CY")
        }
    }
}
