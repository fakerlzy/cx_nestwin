import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    implicitHeight: 50*dShowRatio_H
    implicitWidth: 200*dShowRatio_W

    property string tag: ""         //参数
    property var para_name: ""      //配置文件参数名
    property var cur_value: ""       //当前值
    property var max_value: 100     //最大值
    property var min_value: 0     //最小值
    property var offset_value: 0     //数值以0为基准偏移
    property int decimal: 2         //输入框保留的小数位数
    property var fontsize:14*dShowRatio_Min
    property var valueframsize:30*dShowRatio_H
    property var disablefresh:0

    property var default_value:-1
    signal move

    Text {
        x: 5*dShowRatio_W
        y: 5*dShowRatio_H
//        font.pixelSize: fontsize
        font.pointSize: 10.5*dShowRatio_Min
        font.family: localFont.name
        text: tag
    }

    TextField {
        id: textField
        width: 80*dShowRatio_W
        height: valueframsize
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        anchors.right: parent.right
        anchors.rightMargin: 5
//        font.pixelSize: fontsize
        font.pointSize: 10*dShowRatio_Min
        font.family: localFont.name
        selectByMouse: true
        onEditingFinished: {
            if(text===""||text==="nan"){
                text="0"
            }
            textField.focus = false
            if(decimal>0){
                cur_value =  (parseFloat(text)+parseFloat(offset_value*(-1))).toFixed(decimal)
            }else{
                cur_value =  parseInt(text)+parseInt(offset_value*(-1))
            }
            if(cur_value<0)
                cur_value*=-1
            slider.value = cur_value/max_value
            var dest_value=0
            if(para_name != ""){
                if(decimal>0){
                   dest_value = (parseFloat(cur_value)+parseFloat(offset_value)).toFixed(decimal)
                }else{
                   dest_value = parseInt(cur_value)+parseInt(offset_value)
                }
                cpp_para.set_para(para_name, dest_value)

                //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
            }
            textField.text=dest_value
        }
        onFocusChanged: {
            if(focus&&m_para.enableShowMoveKeyBoard){

                m_para.targetInput = textField    //设置输入对象
                m_para.isShowMoveKeyBoard = true  //显示输入键盘
                m_para.open_keyboard()//显示输入键盘
                m_para.targetName = tag
            }
        }
    }

    Slider {
        id: slider
        width: parent.width
        height: 18*dShowRatio_H

//
        anchors.bottom: parent.bottom
        value: 0.5
        onMoved: {
            cur_value = (max_value*value).toFixed(decimal)
            if(cur_value<min_value){
                cur_value = min_value
            }
            value = cur_value/max_value
            var dest_value=0
            if(decimal>0){
                textField.text = (parseFloat(cur_value) + parseFloat(offset_value)).toFixed(decimal)
                dest_value = parseFloat(cur_value)+parseFloat(offset_value)
            }else{
                textField.text = parseInt(cur_value) + parseInt(offset_value)
                dest_value = parseInt(cur_value)+parseInt(offset_value)
            }
            if(para_name != ""){
                var setvalue = dest_value.toString()
                cpp_para.set_para(para_name, setvalue)
                move()
                //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
            }
        }


    }

    // 刷新参数
    Component.onCompleted: {
        if(default_value!=-1 && para_name != ""){
            var dest_value = parseInt(default_value)+parseInt(offset_value)
            cpp_para.set_para(para_name, dest_value)
        }
        fresh_data()
    }
    Connections {
        target: cpp_signal
        onQml_fresh_parameter: {
            if(disablefresh===0){//禁止刷新被关闭才会执行刷新
                fresh_data()
            }
        }
    }

    // 刷新参数功能函数
    function fresh_data(){
        var src_value=0
        if(para_name != ""){
            src_value = cpp_para.try_get_para(para_name,"0")
            if(decimal>0){
                cur_value = (parseFloat(src_value)-parseFloat(offset_value)).toFixed(decimal)
            }else{
               cur_value = parseInt(src_value)-parseInt(offset_value)
            }

            //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
        }

        if(decimal>0){
            src_value = parseFloat(src_value).toFixed(decimal)
        }
        textField.text = src_value
        slider.value = cur_value/max_value
    }
}
