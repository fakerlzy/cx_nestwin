import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

Rectangle {
    id: child_rect
    border.width: 1
    implicitWidth: 120*dShowRatio_W
    implicitHeight: 502*dShowRatio_H

    property int currentIndex: 0
    signal selectObj(var obj)

    onCurrentIndexChanged: {
        check(currentIndex)
    }

//    property var layer_colors //记录笔号对应的颜色
//    property var colors_index //颜色对应的索引
    // 笔号和颜色
    Text {
        width: 48*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("笔号")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
    }

    Text {
        x: 48*dShowRatio_W
        width: 72*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("颜色")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    Rectangle {
        y: 30*dShowRatio_H
        width: parent.width
        height: 1
        color: "lightgray"
    }

    ListModel {
        id: tlayer_model
    }

    // 底部进行加载对应的笔号
    Component {
        id: pen_delegate
        Item {
            width: child_rect.width
            height: 30*dShowRatio_H

            // 序号
            Text {
                width: 48*dShowRatio_W
                height: 30*dShowRatio_H
                text: colors_index
//                font.pixelSize: 14
                font.pointSize: 10.5*dShowRatio_Min
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
            }

            // 颜色
            Rectangle {
                x: 51*dShowRatio_W
                y: 3*dShowRatio_H
                width: 66*dShowRatio_W
                height: 24*dShowRatio_H
                color: layer_colors
            }

            // 分割线
            Rectangle {
                width: parent.width
                height: 1*dShowRatio_H
                color: "lightgray"
                y: parent.height-1
            }

            MouseArea {
                anchors.fill: parent
                onClicked: change_layer(index)
            }
        }
    }

    ListView {
        id: list_view
        anchors.fill: parent
        anchors.topMargin: 30*dShowRatio_H
        highlightMoveDuration: 0
        focus: true
        clip: true
        model: tlayer_model
        delegate: pen_delegate
        highlight: Rectangle{ color: "lightsteelblue" }
    }

    Component.onCompleted: {
        //cpp_tool.send_cmd("TechLib", "init_file")
        initLayer()
        //reload_pen_choose()

//        for (var i=0; i<child_rect.children.length; i++) {
//            child_rect.children[i].index = i
//        }
        // 切换到当前
        check(currentIndex)
    }

    function initLayer(){
        for(var i=0;i<8;i++){   //原是 i<12
            var obj = {
                "colors_index": i,
                "checked": false,
                "layer_colors": cpp_para.get_para("Color_"+i)
            }
            tlayer_model.append(obj)
        }
    }
    function reload_pen_choose() {
        // 获取颜色数组
        //layer_colors = tech_tool.get_tech_para("layer_colors")
        //colors_index = tech_tool.get_tech_para("pen_list")

        // 获取当前选中的参数图层
//        var layer_index = tech_tool.get_tech_para("layer_index")
//        list_view.currentIndex = layer_index
//        sel_layer.color = layer_colors[layer_index]
        // 获取传入的当前层数据
//        curve_index = input_para["cur_index"]
//        curve_color = m_para.layer_items.get(curve_index)["mcolor"]
        // 刷新参数界面
//        change_layer(layer_index)


    }

    function change_layer(cindex){
        // 改变控件的背景高亮
        // 设置到C++中
        // 改变控件颜色
        // 告诉C++去加载对应的参数界面
        var obj = tlayer_model.get(cindex)

        var tmpIndex =  obj["colors_index"]
        //cpp_tool.send_cmd("TechLib", "retech#"+tmpIndex)
        sel_layer.color =  obj["layer_colors"]
        list_view.currentIndex=cindex

        currentIndex = cindex
        //tech_tool.set_tech_para("layer_index", list_view.currentIndex)
        //check(cindex)
    }

    function check(index){
        for (var i=0; i<8; i++) {  //原是 i<12
            var obj = tlayer_model.get(i)

            obj["checked"] = false
        }
        currentIndex = index
        var objsel = tlayer_model.get(currentIndex)

        objsel["checked"] = true
        // 发送信号
        selectObj(objsel)
    }

    Connections{
        target: cpp_signal
        onUpdate_penlist_toTechlib: { //(nlayer,tcolor,num)
            layer_colors = tcolor
            colors_index = nlayer
            var cursellayer = num
            var layer_index = 0
            //遍历传入的所有图层编号 获取当前选中的参数图层
            for(var i=0;i<nlayer.length;i++){
                if(cursellayer===colors_index[i]){
                    sel_layer.color = layer_colors[i]
                    curve_color = sel_layer.color
                    list_view.currentIndex = i
                    layer_index = colors_index[i]
                    break
                }
            }

//            cpp_tool.send_cmd("TechLib", "init_retech#"+layer_index)

            // 获取传入的当前层数据
            curve_index = input_para["cur_index"]//图元排序编号
            //curve_color= cpp_para.get_para(curve_index,"Color")
//            curve_color = m_para.layer_items.get(curve_index)["mcolor"]
            // 刷新参数界面
            //change_layer(layer_index)

        }
    }
}
