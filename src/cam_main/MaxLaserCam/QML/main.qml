import QtQuick 2.9
import QtQuick.Window 2.2
import QtQuick.Controls 2.2
import JHQML 1.0
import "Module" as Module

Window{
    width: 1376
    height: 809
    visible: true
    //flags: Qt.FramelessWindowHint

    property alias m_para:   m_para     //全局配置参数
    property alias m_root:   m_root     //根界面
    property alias m_debug:  m_debug    //调试界面
    property alias m_front:  m_front    //弹窗界面
    property alias m_dialog: m_dialog   //对话框界面
    property double  dShowRatio_W: 1.0  //不同分辨率下的 调整qml控件显示比例
    property double  dShowRatio_H: 1.0
    property double  dShowRatio_Min: 1.0
    property double  dShowRatio_Max: 1.0
    title:  m_para.software_title

     Component.onCompleted: {
//        showMaximized() //最大化显示
        timer.start()
    }

    Timer {
        id: timer
        interval: 1
        onTriggered: {

//            show_qml("qrc:/ProcessCad2D/Module/MainFrame.qml", m_root)
            show_qml("qrc:/MaxLaserCam/HMI/Cad/Interface/CadInterface.qml", m_root)
            timer.stop()
        }
    }

    //添加外部字体
    FontLoader {
        id: localFont
//        source: "qrc:/ProcessCad2D/Fonts/SourceHanSansCN-Regular.ttf"
        source: "qrc:/MaxLaserCam/Fonts/SourceHanSansCN-Regular.ttf"
    }


    // 参数配置，可实现各个模块间的协同
    Module.Parameter {
        id: m_para

    }


    // 调试窗口模块
    Module.DebugWindow {
        id: m_debug
    }

    Item {
        id: m_root
        anchors.fill: parent
    }
    // 弹出可追加的对话框
    Item {
        id: m_front
        anchors.fill: parent
        z: 10
    }

    // 弹出临时对话框，可被替代
    Item {
        id: m_dialog
        anchors.fill: parent
        z: 20
    }

    // QML 消息框（避免与原生对话框抢焦点）
    Item {
        id: m_msgBoxContainer
        anchors.fill: parent
        z: 50

        Module.QmlMessageBox {
            id: m_msgBox
        }
    }

    // 键盘显示
    Module.KeyBoard {
        id: keyBoard
        anchors.centerIn: parent
        z: 30
        width: m_para.keyboard_width
        height: m_para.keyboard_height
        visible: m_para.isShowKeyBoard&&m_para.enableShowKeyBoard
        onVisibleChanged: {
            getInput.selectAll()//弹出时全选当前文本
        }
    }


    // 锁屏界面
    Rectangle {
        id: lock_page
        z: 30
        anchors.fill: parent
        visible: false
        color: "#55000000"
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }

        Text {
            id: lock_tag
            text: qsTr("当前屏幕已锁定")
            font.pixelSize: 60
            anchors.centerIn: parent
            color: "white"
        }

        Rectangle {
            width: 120*dShowRatio_W
            height: 60*dShowRatio_H
            radius: 5*dShowRatio_Min
            color: "#99c5ff"
            anchors.top: lock_tag.bottom
            anchors.topMargin: 10*dShowRatio_H
            anchors.horizontalCenter: parent.horizontalCenter
            Text {
                anchors.centerIn: parent
                text: qsTr("解锁")
                font.pixelSize: 24*dShowRatio_Min
            }
            MouseArea {
                anchors.fill: parent
                //onClicked: lock_page.visible=false
            }
        }
    }
    Connections {
        target: cpp_signal

        onUpdate_date_lock:{
            if(nLock===1){
                //lock_page.visible = true
                Qt.createComponent("qrc:/MaxLaserCam/Module/ProgressBar.qml").createObject(m_front);//

            }

        }

        // 新增：只遮挡按钮区域的蒙版
        onUpdate_button_lock:{
            console.log("收到 update_button_lock 信号, nLock =", nLock);
            if(nLock===1){
                console.log("开始创建 ButtonLockMask 组件");
                var component = Qt.createComponent("qrc:/MaxLaserCam/Module/ButtonLockMask.qml");
                if (component.status === Component.Ready) {
                    var obj = component.createObject(m_front);
                    if (obj === null) {
                        console.error("ButtonLockMask 创建失败！");
                    } else {
                        console.log("ButtonLockMask 创建成功");
                    }
                } else if (component.status === Component.Error) {
                    console.error("ButtonLockMask 组件加载错误:", component.errorString());
                }
            }
        }
    }
    //@disable-check M16
    onClosing: function(closeevent){
        //CloseEvent的accepted设置为false就能忽略关闭软件事件
        closeevent.accepted = false
        Qt.quit()
        //显示退出软件的提示弹窗
        //show_qml("qrc:/StandardQml/Middleware/CloseDialog.qml", m_dialog)
    }
    // 功能函数部分
    function clear_childs(frame){    //清空某个控件里面的所有对象
        var childs = frame.children

        for(var i in childs){
            childs[i].destroy()
        }
    }

    function show_qml(qml, frame){  //在某个控件里面显示一个QML控件
        // 销毁对象
        clear_childs(frame)
        // 创建对象
        Qt.createComponent(qml).createObject(frame)
    }

    function add_qml(qml, frame, paravalue){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                return
            }
        }
        // 创建对象
        var input_para = arguments[2] ? arguments[2] : {};
        Qt.createComponent(qml).createObject(frame, {"component_src": qml, "input_para": input_para})
    }

    function delete_qml(qml, frame){  //在某个控件里面删除一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
            }
        }
    }
}






