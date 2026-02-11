import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    Rectangle {
        x: viewwidth + 10
        y: parent.top+5
        width: parent.width-20
        height: parent.height-10

        JComboBox_Text {
            id: axis
            x: 25
            y: 8
            tag: qsTr("电机轴选择:")
            para_name: "motor_axis"
            box.model: ["X", "Y", "Z", "U", "W", "K"]
            onIndex_change: {
                // 更改编号
                appendfix = ""+index
                // 刷新参数
                cpp_log.qml_fresh_parameter()
            }
        }
        // 第一个分割线
        Rectangle {
            x: 8
            y: 46
            height: 1
            width: parent.width
            color: "lightgray"
        }
        // 电机极性控制
        JComboBox_Text {
            x: 58
            y: 56
            tag: qsTr("方向极性:")
            para_name: "方向极性_"+appendfix
            para_table: "厂家参数_轴参数"
            box.model: ["负", "正"]
        }
        JComboBox_Text {
            x: 373
            y: 56
            width: 220
            tag: qsTr("控制方式:")
            para_name: "控制方式_"+appendfix
            para_table: "厂家参数_轴参数"
            box.model: ["脉冲+方向", "双脉冲"]
        }
        JComboBox_Text {
            x: 58
            y: 92
            tag: "限位极性:"
            para_name: "限位极性_"+appendfix
            para_table: "厂家参数_轴参数"
            box.model: ["负", "正"]
        }
        JInput_Suffix {
            x: 79
            y: 137
            tag: "幅面:"
            suffix: "mm"
            para_name: "幅面_"+appendfix
            para_table: "厂家参数_轴参数"

        }
        JInput_Suffix {
            x: 79
            y: 188
            tag: "原点偏移:"
            suffix: "mm"
            para_name: "原点偏移_"+appendfix
            para_table: "厂家参数_轴参数"
        }
        JInput_Autoset {
            id: steplen
            x: 81
            y: 239
            width: 152
            tag: "步距(um):"
            fontheight: 14
            para_name: "步距_"+appendfix
            para_table: "厂家参数_轴参数"

        }
        JButton_Text {

            x: 239
            y: 240
            width: 30
            height: 27
            radius: 0
            btn_text: qsTr("...")
            font_pSize: 14*dShowRatio_Min
            onClick: {

                add_qml("qrc:/SoftConfig/CalPulse.qml",
                        m_front,
                        {
                            "steplen": steplen
                        }
                        )
            }

        }
        JCheckBox {
            x: 383
            y: 207
            tag: "硬限位保护"
            para_name: "硬限位保护_"+appendfix
            para_table: "厂家参数_轴参数"
        }
        JCheckBox {
            x: 383
            y: 171
            width: 200
            tag: "PWM上升沿有效"
            para_name: "PWM上升沿有效_"+appendfix
            para_table: "厂家参数_轴参数"
        }
        JCheckBox {
            x: 383
            y: 135
            width: 200
            tag: "使能开机执行HOME"
            para_name: "使能开机执行HOME_"+appendfix
            para_table: "厂家参数_轴参数"
        }
        JCheckBox {
            x: 383
            y: 240
            width: 150
            tag: "伺服报警使能"
            para_name: "伺服报警使能_"+appendfix
            para_table: "厂家参数_轴参数"
        }
        // 第二个分割线
        Rectangle {
            x: 10
            y: 275
            height: 1
            width: parent.width
            color: "lightgray"
        }
        GroupBox {
            x: 10
            y: 284
            width: 598
            height: 127
//            font.pixelSize: 16
            font.pointSize: 12
            title: "速度设置"

            // 电机速度
            JInput_Suffix {
                x: 79
                y: 10
                tag: "起跳速度:"
                suffix: "mm/s"
                para_name: "起跳速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 352
                y: 10
                width: 240
                tag: "最大加速度:"
                suffix: "mm/s2"
                para_name: "最大加速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79
                y: 50
                tag: "最大速度:"
                suffix: "mm/s"
                para_name: "最大速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 352
                y: 50
                width: 240
                tag: "急停加速度:"
                suffix: "mm/s2"
                para_name: "急停加速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
        }
        GroupBox {
            x: 10
            y: 423
            width: 598
            height: 167
//            font.pixelSize: 16
            font.pointSize: 12
            title: "HOME设置"

            // 电机速度
            JInput_Suffix {
                x: 79
                y: 10
                tag: "慢速回零速度:"
                suffix: "mm/s"
                para_name: "慢速回零速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 352
                y: 10
                width: 240
                tag: "快速回零速度:"
                suffix: "mm/s"
                para_name: "快速回零速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79
                y: 50
                tag: "回退距离:"
                suffix: "mm"
                para_name: "HOME回退距离_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 352
                y: 50
                width: 240
                tag: "回零加速度:"
                suffix: "mm/s²"
                para_name: "回零加速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JCheckBox {
                x: 79
                y: 90
                width: 200
                tag: "正向回零"
                para_name: "正向回零_"+appendfix
                para_table: "厂家参数_轴参数"
            }


        }
        GroupBox {
            x: 10
            y: 603
            width: 598
            height: 207
//            font.pixelSize: 16
            font.pointSize: 12
            title: "按键"

            // 电机速度
            JInput_Suffix {
                x: 79
                y: 10
                tag: "起跳速度:"
                suffix: "mm/s"
                para_name: "起跳速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79
                y: 52
                tag: "加速度:"
                suffix: "mm/s2"
                para_name: "按键加速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79
                y: 93
                tag: "按键慢速移动速度:"
                suffix: "mm/s"
                para_name: "按键慢速速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79
                y: 134
                tag: "按键快速移动速度:"
                suffix: "mm/s"
                para_name: "按键快速速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }


            JCheckBox {
                x: 383
                y: 10
                tag: "按键反向"
                para_name: "按键反向_"+appendfix
                para_table: "厂家参数_轴参数"
            }

        }
    }
}
