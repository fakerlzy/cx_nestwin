import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

Rectangle {
    id: rect
    border.width: 1
    implicitWidth: 558
    implicitHeight: 502
    focus: true

    JTabBar {
        id: tabbar
        width: 558

        JTabButton{
            x: 1
            y: 1
            width: 276
            btn_text: qsTr("图层参数")
        }
        JTabButton{
            x: 278
            y: 1
            width: 276
            btn_text: qsTr("全局参数")
        }
//        JTabButton{
//            x: 372
//            y: 1
//            width: 185
//            btn_text: qsTr("电机参数")
//        }
//        JTabButton{
//            x: 418
//            y: 1
//            width: 139
//            btn_text: qsTr("附加参数")
//        }
        onSelectObj: fresh_selector(obj)
    }

    SwipeView {
        id: swipeView
        y: 31
        x: 1
        width: parent.width-2
        height: parent.height-32
        clip: true
        focus: true

        currentIndex: tabbar.currentIndex
        onCurrentIndexChanged: tabbar.check(currentIndex)

        LayerParaPage { //图层参数
            id:layerShow
        }

        GlobalParaPage { //全局参数

        }

//        MotorParaPage { //电机参数

//        }

//        AdditionalParaPage { //附加参数

//        }
    }

    /************************ 逻辑功能部分 *************************/
    function fresh_selector(obj) { //刷新二级菜单
//        // 将三级参数清空
//        //paraShow.clear_para_show()
//        // 刷新二级导航栏
//        paraSelector.paratile  = obj.btn_text
//        paraSelector.paraitems = cpp_para.get_table_keys(obj.btn_text)
//        // 刷新最新的参数
//        if(paraSelector.paraitems.length > 0){
//            paraSelector.update_paras(0)
//        }
    }


    function fresh_parashow(table_name) { //在参数界面根据参数表显示具体参数
        //layerShow.get_para_items(table_name)
    }
}
