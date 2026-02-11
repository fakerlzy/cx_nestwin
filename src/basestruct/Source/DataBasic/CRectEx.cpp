#include "DataBasic/CRectEx.h"

#include "DataBasic/ElementBase.h"

#include <qmath.h>

CRectEx::CRectEx()
{
    Xmin = 0;
    Ymin = 0;
    Xmax = 0;
    Ymax = 0;
}
//直接设置矩形框
CRectEx::CRectEx(int xmin, int ymin, int xmax, int ymax)
{
    Xmin = xmin;
    Ymin = ymin;
    Xmax = xmax;
    Ymax = ymax;
}

//通过中心点和矩形框的宽高来设置矩形框
CRectEx::CRectEx(QPoint point, int w, int h)
{
    Xmin = point.x() - w / 2;
    Ymin = point.y() - h / 2;
    Xmax = point.x() + w / 2;
    Ymax = point.y() + h / 2;
}
//通过任意两点设置矩形框
CRectEx::CRectEx(QPoint point1, QPoint point2)
{
    Xmax = point1.x() >= point2.x() ? point1.x() : point2.x();
    Xmin = point1.x() < point2.x() ? point1.x() : point2.x();
    Ymax = point1.y() >= point2.y() ? point1.y() : point2.y();
    Ymin = point1.y() < point2.y() ? point1.y() : point2.y();
}

CRectEx::~CRectEx()
{
}
//获取矩形框宽度
int CRectEx::Width(void)
{
    int tResult = 0;
    tResult = Xmax - Xmin;

    return tResult;
}
//获取矩形框高度
int CRectEx::Height(void)
{
    int tResult = 0;

    tResult = Ymax - Ymin;
    return tResult;
}
//获取矩形框左下点
QPoint CRectEx::MinPoint(void)
{
    QPoint tResult;
    tResult.setX(Xmin);
    tResult.setY(Ymax);

    return tResult;
}
//获取矩形框右上点
QPoint CRectEx::MaxPoint(void)
{
    QPoint tResult;

    tResult.setX(Xmax);
    tResult.setY(Ymin);
    return tResult;
}
//获取矩形框中心点
QPoint CRectEx::CenterPoint()
{
    QPoint tResult;
    tResult.setX(Xmin + (Xmax - Xmin) / 2);
    tResult.setY(Ymin + (Ymax - Ymin) / 2);

    return tResult;
}
//矩形框是否覆盖的区域为空，当矩形宽或高为0时，返回TRUE
bool CRectEx::IsRectEmpty(void)
{
    bool tResult = false;
    if ((Xmax - Xmin == 0) || (Ymax - Ymin == 0))
        tResult = true;

    return tResult;
}
//按设置误差精度(默认为1um)判断点是否在矩形框内
bool CRectEx::PtInRect(QPoint point, int err)
{
    bool tResult = false;
    CRectEx trc(Xmin - err, Ymin - err, Xmax + err, Ymax + err);
    if (point.x() <= trc.Xmax && point.x() >= trc.Xmin && point.y() <= trc.Ymax && point.y() >= trc.Ymin)
        tResult = true;
    return tResult;
}
//按设置误差精度(默认为1um)判断两矩形框是否完全相等
bool CRectEx::EqualRect(CRectEx rect, int err)
{
    bool tResult = true;
    if (rect.Xmax<Xmax - err || rect.Xmax>Xmax + err ||
        rect.Xmin<Xmin - err || rect.Xmin>Xmin + err ||
        rect.Ymax<Ymax - err || rect.Ymax>Ymax + err ||
        rect.Ymin<Ymin - err || rect.Ymin>Ymin + err)
        tResult = false;//符合其中一条表示两个框不相等

    return tResult;
}
//获取离输入点最近的外框顶点坐标
QPoint CRectEx::GetRectLessDistPt(QPoint pt)
{
    int nIndex = 0;
    int dMin = 0;
    int dDist[4] = { 0 };
    QPoint rcPt[4] = { QPoint(Xmin,Ymin),QPoint(Xmin,Ymax),QPoint(Xmax,Ymax),QPoint(Xmax,Ymin) };
    for (int i = 0; i < 4; i++)
    {
        dDist[i] = sqrt((pt.x() - rcPt[i].x()) * (pt.x() - rcPt[i].x()) + (pt.y() - rcPt[i].y()) * (pt.y() - rcPt[i].y()));
        if (i == 0)
            dMin = dDist[i];
        if (dDist[i] <= dMin)
        {
            nIndex = i;
            dMin = dDist[i];
        }
    }

    return rcPt[nIndex];
}

//矩形框缩放，正值代表放大，负值代表缩小 //设置矩形在X和Y方向缩放值
void CRectEx::InflateRect(int x, int y)
{
    Xmin -= x;
    Xmax += x;
    Ymin -= y;
    Ymax += y;
}
//设置矩形框在四个方向上缩放值
void CRectEx::InflateRect(int Nx, int Px, int Ny, int Py)
{
    Xmin -= Nx;
    Xmax += Px;
    Ymin -= Ny;
    Ymax += Py;
}
//矩形框标准化，使矩形框的Xmin<=Xmax,Ymin<=Ymax
void CRectEx::NormalizeRect(void)
{
    if (Xmax < Xmin)
    {
        int temp = Xmax;
        Xmax = Xmin;
        Xmin = temp;
    }
    if (Ymax < Ymin)
    {
        int temp = Ymax;
        Ymax = Ymin;
        Ymin = temp;
    }
}
//矩形框偏移
void CRectEx::OffsetRect(int x, int y)
{
    Xmin += x;
    Xmax += x;
    Ymin += y;
    Ymax += y;
}

void CRectEx::OffsetRect(QPoint point)
{
    Xmin += point.x();
    Xmax += point.x();
    Ymin += point.y();
    Ymax += point.y();
}

//求两矩形框的相交区域
bool CRectEx::IntersectRect(CRectEx rect2, CRectEx& InterRect)
{
    bool tResult = false;
    QPoint cpt1, cpt2;
    cpt1 = CenterPoint();
    cpt2 = rect2.CenterPoint();

    int Width1 = Width();
    int Width2 = rect2.Width();
    int Height1 = Height();
    int Height2 = rect2.Height();

    if (fabs(cpt1.x() - cpt2.x()) <= (Width1 / 2 + Width2 / 2) &&
        fabs(cpt1.y() - cpt2.y()) <= (Height1 / 2 + Height2 / 2))
    {//同时满足上述两个条件表示矩形相交
        tResult = true;
        InterRect.Xmin = qMax(Xmin, rect2.Xmin);
        InterRect.Ymin = qMax(Ymin, rect2.Ymin);
        InterRect.Xmax = qMin(Xmax, rect2.Xmax);
        InterRect.Ymax = qMin(Ymax, rect2.Ymax);
    }
    return tResult;
}
//返回合并后的矩形框
CRectEx CRectEx::UnionRect(CRectEx rect1, CRectEx rect2)
{
    CRectEx tResult;
    tResult.Xmin = qMin(rect1.Xmin, rect2.Xmin);
    tResult.Ymin = qMin(rect1.Ymin, rect2.Ymin);
    tResult.Xmax = qMax(rect1.Xmax, rect2.Xmax);
    tResult.Ymax = qMax(rect1.Ymax, rect2.Ymax);

    return tResult;
}
//在当前矩形框基础上合并输入矩形框
void CRectEx::AddRect(CRectEx rect)
{
    Xmin = qMin(Xmin, rect.Xmin);
    Ymin = qMin(Ymin, rect.Ymin);
    Xmax = qMax(Xmax, rect.Xmax);
    Ymax = qMax(Ymax, rect.Ymax);
}

//是否包含指定矩形框
bool CRectEx::IsInclude(CRectEx rect, double err)
{
    bool tResult = false;

    CRectEx trc = CRectEx(Xmin, Ymin, Xmax, Ymax);
    trc.InflateRect(err, err);
    if (rect.Xmin >= trc.Xmin &&
        rect.Ymin >= trc.Ymin &&
        rect.Xmax <= trc.Xmax &&
        rect.Ymax <= trc.Ymax)
        tResult = true;
    return tResult;
}
//当前矩形框相对于指定点缩放，这个函数不确定
void CRectEx::Drag(int x, int y, int ratiox, int ratioy)
{
    Xmin = ((Xmin - x) * ratiox + x);
    Xmax = ((Xmax - x) * ratiox + x);

    Ymin = (Ymin - y) * ratioy + y;
    Ymax = (Ymax - y) * ratioy + y;
}
//当前矩形框相对于指定点旋转,这个函数不确定
void CRectEx::Rotate(int x, int y, double angle)
{
    /*
    设平面上一点（x1,y1），绕另一点（x0,y0）逆时针旋转A角度后的点为（x2,y2）,则：
    x2 = (x1-x0)*cosA - (y1-y0)*sinA + x0
    y2 = (x1-x0)*sinA + (y1-y0)*cosA + y0
    */

    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = x / DATA_UNIT;
    dcy = y / DATA_UNIT;

    rx0 = Xmin / DATA_UNIT;
    ry0 = Ymin / DATA_UNIT;
    rx1 = (rx0 - dcx) * qCos(angle) - (ry0 - dcy) * qSin(angle) + dcx;
    ry1 = (rx0 - dcx) * qSin(angle) + (ry0 - dcy) * qCos(angle) + dcy;
    rx1 *= DATA_UNIT;
    ry1 *= DATA_UNIT;
    Xmin = rx1;
    Ymin = ry1;

    rx0 = Xmax / DATA_UNIT;
    ry0 = Ymax / DATA_UNIT;
    rx1 = (rx0 - dcx) * qCos(angle) - (ry0 - dcy) * qSin(angle) + dcx;
    ry1 = (rx0 - dcx) * qSin(angle) + (ry0 - dcy) * qCos(angle) + dcy;
    rx1 *= DATA_UNIT;
    ry1 *= DATA_UNIT;
    Xmax = rx1;
    Ymax = ry1;
}

void CRectEx::ResetRect()
{
    Xmin = 0;
    Xmax = 0;
    Ymin = 0;
    Ymax = 0;
}

//获取指定特殊位置点(9点,0-8),nCoor 原点方位
QPoint CRectEx::GetDragPoint(unsigned short nBlock, int nLen)
{
    QPoint tResult;
    switch (nBlock)
    {
    case 6:
        tResult = QPoint(Xmin - nLen, Ymin - nLen);
        break;
    case 7:
        tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymin - nLen);
        break;
    case 8:
        tResult = QPoint(Xmax + nLen, Ymin - nLen);
        break;
    case 3:
        tResult = QPoint(Xmin - nLen, Ymin + (Ymax - Ymin) / 2);
        break;
    case 4: //中点
        tResult = CenterPoint();
        break;
    case 5:
        tResult = QPoint(Xmax + nLen, Ymin + (Ymax - Ymin) / 2);
        break;
    case 0:
        tResult = QPoint(Xmin - nLen, Ymax + nLen);
        break;
    case 1:
        tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymax + nLen);
        break;
    case 2:
        tResult = QPoint(Xmax + nLen, Ymax + nLen);
        break;
    }

    return tResult;
}

QPoint CRectEx::GetRectPoint(unsigned short nBlock, int nCoor)
{
    QPoint tResult;
    if (nCoor == 2) {
        switch (nBlock)
        {
        case 6:
            tResult = QPoint(Xmax, Ymin);
            break;
        case 7:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymin);
            break;
        case 8:
            tResult = QPoint(Xmin, Ymin);
            break;
        case 3:
            tResult = QPoint(Xmax, Ymin + (Ymax - Ymin) / 2);
            break;
        case 4: //中点
            tResult = CenterPoint();
            break;
        case 5:
            tResult = QPoint(Xmin, Ymin + (Ymax - Ymin) / 2);
            break;
        case 0:
            tResult = QPoint(Xmax, Ymax);
            break;
        case 1:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymax);
            break;
        case 2:
            tResult = QPoint(Xmin, Ymax);
            break;
        }
    }
    else if (nCoor == 1) {
        switch (nBlock)
        {
        case 6:
            tResult = QPoint(Xmax, Ymax);
            break;
        case 7:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymax);
            break;
        case 8:
            tResult = QPoint(Xmin, Ymax);
            break;
        case 3:
            tResult = QPoint(Xmax, Ymin + (Ymax - Ymin) / 2);
            break;
        case 4: //中点
            tResult = CenterPoint();
            break;
        case 5:
            tResult = QPoint(Xmin, Ymin + (Ymax - Ymin) / 2);
            break;
        case 0:
            tResult = QPoint(Xmax, Ymin);
            break;
        case 1:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymin);
            break;
        case 2:
            tResult = QPoint(Xmin, Ymin);
            break;
        }
    }
    else if (nCoor == 0) {
        switch (nBlock)
        {
        case 6:
            tResult = QPoint(Xmin, Ymax);
            break;
        case 7:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymax);
            break;
        case 8:
            tResult = QPoint(Xmax, Ymax);
            break;
        case 3:
            tResult = QPoint(Xmin, Ymin + (Ymax - Ymin) / 2);
            break;
        case 4: //中点
            tResult = CenterPoint();
            break;
        case 5:
            tResult = QPoint(Xmax, Ymin + (Ymax - Ymin) / 2);
            break;
        case 0:
            tResult = QPoint(Xmin, Ymin);
            break;
        case 1:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymin);
            break;
        case 2:
            tResult = QPoint(Xmax, Ymin);
            break;
        }
    }
    else if (nCoor == 3) {
        switch (nBlock)
        {
        case 6:
            tResult = QPoint(Xmin, Ymin);
            break;
        case 7:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymin);
            break;
        case 8:
            tResult = QPoint(Xmax, Ymin);
            break;
        case 3:
            tResult = QPoint(Xmin, Ymin + (Ymax - Ymin) / 2);
            break;
        case 4: //中点
            tResult = CenterPoint();
            break;
        case 5:
            tResult = QPoint(Xmax, Ymin + (Ymax - Ymin) / 2);
            break;
        case 0:
            tResult = QPoint(Xmin, Ymax);
            break;
        case 1:
            tResult = QPoint(Xmin + (Xmax - Xmin) / 2, Ymax);
            break;
        case 2:
            tResult = QPoint(Xmax, Ymax);
            break;
        }
    }

    return tResult;
}

void CRectEx::WriteDataFile(QDataStream& dFile)
{
    dFile << Xmin;
    dFile << Ymin;
    dFile << Xmax;
    dFile << Ymax;
}
void CRectEx::ReadDataFile(QDataStream& dFile)
{
    dFile >> Xmin;
    dFile >> Ymin;
    dFile >> Xmax;
    dFile >> Ymax;
}

bool CRectEx::isValid()
{
    return !(0 == Xmin && 0 == Ymin && 0 == Xmax && 0 == Ymax);
}

/*
void CRectEx::Serialize(CArchive &ar)
{
    if(ar.IsStoring())
    {
        ar<<Xmin;
        ar<<Ymin;
        ar<<Xmax;
        ar<<Ymax;
    }
    else
    {
        ar>>Xmin;
        ar>>Ymin;
        ar>>Xmax;
        ar>>Ymax;
    }
}

*/