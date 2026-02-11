import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

JWidget {
    id: rect
    title_text: qsTr("材质编号配置")
    width: 450*dShowRatio_W
    height: 650*dShowRatio_H

    //输入口
    GroupBox
    {
        x: 30*dShowRatio_W
        y: 50*dShowRatio_H
        width: 400*dShowRatio_W
        height: 551*dShowRatio_H
        title: qsTr("")

        // M 数据部分
        ListModel {
            id: name_model
        }


        // C 代理控制部分
        Component {
            id: input_delegate
            Input_Material {
                width: parent.parent.width
                tag: texture_name
                para_name: paraname
                Component.onCompleted: {
//                    var tmp = cpp_para.try_get_para(paraname,index)
//                    if(tmp===""){
//                        cpp_para.set_para(tmp,texture_name)
//                    }
                }
            }
        }

        // V 显示部分
        GridView {
            id: gridViewinput
            anchors.fill: parent
            anchors.leftMargin: 10*dShowRatio_W
            anchors.topMargin: 5*dShowRatio_H
            anchors.margins: 15*dShowRatio_W
            model: name_model
            delegate: input_delegate
            cellWidth: width
            cellHeight: 35*dShowRatio_H
            focus: true
        }

    }


    JButton_Text {
        x: 312*dShowRatio_W
        y: 612*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{

            rect.destroy()
        }
    }

    function initName(){
        for(var i=0;i<32;i++){
            var obj = {
                "texture_name": qsTr("No."+i),//qsTr(i+"号材质"),
                "paraname":("material_"+i)
            }
            name_model.append(obj)
        }
    }

    Component.onCompleted: {
        initName()
    }


}
