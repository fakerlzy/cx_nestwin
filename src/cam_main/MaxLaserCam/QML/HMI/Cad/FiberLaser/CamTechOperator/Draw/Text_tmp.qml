import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 500
    implicitHeight: 24*7 + 176
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5

    visible: true
    modal: true

    property bool bChoosed_style: false
    property bool bChoosed_font: false

    property var preContentHeight:0
    property var cadtext:"TEXT"
    property var textList:[]
    property var trueTypeList: {
        "TrueType": [],
        "Single": []
//        "条形码字体-34": []
    }
    height: 320*dShowRatio_H
    closePolicy: Popup.NoAutoClose

    background: Rectangle//背景层
    {
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1

        //标题栏
        Rectangle
        {
            id: title
            x: 1
            y: 1
            width: parent.width - 2
            height: 35
            color: "#272727"

            Text
            {
                id: titleText
                text: qsTr("文字")
                color: "#FFFFFF"
                font.family: localFont.name
                font.pixelSize: 16
                font.bold: true

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                anchors.fill: parent
                anchors.leftMargin: 5
            }

            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.fill: parent
                property point clickPos: "0,0"

                onPressed:
                {
                    clickPos  = Qt.point(mouse.x,mouse.y)
                    popWindow.forceActiveFocus()
                }
                onPositionChanged: {
                    // 计算新位置
                    var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
                    popWindow.x += delta.x
                    popWindow.y += delta.y
                }

                onWheel: {

                }
            }
        }

        Text
        {
            id:textDescribe

            anchors.left: title.left
            anchors.leftMargin: 297
            anchors.top: title.bottom
            width: 150
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能数值单位mm")
            anchors.topMargin: 6
        }

        //确定取消区域
        CamButton_Normal
        {
            id: btnOk

            width: 54
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: qsTr("确定")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")

                textList[0]= "text"//textEdit.text
                textList[1]=textheight.input.text
                textList[2]=textColumn.input.text
                textList[3]= myComboBox.displayText
                textList[4]= myComboBox.currentIndex
                textList[5]=textAngle.input.text
                textList[6] = control.currentIndex
                var textDest = ""
                for(var i=0;i<textList.length;i++){
                    textDest+=("##"+textList[i])
                }
                textDest += "## "//增加一个空格符，用于做标记，空格符之后的数据都是文字内容
                textDest += textEdit.text
                cpp_tool.send_cmd("ProcessCad2D","Qml##text##set_text_tmp_by_qml"+textDest)

                popWindow.close()
            }
        }

        CamButton_Normal
        {
            id: btnCancel

            width: 54
            height: 36
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6

            strText: qsTr("取消")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##text##delete_text_tmp")
                popWindow.close()
            }
        }

        Item {
            id: tflow
            x: 1
            y: 37
            width: 498
            height: 267

            clip: true

            ComboBox {
                id:control
                x:297
                y:43
                width: 159
                height: 28
                //visible: false
                model: [qsTr("TrueType字体-311"), qsTr("单线字体")/*, qsTr("条形码字体-34")*/]
                background: Rectangle {
                    border.width: 1
                    border.color: "white"
                    color: "#00000000"
                }
                contentItem: Text {
                    text: control.displayText
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    font.family:localFont.name
                    color: "white"
                    font.pointSize: 12
                }

                indicator:Canvas
                {
                    id: canvsTriangle

                    width: parent.width
                    height: parent.height

                    onPaint:
                    {
                        var ctx = getContext("2d");
                        ctx.clearRect(0, 0, width, height);
                        ctx.lineWidth = 0;

                        ctx.beginPath();
                        if(!bChoosed_style)
                        {
                            ctx.fillStyle = "white";
                            ctx.strokeStyle =  "white";
                            ctx.moveTo(width - 12, height / 2 + 4);
                            ctx.lineTo(width - 6, height / 2);
                            ctx.lineTo(width - 12, height / 2 - 4);
                        }
                        else
                        {
                            ctx.fillStyle =  "white";
                            ctx.strokeStyle =  "white";
                            ctx.moveTo(width - 14, height / 2 - 3);
                            ctx.lineTo(width - 6, height / 2 - 3);
                            ctx.lineTo(width - 10, height / 2 + 3);
                        }
                        ctx.closePath();

                        ctx.fill();
                        ctx.stroke();
                    }
                }

                onActivated: {
                    cpp_para.set_para("m_nCurTrueTypeIndex",currentIndex)
                    control.displayText = control.model[currentIndex]
                    if(currentIndex === 0){
                        trueTypeList["TrueType"] = MaxLaserCam.get_fonts("TrueType字体-311")
                        myComboBox.model = trueTypeList["TrueType"]
                        var nFontIndex = parseInt(cpp_para.try_get_para("m_nTrueTypeFontIndex","0"))
                        myComboBox.currentIndex = nFontIndex
                        myComboBox.displayText = myComboBox.model[nFontIndex]
                    }
                    else if(currentIndex === 1){
                        trueTypeList["Single"] = MaxLaserCam.get_single_line_fonts()
                        myComboBox.model = trueTypeList["Single"]
                        var nSingleIndex = parseInt(cpp_para.try_get_para("m_nSingleFontIndex","0"))
                        myComboBox.currentIndex = nSingleIndex
                        myComboBox.displayText = myComboBox.model[nSingleIndex]
                    }
                }


            }
            ComboBox {
                id:myComboBox
                x:297
                y:77
                width: 159
                height: 30
                onActivated: {
                    var nTrueTypeIndex = parseInt(cpp_para.try_get_para("m_nCurTrueTypeIndex","0"))
                    if(nTrueTypeIndex===0){
                        cpp_para.set_para("m_nTrueTypeFontIndex",currentIndex)
                    }
                    else if(nTrueTypeIndex===1){
                        cpp_para.set_para("m_nSingleFontIndex",currentIndex)
                    }
                    myComboBox.displayText = modal[currentIndex]

                }



                indicator:Canvas
                {
                    id: canvsfont

                    width: parent.width
                    height: parent.height

                    onPaint:
                    {
                        var ctx = getContext("2d");
                        ctx.clearRect(0, 0, width, height);
                        ctx.lineWidth = 0;

                        ctx.beginPath();
                        if(!bChoosed_font)
                        {
                            ctx.fillStyle = "white";
                            ctx.strokeStyle =  "white";
                            ctx.moveTo(width - 12, height / 2 + 4);
                            ctx.lineTo(width - 6, height / 2);
                            ctx.lineTo(width - 12, height / 2 - 4);
                        }
                        else
                        {
                            ctx.fillStyle =  "white";
                            ctx.strokeStyle =  "white";
                            ctx.moveTo(width - 14, height / 2 - 3);
                            ctx.lineTo(width - 6, height / 2 - 3);
                            ctx.lineTo(width - 10, height / 2 + 3);
                        }
                        ctx.closePath();

                        ctx.fill();
                        ctx.stroke();
                    }
                }

                delegate:ItemDelegate{
                    x:2
                    y:0
                    width: myComboBox.width
                    contentItem: Text{
                        text: modelData
                        color: myComboBox.highlightedIndex === index? "lightred":"black"
                        font.family: modelData
                        font.pointSize: 12*dShowRatio_Min

                    }
                }

                popup: Popup {

                    y: myComboBox.height + 1
                    width: parent.width
                    implicitHeight: 300//contentItem.implicitHeight>300 ? 300 : contentItem.implicitHeight

                    contentItem: ListView {
                        clip: true
                        //anchors.fill: parent
                        x:2
                        width: parent.width
                        model: myComboBox.popup.visible ? myComboBox.delegateModel : null
                        ScrollBar.vertical:ScrollBar {
                            width:20
                            anchors.right: parent.right
                            policy: ScrollBar.AlwaysOn
                        }

                        delegate: Text {
                            width: parent.width
                            height: 30
                            //text: "Test" // How to access flat model, modelData is null and model.get(index) is not allowed in .ui.qml
                            color: "white"//"#ffffff"
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.left: parent.left
                            font.pointSize: 12
                            font.family: model[index]//.toString()//给每一项设置字体
                        }

                        highlight: Rectangle { color: "lightblue" }

                    }

                }

                background: Rectangle {
                    border.width: 1
                    border.color: "white"
                    color: "#00000000"
                }
                contentItem: Text {
                    text: myComboBox.displayText
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                    font.family:myComboBox.displayText
                    color: "white"
                    font.pointSize: 12
                }
            }

            ScrollView {
                id: scView
                x: 8
                y:8
                width: 280
                height: 260
                background: Rectangle {
                    anchors.fill: parent
                    border.color: "white"
                    border.width: 1
                    radius: 1
                    color: "#00000000"
                }
                ScrollBar.vertical:ScrollBar {
                    anchors.right: parent.right
                    anchors.rightMargin: 5


                    height: parent.height
                    width:20
                    policy: ScrollBar.AlwaysOn
                    background: Rectangle{
                        anchors.right: parent.right
                        anchors.rightMargin: -5
                        width: 25
                        color: "white"
                        radius: 2
                    }
                }
                TextArea {
                    id: textEdit
                    property int preContentHeight: 0
                    x: 0
                    y:0
                    width: 280
                    height: 220
                    color: "white"
                    font.pointSize: 14
                    font.family: localFont.name
                    wrapMode: TextArea.Wrap; selectByMouse: true;
                    onContentHeightChanged: {
                        //每一行为高度为14， 当输入大于3行的时候自动滚动
                        //                    if(contentHeight > 14 && contentHeight < 56) {
                        //                        if(contentHeight != preContentHeight) {
                        //                            preContentHeight = contentHeight;
                        //                            scView.height += 14;
                        //                        }
                        //                    }
                    }
                    onEditingFinished: {
                        cpp_para.set_para("m_strCurTextEdit",textEdit.text)
                        if(textColumn.input.text.indexOf("\n")<0){

                            textList[0]=textEdit.text
                            textList[1]=textheight.input.text
                            textList[2]=textColumn.input.text
                            textList[3]= myComboBox.displayText
                            textList[4]= myComboBox.currentIndex
                            textList[5]=textAngle.input.text
                            textList[6] = control.currentIndex
                        }

                    }
                }
            }



            Text
            {
                x:295
                y:158
                height: 30
                width: 50

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("字体高度")
            }
            IconInput {
                id:textheight//字体高度
                x:356
                y:158
                height: 30
                width: 100
                icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/font1.png"
                textheight: 28
                textfontsieze:12
                //validator: RegExpValidator{regExp: /^[0-9]+$/}
                input.onEditingFinished: {

                    if(textColumn.input.text.indexOf("\n")>=0){

                        return ;
                    }
                    textList[0]=textEdit.text
                    textList[1]=textheight.input.text
                    textList[2]=textColumn.input.text
                    textList[3]= myComboBox.displayText
                    textList[4]= myComboBox.currentIndex
                    textList[5]=textAngle.input.text
                    textList[6] = control.currentIndex
                    focus = false

                    cpp_para.set_para("m_nTextHeight",textList[1])
                }

            }
            Text
            {
                x:295
                y:122
                height: 30
                width: 50

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("多行间距")
            }
            IconInput {
                id:textColumn//纵向间距
                x:356
                y:122
                height: 30
                width: 100

                icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/font2.png"
                textheight: 28
                textfontsieze:12
                //visible: false
                input.onEditingFinished: {
                    textList[0]=textEdit.text
                    textList[1]=textheight.input.text
                    textList[2]=textColumn.input.text
                    textList[3]= myComboBox.displayText
                    textList[4]= myComboBox.currentIndex
                    textList[5]=textAngle.input.text
                    textList[6] = control.currentIndex
                    focus = false
                    cpp_para.set_para("m_nTextColumn",textList[2])
                }

            }

            Text
            {
                x:295
                y:194
                height: 30
                width: 50

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("字体角度")
            }
            IconInput {
                id:textAngle//字体角度
                x:356
                y:194
                height: 30
                width: 100

                icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/rotate180.png"
                textheight: 28
                textfontsieze:12
                //visible: false
                input.onEditingFinished: {
                    textList[0]=textEdit.text
                    textList[1]=textheight.input.text
                    textList[2]=textColumn.input.text
                    textList[3]= myComboBox.displayText
                    textList[4]= myComboBox.currentIndex
                    textList[5]=textAngle.input.text
                    textList[6] = control.currentIndex
                    focus = false
                    cpp_para.set_para("m_nTextAngle",textList[5])
                }

            }
            Text {
                x: 458
                y: 194
                height: 30
                width: 50

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "Microsoft YaHei"
                color: "#FFFFFF"

                text: "（°）"
            }


        }

        Component.onCompleted: {
            var tIndex =parseInt(cpp_para.try_get_para("m_nCurTrueTypeIndex","0"))
            control.currentIndex = tIndex
            if(tIndex === 0){
                trueTypeList["TrueType"] = MaxLaserCam.get_fonts("TrueType字体-311")
                myComboBox.model = trueTypeList["TrueType"]
                var nFontIndex = parseInt(cpp_para.try_get_para("m_nTrueTypeFontIndex","0"))
                myComboBox.currentIndex = nFontIndex
                myComboBox.displayText = myComboBox.model[nFontIndex]

            }
            else if(tIndex === 1){
                trueTypeList["Single"] = MaxLaserCam.get_single_line_fonts()
                myComboBox.model = trueTypeList["Single"]
                var nSingleIndex = parseInt(cpp_para.try_get_para("m_nSingleFontIndex","0"))
                myComboBox.currentIndex = nSingleIndex
                myComboBox.displayText = myComboBox.model[nSingleIndex]
            }

            textheight.input.text = (cpp_para.try_get_para("m_nTextHeight","16"))
            textColumn.input.text = (cpp_para.try_get_para("m_nTextColumn","10"))
            textAngle.input.text = (cpp_para.try_get_para("m_nTextAngle","0"))

            textEdit.text = cpp_para.try_get_para("m_strCurTextEdit","hello")


//            trueTypeList["单线字体-8"] = cpp_para.try_get_para("单线字体-8", "Fonts").split(",")
//            trueTypeList["条形码字体-34"] = cpp_para.try_get_para("条形码字体-34", "Fonts").split(",")
            //myComboBox.displayText = cpp_para.try_get_para("m_strCurFont")
            //myComboBox.model = cpp_para.get_para("当前字体")

            cpp_tool.send_cmd("ProcessCad2D","Qml##text##update_text_tmp_info")

        }

        Connections{
            target: cpp_signal
            onSet_text_by_cpp:{//(textList)

//                textEdit.text = textList[0]
//                textheight.input.text = textList[1]
//                textColumn.input.text = textList[2]
//                textAngle.input.text = textList[5]
//                control.currentIndex = textList[6]
//                myComboBox.currentIndex =textList[4]


//                control.displayText = control.model[control.currentIndex]
//                myComboBox.displayText = myComboBox.model[myComboBox.currentIndex]

                cpp_para.set_para("m_strCurFont",textList[3])
            }

        }

    }

}
