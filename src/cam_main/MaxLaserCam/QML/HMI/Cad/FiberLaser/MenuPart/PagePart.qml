import QtQuick 2.0

BasePart {
    id:tpart
    y:40*dShowRatio_H
    height: 120*dShowRatio_H
    width: 150*dShowRatio_W
    color: "#ffffff"
    border.color: "lightgray"
    border.width: 1
    Component.onCompleted: {
        tcoorX = input_para["tcoorX"]
        tcoorY = input_para["tcoorY"]
        parentDir =input_para["parentDir"]
        x = tcoorX
        y = tcoorY
    }

    Flow {
        id:tflow
        anchors.fill: parent
        anchors.margins: 1
        clip: true



        PartItem {
            tag: "显示幅面"
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##breadth")//显示幅面
                closePart()
            }
        }

        PartItem {
            tag: qsTr("显示全部图形")
            onClick: {//
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##drawdatarange")
                closePart()
            }
        }

        PartItem {
            tag: qsTr("显示选中图形")
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##seldatarange")
                closePart()
            }
        }
        PartItem {
            tag: qsTr("框选缩放")
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##rectdatarange")
                closePart()
            }
        }


    }

    function closePart(){
        tpart.destroy()
        checkclose(parentDir,m_front)
    }

    function showpart(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
        // 创建对象
        var input_para = arguments[2] ? arguments[2] : {};
        Qt.createComponent(qml).createObject(frame, {"component_src": qml, "input_para": input_para})
    }
    function checkclose(qml, frame){  //在某个控件里面添加一个QML控件
        // 查询是否存在重复
        var childs = frame.children
        for(var i in childs){
            if(childs[i].component_src === qml){
                childs[i].destroy()
                return
            }
        }
    }

}
