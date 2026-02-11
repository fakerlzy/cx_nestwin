import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height


    ScrollView {
        x:0
        y:0
        anchors.margins: 3
        anchors.topMargin: 35
        height: 650
        anchors.rightMargin: 0
        contentHeight: 2000
        contentWidth: parent.width-6
        //visible: false
        clip: true

        ScrollBar.vertical:ScrollBar {
            anchors.right: parent.right
            anchors.rightMargin: 5
            height: parent.height
            width:20
            policy: ScrollBar.AlwaysOn
        }
        JTitleLine{
            x:10
            y:5
            width: 500
            height: 20
            title: qsTr("去除极小图形")
        }

        JCheckBox {
            x: 10
            y: 27
            width: 212
            height: 25
            tag: qsTr("自动去除文件中极小图形")
            para_name: "m_nAutoMicroCurve"

        }
        JInput_Suffix {
            x: 10
            y: 63
            height: 30
            width: 450
            tfontsize: 12
            tag: qsTr("微小图形尺寸范围:")
            suffix: "mm"
            para_name: "m_dMicroCurveLength"

        }

        JTitleLine {
            x: 0
            y: 100
            width: 500
            height: 20
            title: qsTr("去除重复线")
        }


        JCheckBox {
            x: 10
            y: 130
            width: 156
            height: 25
            tag: qsTr("自动去除重复线")
            para_name: "m_nEnableClearRepeat"

        }
        JInput_Suffix {
            x: 10
            y: 157
            height: 30
            width: 450
            tfontsize: 12
            tag: qsTr("去除精度(最大间距):")
            suffix: "mm"
            para_name: "m_dClearRepeatMaxDist"

        }



        JTitleLine {
            x: 10
            y: 209
            width: 500
            height: 20
            title: qsTr("合并相连线")
        }

        JCheckBox {
            x: 10
            y: 241
            width: 156
            height: 25
            tag: qsTr("自动合并相连线")
            para_name: "m_nEnableAutoCombine"

        }
        JInput_Suffix {
            x: 10
            y: 265
            height: 30
            width: 450
            tfontsize: 12
            tag: qsTr("合并精度(最大距离):")
            suffix: "mm"
            para_name: "m_dCombineMaxDist"

        }


        JTitleLine{
            x:10
            y:310
            width: 500
            height: 20
            title: qsTr("自动平滑")
        }




        JCheckBox {
            x: 10
            y: 346
            width: 212
            height: 25
            tag: qsTr("打开文件时自动曲线平滑")
            para_name: "m_nEnableAutoSmooth"
        }

        JInput_Suffix {
            x: 10
            y: 378
            height: 30
            width: 450
            tfontsize: 12
            tag: qsTr("平滑精度:")
            suffix: "mm"
            para_name: "m_dSmoothPrecision"

        }

        JTitleLine{
            x:10
            y:410
            width: 500
            height: 20
            title: qsTr("曲线起点与终点过近自动闭合")
        }




        JCheckBox {
            x: 10
            y: 466
            width: 212
            height: 25
            tag: qsTr("自动闭合")
            para_name: "m_nEnableAutoClose"
        }

        JInput_Suffix {
            x: 10
            y: 498
            height: 30
            width: 450
            tfontsize: 12
            tag: qsTr("闭合精度:")
            suffix: "mm"
            para_name: "m_dAutoClosePrecision"

        }


        JTitleLine{
            x:10
            y:556
            width: 500
            height: 20
            title: qsTr("导入图操作习惯")
        }


        JRadioButton{
            id:radio_import_type
            x:10
            y:591
            height: 108
            width: 300
            cell_width: 280
            cell_height: 30
            tspace: 5
            text_size: 16

            bk_color: "#00000000"
            tag_color: "black"
            radio_border_color:"black"
            radio_sel_color: "black"
            para_name: "m_nImportFileType"
            models: [qsTr("导入启用手动追加"),qsTr("导入时清空原数据并自动幅面中心对齐"),qsTr("导入时清空原数据并自动幅面原点对齐")]

            onClick: {

                cpp_tool.send_cmd("ProcessCad2D","Qml##init_cad_para##"+tIndex)

            }
        }


        JTitleLine{
            x:10
            y:705
            width: 500
            height: 20
            title: qsTr("导入图层号设置")

            JRadioButton{
                id:radio_import_layer
                x:10
                y:26
                height: 70
                width: 280
                cell_width: 260
                cell_height: 30
                tspace: 5
                text_size: 16

                bk_color: "#00000000"
                tag_color: "black"
                radio_border_color:"black"
                radio_sel_color: "black"
                para_name: "m_nImportLayerType"
                models: [qsTr("导入图形的图层号默认设置为:"),qsTr("导入保留原图层号")]

                onClick: {



                }
            }

            JInput_Suffix {
                x: 260
                y: 26
                height: 30
                width: 150
                tfontsize: 12
                tag_width: 0
                suffix_width: 50
                tag: qsTr("")
                suffix: qsTr("号")
                para_name: "m_nImportDefaultLayer"

            }
        }

        JTitleLine{
            x:10
            y:815
            width: 500
            height: 20
            title: qsTr("绘制文字设置")

            JRadioButton{
                id:radio_text_layer
                x:10
                y:26
                height: 70
                width: 280
                cell_width: 260
                cell_height: 30
                tspace: 5
                text_size: 16

                bk_color: "#00000000"
                tag_color: "black"
                radio_border_color:"black"
                radio_sel_color: "black"
                para_name: "m_nTextLayerType"
                models: [qsTr("绘制文字的图层号默认设置为:"),qsTr("绘制文字使用当前图层号")]

                onClick: {



                }
            }

            JInput_Suffix {
                x: 260
                y: 26
                height: 30
                width: 150
                tfontsize: 12
                tag_width: 0
                suffix_width: 50
                tag: qsTr("")
                suffix: qsTr("号")
                para_name: "m_nTextDefaultLayer"

            }
        }


    }

}
