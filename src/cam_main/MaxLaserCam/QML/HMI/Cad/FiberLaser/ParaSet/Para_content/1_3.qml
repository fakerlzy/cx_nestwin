import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Window 2.2
import JHQML 1.0

Page {
    id: pageRoot
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height
    focus: true

    // 清除输入框焦点的函数
    function clearInputFocus() {
        console.log("clearInputFocus called")
        // 尝试通过 Window 访问当前焦点项
        var window = Window.window
        if (window && window.activeFocusItem) {
            console.log("Current focus item: " + window.activeFocusItem)
            window.activeFocusItem.focus = false
        }
        // 隐藏输入法
        Qt.inputMethod.hide()
        // 让 pageRoot 获取焦点作为备选
        pageRoot.forceActiveFocus()
    }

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
                width: 212
                height: 25
                tag: qsTr("排序使能图层顺序")
                para_name: "m_nEnableLayerPieceSort"

            }

            JCheckBox {
                x: 10
                y: 190
                width: 282
                height: 25
                tag: qsTr("使能单个图形对齐为停靠幅面边缘")
                para_name: "m_nEnableAlignSingleCurve"

            }

            JCheckBox {
                x: 10
                y: 230
                width: 232
                height: 25
                tag: qsTr("选中图形时使能外框辅助图标")
                para_name: "m_nEnableSelCurveIcon"

            }

            JCheckBox {
                x: 10
                y: 270
                width: 232
                height: 25
                tag: qsTr("启用模板功能")
                para_name: "m_nEnableVisionTemplate"

            }
            JCheckBox {
                x: 10
                y: 310
                width: 232
                height: 25
                tag: qsTr("启用套料功能")
                para_name: "m_nEnableNest"

            }
            JCheckBox {
                x: 10
                y: 350
                width: 232
                height: 25
                tag: qsTr("绘图总是默认使用大图层")
                para_name: "m_nDrawUseLargeLayer"

            }

        }

        JTitleLine {
            x: 10
            y: 1020
            width: 500
            height: 20
            title: qsTr("日志文件保存路径")

            JButton_Text{
                x:10
                y:30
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
                y: 30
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
            y: 1100
            width: 500
            height: 20
            title: qsTr("yzt文件手动保存路径")

            JButton_Text{
                x:10
                y:30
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
                y: 30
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
            y: 1180
            width: 500
            height: 20
            title: qsTr("yzt文件自动保存路径")

            JButton_Text{
                x:10
                y:30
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
                y: 30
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
            y: 1240
            width: 500
            height: 20
            title: qsTr("文件导出路径")

            JButton_Text{
                x:10
                y:30
                width: 80
                height: 30
                btn_text: qsTr("选择路径")
                font_pSize:14
                radius: 1
                onClick: {
                    cpp_tool.send_cmd("MaxLaserCam","Qml##set_file_export_path")
                }
            }
            JText_WordWrap{
                x: 95
                y: 30
                width: 400
                height: 30
                tag_width:0
                text_size:16
                para_name: "m_strFileExportPath"
                value_align: "left"
            }

        }

        JTitleLine {
            x: 10
            y: 1300
            width: 500
            height: 20
            title: qsTr("键盘操作")

            JInput_Suffix {
                x: 0
                y: 30
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘WASD键移动图形距离")
                suffix: qsTr("mm")
                para_name: "m_dKey_WASD_MoveCurveStep"
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 1000

            }

            JInput_Suffix {
                x: 0
                y: 80
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘方向键移动图形距离")
                suffix: qsTr("mm")
                para_name: "m_dKeyDir_MoveCurveStep"
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 1000

            }

            JInput_Suffix {
                x: 0
                y: 130
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘R健旋转角度值")
                suffix: qsTr("度")
                para_name: "m_dKey_R_RotateStep"
                enable_value_lmt: 1
                min_value_lmt: 0.01
                max_value_lmt: 360

            }

            JInput_Suffix {
                x: 0
                y: 180
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("键盘CR健旋转角度值")
                suffix: qsTr("度")
                para_name: "m_dKey_CR_RotateStep"
                enable_value_lmt: 1
                min_value_lmt: 0.01
                max_value_lmt: 360

            }

        }

        JTitleLine {
            x: 10
            y: 1540
            width: 500
            height: 20
            title: qsTr("缩略图设置")

            JInput_Suffix {
                x: 0
                y: 30
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("缩略图放大分辨率")
                suffix: qsTr("像素")
                para_name: "m_nScalePictureSize"
                enable_value_lmt: 1
                min_value_lmt: 100
                max_value_lmt: 10000

            }

        }



        JTitleLine {
            x: 10
            y: 1640
            width: 500
            height: 20
            title: qsTr("模拟功能设置")

            JInput_Suffix {
                x: 0
                y: 30
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("模拟节点间距")
                suffix: qsTr("mm")
                para_name: "m_dSimulatePtDist"
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 100

            }
            JInput_Suffix {
                x: 0
                y: 80
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("模拟节点最大间距")
                suffix: qsTr("mm")
                para_name: "m_dSimulatePtMaxDist"
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 1000

            }
            JInput_Suffix {
                x: 0
                y: 130
                height: 30
                tfontsize: 12
                width: 289
                tag: qsTr("模拟节点最小间距")
                suffix: qsTr("mm")
                para_name: "m_dSimulatePtMinDist"
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 10

            }

        }
    }

    // 覆盖层 - 点击任意位置让输入框失去焦点
    // 必须放在所有内容之后，这样它在渲染层级最上方
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        // 使用 onPressed 而不是 onClicked，因为 onClicked 可能被吞掉
        onPressed: {
            console.log("Overlay MouseArea pressed")
            pageRoot.clearInputFocus()
            // 设置为 false 让事件继续传递给下层
            mouse.accepted = false
        }
    }

}
