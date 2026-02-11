import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id:keyrect
    //anchors.fill: parent
    //anchors.margins: 5
    width: m_para.keyboard_width
    height: m_para.keyboard_height
    color: "#B0C4DE"
    radius: 10
    property alias getInput: getInput


    ListModel {
        id: btnModel

        ListElement { tag: "1"; cmd: "add" }
        ListElement { tag: "2"; cmd: "add" }
        ListElement { tag: "3"; cmd: "add" }
        ListElement { tag: "4"; cmd: "add" }
        ListElement { tag: "5"; cmd: "add" }
        ListElement { tag: "6"; cmd: "add" }
        ListElement { tag: "7"; cmd: "add" }
        ListElement { tag: "8"; cmd: "add" }
        ListElement { tag: "9"; cmd: "add" }
        ListElement { tag: "."; cmd: "add" }
        ListElement { tag: "0"; cmd: "add" }
        ListElement { tag: "00"; cmd: "add" }
        ListElement { tag: "+"; cmd: "add" }
        ListElement { tag: "-"; cmd: "add" }
        ListElement { tag: qsTr("确定"); cmd: "ok" }
        ListElement { tag: qsTr("清空"); cmd: "clear" }
        ListElement { tag: qsTr("Del"); cmd: "del" }
        ListElement { tag: qsTr("取消"); cmd: "esc" }
    }

    Component {
        id: btnDelegate
        Item {
            width: grid.cellWidth
            height: grid.cellHeight

            Rectangle {
                anchors.fill: parent
                anchors.margins: 5
                radius: 5
            }

            Text {
                id: tag_text
                text: tag
                clip: true
                anchors.fill: parent
                //height: 30
                font.pixelSize: 40
                font.bold: true
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
            }

            MouseArea {
                anchors.fill: parent
                onPressed: {
                    tag_text.color = "blue"
                    //tag_text.scale = 1.5
                    tag_text.font.pixelSize=60
                    tag_text.horizontalAlignment = Text.AlignLeft
                }
                onReleased: {
                    tag_text.color = "black"
                    tag_text.font.pixelSize=40
                    //tag_text.scale = 1.0
                    tag_text.horizontalAlignment = Text.AlignHCenter
                }
                onClicked: exec_cmd(tag, cmd)
            }
        }
    }

    Text {
        id: nameInput
        text: m_para.targetName
        width: 200
        anchors.left: grid.left
        anchors.top: getInput.top
        anchors.bottom: getInput.bottom
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 30
        font.bold: false
    }
    TextField{
        id:getInput
        anchors.top: parent.top
        anchors.topMargin: 5
        height: 50
        anchors.left:nameInput.right
        anchors.leftMargin: 5
        anchors.right: grid.right
        anchors.rightMargin: 10
        font.pixelSize: 20
        selectByMouse: true

        echoMode: m_para.targetIsPasswd?TextField.Password:TextField.Normal
        text:(m_para.targetInput!=="")? m_para.targetInput.text:""

    }

    GridView {
        id: grid
        anchors.fill: parent
        anchors.margins: 5
        anchors.topMargin: 60
        cellWidth: (keyrect.width-10)/3
        cellHeight: (keyrect.height-60)/6

        model: btnModel
        delegate: btnDelegate
    }


    // 功能函数
    function exec_cmd(tag, cmd){
        // 如果为空，直接返回不操作
        if(m_para.targetInput === ""){
            return;
        }
        // 执行指令
        if(cmd === "add"){  //需要增加一个字符
            //m_para.targetInput.insert(m_para.targetInput.cursorPosition, tag)
            if(getInput.selectionEnd-getInput.selectionStart>0){
                getInput.remove(getInput.selectionStart, getInput.selectionEnd)
                getInput.select(0,0)
            }

            getInput.insert(getInput.cursorPosition, tag)
        }
        else if(cmd === "del"){ //需要删除一个字符
            //m_para.targetInput.remove(m_para.targetInput.cursorPosition - 1, m_para.targetInput.cursorPosition);
            if(getInput.selectionEnd-getInput.selectionStart>1){
                getInput.remove(getInput.selectionStart, getInput.selectionEnd)
                getInput.select(0,0)
            }
            else{
                getInput.remove(getInput.cursorPosition - 1, getInput.cursorPosition)
            }

        }
        else if(cmd==="clear"){
            //m_para.targetInput.clear()
            getInput.clear()
        }

        else if(cmd==="ok"){
            var newtext = getInput.text
            m_para.targetInput.text = newtext
            m_para.close_keyboard()
            focus=true
            m_para.targetInput.focus = false
        }
        else if(cmd==="esc"){
            m_para.close_keyboard()
            focus=true
            m_para.targetInput.focus = false

        }
    }
}


/*******************
在左移按钮下MouseArea的onClicked函数中添加：
textInput.cursorPosition = textInput.cursorPosition - 1;

在右移按钮下MouseArea的onClicked函数中添加：
textInput.cursorPosition = textInput.cursorPosition + 1;

在Del按钮下MouseArea的onClicked函数中添加：
textInput.remove(textInput.cursorPosition - 1, textInput.cursorPosition);

在数字键按钮下MouseArea的onClicked函数中添加：
textInput.insert(freqTextInput.cursorPosition, "2");


***************/
