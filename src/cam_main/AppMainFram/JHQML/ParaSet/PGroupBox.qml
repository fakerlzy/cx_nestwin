import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PGroupBox"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var radius: 5

    Text {
        id: title
//        font.pixelSize: 14
        font.pointSize: 10.5
        verticalAlignment: Text.AlignBottom
        text:  tag
    }

    Rectangle {
        id: box
        y: 16
        width: parent.width
        height: parent.height-y
        border.width: 1
        border.color: "gray"
        radius: root.radius
    }

    Connections {
        target: cpp_para
        function onPara_changed(ttype, tid, plist, vlist){
            if(pid===tid && ptype===ttype){
                var count = plist.length
                for(var i=0; i<count; i++){
                    root[plist[i]] = vlist[i]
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
        radius = paras[2]
    }
}
