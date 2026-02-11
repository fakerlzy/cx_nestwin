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
            text: qsTr("工艺")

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
        id: btnStart

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: "起点"

        Component.onCompleted:
        {
            btnStart.insertItem("起点", false)
            btnStart.insertItem("一键起点", false)
        }
    }

    CamButton_Combo
    {
        id: btnMicro

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnStart.left
        anchors.top: btnStart.bottom

        bAllowChoose: true
        strText: "微连"

        Component.onCompleted:
        {
            btnMicro.insertItem("微连", false)
            btnMicro.insertItem("手动微连", false)
            btnMicro.insertItem("滑行微连", false)
        }
    }

    CamButton_Combo
    {
        id: btnLeadline

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnMicro.left
        anchors.top: btnMicro.bottom

        bAllowChoose: true
        strText: "引线"

        Component.onCompleted:
        {
            btnLeadline.insertItem("手动引入", false)
            btnLeadline.insertItem("手动引出", false)
            btnLeadline.insertItem("重新区分内外轮廓", false)
        }
    }

    CamButton_Normal
    {
        id: btnCutIn

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnStart.right
        anchors.top: btnStart.top

        strText: "阴切"
    }

    CamButton_Normal
    {
        id: btnCutOut

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutIn.left
        anchors.top: btnCutIn.bottom

        strText: "阳切"
    }

    CamButton_Combo
    {
        id: btnDirection

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutOut.left
        anchors.top: btnCutOut.bottom

        bAllowChoose: true
        strText: "反向"

        Component.onCompleted:
        {
            btnDirection.insertItem("反向", false)
            btnDirection.insertItem("顺时针", false)
            btnDirection.insertItem("逆时针", false)
        }
    }

    CamButton_Combo
    {
        id: btnChamfer

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCutIn.right
        anchors.top: btnCutIn.top

        bAllowChoose: true
        strText: "倒角"
        Component.onCompleted:
        {
            btnChamfer.insertItem("环切", false)
            btnChamfer.insertItem("手动倒圆角", false)
            btnChamfer.insertItem("自动倒圆角", false)
            btnChamfer.insertItem("手动冷却点", false)
            btnChamfer.insertItem("自动冷却点", false)
        }
    }

    CamButton_Normal
    {
        id: btnCompansent

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnChamfer.left
        anchors.top: btnChamfer.bottom

        strText: "补偿"
    }

    CamButton_Combo
    {
        id: btnOverCut

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnCompansent.left
        anchors.top: btnCompansent.bottom

        bAllowChoose: true
        strText: "阵列"

        Component.onCompleted:
        {
            btnOverCut.insertItem("过切", false)
            btnOverCut.insertItem("欠切", false)
            btnOverCut.insertItem("封口", false)
        }
    }

    CamButton_Normal
    {
        id: btnBridge

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnChamfer.right
        anchors.top: btnChamfer.top

        strText: "桥接"
    }

    CamButton_Normal
    {
        id: btnLocate

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnBridge.left
        anchors.top: btnBridge.bottom

        strText: "停靠"
    }

    CamButton_Normal
    {
        id: btnOnceAllTech

        width: parent.width / 5
        height: (parent.height - 20) / 3
        anchors.left: btnLocate.left
        anchors.top: btnLocate.bottom

        strText: "一键处理"
    }

    CamButton_Combo
    {
        id: btnClear

        width: parent.width / 5
        height: (parent.height - 20)
        anchors.left: btnBridge.right
        anchors.top: btnBridge.top

        bAllowChoose: true
        strText: "清除"

        Component.onCompleted:
        {
            btnClear.insertItem("手动清除冷却点", false)
            btnClear.insertItem("清除引线", false)
            btnClear.insertItem("清除微连", false)
            btnClear.insertItem("清除冷却点/环切", false)
            btnClear.insertItem("清除补偿", false)
            btnClear.insertItem("清除桥接", false)
            btnClear.insertItem("清除共边", false)
        }
    }
}
