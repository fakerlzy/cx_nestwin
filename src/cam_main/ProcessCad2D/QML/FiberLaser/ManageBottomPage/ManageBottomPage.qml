import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Item {
    id: manger
    width: 230*dShowRatio_W
    property var propertyvisiable: true //是否显示属性界面
    property var layerMsgvisiable: true //是否显示层管理器

    property var toffset:30*dShowRatio_H //属性和管理界面的内容Y轴起点位置
    property var commType:0 //联网模式，由comType控件赋值
    property var iconSrc:""
    property var isCamopen: false
    property var isCardconnect: false
    property var waittype: 0 //0-连接中  1-拍照中
    clip: true

    Rectangle
    {
        id: spaceLine1
        x: 20
        y:  1

                height: 1
                width: parent.width - 40
                color: spaceColor1
    }
    Rectangle
    {
        id: spaceLine2
        x: 20
        y:  2

                height: 1
                width: parent.width - 40
                color: spaceColor2
    }
    JTabBar {
        id: tabbar
        anchors.top: spaceLine2.bottom
        height: 26
        JTabButton{
            x: 0
            width: 115
            btn_text: qsTr("绘图")
            //visible: propertyvisiable
        }
        JTabButton{
            x:115
            width: 115
            btn_text: qsTr("系统")
        }

        Component.onCompleted: {
            tabbar.check(1)
        }

    }

    SwipeView {
        id: swipeView
        anchors.top: tabbar.bottom
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.right: parent.right

        currentIndex: tabbar.currentIndex
        onCurrentIndexChanged: tabbar.check(currentIndex)
        Component.onCompleted: {
            contentItem.highlightMoveDuration = 0//将滑动效果移动时间设置0 表示取消滑动效果
        }

        Page {
            DrawInfo {
                id: draw_manage
                anchors.fill: parent
            }
        }
        Page {

            SystemInfo {
                id: system_manage
                anchors.fill: parent

            }
        }
    }
    Connections {
        target: cpp_signal


    }

}
