#ifndef CRECTEX_H
#define CRECTEX_H

#include <qdatastream.h>
#include <qpoint.h>
#include <QDir>
#include "CLineEx.h"
#include "BaseStruct_global.h" 

//////////////////////////////////////////////////////////////////////////
//自定义矩形框类
class BASESTRUCT_EXPORT CRectEx
{
public:
    int Xmin = 0;
    int Ymin = 0;
    int Xmax = 0;
    int Ymax = 0;

public:
    CRectEx();
    CRectEx(int xmin, int ymin, int xmax, int ymax);	//直接设置矩形框
    CRectEx(QPoint point, int w, int h);					//通过中心点和矩形框的宽高来设置矩形框
    CRectEx(QPoint point1, QPoint point2);						//通过任意两点设置矩形框
    ~CRectEx();
public:
    int Width(void);											//获取矩形框宽度
    int Height(void);										//获取矩形框高度
    QPoint MinPoint(void);										//获取矩形框左下点
    QPoint MaxPoint(void);										//获取矩形框右上点
    QPoint CenterPoint();									//获取矩形框中心点
    bool IsRectEmpty(void);										//矩形框是否覆盖的区域为空，当矩形宽或高为0时，返回TRUE;
    bool PtInRect(QPoint point, int err = 0.001);				//按设置误差精度(默认为1um)判断点是否在矩形框内
    bool EqualRect(CRectEx rect, int err = 0.001);				//按设置误差精度(默认为1um)判断两矩形框是否完全相等
    QPoint GetRectLessDistPt(QPoint pt);//					//获取离输入点最近的外框顶点坐标
    //矩形框缩放，正值代表放大，负值代表缩小
    void InflateRect(int x, int y);								//设置矩形在X和Y方向缩放值
    void InflateRect(int Nx, int Px, int Ny, int Py);			//设置矩形框在四个方向上缩放值

    void NormalizeRect(void);											//矩形框标准化，使矩形框的Xmin<=Xmax,Ymin<=Ymax
    void OffsetRect(int x, int y);									//矩形框偏移
    void OffsetRect(QPoint point);

    bool IntersectRect(CRectEx rect2, CRectEx& InterRect);	//求两矩形框的相交区域
    CRectEx UnionRect(CRectEx rect1, CRectEx rect2);						//返回合并后的矩形框
    void AddRect(CRectEx rect);											//在当前矩形框基础上合并输入矩形框
    bool IsInclude(CRectEx rect, double err = 0.01);							//是否包含指定矩形框

    void Drag(int x, int y, int ratiox, int ratioy);			//当前矩形框相对于指定点缩放
    //当前矩形框相对于指定点旋转
    void Rotate(int x, int y, double angle);
    //参数2. 外扩方框或内缩方框
    QPoint GetDragPoint(unsigned short nBlock, int nLen = 0);								//获取指定特殊位置点(9点,0-8)
    QPoint GetRectPoint(unsigned short nBlock, int nCoor);

    void ResetRect();

    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);

    bool isValid();

    //    void Serialize(CArchive &ar);
};

#endif // CRECTEX_H
