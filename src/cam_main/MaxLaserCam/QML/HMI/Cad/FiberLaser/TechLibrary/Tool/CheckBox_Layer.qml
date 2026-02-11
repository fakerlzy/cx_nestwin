import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    implicitWidth: 120*dShowRatio_W
    implicitHeight: 30*dShowRatio_H

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var  curstd:"0"
    property alias check_box: check_box
    property var nlayer: 0
    property var input_tech:"" //工艺
    property var tfontsize: 14*dShowRatio_Min

    signal click(bool checked)

    CheckBox {
        id: check_box
        width: parent.width
        height: parent.height
        text: tag
//        font.pixelSize: tfontsize
        font.pointSize: tfontsize*0.75
        indicator: Rectangle{
            width: check_box.height
            height: check_box.height
            x: check_box.x
            y:check_box.y
            border.color: check_box.down ? "#dark":"#gray"
            Rectangle{
                anchors.fill: parent
                anchors.margins: 5*dShowRatio_W
                color: check_box.down? "#dark" : "#gray"
                visible: check_box.checked
            }
        }
        onClicked: {
            if(para_name != ""){
                if(checked){
                    curstd = "1"
                }else{
                    curstd ="0"
                }
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                var Configpath = param_mge.get_config_path()
                var path = Configpath+"TechLibrary/"+packname+"/"+materialname
                param_mge.set_path_para(path,input_tech, nlayer+".ini", para_name,curstd) //进行参数永久化存储

//                cpp_para.set_para(para_name, curstd)
            }
            curstd = checked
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
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                var Configpath = param_mge.get_config_path()
                var path = Configpath+"TechLibrary/"+packname+"/"+materialname
                param_mge.set_path_para(path,input_tech, nlayer+".ini", para_name,curstd) //进行参数永久化存储
            }
        }

        Component.onCompleted: {
            if(para_name != ""){
                 //curstd = cpp_para.try_get_para(para_name,"0")
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                var  Configpath= param_mge.get_config_path()
                var path =Configpath+"TechLibrary/"+packname+"/"+materialname
                curstd = param_mge.try_get_path_para(path,input_tech, nlayer+".ini", para_name,"0") //进行参数永久化存储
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
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                var  Configpath= param_mge.get_config_path()
                var path = Configpath+"TechLibrary/"+packname+"/"+materialname
                curstd = param_mge.try_get_path_para(path,input_tech, nlayer+".ini", para_name,"0") //进行参数永久化存储
                if(curstd===1 ||curstd==="1"){
                    check_box.checked = true
                }else
                {
                    check_box.checked = false
                }
            }
        }
    }
}
