import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id: rect
    width: parent.width
     //height: m_para.toolBar_height
    height: 30*dShowRatio_H
    color: "#FFFFFF"
    property string tag: qsTr("Item")
    property string tag2: ""
    property int    tag2_x: 80*dShowRatio_W
    property var    icon_src:""
    property var    subDir: "" //自己的二级菜单 如果不为空说明有二级菜单
    property var    parentDir: "" //上一级菜单
    property var    item_allSubDir:[]         //所有二级菜单
    property var    item_dirNum:0         //二级菜单数量
    property var    parentX:0         //上级菜单的左上角坐标X
    property var    parentY:0         //上级菜单的左上角坐标Y

    signal click
    Image {
        id:mima
        x: 5*dShowRatio_W
        y: 15*dShowRatio_H
        width: 15*dShowRatio_W
        height: 15*dShowRatio_H
        source: icon_src
        visible: false
    }
    Text {
        x: 25*dShowRatio_W
        //y: 15
        anchors.verticalCenter: parent.verticalCenter
        text: tag
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
    }

    Text {
        x: tag2_x
        //y: 15
        anchors.verticalCenter: parent.verticalCenter
        text: tag2
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
    }

    Rectangle {
        x: 5*dShowRatio_W
        y: parent.height-1
        width: parent.width-10
        height: 1
        color: "lightgray"
    }

    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        hoverEnabled : true
        onEntered: {
            rect.color = "lightcyan"
            closeAllsubDir()
            if(subDir!==""){
                showpart(subDir,m_front,
                         {
                             "tcoorX": parentX+rect.x+rect.width,
                             "tcoorY": parentY+rect.y,
                             parentDir
                         }
                         )
            }
        }
        onExited: {
            rect.color = "white"
        }
        onClicked: {
            click()
            mouse.accepted = true
        }
    }

    //关闭所有二级菜单
    function closeAllsubDir(){
        for(var i=0;i<item_dirNum;i++){
            checkclose(item_allSubDir[i],m_front)
        }
    }

    function showpart(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
        // 创建对象
        var input_para = arguments[2] ? arguments[2] : {};
        Qt.createComponent(qml).createObject(frame, {"component_src": qml, "input_para": input_para})
    }
    function checkclose(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
    }

}
