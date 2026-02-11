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
        y:3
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
            y:4
            width: 500
            height: 20
            title: qsTr("连续操作")


            JCheckBox {
                x: 10
                y: 39
                width: 212
                height: 25
                tag: qsTr("单点绘图启用连续画点")
                para_name: "m_nDrawPointSerial"

            }
            JCheckBox {
                x: 10
                y: 79
                width: 239
                height: 25
                tag: qsTr("单点打断曲线启用连续打断")
                para_name: "m_nBreakCurveSerial"

            }
            JCheckBox {
                x: 10
                y: 119
                width: 212
                height: 25
                tag: qsTr("复制图形启用连续粘贴")
                para_name: "m_nCopyCurveSerial"

            }

            JCheckBox {
                x: 10
                y: 159
                width: 212
                height: 25
                tag: qsTr("倒角启用连续操作")
                para_name: "m_nManualChamferSerial"

            }

            JCheckBox {
                x: 10
                y: 199
                width: 212
                height: 25
                tag: qsTr("冷却点启用连续操作")
                para_name: "m_nCoolPointSerial"

            }


            JCheckBox {
                x: 10
                y: 239
                width: 212
                height: 25
                tag: qsTr("修改起点启用连续操作")
                para_name: "m_nModifyStartSerial"

            }

            JCheckBox {
                x: 10
                y: 279
                width: 212
                height: 25
                tag: qsTr("裁剪曲线启用连续操作")
                para_name: "m_nModifyCutCurveSerial"

            }
        }


        JTitleLine {
            x: 10
            y: 325
            width: 500
            height: 20
            title: qsTr("捕捉")


            JCheckBox {
                x: 10
                y: 40
                width: 212
                height: 25
                tag: qsTr("启用捕捉网格节点")
                para_name: "m_nEnableCatchGridPt"

            }
            JInput_Suffix {
                x: 0
                y: 80
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("网格节点捕捉像素范围")
                suffix: qsTr("像素")
                para_name: "m_nGridCatchWidth"

            }

            JCheckBox {
                x: 10
                y: 140
                width: 212
                height: 25
                tag: qsTr("启用捕捉图形节点")
                para_name: "m_nEnableCatchDrawPt"

            }
            JCheckBox {
                x: 250
                y: 140
                width: 212
                height: 25
                tag: qsTr("启用捕捉图形线段中点")
                para_name: "m_nEnableCatchLineCenterPt"
                visible: false
            }
            JInput_Suffix {
                x: 0
                y: 179
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("图形节点捕捉像素范围")
                suffix: qsTr("像素")
                para_name: "m_nDrawCatchWidth"

            }
        }




        JTitleLine {
            x: 10
            y: 558
            width: 500
            height: 20
            title: qsTr("其他")
            JButton_Text {

                x:10
                y:30
                width: 140
                height: 30
                radius: 2
                btn_text: qsTr("恢复默认颜色")
                font_pSize:16
                onClick: {
                    cpp_tool.send_cmd("ProcessCad2D","Qml##set_default_color##0")
                }
            }

            JCheckBox {
                x: 10
                y: 70
                width: 262
                height: 25
                tag: qsTr("新建功能启用创建新CAD选项卡")
                para_name: "m_nEnableCreatNewCad"

            }
            JCheckBox {
                x: 10
                y: 110
                width: 212
                height: 25
                tag: qsTr("启用图层管理功能")
                para_name: "m_nEnableLayerMge"

            }

            JCheckBox {
                x: 10
                y: 150
                width: 282
                height: 25
                tag: qsTr("使能单个图形对齐为停靠幅面边缘")
                para_name: "m_nEnableAlignSingleCurve"

            }

            JCheckBox {
                x: 10
                y: 190
                width: 232
                height: 25
                tag: qsTr("选中图形时使能外框辅助图标")
                para_name: "m_nEnableSelCurveIcon"

            }

        }

        JTitleLine {
            x: 10
            y: 790
            width: 500
            height: 20
            title: qsTr("日志文件保存路径")

            JButton_Text{
                x:10
                y:25
                width: 80
                height: 30
                btn_text: qsTr("选择路径")
                font_pSize:14
                radius: 1
                onClick: {
                    cpp_tool.send_cmd("MaxLaserCam","Qml##set_log_path")
                }
            }
            JText_WordWrap{
                x: 95
                y: 25
                width: 400
                height: 30
                tag_width:0
                text_size:16
                para_name: "m_strLogFilePath"
                value_align: "left"
            }
        }


        JTitleLine {
            x: 10
            y: 850
            width: 500
            height: 20
            title: qsTr("yzt文件手动保存路径")

            JButton_Text{
                x:10
                y:25
                width: 80
                height: 30
                btn_text: qsTr("选择路径")
                font_pSize:14
                radius: 1
                onClick: {
                    cpp_tool.send_cmd("MaxLaserCam","Qml##set_project_path")
                }
            }
            JText_WordWrap{
                x: 95
                y: 25
                width: 400
                height: 30
                tag_width:0
                text_size:16
                para_name: "m_strProjectPath"
                value_align: "left"
            }

        }

        JTitleLine {
            x: 10
            y: 910
            width: 500
            height: 20
            title: qsTr("yzt文件自动保存路径")

            JButton_Text{
                x:10
                y:25
                width: 80
                height: 30
                btn_text: qsTr("选择路径")
                font_pSize:14
                radius: 1
                onClick: {
                    cpp_tool.send_cmd("MaxLaserCam","Qml##set_project_path_auto")
                }
            }
            JText_WordWrap{
                x: 95
                y: 25
                width: 400
                height: 30
                tag_width:0
                text_size:16
                para_name: "m_strProjectAutoPath"
                value_align: "left"
            }

        }

        JTitleLine {
            x: 10
            y: 970
            width: 500
            height: 20
            title: qsTr("键盘操作")

            JInput_Suffix {
                x: 0
                y: 20
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘WASD键移动图形距离")
                suffix: qsTr("mm")
                para_name: "m_dKey_WASD_MoveCurveStep"

            }

            JInput_Suffix {
                x: 0
                y: 70
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘方向键移动图形距离")
                suffix: qsTr("mm")
                para_name: "m_dKeyDir_MoveCurveStep"

            }

            JInput_Suffix {
                x: 0
                y: 120
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘R健旋转角度值")
                suffix: qsTr("度")
                para_name: "m_dKey_R_RotateStep"

            }

            JInput_Suffix {
                x: 0
                y: 170
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘CR健旋转角度值")
                suffix: qsTr("度")
                para_name: "m_dKey_CR_RotateStep"

            }

        }


    }

}
