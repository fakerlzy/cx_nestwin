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
            text: qsTr("绘图")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#0F0F0F"
    }

    CamButton_Normal
    {
        id: btnPoint

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: "点"

        onBtnClicked:
        {
            cpp_main.send_cmd("cad_2d", "Qml##draw##Rectangle");//折线
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnPoint.resetButtonStyle(false)
            }
        }
    }

    CamButton_Combo
    {
        id: btnLine

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnPoint.left
        anchors.top: btnPoint.bottom

        bAllowChoose: true
        strText: "直线"

        Component.onCompleted:
        {
            btnLine.insertItem("直线", false)
            btnLine.insertItem("多段线", false)
            btnLine.insertItem("曲线", false)
            btnLine.insertItem("多边形", false)
            btnLine.insertItem("星形", false)
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Line");//线
            else if(iSelectIndex === 1)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Polyline");//多段线
            else if(iSelectIndex === 2)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Spline");//曲线
//            else if(iSelectIndex === 3)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##Spline");//多边形
//            else if(iSelectIndex === 4)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##Spline");//星形
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnLine.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnText

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnLine.left
        anchors.top: btnLine.bottom

        bAllowChoose: true
        strText: "文字"

        Component.onCompleted:
        {
            btnText.insertItem("广告字填充", false)
            btnText.insertItem("打散为曲线", false)
        }
    }

    CamButton_Combo
    {
        id: btnRectangle

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnPoint.right
        anchors.top: btnPoint.top

        bAllowChoose: true
        strText: "矩形"

        Component.onCompleted:
        {
            btnRectangle.insertItem("矩形", false)
            btnRectangle.insertItem("圆角矩形", false)
            btnRectangle.insertItem("跑道矩形", false)
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Rectangle");//矩形
//            else if(iSelectIndex === 1)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##");//圆角矩形
//            else if(iSelectIndex === 2)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##");//跑道矩形
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnLine.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnCircle

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnRectangle.left
        anchors.top: btnRectangle.bottom

        bAllowChoose: true
        strText: "圆形"

        Component.onCompleted:
        {
            btnCircle.insertItem("圆形", false)
            btnCircle.insertItem("椭圆", false)
            btnCircle.insertItem("三点圆弧", false)
            btnCircle.insertItem("扫描圆弧", false)
            btnCircle.insertItem("小圆替换为点", false)
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Circle");//圆形
            else if(iSelectIndex === 1)
                cpp_main.send_cmd("cad_2d", "Qml##draw##Ellipse");//椭圆
//            else if(iSelectIndex === 2)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##");//三点圆弧
//            else if(iSelectIndex === 3)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##");//扫描圆弧
//            else if(iSelectIndex === 3)
//                cpp_main.send_cmd("cad_2d", "Qml##draw##");//小圆替换点
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnLine.resetComboStyle()
            }
        }
    }

    CamButton_Normal
    {
        id: btnStandardImage

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnCircle.left
        anchors.top: btnCircle.bottom

        bAllowChoose: true
        strText: "标准图"
    }

    CamButton_Normal
    {
        id: btnSize

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnRectangle.right
        anchors.top: btnRectangle.top

        bAllowChoose: true
        strText: "尺寸"
    }

    CamButton_Combo
    {
        id: btnModify

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnSize.left
        anchors.top: btnSize.bottom

        bAllowChoose: true
        strText: "修改"

        Component.onCompleted:
        {
            btnModify.insertItem("裁剪", false)
            btnModify.insertItem("延伸", false)
            btnModify.insertItem("分割", false)
        }
    }

    CamButton_Combo
    {
        id: btnArray

        width: parent.width / 3
        height: (parent.height - 20) / 3
        anchors.left: btnModify.left
        anchors.top: btnModify.bottom

        bAllowChoose: true
        strText: "阵列"

        Component.onCompleted:
        {
            btnArray.insertItem("阵列", false)
            btnArray.insertItem("布满排样", false)
        }
    }
}
