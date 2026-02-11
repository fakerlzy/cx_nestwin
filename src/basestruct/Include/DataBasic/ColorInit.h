#ifndef COLORINIT_H
#define COLORINIT_H

#include "QColor"

#include "BaseStruct_global.h"

//#define  SETCOLOR_1				qRgb(30, 144, 255)
//#define  SETCOLOR_2				qRgb(0, 0, 255)
//#define  SETCOLOR_3				qRgb(255, 0, 0)
//#define  SETCOLOR_4				qRgb(0, 255, 0)
//#define  SETCOLOR_5				qRgb(250, 128, 114)
//#define  SETCOLOR_6				qRgb(255, 255, 0)
//#define  SETCOLOR_1				qRgb(255, 0, 0)
//#define  SETCOLOR_2				qRgb(255, 255, 0)
//#define  SETCOLOR_3				qRgb(0, 255, 0)
//#define  SETCOLOR_4				qRgb(0, 255, 255)
//#define  SETCOLOR_5				qRgb(0, 0, 255)
//#define  SETCOLOR_6				qRgb(255, 0, 255)
#define  SETCOLOR_1				qRgb(187, 187, 187)
#define  SETCOLOR_2				qRgb(85, 239, 239)
#define  SETCOLOR_3				qRgb(239, 85, 239)
#define  SETCOLOR_4				qRgb(0, 239, 0)
#define  SETCOLOR_5				qRgb(85, 85, 239)
#define  SETCOLOR_6				qRgb(239, 170, 00)
#define  SETCOLOR_7				qRgb(30,144,255)
#define  SETCOLOR_8				qRgb(0, 128, 92)
#define  SETCOLOR_9				qRgb(128, 128, 128)
#define  SETCOLOR_10			qRgb(219, 118, 152)
#define  SETCOLOR_11			qRgb(250, 144, 87)
#define  SETCOLOR_12			qRgb(176, 158, 250)
#define  SETCOLOR_13			qRgb(234, 210, 219)
#define  SETCOLOR_14			qRgb(100, 110, 230)
#define  SETCOLOR_15			qRgb(213, 251, 180)
#define  SETCOLOR_16			qRgb(250, 60, 120)
#define  SETCOLOR_17			qRgb(219, 118, 39)
#define  SETCOLOR_18			qRgb(136, 115, 222)
#define  SETCOLOR_19			qRgb(117, 221, 115)
#define  SETCOLOR_20			qRgb(179, 160, 117)

#define  SETCOLOR_21			qRgb(194, 24, 182)
#define  SETCOLOR_22			qRgb(0, 23, 161)
#define  SETCOLOR_23			qRgb(161, 21, 122)
#define  SETCOLOR_24			qRgb(140, 73, 110)

//#define  COLORKINDNUM           12 //颜色种类

class BASESTRUCT_EXPORT CadColor {
public:
    CadColor();
    ~CadColor();
    QColor m_Color[256];
    QColor GetCadColor(unsigned char nIndex);
    void SetCadColor(QColor clrValue, int nIndex);
};

#endif // COLORINIT_H
