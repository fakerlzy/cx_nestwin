import QtQuick 2.9
import QtQuick.Window 2.2
import QtQuick.Controls 2.5
import QtQuick.Controls.Styles 1.4

Item {
    visible: true
    implicitHeight: 80*dShowRatio_H
    implicitWidth: 100*dShowRatio_W
//    anchors.right: parent.right
//    anchors.rightMargin: 10
//    anchors.left: parent.left
//    anchors.leftMargin: 10
//    anchors.top: parent.top

    property string tag: ""         //参数
    property var para_name: ""      //配置文件参数名
    property var cur_value: 0       //当前值
    property var max_value: 100     //最大值
    property var min_value: 0     //最小值
    property int decimal: 2         //输入框保留的小数位数
    property var fontsize: 14*dShowRatio_Min
    property var valueframsize:30*dShowRatio_H
    property var disablefresh:0

    property var sel_layer_color:"gray"
    property var sel_layer_index:0
    property var tech_name:""

    property var default_value:-1
    property var m_nUseLayerSelfParam :""
    signal move
    signal moved()


    //记录滑块在进度条中的位置（百分比）
    property double position:processBarDone.width/(processBar.width-sliderRect.width)


    Text {
        x: 5*dShowRatio_W
        y: 5*dShowRatio_H
//        font.pixelSize: fontsize
        font.pointSize: fontsize*0.75
        font.family: localFont.name
        text: tag
    }

    TextField {
        id: textField
        width: 80*dShowRatio_W
        height: valueframsize
        horizontalAlignment: Text.AlignHCenter
        anchors.right: parent.right
        anchors.rightMargin: 5*dShowRatio_W
//        font.pixelSize: fontsize
        font.pointSize: fontsize*0.75
        font.family: localFont.name
        selectByMouse: true
        onEditingFinished: {
            textField.focus = false
            cur_value = parseFloat(text)
            sliderRect.x = (cur_value/max_value)*(processBar.width-sliderRect.width)
            processBarDone.width = sliderRect.x
            if(para_name != ""){
                cpp_para.set_para(para_name, cur_value)
                //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                var Configpath = param_mge.get_config_path()
                var path=""
                if(m_nUseLayerSelfParam==="0"){
                    path= Configpath+"TechLibrary/"+packname
                    param_mge.set_path_para(path,materialname,tech_name+".ini",para_name,cur_value);

                }
                else{
                    path = Configpath+"TechLibrary/"+packname+"/"+materialname
                    param_mge.set_path_para(path,tech_name, sel_layer_index+".ini", para_name,cur_value) //进行参数永久化存储
                }
            }
        }
    }

    //当移动滑块时产生此信号

    //自定义进度条
    Rectangle{
        id: processBar
        width: parent.width
        height: 6*dShowRatio_H
        radius: 2.5*dShowRatio_H
        color: "lightgray"
        anchors.centerIn: parent
        anchors.bottom: parent.bottom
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
                    var packname = param_mge.get_local_para("m_strPackName")
                    var materialname = param_mge.get_local_para("m_strMaterialName")
                    var  Configpath= param_mge.get_config_path()
                    if(m_nUseLayerSelfParam==="0"){
                        var path = Configpath+"TechLibrary/"+packname
                        param_mge.set_path_para(path,materialname,tech_name+".ini",para_name,cur_value);

                    }
                    else{
                        //cur_value = cpp_para.try_get_para(para_name,"0")
                        sel_layer_color = cpp_para.try_get_para("m_strSelColor","gray")
                        sel_layer_index = cpp_para.try_get_para("m_strSelLayerIndex","gray")
                        //sel_layer_color = "lightgray"
                        //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)

                        var path1 = Configpath+"TechLibrary/"+packname+"/"+materialname
                        param_mge.set_path_para(path1,tech_name, sel_layer_index+".ini", para_name,cur_value) //进行参数永久化存储
                    }

                    move()
                    //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)
                }

            }
        }

        //已加载部分
        Rectangle{
            id: processBarDone
            width: 0
            height: parent.height
            radius: parent.radius
            color: "#78b0f3"
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
        }
        //可滑动的滑块
        Rectangle{
            id: sliderRect
            width: 26*dShowRatio_W
            height: 26*dShowRatio_H
            radius: 13*dShowRatio_H
            color: "#78b0f3"
            anchors.verticalCenter: parent.verticalCenter
            x: 0
            //可滑动的滑块
            Rectangle{

                width: 24*dShowRatio_W
                height: 24*dShowRatio_H
                radius: 12*dShowRatio_H
                color: "#ffffff"
                anchors.verticalCenter: parent.verticalCenter
                anchors.horizontalCenter: parent.horizontalCenter
                Rectangle{
                    color: sel_layer_color
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 8*dShowRatio_H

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
                                var packname = param_mge.get_local_para("m_strPackName")
                                var materialname = param_mge.get_local_para("m_strMaterialName")
                                var  Configpath= param_mge.get_config_path()
                                if(m_nUseLayerSelfParam==="0"){
                                    var path = Configpath+"TechLibrary/"+packname
                                    param_mge.set_path_para(path,materialname,tech_name+".ini",para_name,cur_value);

                                }
                                else{
                                    //cur_value = cpp_para.try_get_para(para_name,"0")
                                    sel_layer_color = cpp_para.try_get_para("m_strSelColor","gray")
                                    sel_layer_index = cpp_para.try_get_para("m_strSelLayerIndex","gray")
                                    //sel_layer_color = "lightgray"
                                    //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)

                                    var path1 =Configpath+ "TechLibrary/"+packname+"/"+materialname
                                    param_mge.set_path_para(path1,tech_name, sel_layer_index+".ini", para_name,cur_value) //进行参数永久化存储
                                }
                                move()

                            }
                        }
                    }
                }

            }
        }

    }

    // 刷新参数
    Component.onCompleted: {
        m_nUseLayerSelfParam = param_mge.try_get_ini_para("m_nUseLayerSelfParam","0")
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
            var packname = param_mge.get_local_para("m_strPackName")
            var materialname = param_mge.get_local_para("m_strMaterialName")//cpp_para.get_para("m_strCurModifyMaterial")//param_mge.get_local_para("m_strMaterialName")
            var  Configpath= param_mge.get_config_path()
            if(m_nUseLayerSelfParam==="0"){
                var path = Configpath+"TechLibrary/"+packname
                //cur_value = param_mge.try_get_path_fp_para(path,tech_name, sel_layer_index+".ini", para_name,"0") //进行参数永久化存储
                cur_value = param_mge.try_get_path_para(path,materialname,tech_name+".ini",para_name,"0");

            }
            else{
                //cur_value = cpp_para.try_get_para(para_name,"0")
                sel_layer_color = cpp_para.try_get_para("m_strSelColor","gray")
                sel_layer_index = cpp_para.try_get_para("m_strSelLayerIndex","gray")
                //sel_layer_color = "lightgray"
                //cpp_tool.send_cmd("OneLaser","slidervalue#"+para_name+"#"+cur_value)

                var path1 = Configpath+"TechLibrary/"+packname+"/"+materialname
                cur_value = param_mge.try_get_path_para(path1,tech_name, sel_layer_index+".ini", para_name,"0") //进行参数永久化存储
            }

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
