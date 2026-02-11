import QtQuick 2.0

Rectangle {
    id: rect
    y: m_para.toolBar_height
    implicitWidth: 80*dShowRatio_Min
    implicitHeight: 30*dShowRatio_Min
    border.color: "lightgray"
    border.width: 1
    color: "#000000"
    visible: true


    property var tshow: 1
    property string component_src: "" //记录控件路径，同时用于防止控件多次弹出
    property var    input_para        //传入的参数
    property var    tcoorX:20*dShowRatio_Min         //左上角坐标X
    property var    tcoorY:40*dShowRatio_Min         //左上角坐标Y
    property var    nType:0
    property var    customerType:"系统厂家"      //0.系统厂家 1.设备厂 2.经销商 3.终端用户
    property var    parentDir:""  //上级菜单
    property bool   sys_visiable:false
    property bool   fac_visiable:false
    property bool   bus_visiable:false
    property bool   terminal_visiable:false

//    onFocusChanged: {
//        if(!focus){
//            rect.visible = false
//        }
//    }

//    function show(){
//        rect.focus = true
//        rect.visible = true
//    }
}
