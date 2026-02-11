import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    implicitWidth: 120*dShowRatio_W
    implicitHeight: 30*dShowRatio_H

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var  curstd:"0"
    property var  tag_color:"black"
    property var  tag_size:12
    property alias check_box: check_box

    signal click(bool checked)

    CheckBox {
        id: check_box
        width: parent.width
        height: parent.height
        text: tag

//        font.pixelSize: 16
        font.pointSize: tag_size
        font.family: localFont.name
        indicator: Rectangle{
            width: check_box.height
            height: check_box.height
            x: check_box.x
            y:check_box.y
            border.color: check_box.down ? "#dark":"#gray"
            Rectangle{
                anchors.fill: parent
                anchors.margins: 5*dShowRatio_Min
                color: check_box.down? "#dark" : "#gray"
                visible: check_box.checked
            }
        }

        contentItem: Text{
            id:tckText
            font: check_box.font
            opacity: enabled?1.0:0.3
            color: tag_color
            text: tag
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            leftPadding: check_box.indicator.width+check_box.spacing
        }
        onClicked: {
            check_box.forceActiveFocus() // 让输入框失去焦点
            if(para_name != ""){
                if(checked){
                    curstd = "1"
                }else{
                    curstd ="0"
                }

                cpp_para.set_para(para_name, curstd)
            }
//240603            curstd = checked
            click(checked)
        }
        onCheckedChanged: {
            if(para_name != ""){
                if(checked){
                    curstd = "1"
                }else{
                    curstd ="0"
                }
                cpp_para.set_para(para_name, curstd)
                if(para_name==="m_bUseJogStep"){
                    cpp_tool.send_cmd("GtsGlueMotion","updataParam")
                }
            }
        }

        Component.onCompleted: {
            if(para_name != ""){
                 curstd = cpp_para.try_get_para(para_name,"0")
                if(curstd===1 ||curstd==="1"){
                    check_box.checked = true
                }else
                {
                    check_box.checked = false
                }
            }
        }
    }

    // 绑定更新参数的信号
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                var tvalue = cpp_para.try_get_para(para_name,"0")
                check_box.checked = tvalue==="1"
            }
        }
    }

    function set_check(tcheck)
    {
        check_box.checked = tcheck
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
