import QtQuick 2.0
import JHQML 1.0

Rectangle
{
    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("工具")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#0F0F0F"
    }

    CamButton_Combo
    {
        id: btnShow

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: "显示"

        Component.onCompleted:
        {
            btnShow.insertItem("网格", false)
            btnShow.insertItem("序号", false)
            btnShow.insertItem("共边序号", false)
            btnShow.insertItem("起点", false)
            btnShow.insertItem("方向", false)
            btnShow.insertItem("微连标记", false)
            btnShow.insertItem("不封闭轮廓", false)
            btnShow.insertItem("空移线", false)
            btnShow.insertItem("裸图形", false)
        }
    }

    CamButton_Normal
    {
        id: btnMeasure

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnShow.left
        anchors.top: btnShow.bottom

        bAllowChoose: true
        strText: "测量"
    }

    CamButton_Combo
    {
        id: btnCatch

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnMeasure.left
        anchors.top: btnMeasure.bottom

        bAllowChoose: true
        strText: "捕捉"

        Component.onCompleted:
        {
            btnCatch.insertItem("捕捉端点", false)
            btnCatch.insertItem("捕捉网格点", false)
        }
    }

    CamButton_Combo
    {
        id: btnChange

        width: parent.width / 4
        height: (parent.height - 20) / 2
        anchors.left: btnShow.right
        anchors.top: btnShow.top

        bAllowChoose: true
        strText: "变换"

        Component.onCompleted:
        {
            btnChange.insertItem("对齐", false)
            btnChange.insertItem("平移", false)
            btnChange.insertItem("缩放", false)
            btnChange.insertItem("镜像", false)
            btnChange.insertItem("旋转", false)
        }
    }

    CamButton_Combo
    {
        id: btnOptimization

        width: parent.width / 4
        height: (parent.height - 20) / 2
        anchors.left: btnChange.left
        anchors.top: btnChange.bottom

        bAllowChoose: true
        strText: "优化"

        Component.onCompleted:
        {
            btnOptimization.insertItem("干涉检查", false)
            btnOptimization.insertItem("删除重复线", false)
            btnOptimization.insertItem("合并相连线", false)
        }
    }

    CamButton_Combo
    {
        id: btnGroup

        width: parent.width / 4
        height: (parent.height - 20) / 2
        anchors.left: btnChange.right
        anchors.top: btnChange.top

        bAllowChoose: true
        strText: "群组"

        Component.onCompleted:
        {
            btnGroup.insertItem("设为群组", false)
            btnGroup.insertItem("打散为图元", false)
        }
    }

    CamButton_Normal
    {
        id: btnNestingMaterial

        width: parent.width / 4
        height: (parent.height - 20) / 2
        anchors.left: btnGroup.left
        anchors.top: btnGroup.bottom

        bAllowChoose: true
        strText: "套料"
    }

    CamButton_Normal
    {
        id: btnSetting

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnGroup.right
        anchors.top: btnGroup.top

        bAllowChoose: true
        strText: "设置"
    }

    CamButton_Normal
    {
        id: btnMapLayer

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnSetting.left
        anchors.top: btnSetting.bottom

        bAllowChoose: true
        strText: "图层映射"
    }

//    CamButton_Check
//    {
//        id: btnChooseWork

//        width: parent.width / 3
//        height: (parent.height - 20) / 3
//        anchors.left: btnModify.left
//        anchors.top: btnModify.bottom

//        bAllowChoose: true
//        strText: "选中加工"
//    }
}
