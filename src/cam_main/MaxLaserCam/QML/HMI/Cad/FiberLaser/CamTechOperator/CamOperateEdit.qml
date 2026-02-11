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

    CamButton_Combo
    {
        id: btnNew

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        strText: qsTr("新建")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/New.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/New.png"
        offset: 10
        Component.onCompleted:
        {
            //btnNew.insertItem(qsTr("打开图形"), false)
        }
        onClick:
        {
            var nEnableCreatNewCad = parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))
            if(nEnableCreatNewCad===1){
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/AddNewCad.qml", m_front)
            }
            else{
                //如果不启用选项卡模式，直接给新工程命名default
                var nFinishSaveFile = parseInt(cpp_para.try_get_para("m_nFinishSaveFile","0"))
                if(nFinishSaveFile===1){//
                    cpp_tool.send_cmd("ProcessCad2D","Qml##creat_new_page##cancle##default")
                }
                else{//如果文件未保存，弹框确认是否保存
                    //add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/CreatNewFile.qml", m_front, { "textureName": textInput.text })
                    //弹出保存界面框
                    cpp_tool.send_cmd("MaxLaserCam","Qml##save_file_and_creat")
                }

            }
            cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")


        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
            {
                var nFinishSaveFile = parseInt(cpp_para.try_get_para("m_nFinishSaveFile","0"))
                if(nFinishSaveFile===1){//
                    m_para.import_file_type = 6
                    Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml").createObject(m_front);
                }
                else{//如果文件未保存，弹框确认是否保存
                    cpp_tool.send_cmd("ProcessCad2D","Qml##save_file_and_open_yzt")
                }
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

            }

            btnNew.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnNew.resetComboStyle()
            }
            onOpen_import_manage_yzt:{
                m_para.import_file_type = 6
                Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml").createObject(m_front);
            }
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

        strText: qsTr("导入")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Import.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Import.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("ProcessCad2D","Qml##open_watch##1")
            //oldCamName = m_para.cur_name_text
            //add_qml("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml", m_front)
            //wndWatch.signal_ImportSelectFile.connect(slot_ImportSelectFile)
            m_para.import_file_type = 3
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml").createObject(m_front);

        }
    }
    CamButton_Normal
    {
        id: btnSaveAs
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnImport.left
        anchors.top: btnImport.bottom

        strText: qsTr("导出")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Export.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Export.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("MaxLaserCam","Qml##export_file")
        }
    }

    CamButton_Normal
    {
        id: btnSave
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnNew.right
        anchors.top: btnNew.top

        strText: qsTr("保存")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Save.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Save.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("ProcessCad2D","Qml##savefile")
        }
    }

    CamButton_Normal
    {
        id: btnUndo
        iIndex: 0

        width: parent.width / 2
        height: (parent.height - 20) / 3
        anchors.left: btnNew.right
        anchors.top: btnSave.bottom

        strText: qsTr("撤销")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Undo.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Undo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("ProcessCad2D","key##CZ")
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

        strText: qsTr("重做")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Redo.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Redo.png"
        offset: 10
        onBtnClicked:
        {
            cpp_tool.send_cmd("ProcessCad2D","key##CY")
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
