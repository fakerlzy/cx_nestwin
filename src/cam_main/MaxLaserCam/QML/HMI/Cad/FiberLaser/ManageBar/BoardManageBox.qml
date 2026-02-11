import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id: manger
    width: 230*dShowRatio_W
    anchors.top: parent.top
    anchors.bottom: parent.bottom

    property var colorR: 75
    property var colorG: 75
    property var colorB: 75
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    property var propertyvisiable: true //是否显示属性界面
    property var layerMsgvisiable: true //是否显示层管理器

    property var toffset:30*dShowRatio_H //属性和管理界面的内容Y轴起点位置
    property var commType:0 //联网模式，由comType控件赋值
    property var iconSrc:["qrc:/Image/machine/unwifi.png","qrc:/Image/machine/unusb.png"]
    property var isCamopen: false
    property var isCardconnect: false
    property var waittype: 0 //0-连接中  1-拍照中
    clip: true
    color:bkColor


    Item {
        width: parent.width
        height: parent.height
        anchors.top:  parent.top
//        anchors.topMargin: 30*dShowRatio_H
        JTitleLine {
            id:tManageLayer
            x:5*dShowRatio_Min
            y:0
            tfontsize: 12*dShowRatio_Min
            title: qsTr("板材管理")
            title_color: "white"
            width: parent.width
            visible: false
            //anchors.top: tbottombar.bottom
            //anchors.topMargin: 30
        }

        BoardLibrary {
            id: layer_manage
            width: parent.width
            anchors.bottom: parent.bottom
            anchors.top: parent.top
            anchors.topMargin: 40
        }
        JColor_Icon {
            x:5
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Import.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("导入板材")
            offset: 0
            visible: true
            onClick: {
                m_para.import_file_type = 1
                Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml").createObject(m_front);
            }
        }
        JColor_Icon {
            x:35
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/mouse_sel.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("全选")
            offset: 0
            visible: true
            onClick: {
                layer_manage.select_all()
            }
        }
        JColor_Icon {
            x:65
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/CheckBox_Unsel.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("不选")
            visible: true
            offset: 0
            onClick: {
                layer_manage.select_null()
            }
        }
        JColor_Icon {
            id:btDown
            x:95
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Reverse_Sel.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("反选")
            visible: true
            offset: 0
            onClick: {
                layer_manage.select_reverse()
            }
        }

        JColor_Icon {
            id:btDeleteSel
            x:125
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/delete.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("删除选中")
            visible: true
            offset: 0
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##nesting##delete_select_board")
            }
        }
        JColor_Icon {
            id:btDeleteAll
            x:155
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Clear.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("删除全部")
            visible: true
            offset: 0
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##nesting##delete_all_board")

            }
        }

        JColor_Icon {
            id:btNest
            x:185
            y:10
            width: 24
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Nesting.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("排样")
            visible: false
            offset: 0
            onClick: {
                 cpp_tool.send_cmd("NestCad2D","Qml##nesting##start_board_nest")
            }
        }
    }
    Connections {
        target: cpp_signal


    }

}
