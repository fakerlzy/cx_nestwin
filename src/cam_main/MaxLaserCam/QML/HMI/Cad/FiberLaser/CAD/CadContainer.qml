import QtQuick 2.8
import QtQuick.Controls 2.2
import "../"
import JHQML 1.0

Rectangle {
    id:cad_container
    width: 400
    height: 400
    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var spaceColor1: Qt.rgba(22/255, 22/255, 22/255, 0.8)
    property var spaceColor2: Qt.rgba(224/255, 224/255, 224/255, 0.3)

    property int cad_cur_index: 0
    property alias tabBar: tabBar
    property alias swipeView: swipeView

    color: bkColor


    Rectangle
    {
        id: spaceLine1
        x: 20
        y:  1

                height: 1
                width: parent.width - 40
                color: spaceColor1
    }
    Rectangle
    {
        id: spaceLine2
        x: 20
        y:  2

                height: 1
                width: parent.width - 40
                color: spaceColor2
    }

    //导航栏部分
    TabBar {
        id: tabBar
        width: parent.width
        y:10
        height: 25
        background: Rectangle{
            color: bkColor
        }
        function getTabButtonByIndex(index){
            if(index>=0 && index < tabBar.count){
                return tabBar.itemAt(index)
            }
            return null
        }
        Component.onCompleted: {
            var nEnableCreatNewCad = parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))
            if(nEnableCreatNewCad===0){
                tabBar.visible = false
            }
            else{
                tabBar.visible = true
            }

        }

    }

    //滑动界面部分
    SwipeView {

        id: swipeView
        y: parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))===1 ? 28:8
        width: parent.width
        height: parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))===1 ?parent.height-28 : parent.height-8
        clip: true
        currentIndex: tabBar.currentIndex
        interactive: false  //让它不响应左右拖动
//        Component.onCompleted: {
//            var nEnableCreatNewCad = parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))
//            if(nEnableCreatNewCad===0){
//                swipeView.y = 0
//                swipeView.height = parent.height
//            }
//            else{
//                swipeView.y = 20
//                swipeView.height = parent.height  - 20
//            }

//        }

    }

    function add_cad(){
        m_para.cad_creat_index += 1
        m_para.cad_max_num+=1
        Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/CadTabButton.qml").createObject(tabBar, {width: 120, tag: "CAM"+m_para.cad_creat_index,cad_name_text:"cadqml_"+m_para.cad_creat_index}) //, {}
        Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/PageCad2D.qml").createObject(swipeView, {name: "cadqml_"+m_para.cad_creat_index})
        tabBar.setCurrentIndex(m_para.cad_max_num-1)
        cpp_main.send_cmd("ProcessCad2D","Qml##add_cad_name##"+"cadqml_"+m_para.cad_creat_index+"##"+"CAM"+m_para.cad_creat_index )

    }
    function add_cad_with_name(pageName){
        Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/CadTabButton.qml").createObject(tabBar, {width: 120, tag: pageName,cad_name_text:"cadqml_"+m_para.cad_creat_index}) //, {}
        Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/PageCad2D.qml").createObject(swipeView, {name: "cadqml_"+m_para.cad_creat_index})
        tabBar.setCurrentIndex(m_para.cad_max_num-1)
        cpp_main.send_cmd("ProcessCad2D","Qml##add_cad_name##"+"cadqml_"+m_para.cad_creat_index+"##"+pageName )
    }

    function remove_cad(cad_name){
        for(var i=0;i<tabBar.count;i++){
            var button = tabBar.getTabButtonByIndex(i)
            var tname = button.cad_name_text
            if(tname===cad_name){
                tabBar.removeItem(i)
                swipeView.removeItem(i)
                m_para.cad_max_num-=1
                cpp_main.send_cmd("ProcessCad2D","Qml##remove_cad##"+m_para.cur_name_text+"##"+button.tag)
            }
        }


    }

    function get_cad_index(){
        cad_cur_index = tabBar.currentIndex+1;
    }
}
