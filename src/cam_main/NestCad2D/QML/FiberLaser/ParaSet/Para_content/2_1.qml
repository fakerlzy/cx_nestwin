import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: 480*dShowRatio_W
    height: parent.height


    Rectangle {
        x: viewwidth + 10*dShowRatio_W
        y: 5*dShowRatio_H
        width: parent.width-20*dShowRatio_W
        height: parent.height-10*dShowRatio_H

        JComboBox_Text {
            id: axis
            x: 29*dShowRatio_W
            y: 10*dShowRatio_H
            width: 274*dShowRatio_W
            height: 30*dShowRatio_H
            tag: qsTr("电机轴选择:")
            para_name: "motor_axis"
            box.model: ["X", "Y", "Z", "W"]
            onIndex_change: {
                // 更改编号
                appendfix = ""+index
                // 刷新参数
                param_mge.refresh_para()
            }
        }

        // 第一个分割线
        Rectangle {
            x: 8*dShowRatio_W
            y: 46*dShowRatio_H
            height: 1
            width: parent.width
            color: "lightgray"
        }

        // 电机极性控制
//        JComboBox_Text {
//            x: 50
//            y: 56
//            width: 233
//            height: 30
//            tag: "方向极性:"
//            para_name: "m_nMotorDir_"+appendfix
//            box.model: ["负", "正"]
//        }
//        JComboBox_Text {
//            x: 49
//            y: 146
//            width: 234
//            height: 30
//            tag: "控制方式:"
//            para_name: "m_nCtrlMode_"+appendfix
//            box.model: ["脉冲+方向", "双脉冲"]
//        }
        JComboBox_Text {
            x: 29*dShowRatio_W
            y: 57*dShowRatio_H
            width: 274*dShowRatio_W
            height: 30*dShowRatio_H
            tag:  qsTr("正限位极性:")
            para_name: "m_nPLimtDir_"+appendfix
            box.model: [qsTr("GND_Level"), qsTr("High_Level")]
        }
        JComboBox_Text {
            x: 29*dShowRatio_W
            y: 101*dShowRatio_H
            width: 274*dShowRatio_W
            height: 30*dShowRatio_H
            tag: qsTr("负限位极性:")
            para_name: "m_nNLimtDir_"+appendfix
            box.model: [qsTr("GND_Level"), qsTr("High_Level")]
        }
//        JInput_Suffix {
//            x: 79
//            y: 137
//            tag: "幅面:"
//            suffix: "mm"
//            para_name: "幅面_"+appendfix
//            para_table: "厂家参数_轴参数"

//        }
        JInput_Suffix {
            id: motorspeed
            x: 29*dShowRatio_W
            y: 141*dShowRatio_H
            width: 348*dShowRatio_W
            height: 28*dShowRatio_H
            tag: qsTr("单轴速度:")
            para_name: "m_dMotorSpeed_"+appendfix
            suffix: "mm/s"
        }
        JInput_Suffix {
            id: steplen
            x: 29*dShowRatio_W
            y: 180*dShowRatio_H
            width: 348*dShowRatio_W
            height: 28*dShowRatio_H
            tag: qsTr("脉冲当量:")
            para_name: "m_dPulLen_"+appendfix
            suffix: ""
        }
        JButton_Text {

            x: 311*dShowRatio_W
            y: 181*dShowRatio_H
            width: 30*dShowRatio_W
            height: 27*dShowRatio_H
            radius: 0
            btn_text: qsTr("...")
            font_pSize: 14*dShowRatio_W
            onClick: {

                add_qml("qrc:/SoftConfig/CalPulse.qml",m_front,{"steplen": steplen})
            }

        }

//        JCheckBox {
//            x: 383
//            y: 207
//            tag: "硬限位保护"
//            para_name: "硬限位保护_"+appendfix
//            para_table: "厂家参数_轴参数"
//        }
//        JCheckBox {
//            x: 383
//            y: 171
//            width: 200
//            tag: "PWM上升沿有效"
//            para_name: "PWM上升沿有效_"+appendfix
//            para_table: "厂家参数_轴参数"
//        }
//        JCheckBox {
//            x: 383
//            y: 135
//            width: 200
//            tag: "使能开机执行HOME"
//            para_name: "使能开机执行HOME_"+appendfix
//        }
        JCheckBox {
            x: 17*dShowRatio_W
            y: 213*dShowRatio_H
            width: 540*dShowRatio_W
            height: 30*dShowRatio_H
            tag:  qsTr("伺服报警使能")
            visible: false
            para_name: "m_nEnableServoAlarm_"+appendfix
        }
        JCheckBox {
            x: 17*dShowRatio_W
            y: 255*dShowRatio_H
            width: 540*dShowRatio_W
            height: 30*dShowRatio_H
            tag: qsTr("坐标刷新显示实际位置")
            visible: false
            para_name: "m_nShowActPos_"+appendfix

        }
        JCheckBox {
            x: 17*dShowRatio_W
            y: 297*dShowRatio_H
            width: 540*dShowRatio_W
            height: 30*dShowRatio_H
            tag: qsTr("实际位置使用内部计数器")
            visible: false
            para_name: "m_nActPosUseFPGA_"+appendfix

        }

        // 第二个分割线
        Rectangle {
            x: 0
            y: 345*dShowRatio_H
            height: 1
            width: parent.width
            color: "lightgray"
        }

        GroupBox {
            x: 4*dShowRatio_W
            y: 375*dShowRatio_W
            width: parent.width-10*dShowRatio_W
            height: 237*dShowRatio_H
//            font.pixelSize: 16
            font.pointSize: 12*dShowRatio_Min
            font.family: localFont.name
            title:  qsTr("HOME设置")

            // 电机速度
            JInput_Suffix {
                x: 10*dShowRatio_W
                y: 10*dShowRatio_H
                width: 360*dShowRatio_W
                height: 30*dShowRatio_H
                tag:  qsTr("慢速回零速度:")
                suffix: "mm/s"
                para_name: "m_dSlowHomeSpeed_"+appendfix
            }
            JInput_Suffix {
                x: 10*dShowRatio_W
                y: 45*dShowRatio_H
                width: 360*dShowRatio_W
                height: 30*dShowRatio_H
                tag: qsTr("快速回零速度:")
                suffix: "mm/s"
                para_name: "m_dFastHomeSpeed_"+appendfix
            }
            JInput_Suffix {
                x: 10*dShowRatio_W
                y: 80*dShowRatio_H
                width: 360*dShowRatio_W
                height: 30*dShowRatio_H
                tag: qsTr("回零加速度:")
                suffix: "mm/s²"
                para_name: "m_dHomeAcc_"+appendfix
            }
            JInput_Suffix {
                x: 10*dShowRatio_W
                y: 115*dShowRatio_H
                width: 360*dShowRatio_W
                height: 30*dShowRatio_H
                tag: qsTr("回退距离:")
                suffix: "mm"
                para_name: "m_dBackMoveLen_"+appendfix
            }

//            JCheckBox {
//                x: 79
//                y: 90
//                width: 200
//                tag: "正向回零"
//                para_name: "正向回零_"+appendfix
//                para_table: "厂家参数_轴参数"
//            }
            JInput_Suffix {
                x: 10*dShowRatio_W
                y: 150*dShowRatio_H
                width: 360*dShowRatio_W
                height: 30*dShowRatio_H
                tag: qsTr("原点偏移:")
                suffix: "mm"
                para_name: "m_dHomeOffset_"+appendfix
            }


        }


        GroupBox {
            x: 10*dShowRatio_W
            y: 603*dShowRatio_H
            width: 598*dShowRatio_W
            height: 207*dShowRatio_H
//            font.pixelSize: 16
            font.pointSize: 12
            title: "按键"
            visible: false
            // 电机速度
            JInput_Suffix {
                x: 79*dShowRatio_W
                y: 10*dShowRatio_H
                tag: "起跳速度:"
                suffix: "mm/s"
                para_name: "起跳速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79*dShowRatio_W
                y: 52*dShowRatio_H
                tag: "加速度:"
                suffix: "mm/s2"
                para_name: "按键加速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79*dShowRatio_W
                y: 93*dShowRatio_H
                tag: "按键慢速移动速度:"
                suffix: "mm/s"
                para_name: "按键慢速速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }
            JInput_Suffix {
                x: 79*dShowRatio_W
                y: 134*dShowRatio_H
                tag: "按键快速移动速度:"
                suffix: "mm/s"
                para_name: "按键快速速度_"+appendfix
                para_table: "厂家参数_轴参数"
            }


            JCheckBox {
                x: 383*dShowRatio_W
                y: 10*dShowRatio_H
                tag: "按键反向"
                para_name: "按键反向_"+appendfix
                para_table: "厂家参数_轴参数"
            }

        }








    }



}
