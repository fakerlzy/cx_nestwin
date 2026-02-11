#include "./DataBasic/CLineEx.h"
#include "./DataBasic/ElementBase.h"

SDPoint::SDPoint()
{
    x = 0;
    y = 0;
}
SDPoint::SDPoint(double tx, double ty) {
    x = tx;
    y = ty;
}

int SDPoint::X_um()
{
    return int(x * DATA_UNIT);
}

int SDPoint::Y_um()
{
    return int(y * DATA_UNIT);
}

CLineEx::CLineEx() {
}
CLineEx::~CLineEx() {
}
CLineEx::CLineEx(SDPoint point1, SDPoint point2) {
    pt1 = point1;
    pt2 = point2;
}
CLineEx::CLineEx(QPoint point1, QPoint point2) {
    double tx = 0;
    double ty = 0;
    tx = double(point1.x()) / DATA_UNIT;
    ty = double(point1.y()) / DATA_UNIT;
    pt1 = SDPoint(tx, ty);

    tx = double(point2.x()) / DATA_UNIT;
    ty = double(point2.y()) / DATA_UNIT;
    pt2 = SDPoint(tx, ty);
}

QPoint CLineEx::GetQpt1() {
    QPoint qpt;
    qpt.setX(int(pt1.x * DATA_UNIT));
    qpt.setY(int(pt1.y * DATA_UNIT));
    return qpt;
}

QPoint CLineEx::GetQpt2() {
    QPoint qpt;
    qpt.setX(int(pt2.x * DATA_UNIT));
    qpt.setY(int(pt2.y * DATA_UNIT));
    return qpt;
}
//线段平移
void CLineEx::MoveLine(int offsetx, int offsety) {
}
//线段旋转
void CLineEx::Rotate(int x, int y, int angle) {
}
//线段是否为一点
bool CLineEx::IsPoint(int err) {
    bool bRes = false;

    return  bRes;
}
//取线段上指定t的数据点,t在线段上的范围[0,1]
SDPoint CLineEx::GetLinePoint(int t) {
    SDPoint pt;

    return  pt;
}
//在线段指定位置将线段分为两个线段
void CLineEx::InsertPoint(int t, CLineEx& line1, CLineEx& line2) {
}
//计算线段长度
int CLineEx::GetLength(void) {
    int nLen = 0;

    return  nLen;
}
//线段反向
void CLineEx::InvertDir(void) {
}

SDPoint CLineEx::decasteljau(SDPoint* coeff, int t) {
    SDPoint pt;

    return  pt;
}
void CLineEx::draw_bezier_curve(SDPoint* coeff) {
}

//输出线段(直线直接输出，其他曲线按设置的精度进行细分后输出)
void CLineEx::OptLine(QList<CLineEx>* pList, int precision, bool bSmooth) {
}
//测试点是否在线段上
bool CLineEx::HitTest(SDPoint pt, int precision, int& t, int strt_t, int end_t) {
    bool bRes = false;

    return bRes;
}