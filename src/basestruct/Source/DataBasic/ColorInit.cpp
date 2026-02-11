#include "DataBasic/ColorInit.h"

CadColor::CadColor() {
    QColor tCadColor[256] =
    {
        QColor(SETCOLOR_1), QColor(SETCOLOR_2),     QColor(SETCOLOR_3),     QColor(SETCOLOR_4),
        QColor(SETCOLOR_5), QColor(SETCOLOR_6),     QColor(SETCOLOR_7),     QColor(SETCOLOR_8),
        QColor(SETCOLOR_9),	QColor(SETCOLOR_10),    QColor(SETCOLOR_11),	QColor(SETCOLOR_12),
        QColor(SETCOLOR_13),QColor(SETCOLOR_14),	QColor(SETCOLOR_15),    QColor(SETCOLOR_16),
        QColor(SETCOLOR_17),QColor(SETCOLOR_18),	QColor(SETCOLOR_19),	QColor(SETCOLOR_20),
        QColor(SETCOLOR_21),QColor(SETCOLOR_22),	QColor(SETCOLOR_23),	QColor(SETCOLOR_24), QColor(qRgb(255, 63, 0)), // 20
        QColor(qRgb(255,159,127)),   QColor(qRgb(204, 51, 0)),      QColor(qRgb(204,127,102)),   QColor(qRgb(153, 38, 0)),   QColor(qRgb(153, 95, 76)), // 25
        QColor(qRgb(127, 31, 0)),    QColor(qRgb(127, 79, 63)),     QColor(qRgb(76, 19, 0)),     QColor(qRgb(76, 47, 38)),   QColor(qRgb(255,127, 0)), // 30
        QColor(qRgb(255,191,127)),   QColor(qRgb(204,102, 0)),      QColor(qRgb(204,153,102)),   QColor(qRgb(153, 76, 0)),   QColor(qRgb(153,114, 76)), // 35
        QColor(qRgb(127, 63, 0)),    QColor(qRgb(127, 95, 63)),     QColor(qRgb(76, 38, 0)),     QColor(qRgb(76, 57, 38)),   QColor(qRgb(255,191, 0)), // 40
        QColor(qRgb(255,223,127)),   QColor(qRgb(204,153, 0)),      QColor(qRgb(204,178,102)),   QColor(qRgb(153,114, 0)),   QColor(qRgb(153,133, 76)), // 45
        QColor(qRgb(127, 95, 0)),    QColor(qRgb(127,111, 63)),     QColor(qRgb(76, 57, 0)),     QColor(qRgb(76, 66, 38)),   QColor(qRgb(255,255, 0)), // 50
        QColor(qRgb(255,255,127)),   QColor(qRgb(204,204, 0)),      QColor(qRgb(204,204,102)),   QColor(qRgb(153,153, 0)),   QColor(qRgb(153,153, 76)), // 55
        QColor(qRgb(127,127, 0)),    QColor(qRgb(127,127, 63)),     QColor(qRgb(76, 76, 0)),     QColor(qRgb(76, 76, 38)),   QColor(qRgb(191,255, 0)), // 60
        QColor(qRgb(223,255,127)),   QColor(qRgb(153,204, 0)),      QColor(qRgb(178,204,102)),   QColor(qRgb(114,153, 0)),   QColor(qRgb(133,153, 76)), // 65
        QColor(qRgb(95,127, 0)),     QColor(qRgb(111,127, 63)),     QColor(qRgb(57, 76, 0)),     QColor(qRgb(66, 76, 38)),   QColor(qRgb(127,255, 0)), // 70
        QColor(qRgb(191,255,127)),   QColor(qRgb(102,204, 0)),      QColor(qRgb(153,204,102)),   QColor(qRgb(76,153, 0)),    QColor(qRgb(114,153, 76)), // 75
        QColor(qRgb(63,127, 0)),     QColor(qRgb(95,127, 63)),      QColor(qRgb(38, 76, 0)),     QColor(qRgb(57, 76, 38)),   QColor(qRgb(63,255, 0)), // 80
        QColor(qRgb(159,255,127)),   QColor(qRgb(51,204, 0)),       QColor(qRgb(127,204,102)),   QColor(qRgb(38,153, 0)),    QColor(qRgb(95,153, 76)), // 85
        QColor(qRgb(31,127, 0)),     QColor(qRgb(79,127, 63)),      QColor(qRgb(19, 76, 0)),     QColor(qRgb(47, 76, 38)),   QColor(qRgb(0,255, 0)), // 90
        QColor(qRgb(127,255,127)),   QColor(qRgb(0,204, 0)),        QColor(qRgb(102,204,102)),   QColor(qRgb(0,153, 0)),     QColor(qRgb(76,153, 76)), // 95
        QColor(qRgb(0,127, 0)),      QColor(qRgb(63,127, 63)),      QColor(qRgb(0, 76, 0)),      QColor(qRgb(38, 76, 38)),   QColor(qRgb(0,255, 63)), //100
        QColor(qRgb(127,255,129)),   QColor(qRgb(0,204, 51)),       QColor(qRgb(102,204,127)),   QColor(qRgb(0,153, 38)),    QColor(qRgb(76,153, 95)), //105
        QColor(qRgb(0,127, 31)),     QColor(qRgb(63,127, 79)),      QColor(qRgb(0, 76, 19)),     QColor(qRgb(38, 76, 47)),   QColor(qRgb(0,255,127)), //110
        QColor(qRgb(127,255,191)),   QColor(qRgb(0,204,102)),       QColor(qRgb(102,204,153)),   QColor(qRgb(0,153, 76)),    QColor(qRgb(76,153,114)), //115
        QColor(qRgb(0,127, 63)),     QColor(qRgb(63,127, 95)),      QColor(qRgb(0, 76, 38)),     QColor(qRgb(38, 76, 57)),   QColor(qRgb(0,255,191)), //120
        QColor(qRgb(127,255,223)),   QColor(qRgb(0,204,153)),       QColor(qRgb(102,204,178)),   QColor(qRgb(0,153,114)),    QColor(qRgb(76,153,133)), //125
        QColor(qRgb(0,127, 95)),     QColor(qRgb(63,127,111)),      QColor(qRgb(0, 76, 57)),     QColor(qRgb(38, 76, 66)),   QColor(qRgb(0,255,255)), //130
        QColor(qRgb(127,255,255)),   QColor(qRgb(0,204,204)),       QColor(qRgb(102,204,204)),   QColor(qRgb(0,153,153)),    QColor(qRgb(76,153,153)), //135
        QColor(qRgb(0,127,127)),     QColor(qRgb(63,127,127)),      QColor(qRgb(0, 76, 76)),     QColor(qRgb(38, 76, 76)),   QColor(qRgb(0,191,255)), //140
        QColor(qRgb(127,223,255)),   QColor(qRgb(0,153,204)),       QColor(qRgb(102,178,204)),   QColor(qRgb(0,114,153)),    QColor(qRgb(76,133,153)), //145
        QColor(qRgb(0, 95,127)),     QColor(qRgb(63,111,127)),      QColor(qRgb(0, 57, 76)),     QColor(qRgb(38, 66, 76)),   QColor(qRgb(0,127,255)), //150
        QColor(qRgb(127,191,255)),   QColor(qRgb(0,102,204)),       QColor(qRgb(102,153,204)),   QColor(qRgb(0, 76,153)),    QColor(qRgb(76,114,153)), //155
        QColor(qRgb(0, 63,127)),     QColor(qRgb(63, 95,127)),      QColor(qRgb(0, 38, 76)),     QColor(qRgb(38, 57, 76)),   QColor(qRgb(0, 63,255)), //160
        QColor(qRgb(127,159,255)),   QColor(qRgb(0, 51,204)),       QColor(qRgb(102,127,204)),   QColor(qRgb(0, 38,153)),    QColor(qRgb(76, 95,153)), //165
        QColor(qRgb(0, 31,127)),     QColor(qRgb(63, 79,127)),      QColor(qRgb(0, 19, 76)),     QColor(qRgb(38, 47, 76)),   QColor(qRgb(0, 0,255)), //170
        QColor(qRgb(127,127,255)),   QColor(qRgb(0, 0,204)),        QColor(qRgb(102,102,204)),   QColor(qRgb(0, 0,153)),     QColor(qRgb(76, 76,153)), //175
        QColor(qRgb(0, 0,127)),      QColor(qRgb(63, 63,127)),      QColor(qRgb(0, 0, 76)),      QColor(qRgb(38, 38, 76)),   QColor(qRgb(63, 0,255)), //180
        QColor(qRgb(159,127,255)),   QColor(qRgb(51, 0,204)),       QColor(qRgb(127,102,204)),   QColor(qRgb(38, 0,153)),    QColor(qRgb(95, 76,153)), //185
        QColor(qRgb(31, 0,127)),     QColor(qRgb(79, 63,127)),      QColor(qRgb(19, 0, 76)),     QColor(qRgb(47, 38, 76)),   QColor(qRgb(127, 0,255)), //190
        QColor(qRgb(191,127,255)),   QColor(qRgb(102, 0,204)),      QColor(qRgb(153,102,204)),   QColor(qRgb(76, 0,153)),    QColor(qRgb(114, 76,153)), //195
        QColor(qRgb(63, 0,127)),     QColor(qRgb(95, 63,127)),      QColor(qRgb(38, 0, 76)),     QColor(qRgb(57, 38, 76)),   QColor(qRgb(191, 0,255)), //200
        QColor(qRgb(223,127,255)),   QColor(qRgb(153, 0,204)),      QColor(qRgb(178,102,204)),   QColor(qRgb(114, 0,153)),   QColor(qRgb(133, 76,153)), //205
        QColor(qRgb(95, 0,127)),     QColor(qRgb(111, 63,127)),     QColor(qRgb(57, 0, 76)),     QColor(qRgb(66, 38, 76)),   QColor(qRgb(255, 0,255)), //210
        QColor(qRgb(255,127,255)),   QColor(qRgb(204, 0,204)),      QColor(qRgb(204,102,204)),   QColor(qRgb(153, 0,153)),   QColor(qRgb(153, 76,153)), //215
        QColor(qRgb(127, 0,127)),    QColor(qRgb(127, 63,127)),     QColor(qRgb(76, 0, 76)),     QColor(qRgb(76, 38, 76)),   QColor(qRgb(255, 0,191)), //220
        QColor(qRgb(255,127,223)),   QColor(qRgb(204, 0,153)),      QColor(qRgb(204,102,178)),   QColor(qRgb(153, 0,114)),   QColor(qRgb(153, 76,133)), //225
        QColor(qRgb(127, 0, 95)),    QColor(qRgb(127, 63,111)),     QColor(qRgb(76, 0, 57)),     QColor(qRgb(76, 38, 66)),   QColor(qRgb(255, 0,127)), //230
        QColor(qRgb(255,127,191)),   QColor(qRgb(204, 0,102)),      QColor(qRgb(204,102,153)),   QColor(qRgb(153, 0, 76)),   QColor(qRgb(153, 76,114)), //235
        QColor(qRgb(127, 0, 63)),    QColor(qRgb(127, 63, 95)),     QColor(qRgb(76, 0, 38)),     QColor(qRgb(76, 38, 57)),   QColor(qRgb(255, 0, 63)), //240
        QColor(qRgb(255,127,159)),   QColor(qRgb(204, 0, 51)),      QColor(qRgb(204,102,127)),   QColor(qRgb(153, 0, 38)),   QColor(qRgb(153, 76, 95)), //245
        QColor(qRgb(127, 0, 31)),    QColor(qRgb(127, 63, 79)),     QColor(qRgb(76, 0, 19)),     QColor(qRgb(76, 38, 47)),   QColor(qRgb(51, 51, 51)), //250
        QColor(qRgb(91, 91, 91)) //255
    };
    for (int i = 0; i < 256; i++) {
        m_Color[i] = tCadColor[i];
    }
}
CadColor::~CadColor() {
}

QColor CadColor::GetCadColor(unsigned char nIndex)
{
    return m_Color[nIndex];
}

void CadColor::SetCadColor(QColor clrValue, int nIndex)
{
    m_Color[nIndex] = clrValue;
}
