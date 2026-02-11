import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PCheckBox"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var value: false

    CheckBox {
        id: checkBox
        height: parent.height
        anchors.right: parent.right
//        font.pixelSize: 14
        font.pointSize: 10.5
        text: tag
        checked: value

        onClicked: {
            if(pid !== -1){
                cpp_para.set_para_by_id(ptype, pid, "value", checked?"1":"0")
            }
        }
    }

    Connections {
        target: cpp_para
        onPara_changed:{//(ttype, tid, plist, vlist){
            if(pid===tid && ptype===ttype){
                var count = plist.length
                for(var i=0; i<count; i++){
                    if(plist[i] === "value"){
                        value = vlist[i]==="1"
                    }
                    else {
                        root[plist[i]] = vlist[i]
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        if(pid === -1)
            return;
        // 获取参数
        var paras = cpp_para.get_para_by_id(ptype, pid)
        // 设置参数
        tag = paras[1]
        value = paras[2]==="1"
    }
}
