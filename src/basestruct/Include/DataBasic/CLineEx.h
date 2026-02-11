#ifndef CLINEEX_H
#define CLINEEX_H

#include "CRectEx.h"

#include "BaseStruct_global.h"

#define DATA_UNIT_TMP 100000.0

class BASESTRUCT_EXPORT SDPoint
{
public:
    SDPoint();
    SDPoint(double tx, double ty);

    int X_um();
    int Y_um();

    double x;//毫米为单位
    double y;

    friend SDPoint operator + (const SDPoint& vertex1, const SDPoint& vertex2)
    {
        SDPoint temp;
        temp.x = vertex1.x + vertex2.x;
        temp.y = vertex1.y + vertex2.y;
        return temp;
    }

    friend SDPoint operator * (const double& d, const SDPoint& vertex)
    {
        SDPoint temp;
        temp.x = d * vertex.x;
        temp.y = d * vertex.y;
        return temp;
    }
    friend SDPoint operator * (const SDPoint& vertex1, const SDPoint& vertex2)
    {
        SDPoint temp;
        temp.x = vertex1.x * vertex2.x;
        temp.y = vertex1.y * vertex2.y;
        return temp;
    }
    friend SDPoint operator - (const SDPoint& vertex1, const SDPoint& vertex2)
    {
        SDPoint temp;
        temp.x = vertex1.x - vertex2.x;
        temp.y = vertex1.y - vertex2.y;
        return temp;
    }
    friend bool operator == (const SDPoint& vertex1, const SDPoint& vertex2)
    {
        int tx1 = int(vertex1.x * DATA_UNIT_TMP);
        int tx2 = int(vertex2.x * DATA_UNIT_TMP);
        int ty1 = int(vertex1.y * DATA_UNIT_TMP);
        int ty2 = int(vertex2.y * DATA_UNIT_TMP);

        if (tx1 == tx2 && ty1 == ty2)
            return true;
        else
            return false;
    }
    friend bool operator != (const SDPoint& vertex1, const SDPoint& vertex2)
    {
        int tx1 = int(vertex1.x * DATA_UNIT_TMP);
        int tx2 = int(vertex2.x * DATA_UNIT_TMP);
        int ty1 = int(vertex1.y * DATA_UNIT_TMP);
        int ty2 = int(vertex2.y * DATA_UNIT_TMP);

        if (tx1 == tx2 && ty1 == ty2)
            return false;
        else
            return true;
    }
};

class BASESTRUCT_EXPORT CLineEx
{
public:
    CLineEx();
    ~CLineEx();
    CLineEx(SDPoint point1, SDPoint point2);
    CLineEx(QPoint point1, QPoint point2);

    void MoveLine(int offsetx, int offsety);					//线段平移
    void Rotate(int x, int y, int angle);				//线段旋转
    bool IsPoint(int err = 1);								//线段是否为一点
    SDPoint GetLinePoint(int t);								//取线段上指定t的数据点,t在线段上的范围[0,1]
    void InsertPoint(int t, CLineEx& line1, CLineEx& line2);	//在线段指定位置将线段分为两个线段
    int GetLength(void);										//计算线段长度
    void InvertDir(void);										//线段反向

    SDPoint decasteljau(SDPoint* coeff, int t);
    void draw_bezier_curve(SDPoint* coeff);

    void OptLine(QList<CLineEx>* pList, int precision, bool bSmooth = false);		//输出线段(直线直接输出，其他曲线按设置的精度进行细分后输出)
    bool HitTest(SDPoint pt, int precision, int& t, int strt_t = 0, int end_t = 1);	//测试点是否在线段上
    QPoint GetQpt1();
    QPoint GetQpt2();

    double mult(double x1, double y1, double x2, double y2, double x3, double y3) {
        return (x1 - x3) * (y2 - y3) - (x2 - x3) * (y1 - y3);
    }
    bool fun(CLineEx tline) {
        if (qMax(this->pt1.x, this->pt2.x) < qMin(tline.pt1.x, tline.pt2.x)) return false;
        if (qMax(this->pt1.y, this->pt2.y) < qMin(tline.pt1.y, tline.pt2.y)) return false;
        if (qMax(tline.pt1.x, tline.pt2.x) < qMin(this->pt1.x, this->pt2.x)) return false;
        if (qMax(this->pt1.y, tline.pt2.y) < qMin(this->pt1.y, this->pt2.y)) return false;
        if (mult(tline.pt1.x, tline.pt1.y, this->pt2.x, this->pt2.y, this->pt1.x, this->pt1.y) *
            mult(this->pt2.x, this->pt2.y, tline.pt2.x, tline.pt2.y, this->pt1.x, this->pt1.y) < 0) return false;
        if (mult(this->pt1.x, this->pt1.y, tline.pt2.x, tline.pt2.y, tline.pt1.x, tline.pt1.y) *
            mult(tline.pt2.x, tline.pt2.y, this->pt2.x, this->pt2.y, tline.pt1.x, tline.pt1.y) < 0) return  false;
        return true;
    }

    int m_nLnType;
    SDPoint pt1;
    SDPoint pt2;
};

#endif // CLINEEX_H
