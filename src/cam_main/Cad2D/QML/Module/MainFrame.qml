import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "../FiberLaser/CAD"
import "../FiberLaser/Design"
import "../FiberLaser/CamInfo"
import "../FiberLaser/CamTechOperator"
import "../FiberLaser/DrawInteraction"
import "../FiberLaser/Layer"
Rectangle {
    id:mainRect
    anchors.fill: parent
    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var spaceColor1: Qt.rgba(22/255, 22/255, 22/255, 0.8)
    property var spaceColor2: Qt.rgba(224/255, 224/255, 224/255, 0.3)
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
        height: 120
    }

    Rectangle
    {
        id: spaceLine1
        x: 20
        y: 30 + 120 + 6

                height: 1
                width: parent.width - 40
                color: spaceColor1
    }
    Rectangle
    {
        id: spaceLine2
        x: 20
        y: 30 + 120 + 7

                height: 1
                width: parent.width - 40
                color: spaceColor2
    }

    //分割线上下间隔6px
    CadContainer {
        id: cadContainer
        x: 0
        y: 30 + 120 + 15
        width: parent.width - 40
        height: parent.height - 30 - 120 - 15
    }
    //    SideBar{
    //        id:sidebar
    //        x:0
    //        anchors.top: cadContainer.top
    //        anchors.topMargin: 40
    //        width: 50
    //        height: parent.height-40
    //    }

    Layer
    {
        id: camLayer
        anchors.top: cadContainer.top
        anchors.left: cadContainer.right
        width: 40
        height: parent.height - 30
    }


    //    DrawInteraction
    //    {
    //        id: camInteraction
    //        x: 50
    //        y: parent.height - 100
    //        width: parent.width - 50 - 36
    //        height: 100
    //    }
    Component.onCompleted: {
        cadContainer.add_cad()
        m_para.mainwin = mainRect
    }

    function add_cad_with_name(pageName){
        cadContainer.add_cad_with_name(pageName)
    }

    //    Button {
    //        text: "删除"
    //        onClicked: {
    //            cadContainer.get_cad_index()
    //            cadContainer.remove_cad(cadContainer.cad_cur_index-1)
    //        }
    //    }

    //    Button {
    //        text: "添加"
    //        y: 50
    //        onClicked:{
    //            cadContainer.add_cad()

    //        }
    //    }

    //    Button {
    //        text: "文件"
    //        y: 100
    //        onClicked: {
    //            var filepath = cpp_main.get_filename("导入文件", "D:/Files/dxf", "DXF Files (*.dxf)")
    //            if(filepath){
    //                cad_2d.simple_cmd("openfile##"+filepath+"##"+"cadqml_"+cadContainer.cur_name_text)
    //            }
    //        }
    //    }


}
