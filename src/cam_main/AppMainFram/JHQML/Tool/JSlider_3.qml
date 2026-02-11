import QtQuick 2.9
import QtQuick.Window 2.2
import QtQuick.Controls 2.5
import QtQuick.Controls.Styles 1.4

Item {
    visible: true
    implicitHeight: 80*dShowRatio_H
    implicitWidth: 120*dShowRatio_W

    property string tag: ""         //参数
    property var tag_width: 100*dShowRatio_Min         //参数
    property var para_name: ""      //配置文件参数名
    property var cur_value: 0       //当前值
    property var max_value: 100     //最大值
    property var min_value: 0     //最小值
    property int decimal: 2         //输入框保留的小数位数
    property var fontsize:18*dShowRatio_Min
    property var valueframsize:24*dShowRatio_Min
    property var disablefresh:0
    property var ctrlColor:"#78b0f3"

    property var default_value:-1
    signal move
    signal moved()


    //记录滑块在进度条中的位置（百分比）
    property double position:processBarDone.width/(processBar.width-sliderRect.width)
    height: 80*dShowRatio_H



    Text {
        id:tname
        x: 5*dShowRatio_W
        y: 10*dShowRatio_H
        width: tag_width
//        font.pixelSize: fontsize
        font.pointSize: fontsize//*0.75
        font.family: localFont.name
        text: tag
    }

    TextField {
        id: textField
        width: 80*dShowRatio_W
        height: valueframsize
        horizontalAlignment: Text.AlignHCenter
        anchors.right: parent.right
        anchors.rightMargin: 5
//        font.pixelSize: fontsize
        font.pointSize: fontsize*0.75
        font.family: localFont.name
        selectByMouse: true
        onEditingFinished: {
            textField.focus = false
            cur_value = text
            sliderRect.x = cur_value/max_value
            if(para_name != ""){
                cpp_para.set_para(para_name, cur_value)
                //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
            }
        }
        visible: false
    }

    //当移动滑块时产生此信号

    //自定义进度条
    Rectangle{
        id: processBar
        width: parent.width
        height: 10*dShowRatio_H
        radius: 2.5*dShowRatio_H
//        anchors.leftMargin: tname.left
        color: "lightgray"
        anchors.left: tname.left
        y:56*dShowRatio_H

        //点击进度条时实现快速快进快退
        MouseArea{
            anchors.fill: parent
            onClicked: {
//                sliderRect.x = mouseX

//                //产生信号
//                move(position)

                sliderRect.x = (mouseX-sliderRect.width*0.5)

                //限制滑块不能超出父控件的边界
                if(sliderRect.x < 0)
                {
                    sliderRect.x = 0
                    //设置已加载部分的颜色
                    processBarDone.width = 0
                }
                else if((sliderRect.x+sliderRect.width) > (processBar.width))
                {
                    sliderRect.x = processBar.width - sliderRect.width
                    processBarDone.width = sliderRect.x
                }
                else{
                    processBarDone.width = sliderRect.x
                }


                cur_value = (max_value*position).toFixed(decimal)
                if(cur_value<min_value){
                    cur_value = min_value
                }
                if(cur_value>max_value){
                    cur_value = max_value
                }

                textField.text = cur_value
                //产生信号
                moved(position)
                if(para_name != ""){
                    cpp_para.set_para(para_name, cur_value)
                    move()
                    //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
                }

            }
        }

        //已加载部分
        Rectangle{
            id: processBarDone
            y:0
            width: 0
            height: parent.height
            radius: parent.radius
            color: ctrlColor
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
        }
        //可滑动的滑块
        Rectangle{
            id: sliderRect
            width: 30*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 15*dShowRatio_H
            color: ctrlColor
            anchors.verticalCenter: parent.verticalCenter
            x: 0


            Rectangle{
                color: "#ffffff"
                anchors.fill: parent
                anchors.margins: 3
                radius: 10*dShowRatio_H

                //实现鼠标点击滑块时的滑动事件
                MouseArea{
                    anchors.fill: parent
                    onMouseXChanged: {
                        sliderRect.x += (mouseX-sliderRect.width*0.5)

                        //限制滑块不能超出父控件的边界
                        if(sliderRect.x < 0)
                        {
                            sliderRect.x = 0
                            //设置已加载部分的颜色
                            processBarDone.width = 0
                        }
                        else if((sliderRect.x+sliderRect.width) > (processBar.width))
                        {
                            sliderRect.x = processBar.width - sliderRect.width
                            processBarDone.width = sliderRect.x
                        }
                        else{
                            processBarDone.width = sliderRect.x
                        }


                        cur_value = (max_value*position).toFixed(decimal)
                        if(cur_value<min_value){
                            cur_value = min_value
                        }
                        if(cur_value>max_value){
                            cur_value = max_value
                        }

                        textField.text = cur_value
                        //产生信号
                        moved(position)
                        if(para_name != ""){
                            cpp_para.set_para(para_name, cur_value)
                            move()
                            //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
                        }
                    }
                }
            }
            Text {
                anchors.fill: parent
//                font.pixelSize: 15
                font.pointSize: 11*dShowRatio_Min
                font.family: localFont.name
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: cur_value
            }

        }

    }

    // 刷新参数
    Component.onCompleted: {
        if(default_value!=-1 && para_name != ""){
            cpp_para.set_para(para_name, default_value)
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
        if(para_name != ""){
            cur_value = cpp_para.try_get_para(para_name,"0")
            //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
        }
        textField.text = cur_value
        var svalue = cur_value/max_value
        processBarDone.width = svalue*(processBar.width-sliderRect.width)
        sliderRect.x = processBarDone.width
        //限制滑块不能超出父控件的边界
        if(sliderRect.x < 0)
        {
            sliderRect.x = 0
            //设置已加载部分的颜色
            processBarDone.width = 0
        }
        else if((sliderRect.x+sliderRect.width) > (processBar.width))
        {
            sliderRect.x = processBar.width - sliderRect.width
            processBarDone.width = sliderRect.x
        }
        else{
            processBarDone.width = sliderRect.x
        }

        processBarDone.width = sliderRect.x
    }

}
