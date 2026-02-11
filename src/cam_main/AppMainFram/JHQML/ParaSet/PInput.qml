import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PInput"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var tag_width: 0
    property var tag_suffix: ""
    property var value: ""

    property bool isEditing: false

    signal edit_finished
    Text { //左侧文字
        id: l_tag
        text: tag
//        font.pixelSize: 14
        font.pointSize: 10.5
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: tag_width
        height: parent.height
    }

    Text { //右侧文字
        id: r_tag
        text: tag_suffix
//        font.pixelSize: 14
        font.pointSize: 10.5
        verticalAlignment: Text.AlignVCenter
        //horizontalAlignment: Text.AlignRight
        height: parent.height
        anchors.right: root.right
    }

    TextField { //中间文本
        id: input
        x: tag_width+5
        width: parent.width-x-r_tag.width-5
        height: parent.height
//        font.pixelSize: 14
        font.pointSize: 10.5
        horizontalAlignment: Text.AlignHCenter
        selectByMouse: true
        text: value

        onFocusChanged: {
            if(focus){
                isEditing = true
                m_para.targetInput = input    //设置输入对象
                m_para.isShowKeyBoard = true  //显示输入键盘
            }
            else {
                isEditing = false
                if(m_para.targetInput === input){
                    m_para.targetInput = ""       //设置输入对象
                    m_para.isShowKeyBoard = false //关闭输入键盘
                }
            }
        }

        onEditingFinished: {
            input.focus = false
            edit_finished()
        }

        onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，
            if(pid!==-1 && isEditing){
                cpp_para.set_para_by_id(ptype, pid, "value", input.text)
            }
        }
    }

    Connections {
        target: cpp_para
        onPara_changed:{//(ttype, tid, plist, vlist){
            if(pid===tid && isEditing===false && ptype===ttype){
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
        tag = tag==="" ? paras[1] : tag
        tag_width = paras[2]
        tag_suffix = paras[3]
        value = paras[4]
    }
}
