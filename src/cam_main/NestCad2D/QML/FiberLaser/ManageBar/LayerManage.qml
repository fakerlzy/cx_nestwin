import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


Rectangle {
    id: layer_root
    property var colorR: 75
    property var colorG: 75
    property var colorB: 75
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    property bool isCtrlKey: false
    property bool isShiftKey: false
    color: bkColor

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

//    JTabBar {
//        id: tabBar
//        JTabSubButton {
//            width: 67
//            btn_text: qsTr("全部")
//        }
//        JTabSubButton {
//            x: 67
//            width: 67
//            btn_text: qsTr("切割")
//        }
//        JTabSubButton {
//            x: 134
//            width: 66
//            btn_text: qsTr("雕刻")
//        }
//    }

    ListView {
        id: list_view
        anchors.fill: parent
        anchors.leftMargin: 5
        focus: true
        clip: true
        model: m_para.layer_items
        delegate: LayerDelegate{ }
        highlightMoveDuration: 0

        ScrollIndicator.vertical: ScrollIndicator {
            hoverEnabled: true
            orientation: Qt.Vertical
          active: true
          width: 20*dShowRatio_W
        }

//        MouseArea{
//            anchors.fill: parent
//            onWheel: {
//                if (wheel.angleDelta.y > 0) {
//                    vbar.decrease();
//                }
//                else {
//                    vbar.increase();
//                }
//            }

//        }
        ScrollBar {
            id: vbar
            hoverEnabled: true
            active: true
            orientation: Qt.Vertical
            size: list_view.height// / (m_para.layer_items.lenght)
            width: 15*dShowRatio_W
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            Component.onCompleted: {
                position = 0
            }
        }

    }

    function unselect_all(){
        for(var i=0; i<m_para.layer_items.count; i++) {
            m_para.layer_items.get(i)["isSelect"] = false
        }
    }

    function show_select(){
        var arr = new Array();
        for(var i=0; i<m_para.layer_items.count; i++) {
            if(m_para.layer_items.get(i)["isSelect"]){
                arr.push(i)
            }
        }
        //cad_tool.layer_select_by_qml(arr)
    }

    Connections {
        target: cpp_signal
        onLayer_clearall_select:{
            unselect_all()
        }

    }
}

