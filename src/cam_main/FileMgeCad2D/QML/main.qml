import QtQuick 2.9
import QtQuick.Window 2.2
import QtQuick.Controls 2.2
import JHQML 1.0
import "Module" as Module

Window{
    width: 1024
    height: 600
    visible: true

    property alias m_para:   m_para     //全局配置参数
    property alias m_root:   m_root     //根界面
    property alias m_debug:  m_debug    //调试界面
    property alias m_front:  m_front    //弹窗界面
    property alias m_dialog: m_dialog   //对话框界面
    property double  dShowRatio_W: 1.0  //不同分辨率下的 调整qml控件显示比例
    property double  dShowRatio_H: 1.0
    property double  dShowRatio_Min: 1.0
    property double  dShowRatio_Max: 1.0

    Component.onCompleted: {
//        showMaximized() //最大化显示
        show_qml("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml", m_root)
    }



    //添加外部字体
    FontLoader {
        id: localFont
        source: "qrc:/FileMgeCad2D/Fonts/SourceHanSansCN-Regular.ttf"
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
        z: 100

        Loader {
            id: msgBoxLoader
            anchors.fill: parent
            source: "qrc:/MaxLaserCam/Module/QmlMessageBox.qml"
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

//Window {
//    property alias m_para:   m_para     //全局配置参数
//    property alias m_root:   m_root     //根界面
//    property alias m_debug:  m_debug    //调试界面
//    property alias m_front:  m_front    //弹窗界面
//    property alias m_dialog: m_dialog   //对话框界面

//    width:  m_para.software_width
//    height: m_para.software_height
//    title:  m_para.software_title
//    visible: true

//    // 定时器，用于软件完全启动后的操作
//    Timer {
//        id: timer
//        interval: 1
//        repeat: false
//        onTriggered: {
//            //启动时需要显示的qml
//            //show_qml(m_para.qml_src, m_root)
//            timer.stop()
//        }
//    }

//    // 参数配置，可实现各个模块间的协同
//    Module.Parameter {
//        id: m_para
//    }

//    // 用于显示后续的界面的占位窗口
//    Item {
//        id: m_root
//        anchors.fill: parent
//    }

//    // 调试窗口模块
//    Module.DebugWindow {
//        id: m_debug
//    }

//    // 弹出可追加的对话框
//    Item {
//        id: m_front
//        anchors.fill: parent
//        z: 10
//    }

//    // 弹出临时对话框，可被替代
//    Item {
//        id: m_dialog
//        anchors.fill: parent
//        z: 20
//    }


//    //@disable-check M16
//    onClosing: function(closeevent){
//        //CloseEvent的accepted设置为false就能忽略关闭软件事件
//        closeevent.accepted = false
//        Qt.quit()
//        //显示退出软件的提示弹窗
//        //show_qml("qrc:/StandardQml/Middleware/CloseDialog.qml", m_dialog)
//    }

//    // 程序就绪后执行初始化代码
//    Component.onCompleted: {
//        if(m_para.isShowMax){
//            //showMaximized() //最大化显示
//        }
//        //timer.start()
//    }


//    // 功能函数部分
//    function clear_childs(frame){    //清空某个控件里面的所有对象
//        var childs = frame.children

//        for(var i in childs){
//            childs[i].destroy()
//        }
//    }

//    function show_qml(qml, frame){  //在某个控件里面显示一个QML控件
//        // 销毁对象
//        clear_childs(frame)
//        // 创建对象
//        Qt.createComponent(qml).createObject(frame)
//    }

//    function add_qml(qml, frame, paravalue){  //在某个控件里面添加一个QML控件
//        // 查询是否存在重复
//        var childs = frame.children
//        for(var i in childs){
//            if(childs[i].component_src === qml){
//                return
//            }
//        }
//        // 创建对象
//        var input_para = arguments[2] ? arguments[2] : {};
//        Qt.createComponent(qml).createObject(frame, {"component_src": qml, "input_para": input_para})
//    }

//    function delete_qml(qml, frame){  //在某个控件里面删除一个QML控件
//        // 查询是否存在重复
//        var childs = frame.children
//        for(var i in childs){
//            if(childs[i].component_src === qml){
//                childs[i].destroy()
//            }
//        }
//    }
//}







