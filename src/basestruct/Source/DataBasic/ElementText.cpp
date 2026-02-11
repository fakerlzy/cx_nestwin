#include "DataBasic/global.h"
#include "DataBasic/ElementText.h"

#include "DataBasic/CCurve.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CDraw.h"
#include "DataBasic/ElementPolyline.h"
#include "DataBasic/CadMath.h"

#include <QRawFont>
#include <QImage>
#include <QFontDatabase>
//#include <QtSvg/QSvgRenderer>

ElementText::ElementText() {
    m_ElementType = ELEMENT_TEXT;
    m_strText = "HELLO";
    m_nTextColumn = 10;
    m_nTextHeigth = 16;
    m_strFont = ("Arial");
    m_dAngle = 0;
    m_nSendPointIndex = 0;
    m_bPathDirty = true;
    m_crColor = CDraw::GetCadColor(m_cLayer);  // 初始化颜色
}

ElementText::~ElementText() {
    DeleteElement();
}

void ElementText::DeleteElement()
{
    m_TextPath = QPainterPath();
    m_bPathDirty = true;
    ElementBase::DeleteElement();
}

void ElementText::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);
    if (g_nWriteVersion >= 1) {
        m_ptCenter.WriteDataFile(dFile);
        dFile << m_strText;
        dFile << m_nTextHeigth;
        dFile << m_nTextColumn;
        dFile << m_strFont;
        dFile << m_dAngle;
        dFile << m_nFontPackIndex;
        dFile << m_nFontIndex;
    }
}

void ElementText::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        m_ptCenter.ReadDataFile(dFile);
        dFile >> m_strText;
        dFile >> m_nTextHeigth;
        dFile >> m_nTextColumn;
        dFile >> m_strFont;
        dFile >> m_dAngle;
        dFile >> m_nFontPackIndex;
        dFile >> m_nFontIndex;
    }
    BuildTextPath();
    // TextToDraw();  // 暂时禁用多边形转换，测试是否影响显示
}

void ElementText::Draw(QPainter* painter, CadPaintPara* pPara) {
    paint_para = pPara;

    // 确保路径已构建
    if (m_bPathDirty || m_TextPath.isEmpty()) {
        BuildTextPath();
    }

    if (m_TextPath.isEmpty()) {
        return;
    }

    // 设置画笔（参考ElementPolyline的做法）
    if (m_bSelected == false) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }

    // 保存状态，设置无填充
    painter->save();
    painter->setBrush(Qt::NoBrush);

    // 使用drawPath绘制路径轮廓
    painter->drawPath(m_TextPath);

    painter->restore();

    ElementBase::DrawBase(painter, pPara);
}
void ElementText::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
    //    int nLen = m_PolygonFList.size();
    //    QPainterPath path;
    //    for(int i=0;i<nLen;i++){
    //        path.addPolygon(m_PolygonFList[i]);
    //    }

    //    painter->fillPath(path,painter->brush());
}

void ElementText::DrawFirstPoint(QPainter* painter) {
    // 使用QPainterPath的第一个点
    if (m_TextPath.isEmpty()) return;
    
    QColor rect_color = painter->pen().color();
    int rect_width = painter->pen().width() * 2;
    QPointF firstPt = m_TextPath.elementAt(0);
    painter->fillRect(PointToRect(firstPt.toPoint(), rect_width), rect_color);
}
void ElementText::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    // 使用QPainterPath绘制，不再依赖CGroup
}

void ElementText::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    // 使用QPainterPath绘制，不再依赖CGroup
}
//绘制箭头
void ElementText::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    // 文字不需要绘制箭头
    return;
    Q_UNUSED(painter);
    Q_UNUSED(color);
    Q_UNUSED(pPara);
}

void ElementText_DrawArrow_UNUSED(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    Q_UNUSED(painter);
    Q_UNUSED(color);
    Q_UNUSED(pPara);
    int nLen = 0;
    int nPolylen = 0;
    for (int i = 0; i < nLen; i++) {
        QList<QPolygonF> tPolygon;
        nPolylen = tPolygon.size();
        for (int n = 0; n < nPolylen; n++) {
            QList<QPointF> m_BasePointList = tPolygon[n].toList();
            for (int j = 1; j < nPolylen; j++)
            {
                QPoint pt1 = m_BasePointList[j - 1].toPoint();
                QPoint pt2 = m_BasePointList[j].toPoint();
                CLineEx m_Line(pt1, pt2);

                SDPoint apt1, apt2, apt3;
                short signx, signy;
                double kp, b;
                SDPoint point, point1, point2;

                double L = 12 / pPara->m_scale;//箭头长度(像素点数)

                //画箭头
        //        double tx = (m_Line.pt1.x + m_Line.pt2.x)*0.5;
        //        double ty = (m_Line.pt1.y + m_Line.pt2.y)*0.5;
        //        apt1 = SDPoint((tx),(ty));

                apt1 = m_Line.pt1;
                apt2 = m_Line.pt2;

                signx = signy = 1;
                if (apt2.x < apt1.x)	signx = -1;
                if (apt2.y < apt1.y)	signy = -1;

                apt3 = apt2;

                if (apt1.X_um() == apt2.X_um()) {
                }
                else {
                    double angle;
                    kp = fabs((apt2.y - apt1.y) / (apt2.x - apt1.x));//求斜率

                    point = apt3;

                    if (kp <= 1)
                    {
                        if (apt2.x == apt1.x)
                        {
                            if (apt2.y >= apt1.y)
                            {
                                if (apt2.y == apt1.y)
                                    angle = 0;
                                else
                                    angle = PI / 2;
                            }
                            else
                                angle = -PI / 2;
                        }
                        else
                            angle = atan(kp);

                        point1 = SDPoint(((apt3.x - signx * L * cos(PI / 6 - angle) / DATA_UNIT)), ((apt3.y + signy * L * sin(PI / 6 - angle) / DATA_UNIT)));
                        point2 = SDPoint(((apt3.x - signx * L * cos(PI / 6 + angle) / DATA_UNIT)), ((apt3.y - signy * L * sin(PI / 6 + angle) / DATA_UNIT)));

                        painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
                        painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
                    }
                    else
                    {
                        kp = fabs((double)(apt2.x - apt1.x) / (double)(apt2.y - apt1.y));

                        if (apt2.Y_um() == apt1.Y_um())
                        {
                            if (apt2.x >= apt1.x)
                                angle = 0;
                            else
                                angle = PI;
                        }
                        else
                            angle = atan(kp);

                        point1 = SDPoint(((apt3.x - signx * L * sin(angle + PI / 6) / DATA_UNIT)), ((apt3.y - signy * L * cos(angle + PI / 6) / DATA_UNIT)));
                        point2 = SDPoint(((apt3.x + signx * L * sin(PI / 6 - angle) / DATA_UNIT)), ((apt3.y - signy * L * cos(PI / 6 - angle) / DATA_UNIT)));
                        painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
                        painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
                    }
                }
            }
        }
    }
}

void ElementText::DrawSmallImage(QImage& tImage) {
}

void ElementText::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementText::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    // 确保路径已构建
    if (m_bPathDirty || m_TextPath.isEmpty()) {
        return;
    }

    // 创建平移后的路径
    QPainterPath movedPath = m_TextPath.translated(offsetx, offsety);

    // 设置画笔
    CadPaintPara* pPara = paint_para;
    if (pPara != nullptr) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }

    // 保存状态，设置无填充
    painter->save();
    painter->setBrush(Qt::NoBrush);
    
    // 绘制平移后的路径
    painter->drawPath(movedPath);
    
    painter->restore();

    ElementBase::DrawMove(painter, offsetx, offsety);
}

//旋转绘制
void ElementText::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    Q_UNUSED(ccw);
    
    if (qAbs(angle) < 1e-6)
    {
        return;
    }
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    // 确保路径已构建
    if (m_bPathDirty || m_TextPath.isEmpty()) {
        return;
    }

    // 创建旋转变换
    QTransform rotateTrans;
    rotateTrans.translate(cx, cy);
    rotateTrans.rotate(angle * 180.0 / PI);
    rotateTrans.translate(-cx, -cy);
    
    // 应用变换到路径
    QPainterPath rotatedPath = rotateTrans.map(m_TextPath);

    // 设置画笔
    CadPaintPara* pPara = paint_para;
    if (pPara != nullptr) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }

    // 保存状态，设置无填充
    painter->save();
    painter->setBrush(Qt::NoBrush);
    
    // 绘制旋转后的路径
    painter->drawPath(rotatedPath);
    
    painter->restore();

    ElementBase::DrawRotate(painter, cx, cy, angle, ccw);
}

//缩放绘制
void ElementText::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (qAbs(ratiox - 1.0) < tol && qAbs(ratioy - 1.0) < tol)
    {
        return;
    }

    // 确保路径已构建
    if (m_bPathDirty || m_TextPath.isEmpty()) {
        return;
    }

    // 创建缩放变换（以cx, cy为中心）
    QTransform scaleTrans;
    scaleTrans.translate(cx, cy);
    scaleTrans.scale(ratiox, ratioy);
    scaleTrans.translate(-cx, -cy);
    
    // 应用变换到路径
    QPainterPath scaledPath = scaleTrans.map(m_TextPath);

    // 设置画笔
    CadPaintPara* pPara = paint_para;
    if (pPara != nullptr) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }

    // 保存状态，设置无填充
    painter->save();
    painter->setBrush(Qt::NoBrush);
    
    // 绘制缩放后的路径
    painter->drawPath(scaledPath);
    
    painter->restore();
}

void ElementText::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    // 文字不需要胶点
    Q_UNUSED(painter);
    Q_UNUSED(pPara);
}

//统计
CRectEx ElementText::CalcRect(int nType)
{
    if (nType != m_nCalcRectWithoutTech)
    {
        m_elementRect.reset();
        m_nCalcRectWithoutTech = nType;
    }

    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx rect;

    // 使用QPainterPath计算边界
    if (!m_TextPath.isEmpty()) {
        QRectF bounds = m_TextPath.boundingRect();
        rect.Xmin = bounds.left();
        rect.Xmax = bounds.right();
        rect.Ymin = bounds.top();
        rect.Ymax = bounds.bottom();
    }
    m_elementRect = rect;
    auto baseRect = ElementBase::CalcRect(nType);
    if (baseRect.isValid())
    {
        rect = rect.UnionRect(rect, baseRect);
    }
    m_elementRect = rect;
    return rect;
}

void ElementText::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

//判断方框是否在曲线内部
bool ElementText::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    auto rect = CalcRect();
    bRes = rect.IsInclude(tRect);

    return bRes;
}

//判断点是否再闭合曲线内
bool ElementText::IsPtInCurve(MPoint point)
{
    bool tResult = false;

    return tResult;

    /*
    这个算法是源自《计算机图形学基础教程》（孙家广，清华大学出版社），在该书
    的48-49页，名字可称为“改进的弧长法”。该算法只需O(1)的附加空间，时间复杂度为O
    (n)，但系数很小；最大的优点是具有很高的精度，只需做乘法和减法，若针对整数坐标则
    完全没有精度问题。而且实现起来也非常简单，比转角法和射线法都要好写且不易出错。
    首先从该收中摘抄一段弧长法的介绍：“弧长法要求多边形是有向多边形，一般规
    定沿多边形的正向，边的左侧为多边形的内侧域。以被测点为圆心作单位圆，将全部有向
    边向单位圆作径向投影，并计算其中单位圆上弧长的代数和。若代数和为0，则点在多边形
    外部；若代数和为2π则点在多边形内部；若代数和为π，则点在多边形上。”
    按书上的这个介绍，其实弧长法就是转角法。但它的改进方法比较厉害：将坐标原
    点平移到被测点P，这个新坐标系将平面划分为4个象限，对每个多边形顶点P，只考虑
    其所在的象限，然后按邻接顺序访问多边形的各个顶点P，分析P和P[i+1]，有下列
    三种情况：
    （1）P[i+1]在P的下一象限。此时弧长和加π/2；
    （2）P[i+1]在P的上一象限。此时弧长和减π/2；
    （3）P[i+1]在Pi的相对象限。首先计算f=y[i+1]*x-x[i+1]*y（叉积），若f=
    0，则点在多边形上；若f<0，弧长和减π；若f>0，弧长和加π。
    最后对算出的代数和和上述的情况一样判断即可。
    实现的时候还有两点要注意，第一个是若P的某个坐标为0时，一律当正号处理；
    第二点是若被测点和多边形的顶点重合时要特殊处理。
    以上就是书上讲解的内容，其实还存在一个问题。那就是当多边形的某条边在坐标
    轴上而且两个顶点分别在原点的两侧时会出错。如边(3,0)-(-3,0)，按以上的处理，象限
    分别是第一和第二，这样会使代数和加π/2，有可能导致最后结果是被测点在多边形外。
    而实际上被测点是在多边形上（该边穿过该点）。
    对于这点，我的处理办法是：每次算P和P[i+1]时，就计算叉积和点积，判断该
    点是否在该边上，是则判断结束，否则继续上述过程。这样牺牲了时间，但保证了正确性。
    具体实现的时候，由于只需知道当前点和上一点的象限位置，所以附加空间只需O(
    1)。实现的时候可以把上述的“π/2”改成1，“π”改成2，这样便可以完全使用整数进
    行计算。不必考虑顶点的顺序，逆时针和顺时针都可以处理，只是最后的代数和符号不同
    而已。整个算法编写起来非常容易。
    针对以上算法，我写了一个代码，拿ZOJ 1081 Points Within进行测试，顺利Acce
    pted。这证明该算法的正确性还是可以保障的。
        */
}
/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @return 0.不在曲线上  1.在曲线上
 */
int ElementText::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;

    return nRes;
}//随机取一个节点

MPoint ElementText::GetRandPoint() {
    MPoint pt;

    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementText::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    bool bRes = false;

    return bRes;
}

/** 获取曲线长度
 * @brief ElementText::GetLength
 * @return
 */
unsigned int ElementText::GetLength()
{
    // 使用QPainterPath计算长度
    if (!m_TextPath.isEmpty()) {
        return static_cast<unsigned int>(m_TextPath.length());
    }
    return 0;
}

//变换(平移、旋转、缩放、镜向)
void ElementText::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    m_ptCenter = MPoint(m_ptCenter.x() + offsetx, m_ptCenter.y() + offsety);
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    // 平移QPainterPath
    if (!m_TextPath.isEmpty()) {
        m_TextPath.translate(offsetx, offsety);
    }
    //_mutex.unlock();

    m_elementRect.reset();
}

void ElementText::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    int nTextHeigth = int((m_nTextHeigth)*ratiox);
    m_nTextHeigth = nTextHeigth;
    int tx = int((m_ptCenter.x() - x) * ratiox + x);
    int ty = int((m_ptCenter.y() - y) * ratioy + y);

    m_ptCenter = MPoint(tx, ty);

    // 重建路径
    m_bPathDirty = true;
    BuildTextPath();

    m_elementRect.reset();
}

void ElementText::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_dAngle += angle;

    // 计算中心点旋转
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    rx0 = double(m_ptCenter.x()) / DATA_UNIT;
    ry0 = double(m_ptCenter.y()) / DATA_UNIT;
    rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
    ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
    rx1 *= DATA_UNIT;
    ry1 *= DATA_UNIT;
    rx1 += 0.5;
    ry1 += 0.5;
    m_ptCenter = MPoint(int(rx1), int(ry1));

    // 旋转QPainterPath（绕点cx,cy旋转）
    if (!m_TextPath.isEmpty()) {
        QTransform rotateTrans;
        rotateTrans.translate(-cx, -cy);
        rotateTrans.rotate(angle * 180.0 / PI);
        rotateTrans.translate(cx, cy);
        m_TextPath = rotateTrans.map(m_TextPath);
    }
    //_mutex.unlock();

    m_elementRect.reset();
    Q_UNUSED(ccw);
}

void ElementText::TransDir()
{
}

int ElementText::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    // 创建点
    if (m_drawtype == "Text") {
        if (event->buttons() == Qt::LeftButton) {
            m_ptCenter = ptLogic;
            m_bPathDirty = true;
            BuildTextPath();
            TextToDraw();
            m_elementRect.reset();
        }
        else if (event->buttons() == Qt::RightButton) {
            this->m_bFinished = true;
        }
    }
    return 0;
}

int ElementText::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    return 0;
}
int ElementText::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    return 0;
}

int ElementText::IsLineCrossCurve(CLineEx line) {
    // 使用边界矩形检测是否与线相交
    CRectEx rect = CalcRect();
    if (!rect.isValid()) {
        return -1;
    }
    
    // 构建边界矩形的四条边
    QList<CLineEx> rectLines;
    QPoint pt1(rect.Xmin, rect.Ymin);
    QPoint pt2(rect.Xmin, rect.Ymax);
    QPoint pt3(rect.Xmax, rect.Ymax);
    QPoint pt4(rect.Xmax, rect.Ymin);
    
    rectLines.append(CLineEx(pt1, pt2));
    rectLines.append(CLineEx(pt2, pt3));
    rectLines.append(CLineEx(pt3, pt4));
    rectLines.append(CLineEx(pt4, pt1));
    
    // 检查线段是否与边界矩形的任意一条边相交
    foreach(auto rectLine, rectLines) {
        if (CadMath::IsACross(line, rectLine)) {
            return 1;
        }
    }
    
    // 检查线段的端点是否在矩形内部（使用SDPoint的X_um和Y_um方法转换为整数坐标）
    QPoint linePt1(line.pt1.X_um(), line.pt1.Y_um());
    QPoint linePt2(line.pt2.X_um(), line.pt2.Y_um());
    if (rect.PtInRect(linePt1) || rect.PtInRect(linePt2)) {
        return 1;
    }
    
    return -1;
}

int ElementText::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    // 计算鼠标点击位置（选择矩形的中心点）
    MPoint ptMouse;
    ptMouse.setX(rt.Xmin + (rt.Xmax - rt.Xmin) / 2);
    ptMouse.setY(rt.Ymin + (rt.Ymax - rt.Ymin) / 2);
    
    // 获取文本的边界矩形
    CRectEx textRect = CalcRect();
    
    // 检查文本矩形是否有效
    if (!textRect.isValid())
    {
        return -1;
    }
    
    // 检查点击位置是否在文本范围内
    if (!textRect.PtInRect(ptMouse.toPoint()))
    {
        return -1;
    }
    
    // 如果在文本范围内，返回文本中心点
    if (ptCross != nullptr)
    {
        ptCross->setX(m_ptCenter.x());
        ptCross->setY(m_ptCenter.y());
    }
    
    // 返回0表示捕获到文本元素
    return 0;
}

//找到交点就把交点坐标传出
bool ElementText::FineCrossPoint(CRectEx& rcSel, MPoint& resultPt, bool bSetStart)
{
    bool bCross = false;

    QList<CLineEx> m_LineList;
    QPoint pt1, pt2, pt3, pt4;
    pt1 = QPoint(rcSel.Xmin, rcSel.Ymin);
    pt2 = QPoint(rcSel.Xmin, rcSel.Ymax);
    pt3 = QPoint(rcSel.Xmax, rcSel.Ymax);
    pt4 = QPoint(rcSel.Xmax, rcSel.Ymin);
    CLineEx line = CLineEx(pt1, pt2);
    m_LineList.append(line);
    line = CLineEx(pt2, pt3);
    m_LineList.append(line);
    line = CLineEx(pt4, pt1);
    m_LineList.append(line);
    line = CLineEx(pt3, pt4);			//从右往左框，这条边基本是不可能的，所以放最后
    m_LineList.append(line);

    return bCross;
}

MPoint ElementText::GetFirstPoint() const
{
    // 从mTextPath获取第一个点
    if (!m_TextPath.isEmpty() && m_TextPath.elementCount() > 0) {
        QPointF pt = m_TextPath.elementAt(0);
        return MPoint(pt.x(), pt.y());
    }
    return m_ptCenter;
}

MPoint ElementText::GetLastPoint() const
{
    // 从mTextPath获取最后一个点
    if (!m_TextPath.isEmpty() && m_TextPath.elementCount() > 0) {
        QPointF pt = m_TextPath.elementAt(m_TextPath.elementCount() - 1);
        return MPoint(pt.x(), pt.y());
    }
    return m_ptCenter;
}

void ElementText::SetFirstPoint(MPoint pt)
{
}

void ElementText::SetLastPoint(MPoint pt)
{
}

double ElementText::GetCurveLen() const
{
    double sumLen = 0;

    return sumLen;
}

int ElementText::GetCurvePulLen(double dPul) const
{
    return 0;
}

void ElementText::XMirror(int x)
{
    // 使用QTransform对QPainterPath进行X镜像
    if (!m_TextPath.isEmpty()) {
        QTransform mirrorTrans;
        // QTransform按调用顺序应用：先移到原点，再镜像，再移回
        mirrorTrans.translate(-x, 0);
        mirrorTrans.scale(-1, 1);
        mirrorTrans.translate(x, 0);
        m_TextPath = mirrorTrans.map(m_TextPath);
    }

    // 镜像中心点
    int twidth = m_ptCenter.x() - x;
    m_ptCenter.setX(m_ptCenter.x() - 2 * twidth);

    m_elementRect.reset();
}

void ElementText::YMirror(int y)
{
    // 使用QTransform对QPainterPath进行Y镜像
    if (!m_TextPath.isEmpty()) {
        QTransform mirrorTrans;
        mirrorTrans.translate(0, -y);
        mirrorTrans.scale(1, -1);
        mirrorTrans.translate(0, y);
        m_TextPath = mirrorTrans.map(m_TextPath);
    }

    // 镜像中心点
    int theight = m_ptCenter.y() - y;
    m_ptCenter.setY(m_ptCenter.y() - 2 * theight);

    m_elementRect.reset();
}

void ElementText::XMirrorLayer(int x, unsigned char cLayer)
{
    if (m_cLayer != cLayer) {
        return;
    }
    XMirror(x);
}

void ElementText::YMirrorLayer(int y, unsigned char cLayer)
{
    if (m_cLayer != cLayer) {
        return;
    }
    YMirror(y);
}

ElementBase* ElementText::Clone(void)
{
    ElementText* pBase = new ElementText();
    pBase->m_ptCenter = m_ptCenter;
    pBase->m_strFont = m_strFont;
    pBase->m_strText = m_strText;
    pBase->m_dAngle = m_dAngle;
    pBase->m_nTextColumn = m_nTextColumn;
    pBase->m_nTextHeigth = m_nTextHeigth;
    pBase->m_nFontPackIndex = m_nFontPackIndex;
    pBase->m_nFontIndex = m_nFontIndex;

    // 复制QPainterPath
    pBase->m_TextPath = m_TextPath;
    pBase->m_bPathDirty = m_bPathDirty;

    pBase->m_elementRect.reset();
    CloneBase(pBase);

    return (ElementBase*)pBase;
}

//返回值等于1说明数据还没取完，直到返回值等于0
int ElementText::GetAllPoint(QList<MPoint>& tPtList)
{
    // 从QPainterPath获取所有点
    Q_UNUSED(tPtList);
    return 0;
}

int ElementText::GetCatchPoint(QList<MPoint>& tPtList)
{
    // 文字只返回中心点作为捕捉点
    tPtList.append(m_ptCenter);
    ElementBase::GetCatchPoint(tPtList);
    return tPtList.count();
}

int ElementText::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    return 0;
}
int ElementText::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementText::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    return 0;
}

int ElementText::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementText::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    return 0;
}

void ElementText::ShowEditPoint(int nWidth)
{
    //m_nCurMouseHoverIndex = nPtIndex;
}

void ElementText::SelEditPoint()
{
    //m_nCurMousePressIndex = nPtIndex;
}

void ElementText::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
}

void ElementText::AddEditPoint(int nPtIndex)
{
}

void ElementText::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementText::GetPoint(int nPtIndex)
{
    MPoint pt;

    return pt;
}

void ElementText::AddPoint(MPoint pt)
{
}

/**
 * @brief ElementText::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementText::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listHoverPtIndex.count();
    for (int i = 0; i < nLen; i++) {
        //tPtList.append(m_MouseClkList[m_listPtIndex[i]]);
    }
    return nLen;
}

int ElementText::SetEditPointTechInfo(int nValue, int nIndex)
{
    return 0;
}

int ElementText::ResetAllPointTechInfo(int nValue, int nIndex)
{
    return 0;
}

//修改起点
bool ElementText::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    CRectEx rect = CalcRect();	//这里计算了边框，后面则不用计算
    if (rcSel.IsInclude(rect))				//如果包含，则直接是选中的
        return true;
    CRectEx tmp;
    if (rcSel.IntersectRect(rect, tmp) == false)//如果矩形外框不相交，直接返回没框中
        return false;

    bool bCross = false;

    MPoint resultPt;
    bRes = FineCrossPoint(rcSel, resultPt, true);

    return bRes;
}

int ElementText::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;

    return bRes;
}

//设置坐标系参数
void ElementText::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//void drawSVGSingleLineFont(QPainter &painter, const QString &svgFile) {
//    QSvgRenderer renderer(svgFile);
//    renderer.render(&painter);
//}

void drawTextOutline(QPainterPath& textPath, const QString& __text, const QString& fontPath) {
    //加载单线字体（必须是 .ttf 或 .otf）
    QRawFont font(fontPath, 100, QFont::PreferNoHinting);
    if (!font.isValid()) {
        return;
    }

    //生成文字的轨迹
    QString text = __text;
    qreal xOffset = 0;  // 累计X偏移量

    for (const QChar& ch : text) {
        // 获取字形索引
        QVector<quint32> glyphIndexes = font.glyphIndexesForString(QString(ch));
        if (glyphIndexes.isEmpty()) continue;

        // 获取字形路径
        QPainterPath glyphPath = font.pathForGlyph(glyphIndexes.first());

        // 平移字形到正确位置
        glyphPath.translate(xOffset, 0);
        textPath.addPath(glyphPath);

        // 累加字符宽度
        QVector<QPointF> advances = font.advancesForGlyphIndexes(glyphIndexes);
        if (!advances.isEmpty()) {
            xOffset += advances[0].x();
        }
    }
}

//void drawTextOutline(QPainterPath& textPath, const QString &__text, const QString &fontPath) {
//    //加载字体（确保 `.ttf` 或 `.otf`）
//    QRawFont font(fontPath, 100, QFont::PreferNoHinting);
//    if (!font.isValid()) {
//        qDebug() << "字体加载失败：" << fontPath;
//        return;
//    }

//    //生成文字轨迹
//    //QPainterPath textPath;
//    QString text = __text;
//    std::reverse(text.begin(), text.end());
//    for (const QChar &ch : text) {
//        QPainterPath glyphPath = font.pathForGlyph(font.glyphIndexesForString(QString(ch)).first());
//        textPath.addPath(glyphPath);
//        textPath.translate(font.advancesForGlyphIndexes(font.glyphIndexesForString(QString(ch)))[0].x(), 0);
//    }

//    //绘制到图像（或导出 SVG）
////    QImage img(500, 200, QImage::Format_ARGB32);
////    img.fill(Qt::white);
////    QPainter painter(&img);
////    painter.setPen(Qt::black);
////    painter.setRenderHint(QPainter::Antialiasing);
////    painter.translate(20, 150);
////    painter.drawPath(textPath);
////    img.save("output.png");

////    qDebug() << "轨迹转换完成，已保存为 output.png";
//}

/**
 * @brief 构建文字的QPainterPath（CAD坐标系）
 */
void ElementText::BuildTextPath()
{
    if (!m_bPathDirty && !m_TextPath.isEmpty()) {
        return;
    }

    m_TextPath = QPainterPath();

    QFont font;
    font.setWordSpacing(m_nTextColumn);
    font.setPixelSize(m_nTextHeigth);
    //font.setFamily(m_strFont);
    QStringList strList = m_strText.split("\n");
    
    // 构建原始路径（像素坐标）
    QPainterPath rawPath;
    double yOffset = 0;
    
    for (int i = 0; i < strList.count(); i++) {
        if (strList[i].isEmpty()) {
            yOffset += m_nTextHeigth + m_nTextColumn;
            continue;
        }

        QPainterPath linePath;
        if (m_nFontPackIndex == 0) {
            linePath.addText(0, yOffset + m_nTextHeigth, font, strList[i]);
        }
        else if (m_nFontPackIndex == 1 && m_nFontIndex == 0) {
            drawTextOutline(linePath, strList[i], ":/伪单线.ttf");

            // 伪单线字体默认高度为100，需要缩放到实际设置的高度
            double dScale = (double)m_nTextHeigth / 100.0;
            QTransform trans;
            trans.scale(dScale, dScale);
            linePath = trans.map(linePath);

            // 平移到对应行位置，保持基线对齐（与addText逻辑一致）
            linePath.translate(0, yOffset + m_nTextHeigth);
        }

        rawPath.addPath(linePath);
        yOffset += m_nTextHeigth + m_nTextColumn;
    }

    if (rawPath.isEmpty()) {
        m_bPathDirty = false;
        return;
    }

    // 缩放到CAD单位
    // m_nTextHeigth 是像素高度，需要转换为CAD单位（0.01um）
    // DATA_UNIT = 10000.0 表示 1像素 = 10000 * 0.01um = 100um = 0.1mm
    double scale = DATA_UNIT;

    // 缩放路径，同时翻转Y轴
    // Qt的addText使用屏幕坐标系（Y轴向下），而CAD使用Y轴向上的坐标系
    // 使用 scale(scale, -scale) 在缩放的同时翻转Y轴
    QTransform scaleTrans;
    scaleTrans.scale(scale, -scale);
    QPainterPath scaledPath = scaleTrans.map(rawPath);

    // DXF插入点是文字的左下角（基线左端点）
    // 经过Y轴翻转后，scaledBounds.bottom() 是数值上较大的Y，对应几何上的"顶部"
    // scaledBounds.top() 是数值上较小的Y，对应几何上的"底部"
    // 所以 (left, bottom) 是几何上的"左上角"，(left, top) 是几何上的"左下角"
    QRectF scaledBounds = scaledPath.boundingRect();
    
    // 使用边界框的左下角（几何意义上）作为旋转中心
    // 即 (scaledBounds.left(), scaledBounds.top())
    double pivotX = scaledBounds.left();
    double pivotY = scaledBounds.top();  // 几何上的底部
    
    // 1. 移动路径使旋转中心在原点
    m_TextPath = scaledPath;
    m_TextPath.translate(-pivotX, -pivotY);
    
    // 2. 绕原点旋转
    if (qAbs(m_dAngle) > 1e-6) {
        QTransform rotTrans;
        rotTrans.rotate(m_dAngle * 180.0 / PI);
        m_TextPath = rotTrans.map(m_TextPath);
    }
    
    // 3. 移动到目标位置 m_ptCenter
    m_TextPath.translate(m_ptCenter.x(), m_ptCenter.y());
    
    m_bPathDirty = false;
}

/**
 * @brief 计算路径边界矩形
 */
CRectEx ElementText::CalPathRect() const
{
    CRectEx rect;
    if (m_TextPath.isEmpty()) {
        return rect;
    }

    QRectF bounds = m_TextPath.boundingRect();
    rect.Xmin = bounds.left();
    rect.Xmax = bounds.right();
    rect.Ymin = bounds.top();
    rect.Ymax = bounds.bottom();
    return rect;
}

//平滑功能
void ElementText::ElementSmooth() {
}

//判断图形是否为空
bool ElementText::IsCurveEmpty() {
    return m_TextPath.isEmpty();
}
//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementText::GetCurveDir() {
    int nRes = 0;

    return nRes;
}

ElementBase* ElementText::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    return nullptr;
}

void ElementText::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    m_cProcessStd[nIndex] = cProcessStd;
}

void ElementText::length_adjust(QString type, int length)
{
}

int ElementText::GetTotalDrawNum()
{
    int nPtNum = 0;

    return nPtNum;
}

int ElementText::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    // 文字不需要计算胶点
    Q_UNUSED(dMaxDist);
    Q_UNUSED(dMinDist);
    Q_UNUSED(dPointLen);
    Q_UNUSED(npTotalPoint);
    Q_UNUSED(pGluePointList);
    return 0;
}

int ElementText::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
{
    int tempPtNum = 0;
    double tdPul = 1;
    *pnErr = -1;
    if (nSumLen != 0) {
        *pdNewDist = 0;
        double dSumlen = nSumLen / DATA_UNIT;//毫米为单位的分段段长
        double dNodeLen = dSumlen * tdPul;//脉冲为单位的分段段长
        if (dNodeLen < tdPspPointLen * tdPul) {
            *pnErr = 1;
            return 0;
        }
        tempPtNum = int(dNodeLen / (tdPspPointLen * tdPul));//均匀化后的点个数，不整除直接进行整除处理
        double dNewDist = dNodeLen / tempPtNum;
        if (dNewDist > dMaxPtLen * tdPul) {//如果点间距大于极限值则增加一个点
            tempPtNum++;
        }
        if (
            tempPtNum != 0) {
            //double tdNewDist = dNodeLen/tempPtNum;
            //int nNewDist = int(tdNewDist);
            //计算累计的误差脉冲数
            *pnPrecision = 0;//+= (tdNewDist*tempPtNum - nNewDist*tempPtNum);
            *pdNewDist = dNodeLen / tempPtNum;//脉冲为单位的新节点间距
            *pnErr = 0;
        }
        else {
            //show_info_mesgbox("误操作","计算错误脉冲点间距为0");
            *pnErr = -1;
            return 0;
        }
        //设置插补激光指令参数
    }
    else {
        //*pnNewDist = tdPspPointLen*tdPul;
    }

    return tempPtNum;
}
double ElementText::CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
{
    double tdPul = 1;

    if (nResidue == 0) {//上一段计算无剩余长度
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        //int nNewPsplen = dNewPsplen*tdPul;//转换为脉冲单位
        double nSumPsplen = 0;
        if (dDist >= dNewPsplen) {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
            int nPtNum = dDist / (dNewPsplen);
            //double dTmpResidue = (ndist - nNewPsplen*nPtNum);
            for (int j = 0; j <= nPtNum + 1; j++) {
                double nDestPsplen = dNewPsplen;
                if (*pnPrecision > 0) {
                    nDestPsplen++;
                    (*pnPrecision) = (*pnPrecision) - 1;
                }
                double dRatio = (nSumPsplen);

                dRatio /= ndist;
                double dTmpX = pt2.x() - pt1.x();
                double dTmpY = pt2.y() - pt1.y();
                int nPtx = pt1.x() + dTmpX * (dRatio);
                int nPty = pt1.y() + dTmpY * (dRatio);
                //                QString strPtx = QString("##%1").arg(nPtx);
                //                QString strPty = QString("##%1").arg(nPty);
                //                QString strLineIndex = QString("##%1").arg(nGcodeLineIndex);
                if (!(j == 0 && nClose == 1)) {
                    //                    send_cmd("ProcessCad2D","MakeGlueGcode##add_glue_point"+strPtx+strPty+strLineIndex);
                                        //send_cmd("CadMgr2D","MakeGlueGcode#add_glue_point"+strPtx+strPty+strLineIndex);
                    MPoint pt(nPtx, nPty);

                    m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                }
                nSumPsplen += nDestPsplen;//必须放在dRatio赋值之后
                if (nSumPsplen > ndist) {
                    nSumPsplen -= nDestPsplen;
                    break;
                }
            }
            nResidue = ndist - nSumPsplen;
        }
        else if (dDist < dNewPsplen) {
            nResidue = dDist;
        }
    }
    else {//如果上一段有剩余，接下来处理方式是先把剩余的线段用新线段截取一段凑成一个点胶间距，剩下的就跟无剩余状态一样处理方式
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        //ndist = dDist * tdPul;
        //int nNewPsplen = dNewPsplen*DATA_UNIT;
        //线段起始位置肯定是不打点，该线段需要阶段一截距离出来补全上一段剩余距离，凑成一个点胶间距
        double nNewDist = dDist - (dNewPsplen - nResidue);
        if (nNewDist < 0) {//新的一段线段长度加上上一段剩余长度，小于点间距，则把新线段继续加入剩余长度
            nResidue += ndist;
        }
        else if (nNewDist == 0) {//刚好新的一条线段与上一段剩余线段凑成一个点胶间距
            //输出一个点，并且nResidue变为0
//            QString strPtx = QString("##%1").arg(pt2.x());
//            QString strPty = QString("##%1").arg(pt2.y());
//            QString strLineIndex = QString("##%1").arg(nGcodeLineIndex);
//            send_cmd("CadMgr2D","MakeGlueGcode#add_glue_point"+strPtx+strPty+strLineIndex);

            m_ComparePoint.append(GluePoint(pt2, GLUE_WORK_POINT));
            nResidue = 0;
        }
        else {//第二段线段的长度足够长，扣去要给上一段剩余线段组成一个完整的点间距之后的坐标作为第一个输出节点
            double tdR = ((dNewPsplen - nResidue));
            tdR /= ndist;
            double dTmpX = pt2.x() - pt1.x();
            double dTmpY = pt2.y() - pt1.y();
            int nPtx = pt1.x() + dTmpX * (tdR);
            int nPty = pt1.y() + dTmpY * (tdR);
            //            QString strPtx = QString("##%1").arg(nPtx);
            //            QString strPty = QString("##%1").arg(nPty);
            //            QString strLineIndex = QString("##%1").arg(nGcodeLineIndex);
            //            send_cmd("CadMgr2D","MakeGlueGcode#add_glue_point"+strPtx+strPty+strLineIndex);
            MPoint pt(nPtx, nPty);
            m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
            pt1.setX(nPtx);//改变线段起点位置
            pt1.setY(nPty);
            ndist = ndist - (dNewPsplen - nResidue);//改变线段总长度
            nResidue = 0;
            if (nResidue == 0) {//上一段计算无剩余长度
                //int nNewPsplen = dNewPsplen*DATA_UNIT;
                if (nNewDist >= dNewPsplen) {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
                    int nPtNum = nNewDist / (dNewPsplen);
                    //double dTmpResidue = nNewDist - nNewPsplen*nPtNum;
                    double nSumPsplen = 0;
                    for (int j = 0; j <= nPtNum + 1; j++) {
                        double nDestPsplen = dNewPsplen;
                        if (*pnPrecision > 0) {
                            nDestPsplen++;
                            (*pnPrecision) = (*pnPrecision) - 1;
                        }
                        nSumPsplen += nDestPsplen;
                        double dRatio = (nSumPsplen);
                        if (nSumPsplen > ndist) {
                            nSumPsplen -= nDestPsplen;
                            break;
                        }
                        dRatio /= ndist;
                        int nPtx = pt1.x() + (pt2.x() - pt1.x()) * (dRatio);
                        int nPty = pt1.y() + (pt2.y() - pt1.y()) * (dRatio);
                        //                        QString strPtx = QString("##%1").arg(nPtx);
                        //                        QString strPty = QString("##%1").arg(nPty);
                        //                        QString strLineIndex = QString("##%1").arg(nGcodeLineIndex);
                        //                        send_cmd("CadMgr2D","MakeGlueGcode#add_glue_point"+strPtx+strPty+strLineIndex);
                        MPoint pt(nPtx, nPty);
                        m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                    }
                    nResidue = ndist - nSumPsplen;
                }
                else if (nNewDist < dNewPsplen) {
                    nResidue = nNewDist;
                }
            }
        }
    }

    return nResidue;
}

bool ElementText::IsClose(double dErr)
{
    //    if (m_pVoidDraw != nullptr) {
    //        CGroup* pGroup = (CGroup*)m_pVoidDraw;
    //        if (pGroup->m_GroupList.count() == 1) {
    //            CDraw* pDraw = pGroup->m_GroupList.first();
    //            if(pDraw->getDrawType() == DRAWTYPE_GROUP){
    //                CGroup* tGroup = (CGroup*)pDraw;
    //                if(tGroup->m_GroupList.count()==1){
    //                    //两处都是数量1的时候判断是否是单线字体
    //                }
    //            }

    //        }
    //    }
    return true;
    bool bIsClose = false;
    MPoint ptStart = GetFirstPoint();
    MPoint ptEnd = GetLastPoint();
    //两点间距离小于0.01则认为它闭合，并强制修改数值
    double tdist = CadMath::dist(SDPoint(ptStart.x() / DATA_UNIT, ptStart.y() / DATA_UNIT),
        SDPoint(ptEnd.x() / DATA_UNIT, ptEnd.y() / DATA_UNIT));
    if (ptStart != ptEnd)
    {
        if (tdist > dErr)
        {
            bIsClose = false;
        }
        else
        {
            bIsClose = true;
            SetLastPoint(ptStart);//强制闭合
        }
    }
    else {
        bIsClose = true;
    }

    return bIsClose;
}

bool ElementText::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementText::getDirty() const
{
    return m_bDirty;
}

void ElementText::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementText::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if(bSel==false){
        m_listPressPtIndex.clear();
    }
}

unsigned int ElementText::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex;

    return m_nPointEndIndex;
}

unsigned int ElementText::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementText::getPointEndIndex()
{
    return m_nPointEndIndex;
}

/**
 * @brief ElementText::TextToDraw 已废弃，不再需要转换为多边形
 */
void ElementText::TextToDraw(int nType)
{
    Q_UNUSED(nType);
    // 不再转换为多边形，直接使用QPainterPath
}
