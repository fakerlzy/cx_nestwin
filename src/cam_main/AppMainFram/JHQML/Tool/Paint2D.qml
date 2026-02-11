import QtQuick 2.8
import QtQuick.Controls 2.2
import JH.PaintFrame2D 1.0

PaintFrame2D {
    id: paint
    implicitWidth: 100
    implicitHeight: 100

    Component.onCompleted: {
        cpp_main.send_cmd("CadMgr2D", "regist")
    }

    property var t1_prex: 0
    property var t1_prey: 0
    property var t2_prex: 0
    property var t2_prey: 0

    property var isTouch1: false
    property var isTouch2: false

    // 多点触控区域
    MultiPointTouchArea {
        visible: false//cpp_para.get_env()==="ARM"
        anchors.fill: parent
        minimumTouchPoints: 1
        maximumTouchPoints: 2
        touchPoints: [
            TouchPoint {
                id: touch1
                onPressedChanged: {
                    if(touch1.pressed){
                        isTouch1 = true
                        isTouch2 = false
                        timer.start()
                    }
                    else {
                        timer.stop()
                        touch_release(touch1.x, touch1.y)
                    }
                    t1_prex = touch1.x
                    t1_prey = touch1.y
                }
                onXChanged: t1_prex = touch1.previousX
                onYChanged: t1_prey = touch1.previousY
            },
            TouchPoint {
                id: touch2
                onPressedChanged: {
                    isTouch2 = touch2.pressed
                    t2_prex = touch2.x
                    t2_prey = touch2.y
                }
                onXChanged: t2_prex = touch2.previousX
                onYChanged: t2_prey = touch2.previousY
            }
        ]
    }

    Timer {
        id: timer
        interval: 33
        running: false
        repeat: true
        onTriggered: {
            // 处理单指按下
            if(!isTouch2){
                //[1]通知单指按下
                if(isTouch1){
                    isTouch1 = false
                    touch_pressed(touch1.x, touch1.y) //通知C++
                    //console.log("单指按下", "X:", touch1.x, "Y:", touch1.y)
                }
                //[2]通知拖动
                var distance = Math.abs(touch1.x-t1_prex)+Math.abs(touch1.y-t1_prey)
                if(distance > 5){
                    //console.log("单指移动", "X:", touch1.x, "Y:", touch1.y)
                    touch_move(touch1.x, touch1.y)
                }
            }
            // 处理双指按下
            else {
                var t1_mx = touch1.x-t1_prex
                var t1_my = touch1.y-t1_prey
                var t2_mx = touch2.x-t2_prex
                var t2_my = touch2.y-t2_prey

                var movement = Math.abs(t1_mx)+Math.abs(t1_my)+Math.abs(t2_mx)+Math.abs(t2_my)
                if(movement>10){
                    var isX_eq = (t1_mx>=0 && t2_mx>=0) || (t1_mx<=0 && t2_mx<=0)
                    var isY_eq = (t1_my>=0 && t2_my>=0) || (t1_my<=0 && t2_my<=0)

                    if(isX_eq && isY_eq){
                        var mx = (t1_mx+t2_mx)/2
                        var my = (t1_my+t2_my)/2
                        //console.log("双指移动", "X:", mx, "Y:", my)
                        touch_double_move(mx, my)
                    }
                    else {
                        var cx = (touch1.x+touch2.x)/2
                        var cy = (touch1.y+touch2.y)/2

                        var dx = Math.abs(t1_mx-t2_mx)
                        var dy = Math.abs(t1_my-t2_my)
                        if(dx > dy){
                            var px = Math.abs(t1_prex - t2_prex)
                            var nx = Math.abs(touch1.x - touch2.x)
                            //console.log("X缩放", nx-px, cx, cy)
                            touch_scale(nx-px, cx, cy)
                        }
                        else {
                            var py = Math.abs(t1_prey - t2_prey)
                            var ny = Math.abs(touch1.y - touch2.y)
                            //console.log("Y缩放", ny-py, cx, cy)
                            touch_scale(ny-py, cx, cy)
                        }
                    }
                }
                else {
                    //console.log("双指按下")
                    touch_double_pressed()
                }
            }
        }
    }


    // Tool基础参数 x,y,width,height
    signal selected(var obj)                   //被选中的信号
    property var src_component: null           //源Component，用于构造自己
    property string tool_url: "qrc:/JHQML/Tool/Paint2D.qml"

    property var tool_pare: {
        "x": qsTr("X坐标"),
        "y": qsTr("Y坐标"),
        "width": qsTr("宽度"),
        "height": qsTr("高度")
    }


    // 控件参数
    property bool   is_mask: false


    //最下面插入TReactangle属性
    Rectangle {
        id: mask_rect
        anchors.fill: parent
        visible: is_mask
        implicitWidth: 200
        implicitHeight: 200
        color: "#00000000"
        border.color: "lightgreen"
        border.width: 0

        MouseArea {
            anchors.fill: parent
            onClicked: {
                mask_rect.parent.selected(mask_rect.parent)

            }
        }
    }

    function select() {
        mask_rect.border.width = 4
    }

    function unselect() {
        mask_rect.border.width = 0
    }

}
