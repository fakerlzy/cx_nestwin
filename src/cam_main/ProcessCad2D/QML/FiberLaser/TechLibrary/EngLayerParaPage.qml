import QtQuick 2.8
import QtQuick.Controls 2.2
import QtQuick.Window 2.2
import JHQML 1.0
import "./Tool"


Item {
    id: rect
    //title_text: qsTr("参数编辑")
    //anchors.fill: parent

    property var tab_btn_width: 40*dShowRatio_W
    property var tab_btn_space: 5*dShowRatio_H
    property var layer_colors :["#00000000","#00000000","#00000000","#00000000","#00000000","#00000000",
                                "#00000000","#00000000","#00000000","#00000000","#00000000","#00000000"]
    property var colors_index //颜色对应的索引

    property var page_pack:"UP530" //材质
    property var page_material:qsTr("复印纸0mm") //材质
    property var page_tech:"Engraving" //工艺

    Rectangle{
        height: parent.height
        y: 0
        anchors.left: pen_choose.right
        anchors.leftMargin: 3*dShowRatio_W
        anchors.right: parent.right
        anchors.rightMargin: 3*dShowRatio_W
        border.color: "gray"
        border.width: 1
    }

    SwipeView {
        id: swipeView
        clip: true
        anchors.left: pen_choose.right
        anchors.leftMargin: 5*dShowRatio_W
        anchors.right: parent.right
        anchors.rightMargin: 5*dShowRatio_W
        anchors.top: parent.top
        anchors.topMargin: 5*dShowRatio_H
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 5*dShowRatio_H
        currentIndex: pen_choose.currentIndex
        onCurrentIndexChanged: pen_choose.check(currentIndex)

        EngLayerPara{
            techIndex: 0
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 1
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 2
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 3
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 4
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 5
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 6
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 7
            para_tech: page_tech
        }
        EngLayerPara{
            techIndex: 8
            para_tech: page_tech

        }
        EngLayerPara{
            techIndex: 9
            para_tech: page_tech

        }
        EngLayerPara{
            techIndex: 10
            para_tech: page_tech

        }
        EngLayerPara{
            techIndex: 11
            para_tech: page_tech

        }


    }

    PenChoose {
        id: pen_choose
        anchors.left: parent.left
        anchors.top: parent.top
        height: rect.height
        width: 125*dShowRatio_W
        currentIndex: 0
    }

    function refreash_value(){

    }




    Connections{
        target: cpp_signal

    }

}

