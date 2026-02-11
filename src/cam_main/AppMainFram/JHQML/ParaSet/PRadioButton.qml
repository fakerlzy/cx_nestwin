import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PRadioButton"
    property var pid: -1

    // 个性属性
    property var cell_width:  65
    property var cell_height: 30
    property var models: []
    property var value: ""


    Component {
        id: radioDelegate
        RadioButton {
            width: grid.cellWidth
            height: grid.cellHeight
            text: models[index]
            checked: grid.currentIndex == index
            indicator: Rectangle {
                height: parent.height*0.5
                width:  height
                radius: height*0.5
                x: radius
                border.width: 1
                anchors.verticalCenter: parent.verticalCenter
                color: parent.checked ? "#9AC6FF":"#00000000"
            }
//            font.pixelSize: 14
            font.pointSize: 10.5
            onClicked: {
                if(pid!==-1 && value!==text){
                    cpp_para.set_para_by_id(ptype, pid, "value", text)
                }
                value = text
            }
        }
    }

    GridView {
        id: grid
        width: parent.width
        height: parent.height
        cellWidth: cell_width
        cellHeight: cell_height
        delegate: radioDelegate
        model: models
    }

    Connections {
        target: cpp_para
        onPara_changed: { //(ttype, tid, plist, vlist)
            if(pid===tid && ptype===ttype){
                var count = plist.length
                for(var i=0; i<count; i++){
                    if(plist[i] === "models"){
                        models = vlist[i].split(",")
                    }
                    else {
                        root[plist[i]] = vlist[i]
                    }
                }
            }
            // 刷新界面
            update_ui()
        }
    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        if(pid === -1)
            return;
        // 获取参数
        var paras = cpp_para.get_para_by_id(ptype, pid)
        // 设置参数
        cell_width   = paras[1]
        cell_height  = paras[2]
        models       = paras[3].split(",")
        value = paras[4]
        // 初始化控件
        update_ui()
    }

    function update_ui(){
        var index = models.indexOf(value)
        if(index!==-1){
            grid.currentIndex = index
            //grid.itemAtIndex(index).checked = true
            //grid.children[index].checked = true
        }

    }

}
