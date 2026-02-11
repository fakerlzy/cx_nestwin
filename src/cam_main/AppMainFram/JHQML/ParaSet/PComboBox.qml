import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PComboBox"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var tag_width: 0
    property var models: [""]
    property var current_index: 0
    property var value: ""
    property var selIndex: 0
    property alias cbox: cbox
    property var normal_cmd:    "" //指令
    property var en_acitvecmd //标记选择选项时是否执行指令
    signal editTextChange
    Text {
        text: tag.toString()
//        font.pixelSize: 16
        font.pointSize: 12
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: tag_width
        height: parent.height
    }

    ComboBox {
        id: cbox
        x: tag_width+5
        width: parent.width-x
        height: parent.height
        background: Rectangle{color: "#00000000"; border.color:"lightgray"}
//        font.pixelSize: 14
        font.pointSize: 10.5
        font.family:localFont.name
        model: models
        currentIndex: selIndex
        onActivated: {
            if(pid !== -1){
                cpp_para.set_para_by_id(ptype, pid, "value,current_index,models", cbox.currentText+","+cbox.currentIndex+","+models)
                selIndex =cbox.currentIndex
                displayText = models[selIndex]
                editTextChange()
                if(en_acitvecmd===1){
                    exec_cmd(normal_cmd)
                }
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
                        var tindex = models.indexOf(vlist[i])
                        if(cbox.currentIndex!==tindex){
                            cbox.currentIndex = tindex
                            cpp_para.set_para_by_id(ptype, pid, "current_index", tindex)
                        }
                    }
                    else if(plist[i] === "current_index"){
                        if(cbox.currentIndex !== parseInt(vlist[i])){
                            cbox.currentIndex = vlist[i]
                            cpp_para.set_para_by_id(ptype, pid, "value", cbox.currentText)
                        }
                    }
                    else if(plist[i] === "models"){
                        models = vlist[i].split(",")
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
        tag_width = paras[2]
        models = paras[3].split(",")
        value = paras[5]
        current_index = 0
        //查找当前文本是在第几选项
        for(var i=0;i<models.length;i++){
            if(value ===models[i]){
                current_index = paras[4]
                break
            }
        }


        // 初始化控件
        cbox.currentIndex = current_index
    }


    // 执行CMD
    function exec_cmd(cmd) {
        try {
            eval(cmd)
        }
        catch(err){
            console.log(err)
        }
    }

}
