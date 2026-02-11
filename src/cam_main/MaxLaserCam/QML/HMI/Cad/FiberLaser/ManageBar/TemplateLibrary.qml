import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


Rectangle {
    id: layer_root

    property bool isCtrlKey: false
    property bool isShiftKey: false


    property var colorR: 75
    property var colorG: 75
    property var colorB: 75
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    color:bkColor

    MouseArea {
        id:mouseArea
        anchors.fill: parent
        hoverEnabled: true
        onEntered: layer_root.forceActiveFocus()
        onReleased: layer_root.focus = false
        onWheel: {
            if (wheel.angleDelta.y > 0) {
                vbar.decrease();
            }
            else {
                vbar.increase();
            }
        }
    }

    focus: true
    Keys.enabled: true
    Keys.onPressed: {
        if(event.modifiers === Qt.ControlModifier){
            isCtrlKey = true
        }
        else if(event.modifiers === Qt.ShiftModifier){
            isShiftKey = true
        }
        event.accepted = true
    }
    Keys.onReleased: {
        if(event.key === Qt.Key_Control){
            isCtrlKey = false
        }
        else if(event.key === Qt.Key_Shift){
            isShiftKey = false
        }
        event.accepted = true
    }

    ListView {
        id: list_view
        anchors.fill: parent
        anchors.leftMargin: 5
        focus: true
        clip: true
        model: m_para.template_items
        delegate: TemplateDelegate{ }
        highlightMoveDuration: 0

        ScrollIndicator.vertical: ScrollIndicator {
            hoverEnabled: true
            orientation: Qt.Vertical
          active: true
          width: 20
        }
        ScrollBar {
            id: vbar
            hoverEnabled: true
            active: true
            orientation: Qt.Vertical
            size: list_view.height// / (m_para.layer_items.lenght)
            width: 15
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            Component.onCompleted: {
                position = 0
            }
        }

    }

    function select_null(){
        for(var i=0; i<m_para.template_items.count; i++) {
            m_para.template_items.get(i)["bSelect"] = false

        }
        cpp_tool.send_cmd("ProcessCad2D","Qml##vision##set_template_select_null")

    }
    function select_all(){
        for(var i=0; i<m_para.template_items.count; i++) {
            m_para.template_items.get(i)["bSelect"] = true

        }
        cpp_tool.send_cmd("ProcessCad2D","Qml##vision##set_template_select_all")
    }
    function select_reverse(){
        for(var i=0; i<m_para.template_items.count; i++) {
            if(m_para.template_items.get(i)["bSelect"]){
                m_para.template_items.get(i)["bSelect"] = false
            }
            else{
                m_para.template_items.get(i)["bSelect"]=true
            }

        }
        cpp_tool.send_cmd("ProcessCad2D","Qml##vision##set_template_select_reverse")
    }

    function show_select(){

    }

    Connections{
        target: cpp_signal
        onPart_sel_all:{
            select_all()
        }
        onPart_sel_null:{
            select_null()
        }
        onPart_sel_reverse:{
            select_reverse()
        }
    }
}

