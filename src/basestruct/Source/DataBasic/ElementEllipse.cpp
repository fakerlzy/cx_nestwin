#include "DataBasic/ElementEllipse.h"

#include "DataBasic/global.h"

#include "DataBasic/ElementPolyline.h"
#include "DataBasic/CLineEx.h"
#include "DataBasic/CommonHeader.h"
#include "DataBasic/CRectEx.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/CadMath.h"
#include "DataBasic/BaseGeoUtil.h"

#include <cmath>
#include <qdatastream.h>
#include <qglobal.h>
#include <qlist.h>
#include <qpoint.h>
#include <qstring.h>
#include <qvector.h>
#include <qcolor.h>
#include <qevent.h>
#include <qimage.h>
#include <qpainter.h>
#include <qtransform.h>
#include <qdatetime.h>
#include <qpainterpath.h>

ElementEllipse::ElementEllipse() {
    m_ElementType = ELEMENT_ELLIPSE;
}

ElementEllipse::~ElementEllipse() {
    m_BasePointList.clear();
}

void ElementEllipse::DeleteElement()
{
    m_BasePointList.clear();
    ElementBase::DeleteElement();
}

void ElementEllipse::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        dFile << m_x;
        dFile << m_y;
        dFile << m_ndw;
        dFile << m_ndh;

        int nLen = m_BasePointList.size();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            dFile << m_BasePointList[i].toPoint();
        }

        int nLen2 = m_BaseArcList.size();
        dFile << nLen2;
        for (int i = 0; i < nLen2; i++) {
            auto pEle = m_BaseArcList[i];
            auto pArc = dynamic_cast<ElementArc*>(pEle);
            if (pArc)
            {
                pArc->setSamePtAsFullCircle(false);
            }

            pEle->WriteDataFile(dFile);
        }
    }
}

void ElementEllipse::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);

    if (g_nReadVersion >= 1) {
        dFile >> m_x;
        dFile >> m_y;
        dFile >> m_ndw;
        dFile >> m_ndh;

        int nLen = 0;
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            MPoint pt;
            pt.ReadDataFile(dFile);
            m_BasePointList.append(pt);
        }

        resetRect();
        CalcRect();

        int nLen2 = 0;
        dFile >> nLen2;
        for (int i = 0; i < nLen2; i++) {
            ElementArc* pArc = new ElementArc();
            pArc->ReadDataFile(dFile);

            pArc->setSamePtAsFullCircle(false);
            pArc->m_bFinished = true;
            pArc->m_cDrawStep = -1;
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            QVector<MPoint> basePointList{ ps, pe };
            pArc->setPoints(basePointList);
            pArc->setDirty(false);

            m_BaseArcList.append(pArc);
        }
    }
}

void ElementEllipse::Draw(QPainter* painter, CadPaintPara* pPara)
{
    paint_para = pPara;
    int nLen = m_BaseArcList.size();
    if (nLen == 0) {
        painter->drawEllipse(m_x - m_ndw, m_y, m_ndw, m_ndh); //360*16才是整圆
    }

    foreach(auto ele, m_BaseArcList) {
        ele->SetDrawPen(m_crColor.name(), m_cLayer);
        ele->Draw(painter, pPara);
    }

    ElementBase::DrawBase(painter, pPara);
}

void ElementEllipse::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void ElementEllipse::DrawFirstPoint(QPainter* painter) {
    int    rect_width = painter->pen().width() * 3;
    if (m_BaseArcList.count() == 0) {
        return;
    }

    if (!(m_elementRect.has_value())) {
        return;
    }
    CRectEx rect = m_elementRect.value();
    int nHeight = rect.Height();
    int nWidth = rect.Width();
    nHeight *= paint_para->m_scale;
    nWidth *= paint_para->m_scale;
    int nMin = nHeight < nWidth ? nHeight : nWidth;
    if (nMin == 0) {
        nMin = nHeight > nWidth ? nHeight : nWidth;
    }
    if (nMin < 30) {
        return;
    }

    QPainterPath path;
    MPoint ptStart = m_BaseArcList[0]->GetFirstPoint();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    path.addEllipse(ElementBase::PointToRect(ptStart.toPoint(), rect_width));
    QBrush brush = paint_para->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor(g_clrStartPoint);
    painter->setBrush(brush);
    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);
}

void ElementEllipse::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    if (m_BaseArcList.count() == 0) {
        return;
    }
    MPoint ptStart = m_BaseArcList[0]->GetFirstPoint();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    if (m_BaseArcList.size() > 0) {
        QPoint pos = pPara->m_transform.map(ptStart.toPoint());
        pos.setY(pos.y());
        pos.setX(pos.x());
        painter->save();        //缓存之前的缩放与平移效果
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }
}

void ElementEllipse::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    if (m_BaseArcList.count() == 0) {
        return;
    }
    MPoint ptStart = m_BaseArcList[0]->GetFirstPoint();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    if (m_BaseArcList.size() > 0) {
        QPoint pos = pPara->m_transform.map(ptStart.toPoint());
        pos.setY(pos.y());
        pos.setX(pos.x());
        painter->save();        //缓存之前的缩放与平移效果
        QPen pen = painter->pen();
        pen.setColor(QColor("red"));
        painter->setPen(pen);
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }
}

void ElementEllipse::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    int nLen = m_BaseArcList.size();
    for (int i = 10; i < nLen - 10; i += 10)
    {
        m_BaseArcList[i]->DrawArrow(painter, color, pPara);
    }
    ElementBase::DrawArrow(painter, color, pPara);
}

void ElementEllipse::DrawSmallImage(QImage& tImage) {
}

void ElementEllipse::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    foreach(auto ele, m_BaseArcList) {
        ele->HighLightElement(bHighLight, iNodexIndex, ptCatch);
    }
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementEllipse::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->DrawMove(painter, offsetx, offsety);
    }
}

//旋转绘制
void ElementEllipse::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->DrawRotate(painter, cx, cy, angle, ccw);
    }
}

//缩放绘制
void ElementEllipse::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }
}

void ElementEllipse::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    if (g_sShowEquidisPoint == 1)
    {
        foreach(auto ele, m_BaseArcList) {
            ele->DrawGluePoint(painter, pPara);
        }
    }
    else if (g_nSimulateState == 1) {
        foreach(auto ele, m_BaseArcList) {
            ele->DrawGluePoint(painter, pPara);
        }
    }
}

//统计
CRectEx ElementEllipse::CalcRect(int nType)
{
    if (nType != m_nCalcRectWithoutTech) {
        m_elementRect.reset();
        m_nCalcRectWithoutTech = nType;
    }

    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    int nLen = m_BaseArcList.count();
    if (nLen == 0)
    {
        CRectEx rect{ (int)(m_x - m_ndw), (int)m_y, (int)m_x, (int)(m_y + m_ndh) };
        m_elementRect = rect;
        return rect;
    }

    CRectEx rect;
    std::optional<CRectEx> rectByArc;
    if (m_BaseArcList.size() > 0)
    {
        rect = m_BaseArcList[0]->CalcRect();

        foreach(auto element, m_BaseArcList) {
            if (element)
            {
                rect = rect.UnionRect(element->CalcRect(nType), rect);
            }
        }

        rectByArc = rect;
    }

    ElementBase::CalcRect(nType);

    if (rectByArc.has_value())
    {
        m_elementRect = rectByArc;
    }
    else
    {
        int a = 1;
    }

    return rect;
}

void ElementEllipse::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

void ElementEllipse::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    m_cProcessStd[nIndex] = cProcessStd;
    foreach(auto pArc,m_BaseArcList){
        pArc->SetProcessStd(nIndex,cProcessStd);
    }

}

//判断方框是否在曲线内部
bool ElementEllipse::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    return bRes;
}
//判断点是否再闭合曲线内
bool ElementEllipse::IsPtInCurve(MPoint point)
{
    bool tResult = false;
    int nLen = m_BasePointList.size();
    QVector<MPoint> pPointArr;
    pPointArr.resize(nLen + 1);

    if (nLen > 10000)
    {
        return false;
    }
    for (int i = 0; i < nLen; i++)
    {
        pPointArr[i] = m_BasePointList[i];
        pPointArr[i].setX(pPointArr[i].x() - point.x());
        pPointArr[i].setY(pPointArr[i].y() - point.y());
    }
    pPointArr[nLen] = pPointArr[0];

    int t1 = 0, t2 = 0, i = 0, n = 0;
    double  m = 0, sum = 0.0, f = 0;
    n = nLen;
    t1 = pPointArr[0].x() >= 0 ? (pPointArr[0].y() >= 0 ? 0 : 3) : (pPointArr[0].y() >= 0 ? 1 : 2);        // 计算象限
    for (sum = 0, i = 1; i <= n; i++)
    {
        f = pPointArr[i].y() * pPointArr[i - 1].x() - pPointArr[i].x() * pPointArr[i - 1].y();     // 计算叉积
        if (f == 0.0 && pPointArr[i - 1].x() * pPointArr[i].x() <= 0 && pPointArr[i - 1].y() * pPointArr[i].y() <= 0)
            break;  // 点在边上
        t2 = int(pPointArr[i].x() >= 0 ? (pPointArr[i].y() >= 0 ? 0 : 3) : (pPointArr[i].y() >= 0 ? 1 : 2));   // 计算象限
        if ((t2) == ((t1)+1) % 4)
            sum += 1;

        // 情况1
        else if ((t2) == ((t1)+3) % 4)
            sum -= 1;

        // 情况2
        else if (t2 == (t1 + 2) % 4)
            // 情况3
        {
            if (f > 0) sum += 2;
            else sum -= 2;
        }
        t1 = t2;
    }
    if (i <= n || sum != 0.0)
        tResult = true; //在曲线内
    else
        tResult = false;//在曲线外

    return tResult;
}
/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt
 * @return 0.不在曲线上  1.在曲线上
 */
int ElementEllipse::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;

    return nRes;
}

//随机取一个节点
MPoint ElementEllipse::GetRandPoint() {
    MPoint pt;
    int nLen = m_BasePointList.count();
    QTime time;
    time = QTime::currentTime();
    qsrand(time.msec() + time.second() * 1000);
    int n = qrand() % nLen;//产生nLen以内的随机数
    pt = m_BasePointList[n];
    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementEllipse::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    bool bRes = false;
    foreach(auto ele, m_BaseArcList) {
        bRes = ele->IsRectSelDrawNode(rcSel, nPtIndex);
        if (bRes) {
            break;
        }
    }

    return bRes;
}

/** 获取曲线长度
 * @brief ElementEllipse::GetLength
 * @return
 */
unsigned int ElementEllipse::GetLength()
{
    unsigned int nLength = 0;

    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementEllipse::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->TransMove(offsetx, offsety);
    }

    m_x += offsetx;
    m_y += offsety;

    m_elementRect.reset();
    CalcRect();
}

void ElementEllipse::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->TransDrag(ratiox, ratioy, x, y);
    }

    m_ndh *= ratiox;
    m_ndw *= ratioy;

    m_elementRect.reset();
    CalcRect();
}

void ElementEllipse::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->TransRotate(cx, cy, angle, ccw);
    }

    m_elementRect.reset();
    CalcRect();
}

void ElementEllipse::TransDir()
{
    int nLen = m_BaseArcList.count();

    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->TransDir();
    }

    m_bCCW = !m_bCCW;
}

int ElementEllipse::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    QPoint point = ptLogic.toPoint();//paint_para->m_transform.inverted().map(event->pos());
    if (m_cDrawStep == -1) {
        m_nFirstX = point.x();
        m_nFirstY = point.y();
        m_ndw = 1;
        m_ndh = 1;
        m_nMouseStd = 1;

        m_cDrawStep = 0;
    }
    else if (m_cDrawStep == 0) {
        m_cDrawStep = 1;
    }
    return 0;
}

int ElementEllipse::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    QPoint curPos = ptLogic.toPoint();//paint_para->m_transform.inverted().map(event->pos());
    if (g_nOrigin == 1 || true) {
        m_ndw = curPos.x() - m_nFirstX;//小于0 说明X方向从右往左移动，右上角坐标为m_x本身
        m_ndh = curPos.y() - m_nFirstY;//大与0 说明Y方向从下往上移动，右上角坐标为m_y本身
        m_nCurX = curPos.x();
        m_nCurY = curPos.y();

        m_x = m_nFirstX > m_nCurX ? m_nFirstX : m_nCurX;
        m_y = m_nFirstY < m_nCurY ? m_nFirstY : m_nCurY;

        //求出长度宽度较短的值，长度只有正值
        m_ndw = qAbs(m_ndw);
        m_ndh = qAbs(m_ndh);
        //        m_ndw = m_ndw<m_ndh?m_ndw:m_ndh;
        //        m_ndh = m_ndw;
    }

    return 0;
}

int ElementEllipse::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    Q_UNUSED(event)
        this->m_bFinished = true;
    if (g_nOrigin == 1) {
        //TransMove(m_ndw,0);
    }
    m_nMouseStd = 0;
    if (m_cDrawStep == 1) {
        m_cDrawStep = -1;
    }

    return 0;
}

void ElementEllipse::hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    QPoint curPos = ptLogic.toPoint();// paint_para->m_transform.inverted().map(event->pos());
    if (g_nOrigin == 1 || true) {
        m_ndw = curPos.x() - m_nFirstX;//小于0 说明X方向从右往左移动，右上角坐标为m_x本身
        m_ndh = curPos.y() - m_nFirstY;//大与0 说明Y方向从下往上移动，右上角坐标为m_y本身
        m_nCurX = curPos.x();
        m_nCurY = curPos.y();

        m_x = m_nFirstX > m_nCurX ? m_nFirstX : m_nCurX;
        m_y = m_nFirstY < m_nCurY ? m_nFirstY : m_nCurY;

        //求出长度宽度较短的值，长度只有正值
        m_ndw = qAbs(m_ndw);
        m_ndh = qAbs(m_ndh);
        //        m_ndw = m_ndw<m_ndh?m_ndw:m_ndh;
        //        m_ndh = m_ndw;
    }
}

int ElementEllipse::IsLineCrossCurve(CLineEx line) {
    foreach(auto ele, m_BaseArcList) {
        int nRes = ele->IsLineCrossCurve(line);
        if (nRes != -1) {
            return nRes;
        }
    }

    auto isPointInEllipse = [](const MPoint& point, const ElementEllipse* pEllipse)
        {
            MPoint center;
            center.setX(pEllipse->m_x - (int)pEllipse->m_ndw / 2);
            center.setY(pEllipse->m_y + (int)pEllipse->m_ndh / 2);

            int dx = point.x() - center.x();
            int dy = point.y() - center.y();
            double a = std::max(pEllipse->m_ndw, pEllipse->m_ndh);
            double b = std::min(pEllipse->m_ndw, pEllipse->m_ndh);

            //double leftSide = (dx * dx * 1.0) / (a * a * 1.0) + (dy * dy * 1.0) / (b * b * 1.0);
            double ratio1 = dx * 1.0 / (a * 1.0);
            double ratio2 = dy * 1.0 / (b * 1.0);
            double leftSide = ratio1 * ratio1 + ratio2 * ratio2;
            return leftSide <= 1.0;
        };

    MxPoint pt1(line.pt1.X_um(), line.pt1.Y_um());
    MxPoint pt2(line.pt2.X_um(), line.pt2.Y_um());
    bool in1 = isPointInEllipse(pt1, this);
    bool in2 = isPointInEllipse(pt2, this);
    if ((in1 && !in2) || (!in1 && in2))
    {
        return 1;
    }

    return -1;
}

int ElementEllipse::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    int iPtIndex = -1;

    MPoint ptMouse;
    ptMouse.setX(rt.Xmin + (rt.Xmax - rt.Xmin) / 2);
    ptMouse.setY(rt.Ymin + (rt.Ymax - rt.Ymin) / 2);

    double tol = rt.Width();
    int nearestSubArcId = -1;
    if (BaseGeoUtil::isOnEllipseArc(ptMouse, this, (*ptCross), nearestSubArcId, tol))
    {
        iPtIndex = nearestSubArcId;
    }

    return iPtIndex;
}

void ElementEllipse::EllipseToPolyline() {
    m_BasePointList.clear();
    m_ndw = qAbs(m_ndw);
    m_ndh = qAbs(m_ndh);//没绝对值处理 画不成圆

    if (m_ndh < 100 && m_ndw < 200) {
        m_ndh = 10000;
        m_ndw = 20000;
    }
    discretizeEllipse(MPoint(m_x - qAbs(m_ndw) / 2, m_y + m_ndh / 2), m_ndw / 2, m_ndh / 2, 0, DATA_UNIT);
    //
}

MPoint ElementEllipse::GetFirstPoint() const
{
    MPoint pt(0, 0);

    if (m_BaseArcList.count() > 0)
    {
        auto lastEdge = m_BaseArcList.first();
        pt = lastEdge->GetFirstPoint();
    }

    return pt;
}

MPoint ElementEllipse::GetLastPoint() const
{
    MPoint pt(0, 0);

    if (m_BaseArcList.count() > 0)
    {
        auto lastEdge = m_BaseArcList.last();
        pt = lastEdge->GetLastPoint();
    }

    return pt;
}

void ElementEllipse::SetFirstPoint(MPoint pt)
{
}

void ElementEllipse::SetLastPoint(MPoint pt)
{
}

double ElementEllipse::GetCurveLen() const
{
    double sumLen = 0;

    return sumLen;
}

int ElementEllipse::GetCurvePulLen(double dPul) const
{
    return 0;
}

void ElementEllipse::XMirror(int x)
{
    foreach(auto pArc,m_BaseArcList){
        pArc->XMirror(x);
    }
}
void ElementEllipse::YMirror(int y) {
    foreach(auto pArc,m_BaseArcList){
        pArc->YMirror(y);
    }
}

void ElementEllipse::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    foreach(auto pArc,m_BaseArcList){
        pArc->XMirrorLayer(x,cLayer);
    }
}

void ElementEllipse::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    foreach(auto pArc,m_BaseArcList){
        pArc->YMirrorLayer(y,cLayer);
    }
}

ElementBase* ElementEllipse::Clone(void)
{
    ElementEllipse* pBase = new ElementEllipse();

    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        pBase->m_BasePointList.append(m_BasePointList[i]);
    }

    for (auto pArc : m_BaseArcList)
    {
        pBase->m_BaseArcList.append(pArc->Clone());
    }

    pBase->m_x = m_x;
    pBase->m_y = m_y;
    pBase->m_ndw = m_ndw;
    pBase->m_ndh = m_ndh;

    pBase->cloneLeadIn(this);
    pBase->cloneLeadOut(this);

    return (ElementBase*)pBase;
}

int ElementEllipse::GetAllPoint(QList<MPoint>& tPtList)
{
    int count = 0;
    int nLen = m_BaseArcList.count();
    for (int i = 0; i < nLen; i++) {
        count += m_BaseArcList[i]->GetAllPoint(tPtList);
    }

    return  count;
}

int ElementEllipse::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = m_BaseArcList.size();
    for (int i = 0; i < nLen; i++) {
        m_BaseArcList[i]->GetCatchPoint(tPtList);
    }
    ElementBase::GetCatchPoint(tPtList);

    return  nLen;
}

int ElementEllipse::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    return 0;
}
int ElementEllipse::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nDirX = 0;
    int nDirY = 0;
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_BasePointList.size();
    int nCount = 0;
    foreach(auto pEle, m_leaderInList) {
        pEle->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }
    if (nLen > 0) {
        tPtList.append(m_BasePointList[0]);
        tFlagList.append(0);
        tSumList.append(0);
        int nRecordIndex = 0;//记录趋势变化节点序号

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint(), dis);

            if (dis < 20 && i < nLen - 1 /*&&tangle>30*/) {//删除微小线段
                m_BasePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                double dis2 = 0;
                if ((i + 1) < nLen) {
                    CadMath::DistancePP(m_BasePointList[i].toPoint(), m_BasePointList[i + 1].toPoint(), dis2);
                    if (dis2 < 20) {
                        m_BasePointList.removeAt(i);
                        i--;
                        nLen--;
                        continue;
                    }

                    tangleArc = CadMath::CalculateAngleLL(m_BasePointList[i - 1].x(), m_BasePointList[i - 1].y(),
                        m_BasePointList[i].x(), m_BasePointList[i].y(), m_BasePointList[i + 1].x(), m_BasePointList[i + 1].y());
                }
                else {//i+1==nLen  最后一个点
                    tPtList.append(m_BasePointList[i]);
                    tFlagList.append(0);

                    nGluePointSumDis += dis;
                    tSumList.append(nGluePointSumDis);//把最后一段距离加起来
                    break;
                }
                double  tangle = CadMath::RadianToAngle(tangleArc);
                tangle = qAbs(tangle);

                tPtList.append(m_BasePointList[i]);
                //根据趋势处理速度前瞻************************************************
                //CalDirChangeAhead(nDirX,nDirY,dis,i,nSumDis,nRecordIndex,tFlagList);
                //速度前瞻处理*******************************************************
                CalSpeedLookAhead(tangle, dis, dis2, nSumDis, nRecordIndex, i, tFlagList);
                //分段均匀化处理*****************************************************
                CalGluePoint(tangle, dis, nGluePointSumDis, tSumList);

                nCount++;
            }
        }

        if (nSumDis < g_dSmallSize * DATA_UNIT && false) {
            //            tFlagList.append(nSumDis);//把小图实际长度记录起来
                        //tFlagList.append(90);//把小图实际长度记录起来
            tFlagList[nLen - 1] = 90;
            //从记录点的索引到当前点的索引，速度都设置为小图速度
            for (int n = nRecordIndex; n < nLen; n++) {
                //tFlagList[n]=nSumDis;
                tFlagList[n] = 90;
            }
            //记录点索引修改为当前点索引
        }
        else {
            int tCount = m_BasePointList.count();
            tFlagList[tCount - 1] = 0;
        }
    }
    CRectEx trc = CalcRect();
    if (trc.Width() < g_dSmallSize * 2.0 * DATA_UNIT && trc.Height() < g_dSmallSize * 2.0 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 50;
        }
    }
    if (trc.Width() < g_dSmallSize * 1.5 * DATA_UNIT && trc.Height() < g_dSmallSize * 1.5 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 80;
        }
    }

    if (trc.Width() < g_dSmallSize * DATA_UNIT && trc.Height() < g_dSmallSize * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 100;
        }
    }
    if (trc.Width() < 10 * DATA_UNIT && trc.Height() < 10 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 300;
        }
    }
    if (trc.Width() < 20 * DATA_UNIT && trc.Height() < 20 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 200;
        }
    }

    //把tSumList数据节点往前移动一个档位
    int nSumLen = tSumList.count();
    int nMoveRecord = 0;
    for (int i = 0; i < nSumLen; i++) {
        if (tSumList[i] != 0) {
            tSumList[nMoveRecord] = tSumList[i];
            nMoveRecord = i;
        }
    }
    if (nSumLen > 0) {
        tSumList[nSumLen - 1] = 0;
    }
    foreach(auto pEle, m_leaderOutList) {
        pEle->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }
    return  nCount;
}

int ElementEllipse::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementEllipse::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nDirX = 0;
    int nDirY = 0;
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_ComparePoint.size();
    int nCount = 0;
    if (nLen > 0) {
        tPtList.append(m_ComparePoint[0].get_point_value(0));
        tFlagList.append(0);
        tSumList.append(0);
        int nRecordIndex = 0;//记录趋势变化节点序号

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_ComparePoint[i - 1].get_point_value(0).toPoint(), m_ComparePoint[i].get_point_value(0).toPoint(), dis);

            if (dis < 20 && i < nLen - 1 /*&&tangle>30*/) {//删除微小线段
                m_ComparePoint.removeAt(i);
                i--;
                nLen--;
            }
            else {
                double dis2 = 0;
                if ((i + 1) < nLen) {
                    CadMath::DistancePP(m_ComparePoint[i].get_point_value(0).toPoint(), m_ComparePoint[i + 1].get_point_value(0).toPoint(), dis2);
                    if (dis2 < 20) {
                        m_ComparePoint.removeAt(i);
                        i--;
                        nLen--;
                        continue;
                    }

                    tangleArc = CadMath::CalculateAngleLL(m_ComparePoint[i - 1].get_point_value(0).x(), m_ComparePoint[i - 1].get_point_value(0).y(),
                        m_ComparePoint[i].get_point_value(0).x(), m_ComparePoint[i].get_point_value(0).y(), m_ComparePoint[i + 1].get_point_value(0).x(), m_ComparePoint[i + 1].get_point_value(0).y());
                }
                else {//i+1==nLen  最后一个点
                    tPtList.append(m_ComparePoint[i].get_point_value(0));
                    tFlagList.append(0);

                    nGluePointSumDis += dis;
                    tSumList.append(nGluePointSumDis);//把最后一段距离加起来
                    break;
                }
                double  tangle = CadMath::RadianToAngle(tangleArc);
                tangle = qAbs(tangle);

                tPtList.append(m_ComparePoint[i].get_point_value(0));
                //根据趋势处理速度前瞻************************************************
                //CalDirChangeAhead(nDirX,nDirY,dis,i,nSumDis,nRecordIndex,tFlagList);
                //速度前瞻处理*******************************************************
                CalSpeedLookAhead(tangle, dis, dis2, nSumDis, nRecordIndex, i, tFlagList);
                //分段均匀化处理*****************************************************
                CalGluePoint(tangle, dis, nGluePointSumDis, tSumList);

                nCount++;
            }
        }

        if (nSumDis < g_dSmallSize * DATA_UNIT && false) {
            //            tFlagList.append(nSumDis);//把小图实际长度记录起来
                        //tFlagList.append(90);//把小图实际长度记录起来
            tFlagList[nLen - 1] = 90;
            //从记录点的索引到当前点的索引，速度都设置为小图速度
            for (int n = nRecordIndex; n < nLen; n++) {
                //tFlagList[n]=nSumDis;
                tFlagList[n] = 90;
            }
            //记录点索引修改为当前点索引
        }
        else {
            int nCount = m_ComparePoint.count();
            tFlagList[nCount - 1] = 0;
        }
    }
    CRectEx trc = CalcRect();
    if (trc.Width() < g_dSmallSize * 2.0 * DATA_UNIT && trc.Height() < g_dSmallSize * 2.0 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 50;
        }
    }
    if (trc.Width() < g_dSmallSize * 1.5 * DATA_UNIT && trc.Height() < g_dSmallSize * 1.5 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 80;
        }
    }

    if (trc.Width() < g_dSmallSize * DATA_UNIT && trc.Height() < g_dSmallSize * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 100;
        }
    }
    if (trc.Width() < 10 * DATA_UNIT && trc.Height() < 10 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 300;
        }
    }
    if (trc.Width() < 20 * DATA_UNIT && trc.Height() < 20 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 200;
        }
    }

    //把tSumList数据节点往前移动一个档位
    int nSumLen = tSumList.count();
    int nMoveRecord = 0;
    for (int i = 0; i < nSumLen; i++) {
        if (tSumList[i] != 0) {
            tSumList[nMoveRecord] = tSumList[i];
            nMoveRecord = i;
        }
    }
    if (nSumLen > 0) {
        tSumList[nSumLen - 1] = 0;
    }
    return  nCount;
}

int ElementEllipse::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(GluePoint(m_BasePointList[i], 0));
    }
    return nLen;
}

void ElementEllipse::CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList)
{
    if (true) {
        //角度变化小于70度
        if (tangle < 50) {
            if (tangle > 35 && dis2 < 20 * DATA_UNIT) {
                if (nSumDis < 20 * DATA_UNIT) {
                    tFlagList.append(2150);//如果是要设置固定的速度值，此变量设置2000以上，在加工地方去掉两千剩余的就是真实速度值
                    nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
                    nSumDis = 0;
                }
                else {
                    nSumDis = 0;//出现角度在35度以上 50度一下，把累加值清空
                    nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
                    tFlagList.append(0);
                }
            }
            else {
                nSumDis += dis;
                tFlagList.append(0);
            }
        }
        else {
            nSumDis += dis;
            if (tangle < 70) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(tangle);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(200);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(100);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else if (tangle <= 90 && tangle >= 70) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    //                    tFlagList.append(50);
                    tFlagList.append(25);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(150);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(80);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else if (tangle > 90) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(tangle);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(100);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(50);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else {
                tFlagList.append(0);
            }
            nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
            nSumDis = 0;
        }
    }
}

void ElementEllipse::CalDirChangeAhead(int nDirX, int nDirY, double dis, int i, int& nSumDis, int& nRecordIndex, QList<int>& tFlagList)
{
    if (true) {
        if (i == 1) {
            nSumDis += dis;
            tFlagList.append(0);
            //求与趋势变化节点对比，求出趋势状态
            nDirX = m_BasePointList[i].x() - m_BasePointList[i - 1].x();
            nDirY = m_BasePointList[i].y() - m_BasePointList[i - 1].y();
            if (nDirX < 0) { nDirX = -1; }
            if (nDirX > 0) { nDirX = 1; }
            if (nDirY < 0) { nDirY = -1; }
            if (nDirY > 0) { nDirY = 1; }
        }
        else {
            //对比上一个点查看曲线趋势是否有出现变向
            int tndirX = m_BasePointList[i].x() - m_BasePointList[i - 1].x();
            int tndirY = m_BasePointList[i].y() - m_BasePointList[i - 1].y();
            if (tndirX < 0) { tndirX = -1; }
            if (tndirX == 0) {
                tndirX = nDirX;
            }
            if (tndirX > 0) { tndirX = 1; }
            if (tndirY < 0) { tndirY = -1; }
            if (tndirY > 0) { tndirY = 1; }
            if (tndirY) {
                tndirY = nDirY;
            }
            //出现曲线趋势发生变向
            if (tndirX != nDirX || tndirY != nDirY) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(nSumDis);//把小图实际长度记录起来
                    //从记录点的索引到当前点的索引，速度都设置为小图速度
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = nSumDis;
                    }
                    //记录点索引修改为当前点索引
                }
                else {
                    tFlagList.append(0);
                }
                nRecordIndex = i - 1;//记录换趋势的节点索引
                nSumDis = 0;//累加长度清零，重进进行下一段累加
            }
            else {
                nSumDis += dis;
                tFlagList.append(0);
            }
            nDirX = tndirX;
            nDirY = tndirY;
        }
    }
}

/** 在拐弯角度小于110度的拐点会统计与上一个符合条件的拐点之间的距离，使用tSumList列表数据时，需要把非零的数据节点往前移动一个档位
 * @brief ElementPolyline::CalGluePoint
 * @param tangle
 * @param dis
 * @param nGluePointSumDis
 * @param tSumList
 */
void ElementEllipse::CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList)
{
    if (tangle > 70) {
        nGluePointSumDis += dis;
        tSumList.append(nGluePointSumDis);
        nGluePointSumDis = 0;
    }
    else {
        tSumList.append(0);
        nGluePointSumDis += dis;
    }
}

void ElementEllipse::ShowEditPoint(int nWidth)
{
    //m_nCurMouseHoverIndex = nPtIndex;
}

void ElementEllipse::SelEditPoint()
{
    //m_nCurMousePressIndex = nPtIndex;
}

void ElementEllipse::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
    int nLen = m_BaseArcList.count();
    for(int i=0;i<nLen;i++){
        m_BaseArcList[i]->MoveEditPoint(nPtIndex,ptNew);
    }


}

void ElementEllipse::AddEditPoint(int nPtIndex)
{
}

void ElementEllipse::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementEllipse::GetPoint(int nPtIndex)
{
    MPoint pt;

    return pt;
}

void ElementEllipse::AddPoint(MPoint pt)
{
}
/**
 * @brief ElementEllipse::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementEllipse::GetEditPoint(QList<MPoint>& tPtList)
{
    QList<MPoint> tlist;
    int nCount = 0;
    int nLen = m_BaseArcList.count();
    for(int i=0;i<nLen;i++){
       nCount += m_BaseArcList[i]->GetEditPoint(tlist);
       foreach(auto pt,tlist){
           tPtList.append(pt);
       }
    }

    return nCount;
}

int ElementEllipse::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_BaseArcList.count();
    int nCount = 0;
    for(int i=0;i<nLen;i++){
        nCount+=m_BaseArcList[i]->SetEditPointTechInfo(nValue,nIndex);
    }
    return nCount;
}

int ElementEllipse::ResetAllPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_BaseArcList.count();
    int nCount = 0;
    for(int i=0;i<nLen;i++){
        nCount += m_BaseArcList[i]->ResetAllPointTechInfo(nValue,nIndex);
    }
    return nCount;
}

//修改起点
bool ElementEllipse::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    return bRes;
}

int ElementEllipse::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;

    return bRes;
}

//设置坐标系参数
void ElementEllipse::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    foreach(auto tArc, m_BaseArcList) {
        tArc->SetPaintPara(pPara);
    }
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementEllipse::ElementSmooth() {
}

//判断图形是否为空
bool ElementEllipse::IsCurveEmpty() {
    bool bRes = true;

    return bRes;
}

//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementEllipse::GetCurveDir() {
    int tResult = 0;

    SDPoint centerPt;
    auto rect = CalcRect();
    int nXmax = rect.Xmax;

    int nLen = m_BasePointList.count();
    if (nLen < 3) {
        return 0;//节点小于3 无法判断旋向
    }
    //格林公式求出每个向量的曲线积分，计算代数和，如果为正值则是逆时针
    double sum = 0.0;
    for (int i = 0; i < nLen - 1; i++) {
        MPoint pt1 = m_BasePointList[i];
        MPoint pt2 = m_BasePointList[i + 1];
        sum += (-0.5 * (pt2.y() + pt1.y()) * (pt2.x() - pt1.x()));
    }
    if (sum > 0.0)//逆时针
        tResult = 1;
    else if (sum < 0.0)
        tResult = -1;

    return tResult;
}

ElementBase* ElementEllipse::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    ElementBase* pBase1 = new ElementPolyline();
    ElementBase* pBase2 = new ElementPolyline();
    bool bRes = false;
    int nCurveLen = GetLength();
    int nCalLen = 0;
    int nCrossTimes = 0;
    int nCrossType = 0;//2.存在T形相交
    int nFirstIndex = 0;
    int nSecondIndex = 0;
    MPoint ptStart = MPoint(int(tline.pt1.x * DATA_UNIT), int(tline.pt1.y * DATA_UNIT));
    QList<QPoint> ptCrossList;//记录交点坐标
    QList<int> nCrossIndex;//记录产生交点的段号
    QList<int> nCrossSum;//记录每一段的长度
    int nLen = m_BasePointList.count();
    for (int i = 1; i < nLen; i++) {//获取交点信息与段长等数据
        CLineEx tPtLine(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
        //判断两线段是否有交点
        int bCross = false;//CCadMath_1::IsACrossType(tPtLine,tline);
        bool bRes = tPtLine.fun(tline);
        if (bRes == true) {
            bCross = 1;
        }
        else {
            bCross = 0;
        }
        //以两个交点判断作为依据认为空走线穿过避让区，但需要区分线段相交方式
        //1.如果只有一个交点的情况下，线段T形相交是允许的，线段十字相交不允许
        //2.如果有两个以上交点，线段T形相交和十字相交都是允许的
        if (bCross != 0 && nCrossTimes == 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);
            QPoint ptCross = CadMath::GetCross(tPtLine, tline);
            ptCrossList.append(ptCross);
            //开始累计线段长度
        }
        else if (bCross != 0 && nCrossTimes != 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);//记录当前交点所在段号
            QPoint ptCross = CadMath::GetCross(tPtLine, tline);
            ptCrossList.append(ptCross);//记录交点坐标
            nCalLen += tPtLine.GetLength();
            nCrossSum.append(nCalLen);//记录上一交点到当前交点的长度
            nCalLen = 0;
        }
        else {//没有交点往下遍历时，叠加已经遍历的线段长度
            if (nCrossTimes >= 1) {
                nCalLen += tPtLine.GetLength();
            }
        }
    }

    if (nCrossTimes == 0) {
        bRes = false;//没有交点
        delete pBase1;
        pBase1 = nullptr;
        delete pBase2;
        pBase2 = nullptr;
        strErr = "";
    }
    else if (nCrossTimes == 1 && nCrossType != 2) {
        bRes = false;
        delete pBase1;
        pBase1 = nullptr;
        delete pBase2;
        pBase2 = nullptr;
        //strErr = tr("加工曲线在避让区域内，请修改图形确保避让曲线内没有加工图形");
    }
    else if (nCrossTimes > 1 || (nCrossTimes == 1 && nCrossType == 2)) {//有两个以上的交点
        bRes = true;
        //查找离空走线段起点最近的交点
        QPoint ptStart = tline.GetQpt1();
        int nStartCount = ptCrossList.count();
        int nStartIndex = 0;
        int ndist = 99999999;
        for (int i = 0; i < nStartCount; i++) {
            int ncurdist = CadMath::ndist(ptStart, ptCrossList[i]);
            if (ncurdist < ndist) {
                ndist = ncurdist;
                nStartIndex = i;
            }
        }
        int nSrcStartPtIndex = nCrossIndex[nStartIndex];//得到起始点所在段号
        //查找离空走线段末点最近的交点
        QPoint ptEnd = tline.GetQpt2();
        int nEndCount = ptCrossList.count();
        int nEndIndex = 0;
        ndist = 99999999;
        for (int i = 0; i < nEndCount; i++) {
            int ncurdist = CadMath::ndist(ptEnd, ptCrossList[i]);
            if (ncurdist < ndist) {
                ndist = ncurdist;
                nEndIndex = i;
            }
        }
        int nSrcEndPtIndex = nCrossIndex[nEndIndex];//得到末尾点所在段号

        //         pBase1->AddPoint(ptStart);
        //         pBase2->AddPoint(ptStart);
        pBase1->AddPoint(toMPoint(ptCrossList[nStartIndex]));//添加起始交点
        pBase2->AddPoint(toMPoint(ptCrossList[nStartIndex]));
        //判断起始点段号与末尾点段号的大小，求出两个方向的曲线数据，然后选出距离短的曲线作为结果数据
        if (nSrcStartPtIndex < nSrcEndPtIndex) {
            int nCurIndex = nSrcStartPtIndex;
            //正方向增加索引直到末尾点
            while (true) {
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase1->AddPoint(ptEnd);
                    break;
                }
                pBase1->AddPoint(m_BasePointList[nCurIndex]);
                nCurIndex++;
            }
            //负方向减小索引直到末尾点
            nCurIndex = nSrcStartPtIndex - 1;
            if (nCurIndex < 0) {
                nCurIndex = nLen - 1;
            }
            while (true) {
                pBase2->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase2->AddPoint(ptEnd);
                    break;
                }
                if (nCurIndex == 0) {
                    nCurIndex = nLen;
                }
                nCurIndex--;
            }
        }
        else if (nSrcStartPtIndex > nSrcEndPtIndex) {
            int nCurIndex = nSrcStartPtIndex;
            //正方向增加索引直到末尾点
            while (true) {
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase1->AddPoint(ptEnd);
                    break;
                }
                pBase1->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nLen - 1) {
                    nCurIndex = -1;
                }
                nCurIndex++;
            }
            //负方向减小索引直到末尾点
            nCurIndex = nSrcStartPtIndex - 1;
            if (nCurIndex < 0) {
                nCurIndex = nLen - 1;
            }
            while (true) {
                pBase2->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase2->AddPoint(ptEnd);
                    break;
                }
                nCurIndex--;
            }
        }
        else if (nSrcStartPtIndex == nSrcEndPtIndex) {
            pBase1->AddPoint(m_BasePointList[nSrcStartPtIndex]);
        }
        pBase1->AddPoint(toMPoint(ptCrossList[nEndIndex]));//添加末尾交点
        pBase2->AddPoint(toMPoint(ptCrossList[nEndIndex]));
        //        pBase1->AddPoint(ptEnd);//添加目标点
        //        pBase2->AddPoint(ptEnd);

        bRes = true;
        int nBaseLen1 = pBase1->GetLength();
        int nBaseLen2 = pBase2->GetLength();
        if (nBaseLen1 <= nBaseLen2) {
            delete pBase2;
            return pBase1;
        }
        else {
            delete pBase1;
            return pBase2;
        }
    }

    return pBase1;
}

void ElementEllipse::length_adjust(QString type, int length)
{
}

QPointF ElementEllipse::roots(double r1, double r2, int j, int N)
{
    QPointF solu;//此处并不是节点坐标，而是用QPointF代替 具有两个double变量的结构体
    double m_x1, m_x2;
    double a, b, c;
    a = (r1 - r2) / PI;
    b = r2;
    double A = (r1 + r2) * PI / 4;
    c = -4 * A / N * (j + 1);
    double discriminant = b * b - 4 * a * c;

    if (discriminant > 0) {
        m_x1 = (-b + sqrt(discriminant)) / (2 * a);
        m_x2 = (-b - sqrt(discriminant)) / (2 * a);
        solu.setX(m_x1);
        solu.setY(m_x2);
    }
    else if (discriminant == 0) {
        //cout << "Roots are real and same." << endl;
        m_x1 = -b / (2 * a);
        solu.setX(m_x1);
        solu.setY(m_x1);
    }
    else {
        //realPart = -b / (2 * a);
        //imaginaryPart = sqrt(-discriminant) / (2 * a);
        //cout << "Roots are complex and different." << endl;
        //cout << "x1 = " << realPart << "+" << imaginaryPart << "i" << endl;
        //cout << "x2 = " << realPart << "-" << imaginaryPart << "i" << endl;
    }
    return solu;
}

/** 椭圆离散化为多边形
 * @brief ElementEllipse::discretizeEllipse
 * @param x 中心点坐标x
 * @param y 中心点坐标y
 * @param r1 长轴长度
 * @param r2 短轴长度
 * @param alpha 椭圆旋转角度
 * @param L 离散的线段长度
 */
void ElementEllipse::discretizeEllipse(MPoint ptCen, double r1, double r2, double alpha, double L)
{
    double x = ptCen.x();
    double y = ptCen.y();
    double P = 2 * PI * sqrt((r1 * r1 + r2 * r2) / 2);
    double N = P / L;	//计算需要划分的段数
    N = 4 * round((double)N / 4);//将段数转换为4的倍数'

    if (N == 0)
        N = 4;
    for (int j = 0; j < N / 4; j++)
    {
        QPointF rts;
        rts = roots(r1, r2, j, N);
        root_out.append(rts.x());
    }

    for (int k = 0; k < N; k++)
    {
        if (k < N / 4)
        {
            p_out.append(root_out[k]);
        }
        else if ((k >= N / 4) && (k < N / 2 - 1))
        {
            p_out.append(PI - root_out[N / 2 - k - 2]);
        }
        else if (k == N / 2 - 1)
        {
            p_out.append(3.1415);
        }
        else if ((k > N / 2 - 1) && k < N * 3 / 4)
        {
            p_out.append(PI + root_out[k - (N / 2)]);
        }
        else if (k >= N * 3 / 4 && k < N - 1)
        {
            p_out.append(2 * PI - root_out[N - k - 2]);
        }
        else
        {
            p_out.append(2 * PI);
        }
    }
    MPoint ptFirst;
    for (int m = 0; m < N; m++)
    {
        double x1 = r1 * cos(p_out[m]);
        double y1 = r2 * sin(p_out[m]);
        double x2 = x1 * cos(alpha) - y1 * sin(alpha);
        double y2 = x1 * sin(alpha) + y1 * cos(alpha);
        x2 = x2 + x;
        y2 = y2 + y;
        if (m == 0) {
            ptFirst.setX(x2);
            ptFirst.setY(y2);
        }

        m_BasePointList.append(MPoint(x2, y2));
    }
    m_BasePointList.append(ptFirst);
}

int ElementEllipse::GetTotalDrawNum()
{
    int nPtNum = 0;
    nPtNum = m_BasePointList.count();
    return nPtNum;
}

bool ElementEllipse::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementEllipse::getDirty() const
{
    return m_bDirty;
}

void ElementEllipse::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementEllipse::SetSelected(bool bSel)
{
    m_bSelected = bSel;
}

unsigned int ElementEllipse::setPointStartIndex(unsigned int nPointStartIndex)
{
    int nTmpStartIndex = 0;
    int nTmpEndIndex = 0;
    m_nPointStartIndex = nPointStartIndex;
    nTmpStartIndex = nPointStartIndex;
    foreach(auto pArc,m_BaseArcList){
        nTmpEndIndex = pArc->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }
    m_nPointEndIndex = nTmpEndIndex;
    return m_nPointEndIndex;
}

unsigned int ElementEllipse::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementEllipse::getPointEndIndex()
{
    return m_nPointEndIndex;
}

void ElementEllipse::setArcList(QList<ElementBase*>& arcList)
{
    m_BaseArcList = arcList;
}

int ElementEllipse::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    int nRes = 0;
    foreach(auto ele, m_BaseArcList) {
        nRes = ele->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList);
    }
    return nRes;
}

int ElementEllipse::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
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
        if (tempPtNum != 0) {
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
double ElementEllipse::CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
{
    double tdPul = 1;

    if (nResidue == 0) {//上一段计算无剩余长度
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        double nSumPsplen = 0;
        if (dDist >= dNewPsplen) {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
            int nPtNum = dDist / (dNewPsplen);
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
                if (!(j == 0 && nClose == 1)) {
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
            m_ComparePoint.append(GluePoint(pt1, GLUE_WORK_POINT));
        }
    }
    else {//如果上一段有剩余，接下来处理方式是先把剩余的线段用新线段截取一段凑成一个点胶间距，剩下的就跟无剩余状态一样处理方式
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        //线段起始位置肯定是不打点，该线段需要阶段一截距离出来补全上一段剩余距离，凑成一个点胶间距
        double nNewDist = dDist - (dNewPsplen - nResidue);
        if (nNewDist < 0) {//新的一段线段长度加上上一段剩余长度，小于点间距，则把新线段继续加入剩余长度
            nResidue += ndist;
        }
        else if (nNewDist == 0) {//刚好新的一条线段与上一段剩余线段凑成一个点胶间距
            //输出一个点，并且nResidue变为0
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
            MPoint pt(nPtx, nPty);
            m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
            pt1.setX(nPtx);//改变线段起点位置
            pt1.setY(nPty);
            ndist = ndist - (dNewPsplen - nResidue);//改变线段总长度
            nResidue = 0;
            if (nResidue == 0)
            {//上一段计算无剩余长度
                if (nNewDist >= dNewPsplen)
                {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
                    int nPtNum = nNewDist / (dNewPsplen);
                    double nSumPsplen = 0;
                    for (int j = 0; j <= nPtNum + 1; j++)
                    {
                        double nDestPsplen = dNewPsplen;
                        if (*pnPrecision > 0)
                        {
                            nDestPsplen++;
                            (*pnPrecision) = (*pnPrecision) - 1;
                        }
                        nSumPsplen += nDestPsplen;
                        double dRatio = (nSumPsplen);
                        if (nSumPsplen > ndist)
                        {
                            nSumPsplen -= nDestPsplen;
                            //用于解决最后一个点刚好跟点间距差别非常小，属于double计算误差导致最后一个点被跳过
                            //增加此判断，最后一个点就不会漏掉
//                            if((j==nPtNum && qAbs(nSumPsplen-nDestPsplen)<0.00001 )){
//                                m_GluePoint.append(GluePoint(pt2,GLUE_WORK_POINT));
//                                nSumPsplen+=nDestPsplen;
//                            }

                            break;
                        }
                        dRatio /= ndist;
                        int nPtx = pt1.x() + (pt2.x() - pt1.x()) * (dRatio);
                        int nPty = pt1.y() + (pt2.y() - pt1.y()) * (dRatio);
                        MPoint pt(nPtx, nPty);
                        m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                    }
                    nResidue = ndist - nSumPsplen;
                }
                else if (nNewDist < dNewPsplen)
                {
                    nResidue = nNewDist;
                }
            }
        }
    }

    return nResidue;
}

bool ElementEllipse::IsClose(double dErr)
{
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
