import QtQuick 2.0

BasePart {
    id:tpart
    y:40*dShowRatio_H
    height: 80*dShowRatio_H
    width: 240*dShowRatio_W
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

//

//        PartItem {
//            //id:tinput1
//            tag: "相机参数"
//            onClick: {
//                cpp_tool.send_cmd("VisionFunc","cameraParam")
//                closePart()
//            }
//        }

        PartItem {
            id:tinput
            tag: qsTr("帮助")
            onClick: {
                //cpp_tool.send_cmd("CadMgr2D","Qml#sort##lessFastMove")
                closePart()
            }
        }

        PartItem {
            tag: qsTr("调试窗口")
            onClick: {
                add_qml("qrc:/Module/DebugWindow.qml", m_root)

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
