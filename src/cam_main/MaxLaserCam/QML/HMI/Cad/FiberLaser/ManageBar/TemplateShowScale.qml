import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


JWidget {
    id: layer_root

    property bool isCtrlKey: false
    property bool isShiftKey: false
    // 定义缩放比例系数变量,范围在(-20,20)之间
    property double scaleValue: 1.1
    property int scaleLevel: 0
    height: 400
    width: 400

    property var colorR: 175
    property var colorG: 175
    property var colorB: 175
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    property var picture_size: 400

    color: bkColor

    title_text:qsTr("缩略图")
    Image {
        id: showImg

        anchors.top: parent.top
        anchors.topMargin: 40
        anchors.left: parent.left
        anchors.leftMargin: 10
        width: picture_size
        height: picture_size
        anchors.verticalCenterOffset: 0
        fillMode: Image.PreserveAspectFit
        Component.onCompleted: {
            source = "image://process_template_img/"+"thumbnail" +"##"+ Math.random()
            //source = "image://cppimg/none"
        }
    }
    MouseArea{
        id: showImgMouseArea
        anchors.fill: showImg
        //设置拖拽对象以及拖拽区域
        drag.target: showImg
        drag.axis: Drag.XAndYAxis//设置横向纵向拖动

        //设置鼠标悬停以及鼠标响应
        hoverEnabled: true

        // 鼠标滚轮处理函数
        onWheel: {
            if(wheel.angleDelta.y>0&&scaleLevel<=20){//图像放大处理
                showImg.transformOriginPoint.x = wheel.x
                showImg.transformOriginPoint.y = wheel.y
                zoomIn(wheel.x,wheel.y)
            }
            else if(wheel.angleDelta.y<0&&scaleLevel>=-20){//图像缩小处理
                showImg.transformOriginPoint.x = wheel.x
                showImg.transformOriginPoint.y = wheel.y
                zoomOut(wheel.x,wheel.y)
            }
        }
    }

    PinchArea {
        anchors.fill: parent
        pinch.maximumScale:  20
        pinch.minimumScale:  0.2
//            pinch.minimumRotation:  0
//            pinch.maximumRotation:  90
        pinch.target: showImg;
        pinch.dragAxis: Drag.XAndYAxis
    }
    Component.onCompleted: {
        picture_size = input_para["picture_size"]
        if(picture_size===0){
            picture_size = 200
        }

        layer_root.height = picture_size+50
        layer_root.width = picture_size+20
    }


    Connections{
        target: cpp_signal

    }

    //功能函数
    function zoomIn(x,y){ //图像放大
        var beforeWidth  = showImg.width
        var beforeHeight = showImg.height
        showImg.width = showImg.width   * scaleValue
        showImg.height = showImg.height * scaleValue
        showImgMouseArea.width = showImg.width
        showImgMouseArea.height = showImg.height

        showImg.x = showImg.x + x - showImg.width  * x / beforeWidth
        showImg.y = showImg.y + y - showImg.height * y / beforeHeight
        scaleLevel++
    }

    function zoomOut(x,y){ //图像缩小
        var beforeWidth  = showImg.width
        var beforeHeight = showImg.height
        showImg.width = showImg.width   / scaleValue
        showImg.height = showImg.height / scaleValue
        showImgMouseArea.width = showImg.width
        showImgMouseArea.height = showImg.height
        showImg.x = showImg.x + x - showImg.width  * x / beforeWidth
        showImg.y = showImg.y + y - showImg.height * y / beforeHeight
        scaleLevel--
    }

}

