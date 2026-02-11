#include "DataBasic/CCurve.h"

#include "DataBasic/ElementPoint.h"
#include "DataBasic/ElementPolyline.h"
#include "DataBasic/ElementSpline.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementEllipse.h"
#include "DataBasic/ElementImage.h"
#include "DataBasic/ElementText.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CPiece.h"
#include "DataBasic/CSortFunc.h"
#include "DataBasic/global.h"
#include "DataBasic/BaseGeoUtil.h"
#include "enhanced_logging.h"

#include <qdatetime.h>

std::int64_t UniqueID::nextID = 0;

UniqueID::UniqueID() {
    id = nextID++;
}

UniqueID::UniqueID(const UniqueID& orig) {
    id = orig.id;
}

UniqueID& UniqueID::operator=(const UniqueID& orig) {
    id = orig.id;
    return(*this);
}

void readElements(QDataStream& dFile, QList<ElementBase*>& elementList)
{
    ElementBase* pBase;
    int nLen = 0;

    dFile >> nLen;
    if (nLen < 0 || nLen > 100000) {
        LOG_WARNING("Invalid element count in readElements: " << nLen);
        return;
    }
    
    for (int i = 0; i < nLen; i++) {
        unsigned char nElementType = 0;
        dFile >> nElementType;

        if (nElementType == ELEMENT_POLYLINE) {
            ElementPolyline* pTmp = new ElementPolyline();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_ARC) {
            ElementArc* pTmp = new ElementArc();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);

            auto pm = pTmp->getMiddle();
            auto pc = pTmp->getCenter();
            auto ps = pTmp->getStart();
            auto pe = pTmp->getEnd();
            bool ccw = pTmp->getCCW();
            bool asC = pTmp->getSamePtAsFullCircle();
            auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, ccw, M_PI / 50, asC);
            pTmp->setPoints(basePointList);
        }
        else if (nElementType == ELEMENT_CIRCLE) {
            ElementCircle* pTmp = new ElementCircle();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_ELLIPSE) {
            ElementEllipse* pTmp = new ElementEllipse();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_DIB) {
            ElementImage* pTmp = new ElementImage();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_POINT) {
            ElementPoint* pTmp = new ElementPoint();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_SPLINE) {
            ElementSpline* pTmp = new ElementSpline();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
        else if (nElementType == ELEMENT_TEXT) {
            ElementText* pTmp = new ElementText();
            pTmp->ReadDataFile(dFile);
            pBase = (ElementBase*)pTmp;
            pBase->m_elementRect.reset();
            elementList.append(pBase);
        }
    }
}

Curve::Curve() {
    m_bFinished = true;
    m_cDrawType = DRAWTYPE_CURVE;
    m_bCurveNode = false;
    m_bMouseOver = false;
    m_nBeContain = 0;//被包含次数
    m_cEnableFram = 0;//使能轮廓

    m_cCoordinate = 0;          //当前图元所在坐标系编号

    short nLayer = 6;
    QString lightOnPenClr = g_CadColor.m_Color[6].name();
    SetDrawPen(lightOnPenClr, nLayer);

    UniqueID uid;
    m_uid = uid.id;
}

Curve::~Curve() {
    // 清空图元里面基础数据类型的数据
    std::set<ElementBase*> elementSet;
    foreach(auto ele, m_ElementList) {
        elementSet.insert(ele);
    }

    for (auto ele : elementSet)
    {
        if (ele)
        {
            delete ele;
            ele = nullptr;
        }
    }
    m_ElementList.clear();

    foreach(auto element, m_FastMoveList) {
        if (element)
        {
            delete element;
            element = nullptr;
        }
    }
    ClearProcessData();
}

void Curve::WriteDataFile(QDataStream& dFile)
{
    QMutexLocker lock(&this->_mutex);

    CDraw::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        dFile << m_cEnableFram;
        dFile << m_cCoordinate;
        dFile << iChildLevel;
        dFile << iParentLevel;
        m_FiberLaserTech.WriteDataFile(dFile);

        int nLen = m_ElementList.size();

        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            auto pEle = m_ElementList[i];
            if (!pEle) { continue; }

            auto type = m_ElementList[i]->getElementType();
            dFile << type;
            m_ElementList[i]->WriteDataFile(dFile);
        }

        int nOrig = m_origList.size();
        dFile << nOrig;
        for (int i = 0; i < nOrig; i++) {
            dFile << m_origList[i]->getElementType();
            m_origList[i]->WriteDataFile(dFile);
        }

        int tLen = m_FastMoveList.count();
        dFile << tLen;
        for (int i = 0; i < tLen; i++) {
            dFile << m_FastMoveList[i]->getElementType();
            m_FastMoveList[i]->WriteDataFile(dFile);
        }

        int pieceLen = m_PieceList.count();
        dFile << pieceLen;
        for (int i = 0; i < pieceLen; i++) {
            dFile << m_PieceList[i]->getDrawType();
            m_PieceList[i]->WriteDataFile(dFile);
        }
    }
}

void Curve::ReadDataFile(QDataStream& dFile)
{
    CDraw::ReadDataFile(dFile);

    if (g_nReadVersion >= 1) {
        m_bSelected = false;
        dFile >> m_cEnableFram;
        dFile >> m_cCoordinate;
        dFile >> iChildLevel;
        dFile >> iParentLevel;
        m_FiberLaserTech.ReadDataFile(dFile);

        readElements(dFile, m_ElementList);

        readElements(dFile, m_origList);

        readElements(dFile, m_FastMoveList);

        int tLen = 0;
        dFile >> tLen;
        for (int i = 0; i < tLen; i++) {
            unsigned char nDrawType = 0;
            dFile >> nDrawType;
            if (nDrawType == DRAWTYPE_PIECE) {
                CPiece* pPiece = new CPiece();
                pPiece->ReadDataFile(dFile);
                m_PieceList.append(pPiece);
            }
        }
    }
}

void Curve::Draw(QPainter* painter, CadPaintPara* pPara)
{
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    QString strcolor = m_crColor.name();

    if (m_bMouseOver == false && m_bSelected == false) {
        QPen pen = pPara->m_pen;
        pen.setColor(m_crColor);
        pen.setWidthF(1 / pPara->m_scale);
        if (g_cAvoidLayer == m_cLayer && g_cEnableAvoidLine == 1) {
            pen.setStyle(Qt::DotLine);
        }
        else {
            pen.setStyle(Qt::SolidLine);
        }
        painter->setPen(pen);
    }
    else if (m_bMouseOver == true && m_bSelected == false) {
        //鼠标经过图形加粗两倍显示
        QPen pen = pPara->m_pen;
        pen.setColor(m_crColor);
        pen.setWidthF(1 / pPara->m_scale);
        pPara->m_pen.setStyle(Qt::DotLine);
        painter->setPen(pen);
    }
    else if (m_bSelected == true) {
        //图形选中时加粗到3倍

        if (ElementBase::GetEnableEditPoint() == 1) {
            pPara->m_pen.setColor(m_crColor);
            pPara->m_pen.setWidthF(1 / pPara->m_scale);
            pPara->m_pen.setStyle(Qt::SolidLine);
        }
        else {
            QColor clr = m_crColor;
            //            int r, g, b;
            //            clr.getRgb(&r, &g, &b);
            //            r = (r + m_cTick) % 255;
            //            b = (b + m_cTick) % 255;
            //            m_cTick += 10;
            //            if (m_cTick == 255) m_cTick = 0;
            //            pPara->m_pen.setColor(QColor(r, g, b));

            pPara->m_pen.setColor(clr);
            pPara->m_pen.setWidthF(1 / pPara->m_scale);
            pPara->m_pen.setStyle(Qt::DashLine);
        }
        painter->setPen(pPara->m_pen);
    }
    else {
        //QPen pen = pPara->m_pen;
        pPara->m_pen.setColor(m_crColor);
        pPara->m_pen.setWidthF(1 / pPara->m_scale);
        if (g_cAvoidLayer == m_cLayer && g_cEnableAvoidLine == 1) {
            pPara->m_pen.setStyle(Qt::DashLine);
        }
        else {
            pPara->m_pen.setStyle(Qt::SolidLine);
        }
        painter->setPen(pPara->m_pen);
    }

    if (m_cDrawType == DRAWTYPE_DIB) {
        pPara->m_pen.setColor(m_crColor);
        pPara->m_pen.setWidthF(2 / pPara->m_scale);
        painter->setPen(pPara->m_pen);
    }

    int nEle = m_ElementList.size();
    // it is not full circle if there are more than one ele in the curve.
    if (nEle == 1 && m_ElementList[0]->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(m_ElementList[0]);
        if (pArc)
        {
            pArc->m_samePtAsFullCircle = true;
        }
    }

    int nCCW = 0;
    int nCW = 0;
    int i = 0;
    bool hasComp = m_origList.size();
    int nComp = m_origList.size() > 0 ? m_ElementList.size() : 0;

    foreach(ElementBase * ele, m_ElementList) {
        if (!ele)
        {
            continue;
        }

        auto pArc = dynamic_cast<ElementArc*>(ele);
        if (pArc)
        {
            bool ccw = pArc->getCCW();
            if (ccw)
            {
                nCCW++;
            }
            else
            {
                nCW++;
            }

            if (nEle > 1)
            {
                pArc->m_cDrawStep = -1;
            }
        }

        auto color = m_crColor;
        auto techType = ele->getTechType();
        if (hasComp && (techType == TECH_NONE || techType == TECH_COMPENSATE))
        {
            ele->setTechType(TECH_COMPENSATE);
        }
        BaseGeoUtil::setColorByTech(color, techType);
        ele->setColor(color);

        ele->setLayer(m_cLayer);
        ele->Draw(painter, pPara);
        i++;
    }

    for (auto ele : m_origList)
    {
        if (ele->getTechType() == TECH_COMPENSATE)
        {
            ele->setTechType(TECH_NONE);
        }

        ele->setColor(m_crColor);

        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        //pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);

        if (nComp > 1)
        {
            ele->m_cDrawStep = -1;
        }

        ele->Draw(painter, pPara);
    }

    if (m_ElementList.size() > 0)
    {
        if (ElementBase::GetShowStart())
        {
            ElementBase* pBase = m_ElementList[0];
            DrawFirstPoint(painter, pBase, pPara);
        }

        if (g_cShowJumpPath/* && CDraw::m_nEnableAvoidLine==1*/) {
            foreach(ElementBase * ele, m_FastMoveList) {
                ele->setTechType(TECH_FAST_MOVE);
                ele->Draw(painter, pPara);
                ele->DrawArrow(painter, g_clrFastMove, pPara);
            }
        }

        if (g_sShowCurvePath) {
            QPen pen = pPara->m_pen;
            pen.setColor(m_crColor);
            pen.setWidthF(1 / pPara->m_scale);
            pen.setStyle(Qt::SolidLine);
            painter->setPen(pen);
            DrawArrow(painter, QColor("red"), pPara);
        }
    }

    foreach(auto ele, m_TemporaryList)
    {
        ele->SetDrawPen(g_clrTemporary.name(), m_cLayer);
        pPara->m_pen.setColor(g_clrTemporary);
        pPara->m_pen.setWidthF(2 / pPara->m_scale);
        pPara->m_pen.setStyle(Qt::SolidLine);
        painter->setPen(pPara->m_pen);

        ele->Draw(painter, pPara);
    }

    for (auto piece : m_PieceList) {
        piece->setLayer(m_cLayer);
        piece->setColor(m_crColor);
        piece->SetSelected(m_bSelected);
        piece->SetMouseOver(m_bMouseOver);
        piece->Draw(painter, pPara);
    }
    //_mutex.unlock();
}

void Curve::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawTemplate(painter, pPara);
    }
}

void Curve::DrawFirstPoint(QPainter* painter, ElementBase* pBase, CadPaintPara* pPara) {
    if (!painter || !pBase)
    {
        return;
    }

    CRectEx rect = m_DrawRect;
    int nHeight = rect.Height();
    int nWidth = rect.Width();
    nHeight *= pPara->m_scale;
    nWidth *= pPara->m_scale;
    int nMin = nHeight < nWidth ? nHeight : nWidth;
    if (nMin == 0) {
        nMin = nHeight > nWidth ? nHeight : nWidth;
    }
    if (nMin < 30) {
        return;
    }

    pBase->DrawFirstPoint(painter);
}

void Curve::DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str)
{
    if (m_cLayer == 0)
    {
        return;
    }

    if (m_ElementList.count() == 0)
        return;

    bool bShow = true;
    CRectEx rect = m_DrawRect;
    int nHeight = rect.Height();
    int nWidth = rect.Width();
    nHeight *= pPara->m_scale;
    nWidth *= pPara->m_scale;
    int nMin = nHeight < nWidth ? nHeight : nWidth;
    if (nMin == 0) {
        nMin = nHeight > nWidth ? nHeight : nWidth;
    }
    if (nMin < 30) {
        bShow = false;
    }

    ElementBase* pBase = m_ElementList[0];

    if (g_sShowNum == 1) {
        pBase->DrawNumber(painter, str, pPara);

        int nLen = m_PieceList.count();
        for (int i = 0; i < nLen; i++) {
            CPiece* piece = m_PieceList[i];
            piece->setLayer(m_cLayer);
            piece->setColor(m_crColor);
            piece->DrawNumber(painter, pPara, str);
        }
    }
    else {
        for (auto piece : m_PieceList) {
            g_nPieceNumIndex++;
            piece->m_nSortIndex = g_nPieceNumIndex;
            piece->m_strSortIndex = QString("%1").arg(g_nPieceNumIndex);
            piece->DrawNumber(painter, pPara, "");
        }

        if (g_sShowCurveNum == 1) {
            if (m_cDrawType != DRAWTYPE_TEXT) {
                g_nCurveNumIndex++;
            }
            QString strNum = QString("%1").arg(g_nCurveNumIndex);
            if(g_nCurveNumIndex != _nCurveNumIndex){
                set_curve_index(g_nCurveNumIndex);
            }
            if (bShow) {
                pBase->DrawNumber(painter, strNum, pPara);
            }
        }
        else if (g_sShowPieceNum == 1) {
            if (bShow) {
                pBase->DrawNumber(painter, str, pPara);
            }
        }
    }
}

void Curve::DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str)
{
    if (m_ElementList.count() == 0)
    {
        return;
    }

    ElementBase* pBase = m_ElementList[0];

    if (g_sShowNum == 1) {
        pBase->DrawNumber_sort(painter, str, pPara);

        int nLen = m_PieceList.count();
        for (int i = 0; i < nLen; i++) {
            CPiece* piece = m_PieceList[i];
            piece->setLayer(m_cLayer);
            piece->setColor(m_crColor);
            piece->DrawNumber_sort(painter, pPara, str);
        }
    }
    else {
        for (auto piece : m_PieceList) {
            g_nPieceNumIndex_sort++;
            piece->m_nSortIndex = g_nPieceNumIndex_sort;
            piece->m_strSortIndex = QString("%1").arg(g_nPieceNumIndex_sort);
            piece->DrawNumber_sort(painter, pPara, "");
        }

        if (g_sShowCurveNum == 1) {
            g_nCurveNumIndex_sort++;
            QString strNum = QString("%1").arg(g_nCurveNumIndex_sort);
            pBase->DrawNumber_sort(painter, strNum, pPara);
        }
        else if (g_sShowPieceNum == 1) {
            pBase->DrawNumber_sort(painter, str, pPara);
        }
    }
}

void Curve::SetTechName(QString strTechName) {
    m_strTechName = strTechName;
}

//绘制箭头
void Curve::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawArrow(painter, color, pPara);
    }
}

void Curve::DrawSmallImage(QImage& tImage)
{
    //    foreach(ElementBase* curve, m_ElementList) {
    //        curve->DrawSmallImage(tImage);
    //    }
    //    if(m_bUseFillCurve==true){
    //        foreach(auto pDraw,m_FillDrawList){
    //            pDraw->DrawSmallImage(tImage);
    //        }
    //    }

    //m_DrawImage = get_thumbnail(60,60);
    tImage = m_DrawImage;
}

//移动绘制
void Curve::DrawMove(QPainter* painter, int offsetx, int offsety) {
    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawMove(painter, offsetx, offsety);
    }

    foreach(ElementBase * curve, m_origList) {
        curve->DrawMove(painter, offsetx, offsety);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->DrawMove(painter, offsetx, offsety);
    }
}

//旋转绘制
void Curve::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) {
    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawRotate(painter, cx, cy, angle, ccw);
    }

    foreach(ElementBase* curve, m_origList) {
        curve->DrawRotate(painter, cx, cy, angle, ccw);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->DrawRotate(painter, cx, cy, angle, ccw);
    }
}

//缩放绘制
void Curve::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }

    foreach(ElementBase* curve, m_origList) {
        curve->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }
}

void Curve::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    foreach(ElementBase * curve, m_FastMoveList) {
        curve->DrawGluePoint(painter, pPara);
    }

    foreach(ElementBase * curve, m_ElementList) {
        curve->DrawGluePoint(painter, pPara);
    }
}

void Curve::DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara)
{
    if (g_sShowEquidisPoint == 1) {
        foreach(ElementBase * ele, m_EquidisList) {
            if (ele->getElementType() == ELEMENT_POLYLINE) {
                ElementPolyline* pPolyline = (ElementPolyline*)ele;
                pPolyline->DrawEquidisPoint(painter, pPara);
            }
        }
    }
}

void Curve::GetLayerArr(int* nLayerArr)
{
    nLayerArr[m_cLayer] = 1;
}

void Curve::SetDrawPen(QString strPen, short nLayer) {
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);

    foreach(auto ele, m_ElementList) {
        if (ele->getTechType() == TECH_MOVE || ele->getTechType() == TECH_NONE || ele->getTechType() == TECH_FLYCUT_ON)
        {
            ele->SetDrawPen(strPen, nLayer);
        }
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->SetDrawPen(strPen, nLayer);
    }
}

void Curve::SetMouseOver(bool bIsMouseOver) {
    m_bMouseOver = bIsMouseOver;
}

//nType 0.不计算工艺线  1.包含计算工艺线
CRectEx Curve::CalcRect(int nType)
{
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    int nLen = m_ElementList.count();
    if (nLen == 0)
    {
        //_mutex.unlock();
        return CRectEx();
    }
    CRectEx tRect;
    for (int i = 0; i < nLen; i++)
    {
        auto element = m_ElementList[i];
        if (nType != 0)
        {
            if (element->getTechType() == TECH_MOVE || element->getTechType() == TECH_NONE || element->getTechType() == TECH_FLYCUT_ON || element->getTechType() == TECH_FLYCUT_OFF)
            {
                tRect = m_ElementList.at(i)->CalcRect(nType);
                break;
            }
        }
        else if (nType == 0)
        {
            m_ElementList.at(i)->resetRect();
            tRect = m_ElementList.at(i)->CalcRect(nType);
            break;
        }
    }
    //_mutex.unlock();
    locker.unlock();
    for (int i = 0; i < nLen; i++)
    {
        ElementBase* element = GetEleListNode(i);
        if (!element)
        {
            continue;
        }
        if (nType != 0)
        {   //标记不计算工艺
            if (element->getTechType() != TECH_MOVE && element->getTechType() != TECH_NONE && element->getTechType() != TECH_FLYCUT_ON && element->getTechType() != TECH_FLYCUT_OFF)
            {
                continue;
            }
        }
        if (element)
        {
            element->resetRect();
            tRect = tRect.UnionRect(element->CalcRect(nType), tRect);
        }
    }
    m_DrawRect = tRect;
    return tRect;
}

//判断方框是否在曲线内部
bool Curve::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;
    foreach(auto element, m_ElementList) {
        bRes = element->IsIncludeRect(tRect);
        if (bRes)
            return bRes;
    }
    return  bRes;
}

//判断鼠标是否有在节点上 参数2.图形内图元索引，3.图元内节点索引
bool Curve::IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex)
{
    bool bRes = false;
    int nPtIndex = 0;
    m_listEleIndex.clear();
    m_bCurveNode = bRes;
    int nLen = m_ElementList.size();
    m_ptMouseCurveNode.clear();
    for (int i = 0; i < nLen; i++) {
        bRes = m_ElementList[i]->IsRectSelDrawNode(rcSel, nPtIndex);
        if (bRes) {
            pDraw = this;
            listEleIndex.append(i);
            m_bCurveNode = bRes;
            foreach(auto pBase, m_ElementList) {
                pBase->GetEditPoint(m_ptMouseCurveNode);
            }
            m_bCurveNode = bRes;
        }
        else {
            m_ElementList[i]->ShowEditPoint(-1);
        }
    }
    return m_bCurveNode;
}

void Curve::DeleteSelCurvePoint()
{
    //if (m_ptMouseCurveNode.count() == 0) {
    //    return;
    //}

    //封装删除节点函数
/*
    1.选中节点是处在一段ElementArc的中点上，删除中点时，此段ElementArc变为只有两个节点的ElementPolyline
    2.选中节点是处在ElementArc的起点或者终点，判断该节点相连的两段Element如果都是ElementArc并且半径一样，就组成一段新的ElementArc
    3.选中节点是处在ElementArc的起点或者终点，判断该节点相连的两段Element如果都是ElementArc并且半径不一样，索引值较小的那段ElementArc保留
    索引值较大的那段ElementArc删除，并且索引值较小的那段圆弧剩下的一个端点、中点与另一个被删除的圆弧剩下的端点，3个点组成新的圆弧
    4.选中的节点两边是ElementArc和ElementPolyline组合，删除共同的端点之后，生成的新Element属性类型只保留ElementPolyline
    例如在m_ElementList中ElementPolyline与ElementArc的连接点被删除，节点被删除之后，就删除ElementArc，ElementArc剩余端点加入到ElementPolyline
    5.要删除的节点坐标是一个链表，可能是要删除多个节点，按链表顺序依次删除节点
    6.如果一个Curve里是只有单条圆弧，端点被删除则图形直接被删除，中点被删除则变ElementPolyline
    7.如果一个Curve只有两个端点的ElementPolylie端点被删除，则自动变ElementPoint
    8.两段ElementArc组成的整圆，如果删除掉其中的一个节点，两个ElementArc会合成一个ElementCircle
*/

    std::vector<int> selectedIdVec;

    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        if (m_ElementList[i]->m_listPressPtIndex.size() > 0)
        {
            selectedIdVec.push_back(i);
        }
    }

    int nSelected = selectedIdVec.size();
    if (nSelected == 0 || nSelected > 2)
    {
        return;
    }

    if (nSelected == 1)
    {
        int eleId = selectedIdVec[0];
        auto pEle = m_ElementList[eleId];

        // case 7. case 9: only one closed polyline in curve
        if (nLen == 1 && pEle->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(pEle);

            if (pPolyline)
            {
                // case 7
                int c = pPolyline->GetPtListCount();
                if (c == 2)
                {
                    if (pPolyline->m_listPressPtIndex.size() == 1)
                    {
                        int press = pPolyline->m_listPressPtIndex[0];

                        auto pPoint = new ElementPoint();
                        if (press == 0)
                        {
                            auto pt = pPolyline->GetPtListNode(1);
                            pPoint->AddPoint(pt);
                        }
                        else
                        {
                            auto pt = pPolyline->GetPtListNode(0);
                            pPoint->AddPoint(pt);
                        }

                        RemoveOneEleList(pPolyline);
                        delete pPolyline;

                        append(pPoint);

                        return;
                    }
                }

                int nPress = pEle->m_listPressPtIndex.size();

                auto fp = pPolyline->GetFirstPoint();
                auto lp = pPolyline->GetLastPoint();

                bool bClosed = BaseGeoUtil::samePoint(fp, lp);
                if (bClosed)
                {
                    if (nPress == 2)
                    {
                        int press1 = pEle->m_listPressPtIndex[0];
                        int press2 = pEle->m_listPressPtIndex[1];

                        if (press1 == 0 && press2 == c - 1)
                        {
                            pPolyline->DeleteEditPoint(0);
                            int localCount = pPolyline->GetPtListCount();
                            pPolyline->DeleteEditPoint(localCount - 1);

                            auto fp0 = pPolyline->GetFirstPoint();
                            pPolyline->AddPoint(fp0);
                        }
                    }
                    else if (nPress == 1)
                    {
                        int press = pEle->m_listPressPtIndex[0];

                        pPolyline->DeleteEditPoint(press);
                    }
                }

                pPolyline->m_listPressPtIndex.clear();
            }

            return;
        }

        if (nLen > 1 && pEle->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(pEle);

            if (pPolyline)
            {
                int c = pPolyline->GetPtListCount();
                if (c > 2)
                {
                    if (pPolyline->m_listPressPtIndex.size() == 1)
                    {
                        int press = pPolyline->m_listPressPtIndex[0];
                        pPolyline->DeleteEditPoint(press);
                    }

                    pPolyline->m_listPressPtIndex.clear();
                }
            }
        }

        // case 1 & 6
        if (pEle->getElementType() == ELEMENT_ARC)
        {
            if (auto pArc = dynamic_cast<ElementArc*>(pEle))
            {
                int nPress = pArc->m_listPressPtIndex.size();
                if (nPress == 1)
                {
                    int press = pArc->m_listPressPtIndex[0];

                    // case 1
                    // PT_ARC_MIDDLE 3
                    if (3 == press)
                    {
                        auto ps = pArc->getStart();
                        auto pe = pArc->getEnd();
                        auto pPoly = new ElementPolyline();
                        pPoly->AddPoint(ps);
                        pPoly->AddPoint(pe);

                        m_ElementList[eleId] = pPoly;
                        delete pArc;
                    }
                    // case 6
                    // PT_ARC_START 0
                    // PT_ARC_END    2
                    else if (nLen == 1)
                    {
                        if (press == 0 || press == 2)
                        {
                            RemoveOneEleList(pArc);
                            delete pArc;
                        }
                    }
                    else if (nLen > 1)
                    {
                        nSelected = 2;
                        if (press == 2)
                        {
                            int eleId1 = selectedIdVec[0];
                            int eleId2 = (eleId1 + 1) % nLen;
                            selectedIdVec.push_back(eleId2);
                        }
                    }
                }
            }
        }
    }

    if (nSelected == 2)
    {
        int eleId1 = selectedIdVec[0];
        int eleId2 = selectedIdVec[1];

        bool bConsecutive = eleId1 + 1 == eleId2;
        bool passingEndPt = !bConsecutive && eleId1 == 0 && eleId2 == nLen - 1;
        if (!bConsecutive && !passingEndPt)
        {
            return;
        }

        auto pEle1 = m_ElementList[eleId1];
        auto pEle2 = m_ElementList[eleId2];

        // case 2, 3, 8
        if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_ARC)
        {
            auto pArc1 = dynamic_cast<ElementArc*>(pEle1);
            auto pArc2 = dynamic_cast<ElementArc*>(pEle2);

            pArc1->setDirty(true);
            pArc2->setDirty(true);

            int r1 = pArc1->getRadius();
            int r2 = pArc2->getRadius();
            auto pc1 = pArc1->getCenter();
            auto pm1 = pArc1->getMiddle();
            auto pc2 = pArc2->getCenter();
            auto pe2 = pArc2->getEnd();

            int tol_radius = g_base_tol_50;

            // case 2, 8
            if (abs(r1 - r2) < tol_radius && BaseGeoUtil::samePoint(pc1, pc2))
            {
                auto ps1 = pArc1->getStart();
                auto pe1 = pArc1->getEnd();
                auto ps2 = pArc2->getStart();
                auto pe2 = pArc2->getEnd();

                // case 8
                if (nLen == 2)
                {
                    if (BaseGeoUtil::samePoint(pe1, ps2) && BaseGeoUtil::samePoint(pe2, ps1))
                    {
                        if (bConsecutive)
                        {
                            pArc2->setEnd(pArc1->getEnd());

                            bool ccw2 = pArc2->getCCW();
                            MxPoint dir{ pc1.x() - ps2.x(), pc1.y() - ps2.y() };
                            MxPoint midPt{ ps2.x() + dir.x(),  ps2.y() + dir.y() };
                            pArc1->setMiddle(midPt);

                            auto pts = BaseGeoUtil::circleToPointsByTol(pc1.x(), pc1.y(), r1, ps2.x(), ps2.y(), ccw2, g_base_tol_50);
                            QVector<MPoint> qVec = QVector<MPoint>::fromStdVector(pts);

                            auto& fp = qVec.front();
                            auto& lp = qVec.back();
                            if (!BaseGeoUtil::samePoint(fp, lp))
                            {
                                qVec.push_back(fp);
                            }

                            pArc2->setPoints(qVec);

                            RemoveOneEleList(pArc1);
                            delete pArc1;
                        }
                        else
                        {
                            pArc1->setEnd(pArc2->getEnd());

                            bool ccw1 = pArc1->getCCW();
                            MxPoint dir{ pc1.x() - ps1.x(), pc1.y() - ps1.y() };
                            MxPoint midPt{ ps1.x() + dir.x(),  ps1.y() + dir.y() };
                            pArc1->setMiddle(midPt);

                            auto pts = BaseGeoUtil::circleToPointsByTol(pc1.x(), pc1.y(), r1, ps1.x(), ps1.y(), ccw1, g_base_tol_50);
                            QVector<MPoint> qVec = QVector<MPoint>::fromStdVector(pts);

                            const auto& fp = qVec.front();
                            const auto& lp = qVec.back();
                            if (!BaseGeoUtil::samePoint(fp, lp))
                            {
                                qVec.push_back(fp);
                            }

                            pArc1->setPoints(qVec);

                            RemoveOneEleList(pArc2);
                            delete pArc2;
                        }

                        return;
                    }
                }

                // case 2
                {
                    if (passingEndPt)
                    {
                        pArc2->setEnd(pArc1->getEnd());

                        bool ccw2 = pArc2->getCCW();
                        MxPoint midPt;
                        int newR;
                        bool ok4 = BaseGeoUtil::calcArcMidPtAndR(ps1, pe2, pc1, ccw2, midPt, newR);
                        pArc2->setMiddle(midPt);

                        QVector<MPoint> qVec1 = pArc1->getPoints();
                        QVector<MPoint> qVec2 = pArc2->getPoints();
                        auto qVec = qVec2 + qVec1;
                        pArc2->setPoints(qVec);

                        RemoveOneEleList(pArc1);
                        delete pArc1;
                    }
                    else
                    {
                        pArc1->setEnd(pArc2->getEnd());

                        bool ccw1 = pArc1->getCCW();
                        MxPoint midPt;
                        int newR;
                        bool ok4 = BaseGeoUtil::calcArcMidPtAndR(ps1, pe2, pc1, ccw1, midPt, newR);
                        pArc1->setMiddle(midPt);

                        QVector<MPoint> qVec1 = pArc1->getPoints();
                        QVector<MPoint> qVec2 = pArc2->getPoints();
                        auto qVec = qVec1 + qVec2;
                        pArc1->setPoints(qVec);

                        RemoveOneEleList(pArc2);
                        delete pArc2;
                    }

                    return;
                }
            }
            // case 3
            else
            {
                auto ps1 = pArc1->getStart();

                MxPoint bisect1Start;
                MxPoint bisect1End;
                bool ok1 = BaseGeoUtil::calcBiSectLine(ps1, pm1, bisect1Start, bisect1End);

                MxPoint bisect2Start;
                MxPoint bisect2End;
                bool ok2 = BaseGeoUtil::calcBiSectLine(pm1, pe2, bisect2Start, bisect2End);

                MxPoint interPt;
                bool ok3 = BaseGeoUtil::calcLinesInter(bisect1Start, bisect1End, bisect2Start, bisect2End, interPt);

                if (ok3)
                {
                    pArc1->setEnd(pe2);
                    pArc1->setCenter(interPt);

                    bool ccw1 = pArc1->getCCW();
                    MxPoint midPt;
                    int newR;
                    bool ok4 = BaseGeoUtil::calcArcMidPtAndR(ps1, pe2, pc1, ccw1, midPt, newR);
                    pArc1->setMiddle(midPt);
                    pArc1->setRadius(newR);

                    auto ps0 = pArc1->getStart();
                    auto pe0 = pe2;
                    auto pc0 = interPt;
                    bool asC = false;
                    auto basePointList = BaseGeoUtil::arcToPoints(ps0, pe0, pc0, ccw1, M_PI / 50, asC);
                    pArc1->setPoints(basePointList);

                    RemoveOneEleList(pEle2);
                    delete pEle2;
                }

                return;
            }
        }

        // case 4
        if ((pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_POLYLINE) ||
            (pEle2->getElementType() == ELEMENT_ARC && pEle1->getElementType() == ELEMENT_POLYLINE))
        {
            if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_POLYLINE)
            {
                auto pPolyline = dynamic_cast<ElementPolyline*>(pEle2);

                if (pPolyline)
                {
                    auto fp = pEle1->GetFirstPoint();
                    pPolyline->insertListNode(0, fp);

                    RemoveOneEleList(pEle1);
                    delete pEle1;

                    return;
                }
            }
            else
            {
                auto pPolyline = dynamic_cast<ElementPolyline*>(pEle1);

                if (pPolyline)
                {
                    auto lp = pEle2->GetLastPoint();
                    pPolyline->AddPoint(lp);

                    RemoveOneEleList(pEle2);
                    delete pEle2;

                    return;
                }
            }
        }

        // case 10: poly - poly
        if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline1 = dynamic_cast<ElementPolyline*>(pEle1);
            auto pPolyline2 = dynamic_cast<ElementPolyline*>(pEle2);

            if (!pPolyline1 || !pPolyline2)
            {
                return;
            }

            auto lp1 = pEle1->GetLastPoint();
            auto fp2 = pEle2->GetFirstPoint();

            if (BaseGeoUtil::samePoint(lp1, fp2))
            {
                auto pts1 = pPolyline1->GetPts();
                auto pts2 = pPolyline2->GetPts();
                auto pts = pts1 + pts2;
                pPolyline1->SetPtList(pts);

                RemoveOneEleList(pEle2);
                delete pEle2;
                return;
            }

            auto lp2 = pEle2->GetLastPoint();
            auto fp1 = pEle1->GetFirstPoint();

            if (BaseGeoUtil::samePoint(lp2, fp1))
            {
                auto pts1 = pPolyline1->GetPts();
                auto pts2 = pPolyline2->GetPts();
                auto pts = pts2 + pts1;
                pPolyline2->SetPtList(pts);

                RemoveOneEleList(pEle1);
                delete pEle1;
                return;
            }
        }
    }
}

/** 获取曲线长度
 * @brief Curve::GetLength
 * @return 曲线长度值
 */
unsigned int Curve::GetLength()
{
    unsigned int nLength = 0;
    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_ElementList[i]->GetLength();
    }
    return nLength;
}

unsigned int Curve::GetLengthFastMove()
{
    int nLength = 0;
    int nLen = m_FastMoveList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_FastMoveList[i]->GetLength();
    }
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void Curve::TransMove(int offsetx, int offsety)
{
    foreach(ElementBase * curve, m_ElementList)
    {
        curve->TransMove(offsetx, offsety);
    }

    foreach(ElementBase * curve, m_origList)
    {
        curve->TransMove(offsetx, offsety);
    }

    foreach(ElementBase * curve, m_FastMoveList) {
        curve->TransMove(offsetx, offsety);
    }

    foreach(auto pPiece, m_PieceList)
    {
        pPiece->TransMove(offsetx, offsety);
    }

    return;
}

void Curve::TransDrag(double ratiox, double ratioy, int x, int y) {
    foreach(ElementBase * curve, m_ElementList) {
        curve->TransDrag(ratiox, ratioy, x, y);
    }

    foreach(ElementBase* curve, m_origList)
    {
        curve->TransDrag(ratiox, ratioy, x, y);
    }

    foreach(ElementBase * curve, m_FastMoveList) {
        curve->TransDrag(ratiox, ratioy, x, y);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->TransDrag(ratiox, ratioy, x, y);
    }
}

void Curve::TransRotate(int cx, int cy, double angle, bool ccw)
{
    foreach(ElementBase * curve, m_ElementList) {
        curve->TransRotate(cx, cy, angle, ccw);
    }

    foreach(ElementBase * curve, m_origList)
    {
        curve->TransRotate(cx, cy, angle, ccw);
    }

    foreach(ElementBase * curve, m_FastMoveList) {
        curve->TransRotate(cx, cy, angle, ccw);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->TransRotate(cx, cy, angle, ccw);
    }
}

void Curve::TransDir()
{
    foreach(ElementBase * curve, m_ElementList) {
        curve->TransDir();
    }

    foreach(ElementBase * curve, m_origList)
    {
        curve->TransDir();
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->TransDir();
    }
}

int Curve::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    this->m_bFinished = true;
    foreach(auto element, m_ElementList) {
        nErr = element->mousePressEvent(event, ptLogic, ptList);
        if (nErr != 0 && nErr != 1) {
            break;
        }
    }
    return nErr;
}

int Curve::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    this->m_bFinished = true;
    foreach(auto element, m_ElementList) {
        nErr = element->mouseMoveEvent(event, ptLogic, ptList);
        if (nErr != 0 && nErr != 1) {
            break;
        }
    }

    return nErr;
}

int Curve::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    this->m_bFinished = true;
    foreach(auto element, m_ElementList) {
        nErr = element->mouseReleaseEvent(event, ptLogic, ptList);
        if (nErr != 0 && nErr != 1) {
            break;
        }
    }
    return nErr;
}

void Curve::SetSelected(bool bSel) {
    m_bSelected = bSel;

    for (auto pEle : m_ElementList) {
        pEle->SetSelected(bSel);
    }
    for (auto piece : m_PieceList) {
        piece->SetSelected(bSel);
    }
}

void Curve::SetVisible(bool bVisible)
{
    m_bVisible = bVisible;
}

//此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
void Curve::SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor) {
    tHaveLayer[m_cLayer] = true;
    strColor[m_cLayer] = m_crColor.name();
}

int Curve::IsLineCrossCurve(CLineEx line) {
    //    int bRes = 0;

    //    //如果没有相交区域，则表示完全不可能相交
    //    CRectEx rc1,rc2,interRect;
    //    rc1 = CRectEx(line.GetQpt1(),line.GetQpt2());
    //    rc2 = m_DrawRect;
    //    if(!rc1.IntersectRect(rc2,interRect))
    //    {
    //        return 0;
    //    }
    //    //如果外框有相交，则计算每条线段相交情况

    //    foreach(ElementBase* elecurve, m_ElementList) {
    //        bRes = elecurve->IsLineCrossCurve(line);
    //        if (bRes == 1)
    //            return bRes;
    //    }
    //    return bRes;

    int iIntersectIndex = -1;
    int iElementIndex = 0;
    //如果没有相交区域，则表示完全不可能相交
    CRectEx rc1, rc2, interRect;
    rc1 = CRectEx(line.GetQpt1(), line.GetQpt2());
    rc2 = m_DrawRect;
    if (!rc1.IntersectRect(rc2, interRect))
        return -1;

    foreach(ElementBase * elecurve, m_ElementList)
    {
        iIntersectIndex = elecurve->IsLineCrossCurve(line);
        if (iIntersectIndex >= 1)
            return iElementIndex;
        iElementIndex++;
    }
    return -1;
}

bool Curve::IsPtInCurve(QPoint point)
{
    bool tResult = false;
    if (!IsClosed())
        return tResult;

    foreach(auto element, m_ElementList) {
        tResult = element->IsPtInCurve(element->toMPoint(point));
        if (tResult)
            return tResult;
    }
    return tResult;
}

/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt 垂足
 * @return 0.不在曲线上  1.在曲线上
 */
int Curve::IsPtOnCurve(QPoint point, MPoint& ppt)
{
    int tResult = -1;

    foreach(auto element, m_ElementList) {
        tResult = element->IsPtOnCurve(element->toMPoint(point), ppt);
        if (tResult >= 0)
            return tResult;
    }
    return tResult;
}

//判断参数指针指向的图元是否被包含在当前图元内
int Curve::IsCurveInCurve(CDraw* pDraw) {
    int nRes = 1;
    for (int i = 0; i < 3; i++) {
        QPoint pt = pDraw->GetRandPoint();
        bool tb = IsPtInCurve(pt);//三次查找点都再曲线内则认为曲线被包含
        if (tb == false) {
            return 0;
        }
    }

    return nRes;
}
//随机取一个节点
QPoint Curve::GetRandPoint() {
    QPoint pt;
    int nLen = m_ElementList.count();
    QTime time;
    time = QTime::currentTime();
    qsrand(time.msec() + time.second() * 1000);
    int n = qrand() % nLen;    //产生nLen以内的随机数
    pt = m_ElementList[n]->GetRandPoint().toPoint();
    return pt;
}

MPoint Curve::GetFirstPoint() {
    QMutexLocker lock(&this->_mutex);
    MPoint pt{};

    if (m_ElementList.size() > 0)
    {
        if (ElementBase* pBase = m_ElementList.first())
        {
            pt = pBase->GetFirstPoint();
        }
    }

    return pt;
}

MPoint Curve::GetLastPoint() {
    QMutexLocker lock(&this->_mutex);
    MPoint pt;

    if (m_ElementList.size() > 0) {
        if (ElementBase* pBase = m_ElementList.last())
        {
            pt = pBase->GetLastPoint();
        }
    }

    return pt;
}

void Curve::SetFirstPoint(QPoint pt)
{
    int nLen = m_ElementList.count();
    if (nLen == 0) {
        return;
    }
    m_ElementList[0]->SetFirstPoint(m_ElementList[0]->toMPoint(pt));
}

void Curve::SetLastPoint(QPoint pt)
{
    int nLen = m_ElementList.count();
    if (nLen == 0) {
        return;
    }
    m_ElementList[nLen - 1]->SetLastPoint(m_ElementList[0]->toMPoint(pt));
}

double Curve::GetCurveLen()
{
    double sumLen = 0;
    foreach(auto pElement, m_ElementList) {
        sumLen += pElement->GetCurveLen();
    }
    return sumLen;
}

int Curve::GetCurvePulLen(double dPul)
{
    int sumLen = 0;
    foreach(auto pElement, m_ElementList) {
        sumLen += pElement->GetCurvePulLen(dPul);
    }
    return sumLen;
}

void Curve::XMirror(int x) {
    foreach(ElementBase * elecurve, m_ElementList) {
        elecurve->XMirror(x);
    }

    foreach(auto * elecurve, m_origList){
        elecurve->XMirror(x);
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->XMirror(x);
    }
}

void Curve::YMirror(int y) {
    foreach(ElementBase * elecurve, m_ElementList) {
        elecurve->YMirror(y);
    }
    foreach(ElementBase * elecurve, m_origList){
        elecurve->YMirror(y);
    }
    foreach(auto pPiece, m_PieceList) {
        pPiece->YMirror(y);
    }
}

void Curve::XMirrorLayer(int x, unsigned char cLayer)
{
    if (m_cLayer != cLayer) {
        return;
    }
    foreach(ElementBase * elecurve, m_ElementList) {
        elecurve->XMirrorLayer(x, cLayer);
    }
    foreach(auto * elecurve, m_origList){
        elecurve->XMirrorLayer(x,cLayer);
    }
    foreach(auto pPiece, m_PieceList) {
        pPiece->XMirrorLayer(x, cLayer);
    }
}

void Curve::YMirrorLayer(int y, unsigned char cLayer)
{
    if (m_cLayer != cLayer) {
        return;
    }
    foreach(ElementBase * elecurve, m_ElementList) {
        elecurve->YMirrorLayer(y, cLayer);
    }
    foreach(auto * elecurve, m_origList){
        elecurve->YMirrorLayer(y,cLayer);
    }
    foreach(auto pPiece, m_PieceList) {
        pPiece->YMirrorLayer(y, cLayer);
    }
}

CDraw* Curve::Clone(int* pNum)
{
    Curve* pCurve = new Curve();

    pCurve->m_bFinished = m_bFinished;               //鼠标操作结束的标志量
    pCurve->m_bSelected = m_bSelected;				//是否选中
    pCurve->m_cDrawType = m_cDrawType;			//图元类型
    pCurve->SetDrawPen("", m_cLayer);				//图层序号
    pCurve->m_crColor = m_crColor;              //曲线颜色
    pCurve->m_nSortIndex = m_nSortIndex;           //图元编号
    pCurve->m_bClosed = m_bClosed;             //记录是否是闭合曲线
    pCurve->m_bTemplate = m_bTemplate;          //标记是否是裁判外框
    pCurve->m_bMouseOver = m_bMouseOver;         //标记鼠标是否经过
    pCurve->m_DrawRect = m_DrawRect;				//图元外接矩形边框
    pCurve->m_DrawImage = m_DrawImage;
    pCurve->m_strTechName = m_strTechName;          //工艺类型

    pCurve->m_cCoordinate = m_cCoordinate;          //当前图元所在坐标系编号
    pCurve->m_cEnableFram = m_cEnableFram;          //雕刻时使能轮廓

    pCurve->m_FiberLaserTech = m_FiberLaserTech;

    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        ElementBase* pBase = m_ElementList[i];
        pCurve->m_ElementList.append(pBase->Clone());
        //pBase->ClearLeaderLine();
    }

    nLen = m_PieceList.count();
    for (int i = 0; i < nLen; i++) {
        CPiece* pPiece = m_PieceList[i];
        pCurve->m_PieceList.append((CPiece*)pPiece->Clone());
    }

    nLen = m_origList.count();
    for (int i = 0; i < nLen; i++) {
        ElementBase* pBase = m_origList[i];
        pCurve->m_origList.append(pBase->Clone());
    }

    if (pNum != nullptr) {
        *pNum = (*pNum) + 1;
    }

    return (CDraw*)pCurve;
}

//获取所有节点
int Curve::GetAllPoint(QList<MPoint>& tPtList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetAllPoint(tPtList);
    }
    return nPt;
}

int Curve::GetCatchPoint(QList<MPoint>& tPtList)
{
    QMutexLocker lock(&this->_mutex);
    int nPt = 0;

    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetCatchPoint(tPtList);
    }

    QPoint pt = m_DrawRect.CenterPoint();
    MPoint cenPt(pt.x(),pt.y());
    cenPt.m_TechInfoList[POINT_TECH_LEN-1] = 1;//标记此节点是捕捉中点
    tPtList.append(cenPt);
    return nPt;
}

int Curve::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetAllFeedPoint(tPtList, tFlagList);
    }
    return nPt;
}

int Curve::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }

    //开关均匀化
    //    for(int j=1 ;j<tSumList.count();j++ ){
    //        tSumList[0] += tSumList[j];
    //        tSumList[j] = 0;
    //    }
    return nPt;
}

int Curve::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetAllGluePoint(tPtList);
    }
    return nPt;
}

int Curve::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        nPt += m_ElementList[i]->GetAllGluePoint_1(tPtList, tFlagList, tSumList);
    }
    return nPt;
}

int Curve::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nPt = 0;
    int nLen = m_ElementList.size();
    for (int i = 0; i < nLen; i++) {
        if (m_ElementList[i])
            nPt += m_ElementList[i]->GetAllGluePoint_2(tPtList);
    }
    return nPt;
}

//修改起点
bool Curve::ModifyStartPoint(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;

    foreach(auto element, m_ElementList) {
        bRes = element->ModifyStartPoint(rcSel, element->toMPoint(logicPt));
        if (bRes == true)
            return bRes;
    }

    return bRes;
}

//打断曲线
bool Curve::BreakLine(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;

    foreach(auto element, m_ElementList) {
        bRes = element->BreakLine(rcSel, element->toMPoint(logicPt));
        if (bRes == true)
            return bRes;
    }

    return bRes;
}

/**
 * @brief Curve::UnpackCurve 曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
 * @param ppCurve 指向图元指针的指针
 * @return
 */
int Curve::UnpackCurve(CDraw** ppCurve)
{
    int err = 0;
    foreach(auto element, m_ElementList) {
        if (element->getElementType() == ELEMENT_POLYLINE) {
            ElementPolyline* pPolyline = (ElementPolyline*)element;
            if (pPolyline->m_TmpPointList.count() > 0) {//存在第二条线段
                CDraw* pDraw = Clone();
                Curve* pCurve = (Curve*)pDraw;
                pCurve->m_ElementList.clear();
                ElementPolyline* pNewPoly = new ElementPolyline();
                while (pPolyline->m_TmpPointList.count() > 0) {
                    pNewPoly->AddPoint(pPolyline->m_TmpPointList[0]);
                    pPolyline->m_TmpPointList.removeAt(0);
                }
                pCurve->m_ElementList.append((ElementBase*)pNewPoly);
                *ppCurve = nullptr;
                *ppCurve = (CDraw*)(pCurve);
                err = 1;
                return err;
            }
        }
    }

    return err;
}

//设置坐标系参数
void Curve::SetPaintPara(CadPaintPara* pPara)
{
    foreach(auto element, m_ElementList) {
        element->SetPaintPara(pPara);
    }
    foreach(auto element, m_origList) {
        element->SetPaintPara(pPara);
    }
    foreach(auto element, m_FastMoveList) {
        element->SetPaintPara(pPara);
    }
    foreach(auto element, m_TemporaryList) {
        element->SetPaintPara(pPara);
    }
    foreach(auto pPiece, m_PieceList) {
        pPiece->SetPaintPara(pPara);
    }
}

bool Curve::IsClosed(double dErr) {
    if (m_cDrawType == DRAWTYPE_TEXT) {
        return true;
    }
    QPoint ptStart;
    QPoint ptEnd;

    //专门排除带过切工艺时，最后一个节点使用非过切线的末点
    int nLen = m_ElementList.count();

    if (nLen > 0) {
        auto pFirstEle = m_ElementList[0];
        auto pLastEle = m_ElementList[nLen - 1];

        if (pFirstEle && pLastEle)
        {
            ptStart = pFirstEle->GetFirstPoint().toPoint();
            ptEnd = pLastEle->GetLastPoint().toPoint();
        }

        if (pLastEle && pLastEle->getTechType() == TECH_OVERCUT) {
            for (int i = nLen - 1; i >= 0; i--) {
                auto pEle = m_ElementList[i];
                if (!pEle) 
                { 
                    return false; 
                }

                if (pEle ->getTechType() != TECH_OVERCUT) {
                    ptEnd = pEle->GetLastPoint().toPoint();
                    break;
                }
            }
        }
    }

    //两点间距离小于0.01则认为它闭合，并强制修改数值
    double tdist = CadMath::dist(SDPoint(ptStart.x() / DATA_UNIT, ptStart.y() / DATA_UNIT),
        SDPoint(ptEnd.x() / DATA_UNIT, ptEnd.y() / DATA_UNIT));
    if (ptStart != ptEnd) {
        if (tdist > dErr) {
            m_bClosed = false;
        }
        else {
            m_bClosed = true;
            SetLastPoint(ptStart);//强制闭合
        }
    }
    else { m_bClosed = true; }

    return m_bClosed;
}

void Curve::CloseDraw(double dErr)
{
    //末尾加一个起点坐标
    MPoint ptStart = GetFirstPoint();
    int nLen = m_ElementList.count();
    m_ElementList[nLen - 1]->AddPoint(ptStart);
}

void Curve::SetCurveClose()
{
    int nLen = m_ElementList.count();
    if (nLen == 0) {
        return;
    }
}

//判断曲线是否为空
bool Curve::IsCurveEmpty() {
    bool bRes = true;
    if (m_ElementList.count() == 0)
    {
        return bRes;
    }

    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        bRes = m_ElementList[i]->IsCurveEmpty();
        if (bRes == false)
        {
            return bRes;
        }
    }

    return bRes;
}

/**
 * @brief Curve::ClearFlagDelete 图元再算法处理过程中需要被删除，则直接标记删除，等算法计算全部结束后再统一删除被标记的图元
 */
void Curve::ClearFlagDelete()
{
}

void Curve::CurveSmooth() {
    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        ElementBase* pBase = m_ElementList[i];
        pBase->ElementSmooth();
    }
}

/** 创建空走路径
 * @brief Curve_1::CreateFastMoveCurve
 * @param ptLast 上一个图形的末尾点
 * @param tAvoidanceList 所有避让线
 * @param nType 0.直线路径  1.样条曲线路径
 */
void Curve::CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType)
{
    MPoint ptCurFirst = GetFirstPoint();

    // empty move line links the start of lead in ele
    if (m_ElementList.size() > 0)
    {
        auto pFirstEle = m_ElementList[0];
        if (pFirstEle)
        {
            auto leadInEles = pFirstEle->getLeadInElements();
            if (leadInEles.size() > 0)
            {
                ptCurFirst = leadInEles[0]->GetFirstPoint();
            }
        }
    }

    releaseFastMoveList();

    if (m_cLayer == g_cAvoidLayer && g_cEnableAvoidLine == 1) {
        return;
    }

    int nLen = tAvoidanceList.count();
    if (nLen == 0) {//没有避让线，空走路径就按直线处理
        ElementPolyline* tFrontFastMove = new ElementPolyline();
        tFrontFastMove->AddPoint(ptLast);
        tFrontFastMove->AddPoint(ptCurFirst);
        tFrontFastMove->setLayer(m_cLayer);
        tFrontFastMove->setTechType(TECH_FAST_MOVE);
        m_FastMoveList.append((ElementBase*)tFrontFastMove);
        return;
    }

    CLineEx tline(ptLast.toPoint(), ptCurFirst.toPoint());
    MPoint ptCurveEnd;
    QList<CDraw*> tFastMoveDrawList;
    for (int i = 0; i < nLen; i++)
    {
        CDraw* tAvoidDraw = tAvoidanceList[i];
        //        if(tAvoidDraw->IsClose()==false){
        //            continue;
        //        }
        //判断线段是否有穿过图形
        QList<QPoint> tPtList;
        if (tAvoidDraw->getDrawType() == DRAWTYPE_CURVE || tAvoidDraw->getDrawType() == DRAWTYPE_CIRCLE || tAvoidDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
            Curve* pCurve = (Curve*)tAvoidDraw;
            CDraw* tDraw = pCurve->GetAvoidCurve(tline, strErr);
            if (tDraw != nullptr) {
                tFastMoveDrawList.append(tDraw);
            }
        }
    }

    if (tFastMoveDrawList.count() == 0)
    {
        ElementPolyline* tFrontFastMove = new ElementPolyline();
        tFrontFastMove->AddPoint(ptLast);
        tFrontFastMove->AddPoint(ptCurFirst);
        tFrontFastMove->setLayer(m_cLayer);
        tFrontFastMove->setTechType(TECH_FAST_MOVE);
        m_FastMoveList.append((ElementBase*)tFrontFastMove);
        return;
    }

    int nFastMoveDrawLen = tFastMoveDrawList.count();
    if (nFastMoveDrawLen > 1)
    {//有多条线段的时候要执行合并项链线
        //CombineDraw(tFastMoveDrawList,0.1);
        _lessFastMove(tFastMoveDrawList, ptLast);
    }

    if (nFastMoveDrawLen >= 1)
    {
        QList<MPoint> ptNewList;
        ptNewList.append(ptLast);
        foreach(auto tFastMoveDraw, tFastMoveDrawList) {
            QList<MPoint> ptList;
            if (tFastMoveDraw->getDrawType() == DRAWTYPE_CURVE) {
                Curve* tCurve = (Curve*)tFastMoveDraw;
                tCurve->GetAllPoint(ptList);
            }
            int ptLen = ptList.count();
            for (int k = 0; k < ptLen; k++) {
                ptNewList.append(ptList[k]);
            }
        }

        if (ptNewList.count() > 1) {
            ptNewList.append(ptCurFirst);
            ElementPolyline* tFrontFastMove = new ElementPolyline();
            tFrontFastMove->setLayer(m_cLayer);
            tFrontFastMove->setTechType(TECH_FAST_MOVE);
            m_FastMoveList.append((ElementBase*)tFrontFastMove);
        }

        foreach(auto pt, ptNewList) {
            ElementPolyline* tFrontFastMove = (ElementPolyline*)(m_FastMoveList.last());
            tFrontFastMove->AddPoint(pt);
        }
    }
    else {
        ElementPolyline* tFrontFastMove = new ElementPolyline();
        tFrontFastMove->AddPoint(ptLast);
        tFrontFastMove->AddPoint(ptCurFirst);
        tFrontFastMove->setLayer(m_cLayer);
        m_FastMoveList.append((ElementBase*)tFrontFastMove);
    }
}

void Curve::CombineDraw(QList<CDraw*>& tDrawList, double dErr) {
    int nLen = tDrawList.size();
    if (nLen == 0) {
        return;
    }

    double dProcess = 0;
    double dStep = 1.0 / nLen;

    //遍历把需要合并相连的图元全部拿出放到单独链表
    for (int i = 0; i < nLen; i++) {//外层循环
        CDraw* pOne = tDrawList[i];
        if (pOne->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pOne;
            auto items = pGroup->getGroupList();
            _combineGroup(items, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pOne;
            _combineGroup(pPiece->m_CurveList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_CURVE && pOne->IsClosed() == false && pOne->m_bNeedToBeDeleted == false) {
            for (int j = i + 1; j < nLen/*&& j<i+2*/; j++) {//内层循环,为了节省算法运行时间，只检索相邻两条线段是否能够合并
                CDraw* pTwo = tDrawList[j];
                if (pTwo->getDrawType() == DRAWTYPE_CURVE && pTwo->IsClosed() == false && pTwo->m_bNeedToBeDeleted == false) {
                    //判断是否可合并，合并之后的新曲线放到外层循环，再进行内层循环遍历
                    int nRes = 0;
                    nRes = CadMath::IsCombine((void*)(pOne), (void*)pTwo, dErr);
                    if (nRes != 0) {
                        nLen--;
                        Curve* pOneCurve = (Curve*)pOne;
                        Curve* pTwoCurve = (Curve*)pTwo;
                        pOneCurve->CombineNextCurve(pTwoCurve, nRes);//图元合并
                        //tDrawList[j]->m_bNeedBeDelete=true;
                        delete tDrawList[j];
                        tDrawList.removeAt(j);
                        //                        j--;
                        i = 0;
                        break;
                    }
                }
            }
        }

        dProcess += dStep;
    }
}

void Curve::_combineGroup(QList<CDraw*>& tDrawList, double dErr) {
    int nLen = tDrawList.size();
    if (nLen == 0) {
        return;
    }

    //遍历把需要合并相连的图元全部拿出放到单独链表
    for (int i = 0; i < nLen; i++) {//外层循环
        CDraw* pOne = tDrawList[i];
        if (pOne->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pOne;
            auto items = pGroup->getGroupList();
            _combineGroup(items, dErr);
            pGroup->setGroupList(items);
        }
        else if (pOne->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pOne;
            _combineGroup(pPiece->m_CurveList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_CURVE && pOne->IsClosed() == false && pOne->m_bNeedToBeDeleted == false) {
            for (int j = i + 1; j < nLen; j++) {//内层循环
                CDraw* pTwo = tDrawList[i + 1];
                if (pTwo->getDrawType() == DRAWTYPE_CURVE && pTwo->IsClosed() == false && pTwo->m_bNeedToBeDeleted == false) {
                    //判断是否可合并，合并之后的新曲线放到外层循环，再进行内层循环遍历
                    int nRes = 0;
                    nRes = CadMath::IsCombine((void*)(pOne), (void*)pTwo, dErr);
                    if (nRes != 0) {
                        nLen--;
                        Curve* pOneCurve = (Curve*)pOne;
                        Curve* pTwoCurve = (Curve*)pTwo;
                        pOneCurve->CombineNextCurve(pTwoCurve, nRes);//图元合并
                        tDrawList[j]->m_bNeedToBeDeleted = true;
                        tDrawList.removeAt(j);
                        j--;
                    }
                }
            }
        }
    }
}

void Curve::_lessFastMove(QList<CDraw*>& t_DrawList, MPoint ptStart)
{
    QList<CDraw*> t_LayerDrawListArr;//按图层分类存放图形  12
    int nLen = t_DrawList.count();
    if (nLen == 0) {
        return;
    }

    //把数据按图层分类
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = t_DrawList[i];
        switch (pDraw->getDrawType()) {
        case DRAWTYPE_CURVE:
        {
            t_LayerDrawListArr.append(t_DrawList[i]);
            break;
        }
        }
    }
    t_DrawList.clear();

    QList<CDraw*> t_DestDrawList;

    //排序功能函数
    ptStart = lessMove_layer(ptStart, t_LayerDrawListArr, t_DestDrawList);
    foreach(auto tDraw, t_DestDrawList) {
        t_DrawList.append(tDraw);
    }

    t_DestDrawList.clear();
    t_LayerDrawListArr.clear();
}

MPoint Curve::lessMove_layer(MPoint ptStart, QList<CDraw*>& t_LayerDrawList, QList<CDraw*>& t_DestDrawList)
{
    MPoint ptEnd;
    if (t_LayerDrawList.count() == 0) {
        return ptStart;
    }
    //给图形划分区域，首先区域进行排序
    GridData tGrid;
    tGrid.CreatGrid(t_LayerDrawList, 50);//生成网格
    tGrid.AddDrawToGridList(t_LayerDrawList);//把各条曲线加入到网格
    //以ptStart为起点，按网格为单位遍历整个图层图形
    int nCurNodeIndex = tGrid.SearchLessLenGrid(ptStart.toPoint());
    int nNewNodeIndex = 0;
    //遍历网格内所有图形，并且把图形从网格里取出存放到目标位置
    while (true) {
        //在 nCurNodeIndex 编号的网格内 查找距离ptStart最近的曲线
        CDraw* pDraw = nullptr;
        pDraw = tGrid.GetNextSortDraw(ptStart, nNewNodeIndex, nCurNodeIndex);
        nCurNodeIndex = nNewNodeIndex;
        if (pDraw == nullptr) {
            break;
        }
        t_DestDrawList.append(pDraw);//把排序结果加入到目标链表
    }
    ptEnd = ptStart;
    return ptEnd;
}

//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int Curve::GetCurveDir()
{
    int nRes = 0;
    int nLen = m_ElementList.count();
    if (nLen < 1) {
        return nRes;
    }
    nRes = m_ElementList[0]->GetCurveDir();
    nRes *= -1;

    return nRes;
}

/**
 * @brief Curve::GetTotalDrawNum
 * @return
 */
int Curve::GetTotalDrawNum()
{
    return 1;
}

/**
 * @brief Curve::GetTotalDrawLenght 获取图元路径总长度
 * @return
 */
int Curve::GetTotalDrawLenght()
{
    int nCurvelen = 0;

    return nCurvelen;
}

//设置填充功能
void Curve::SetFill(int nFillCurve) 
{
    //取消补偿
    if (nFillCurve == 0) {
        if (m_origList.size() > 0)
        {
            foreach(auto element, m_ElementList) {
                if (element)
                {
                    delete element;
                    element = nullptr;
                }
            }
            m_ElementList = m_origList;

            auto color = CDraw::GetCadColor(m_cLayer);
            for (auto pEle : m_ElementList)
            {
                pEle->setColor(color);
            }

            m_origList.clear();

            foreach(auto pPiece, m_PieceList) {
                pPiece->SetFill(nFillCurve);
            }
        }
    }
}

/** 查询是否有补偿数据
 * @brief Curve::GetFill
 * @return 返回值不为0表示有补偿数据
 */
int Curve::GetFill() {
    return m_origList.count();
}

/**
 * @brief Curve::CalGluePt
 * @param dMaxDist
 * @param dMinDist
 * @param dPointLen
 * @param npTotalPoint
 * @param pGluePointList
 * @param cEnableProcess 0.当前生成的等间距点用于模拟显示  1.当前等间距点用于实际加工
 * @return
 */
int Curve::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    int nLen = 0;

    if (cEnableProcess == 0) {//实际加工时空走段不生成位置比较点
        nLen = m_FastMoveList.count();
        for (int i = 0; i < nLen; i++) {
            ElementBase* pBase = m_FastMoveList[i];
            nErr = pBase->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList);
            if (nErr != 0) {
                return nErr;
            }
        }
    }

    nLen = m_ElementList.count();
    for (int i = 0; i < nLen; i++) {
        ElementBase* pBase = m_ElementList[i];
        if (pBase->getTechType() == TECH_RING_CUT) {//飞切线不生成位置比较点
            continue;
        }
        nErr = pBase->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList);
        if (nErr != 0) {
            return nErr;
        }
    }
    return nErr;
}

void Curve::ClearGluePt()
{
    foreach(auto pBase, m_FastMoveList) {
        pBase->ClearGluePt();
    }
    foreach(auto pBase, m_ElementList) {
        pBase->ClearGluePt();
    }
}

int Curve::CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    int nLen = 0;

    nLen = m_EquidisList.count();
    for (int i = 0; i < nLen; i++) {
        ElementBase* pBase = m_EquidisList[i];
        if (pBase->getTechType() == TECH_RING_CUT) {//飞切线不生成位置比较点
            //continue;
        }
        if (m_EquidisList[i]->getElementType() == ELEMENT_POLYLINE) {
            ElementPolyline* pPolyline = (ElementPolyline*)pBase;
            nErr = pPolyline->CalEquidisPt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList);
            if (nErr != 0) {
                return nErr;
            }
        }
    }
    return nErr;
}

void Curve::ClearEquidisPt()
{
    foreach(auto pBase, m_EquidisList) {
        pBase->ClearGluePt();
    }
}

/**
 * @brief Curve::CreatProcessData
 * @param cType 1.原数据不变，在m_EquidisList里增加转换成多线段的数据  2.直接修改原数据，变成多线段
 */
void Curve::CreatProcessData(unsigned char cType)
{
    if (cType == 1) {//生成等间距点
        QList<ElementBase*> tmpList;
        foreach(auto pDraw, m_EquidisList) {
            tmpList.append(pDraw);
        }
        m_EquidisList.clear();
        foreach(auto tDraw, tmpList) {
            delete tDraw;
        }
        tmpList.clear();

        QList<MPoint>  tPtList;
        int nLen = GetAllPoint(tPtList);
        //清除重复的节点
        for (int i = 0; i < nLen - 1; i++) {
            MPoint pt1 = tPtList[i];
            MPoint pt2 = tPtList[i + 1];
            if (pt1 == pt2) {
                //正常线进入环切线
                if (pt1.GetEnableEquidis() == 1 && pt2.GetEnableEquidis() == 0) {
                    tPtList.removeAt(i + 1);
                    nLen--;
                    i--;
                }
                else if (pt1.GetEnableEquidis() == 0 && pt2.GetEnableEquidis() == 1) {
                    tPtList.removeAt(i);
                    nLen--;
                    i--;
                }
                else {
                    tPtList.removeAt(i + 1);
                    nLen--;
                    i--;
                }
            }
        }
        ElementPolyline* pPolyline = new ElementPolyline();
        pPolyline->SetDrawPen(m_crColor.name(), m_cLayer);
        foreach(auto pt, tPtList) {
            pPolyline->AddPoint(pt);
        }
        m_EquidisList.append((ElementBase*)pPolyline);
        tPtList.clear();
    }
    else if (cType == 2) {//所有element都转换为ElementPolyline
        if (m_cDrawType == DRAWTYPE_CURVE || m_cDrawType == DRAWTYPE_CIRCLE || m_cDrawType == DRAWTYPE_ELLIPSE) {
            int nLen = GetEleListCount();
            for (int i = 0; i < nLen; i++) {
                ElementBase* pBase = GetEleListNode(i);
                if (pBase->getElementType() != ELEMENT_POLYLINE) {
                    QList<MPoint>  tPtList;
                    pBase->GetAllPoint(tPtList);
                    ElementPolyline* pPolyline = new ElementPolyline();
                    pPolyline->setTechType(pBase->getTechType());
                    pPolyline->SetDrawPen(m_crColor.name(), m_cLayer);
                    foreach(auto pt, tPtList) {
                        pPolyline->AddPoint(pt);
                    }
                    SetEleListNode(i, (ElementBase*)pPolyline);
                    delete  pBase;
                }
            }
        }
    }
}

void Curve::ClearProcessData()
{
    foreach(auto ele, m_EquidisList) {
        delete ele;
    }
    m_EquidisList.clear();
}

void Curve::SelDrawPen(int nLayer, QList<CDraw*>& tSelList)
{
    if (m_cLayer == nLayer) {
        m_bSelected = true;
        tSelList.append(this);
    }
}

/**
 * @brief Curve::CombineNextCurve 合并新图元，当前图元终点对接下一图元的起点
 * @param pNextCurve 下一图元指针
 * @param ncombineType 0：没有相连 1:起点起点 2：起点终点 3：终点起点 4：终点终点
 */
void Curve::CombineNextCurve(Curve* pNextCurve, int ncombineType)
{
    //把连接关系处理成 pOne终点连接pTwo起点
    if (ncombineType == 1) {//起点，起点连接，第一个图元反向
        TransDir();
    }
    else if (ncombineType == 2) {//起点，终点，两个图元都反向
        TransDir();
        pNextCurve->TransDir();
    }
    else if (ncombineType == 4) {//终点，终点，第二个图形反向
        pNextCurve->TransDir();
    }

    QList<MPoint> tNextList;
    pNextCurve->GetAllPoint(tNextList);

    int nEleNum = m_ElementList.count();
    if (nEleNum == 0) {
        return;
    }
    int nLen = tNextList.count();
    for (int i = 0; i < nLen; i++) {
        m_ElementList[nEleNum - 1]->AddPoint(tNextList[i]);
    }
}

//同类型同种工艺的Element合并为一条，仅仅针对ElementPolyline
void Curve::CombineNextElement()
{
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    int nLen = m_ElementList.count();
    for (int i = 0; i < nLen - 1; i++) {
        if (m_ElementList[i]->getElementType() == ELEMENT_POLYLINE) {
            if (m_ElementList[i]->getElementType() == m_ElementList[i + 1]->getElementType()) {
                if (m_ElementList[i]->getTechType() == m_ElementList[i + 1]->getTechType()) {
                    QList<MPoint> tNextList;
                    m_ElementList[i + 1]->GetAllPoint(tNextList);
                    if (tNextList.count() != 0) {
                        MPoint ptEnd = m_ElementList[i]->GetLastPoint();
                        if (ptEnd == tNextList[0]) {
                            tNextList.removeFirst();
                        }
                        foreach(auto pt, tNextList) {
                            ElementPolyline* pPolyline = (ElementPolyline*)m_ElementList[i];
                            pPolyline->AddPoint(pt);
                        }
                        ElementBase* pBase = m_ElementList[i + 1];
                        m_ElementList.removeAt(i + 1);
                        delete pBase;
                        nLen--;
                    }
                }
            }
        }
    }
   // _mutex.unlock();
}

/** 获取避让轨迹，一条直线横穿曲线时，把直线衔接较短的曲线生成一条沿着避让线边缘运行的新路径
 * @brief Curve::GetAvoidCurve
 * @param tline 空走轨迹
 * @return 返回避让线数据,如果没有相交就返回null
 */
Curve* Curve::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    Curve* pCurve = new Curve();
    foreach(auto pBase, m_ElementList) {
        ElementBase* pNewBase = pBase->GetAvoidCurve(tline, strErr);
        if (pNewBase != nullptr) {
            pCurve->append(pNewBase);
        }
    }
    if (pCurve->GetLength() == 0) {
        delete pCurve;
        pCurve = nullptr;
    }
    return pCurve;
}

void Curve::HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch)
{
    QMutexLocker lock(&this->_mutex);

    if (iElementIndex >= 0 && iElementIndex < m_ElementList.size())
    {
        ElementBase* pHighLightElement = m_ElementList.at(iElementIndex);
        pHighLightElement->HighLightElement(true, iNodexIndex, pHighLightElement->toMPoint(ptCatch));
    }
    else
    {
        for (auto& curElement : m_ElementList)
        {
            curElement->HighLightElement(false, -1, curElement->toMPoint(ptCatch));
        }

        foreach(auto ele, m_TemporaryList) {
            delete ele;
        }
        m_TemporaryList.clear();
    }
}

void Curve::SetCrdIndex(unsigned char cCrdIndex)
{
    m_cCrdIndex = cCrdIndex;
    foreach(auto curElement, m_ElementList)
    {
        curElement->SetCrdIndex(cCrdIndex);
    }
}

unsigned char Curve::GetCrdIndex()
{
    return m_cCrdIndex;
}

void Curve::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    if (nIndex < 0 || nIndex >= 2)
    {
        return;
    }

    m_cProcessStd[nIndex] = cProcessStd;

    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    foreach(auto curElement, m_ElementList)
    {
        curElement->SetProcessStd(nIndex, cProcessStd);
    }
    //_mutex.unlock();
}

unsigned char Curve::GetProcessStd(int nIndex)
{
    return  m_cProcessStd[nIndex];
}

void Curve::ClearLeaderLine()
{
    foreach(auto ele, m_ElementList) {
        ele->ClearLeaderLine();
    }

    foreach(auto ele, m_origList) {
        ele->ClearLeaderLine();
    }

    foreach(auto pPiece, m_PieceList) {
        pPiece->ClearLeaderLine();
    }
}

bool Curve::HasLeadEdges()
{
    foreach(auto ele, m_ElementList) {
        if (ele->HasLeadEdges())
        {
            return true;
        }
    }

    foreach(auto pPiece, m_PieceList) {
        if (pPiece->HasLeadEdges())
        {
            return true;
        }
    }

    return false;
}

/** 关闭引线
 * @brief Curve::OperatorLearderLine
 * @param nType 预留参数，目前未使用
 */
void Curve::OperatorLearderLine(int nType)
{
    nType = 0;
    //关闭引线
    ClearLeaderLine();
    m_FiberLaserTech.m_sBitLeadLineFunc &= 0x7fff;//启用引线bit置为0
}

void Curve::SetParaLearderLine(FiberLaserTech tLaserTech)
{
    ClearLeaderLine();//先清除引线再重新生成
    m_FiberLaserTech = tLaserTech;
    //根据引线参数生成新的引线数据

    foreach(auto pPiece, m_PieceList) {
        pPiece->SetParaLearderLine(tLaserTech);
    }
}

void Curve::setShortBitValue(QString strValueName, char __bit, char __val)
{
    // 添加位范围检查
    if (__bit < 0 || __bit > 15) {  // short类型位范围是0-15
        return;
    }

    unsigned short ref = 1;
    unsigned short* __src = nullptr;
    ref <<= __bit;

    if (strValueName == "m_sBitLeadLineFunc") {
        __src = &(m_FiberLaserTech.m_sBitLeadLineFunc);
    }
    else {
        // 未知的参数名，直接返回
        return;
    }

    // 添加空指针检查
    if (__src == nullptr) {
        return;
    }

    if (__val == 0)
    {
        if ((*__src & ref) == ref)
        {
            *__src ^= ref;
        }
    }
    else if (__val == 1)
    {
        if ((*__src & ref) == 0)
        {
            *__src ^= ref;
        }
    }
    else
    {
        *__src ^= ref;
    }
}

void Curve::setCharBitValue(QString strValueName, char __bit, char __val)
{
    // 添加位范围检查
    if (__bit < 0 || __bit > 7) {  // char类型位范围是0-7
        return;
    }

    unsigned char ref = 1;
    unsigned char* __src = nullptr;
    ref <<= __bit;

    // 根据参数名设置对应的指针
    if (strValueName == "m_cLeaderLineDir") {
        __src = &(m_FiberLaserTech.m_cLeaderLineDir);
    }
    else if (strValueName == "m_cHandleJunction") {
        __src = &(m_FiberLaserTech.m_cHandleJunction);
    }
    else if (strValueName == "m_cBitRingFunc") {
        __src = &(m_FiberLaserTech.m_cBitRingFunc);
    }
    else {
        // 未知的参数名，直接返回
        return;
    }

    // 添加空指针检查
    if (__src == nullptr) {
        return;
    }

    if (__val == 0)
    {
        if ((*__src & ref) == ref)
        {
            *__src ^= ref;
        }
    }
    else if (__val == 1)
    {
        if ((*__src & ref) == 0)
        {
            *__src ^= ref;
        }
    }
    else
    {
        *__src ^= ref;
    }
}

void Curve::setShortValue(QString strValueName, unsigned short value, int nType)
{
    unsigned short* __src = nullptr;
    if (strValueName == "m_sBitLeadLineFunc") {
        __src = &(m_FiberLaserTech.m_sBitLeadLineFunc);
    }
    else {
        // 未知的参数名，直接返回
        return;
    }

    // 添加空指针检查
    if (__src == nullptr) {
        return;
    }

    if (nType == 0) {
        *__src = value;
    }
    else if (nType == 1) {
        *__src |= value;
    }
    else if (nType == 2) {
        *__src &= value;
    }
    else if (nType == 3) {
        *__src ^= value;
    }
}

void Curve::setCharValue(QString strValueName, unsigned char value, int nType)
{
    unsigned char* __src = nullptr;
    if (strValueName == "m_cLeaderLineDir") {
        __src = &(m_FiberLaserTech.m_cLeaderLineDir);
    }
    else if (strValueName == "m_cHandleJunction") {
        __src = &(m_FiberLaserTech.m_cHandleJunction);
    }
    else if (strValueName == "m_cBitRingFunc") {
        __src = &(m_FiberLaserTech.m_cBitRingFunc);
    }
    else {
        return;
    }

    // 添加空指针检查
    if (__src == nullptr) {
        return;
    }

    if (nType == 0) {
        *__src = value;
    }
    else if (nType == 1) {
        *__src |= value;
    }
    else if (nType == 2) {
        *__src &= value;
    }
    else if (nType == 3) {
        *__src ^= value;
    }
}

void Curve::setFloatValue(QString strValueName, float value, int nType)
{
    float* __src = nullptr;
    if (strValueName == "m_fGapLen") {
        __src = &(m_FiberLaserTech.m_fGapLen);
    }
    else if (strValueName == "m_fOvercutLen") {
        __src = &(m_FiberLaserTech.m_fOvercutLen);
    }
    else {
        return;
    }

    // 添加空指针检查
    if (__src == nullptr) {
        return;
    }

    if (nType == 0) {
        *__src = value;
    }
}

void Curve::setIntValue(QString strValueName, int value, int nType)
{
}

/** 设置曲线起点运控段号
 * @brief Curve::setPointStartIndex
 * @param nPointStartIndex
 * @return 返回自动计算出来的曲线末尾点段号
 */
unsigned int Curve::setPointStartIndex(unsigned int nPointStartIndex)
{
    int nTmpStartIndex = 0;
    int nTmpEndIndex = 0;
    m_nPointStartIndex = nPointStartIndex;
    nTmpStartIndex = nPointStartIndex;

    foreach(auto piece, m_PieceList) {
        nTmpEndIndex = piece->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }

    foreach(auto ele, m_FastMoveList) {
        nTmpEndIndex = ele->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }

    foreach(auto ele, m_ElementList) {
        nTmpEndIndex = ele->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }

    m_nPointEndIndex = nTmpEndIndex;
    return m_nPointEndIndex;
}

unsigned int Curve::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int Curve::getPointEndIndex()
{
    return m_nPointEndIndex;
}

int Curve::count()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    int nC = 0;
    nC = m_ElementList.count();
    //_mutex.unlock();
    return nC;
}

ElementBase* Curve::takeLast()
{
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    ElementBase* pBase;
    pBase = m_ElementList.takeLast();
    //_mutex.unlock();
    return pBase;
}

ElementBase* Curve::last()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    ElementBase* pBase;
    pBase = m_ElementList.last();
    //_mutex.unlock();
    return pBase;
}

ElementBase* Curve::back()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    ElementBase* pBase;
    pBase = m_ElementList.back();
    //_mutex.unlock();
    return pBase;
}
void Curve::append(ElementBase* pBase) {
    QMutexLocker locker(&_mutex);//lxz
   // _mutex.lock();
    m_ElementList.append(pBase);
    //_mutex.unlock();
}

void Curve::clear()
{
    QMutexLocker lock(&this->_mutex);

    foreach(ElementBase * curve, m_ElementList) {
        delete curve;
    }
    m_ElementList.clear();

    std::for_each(m_origList.begin(), m_origList.end(), [](ElementBase* ptr) { delete ptr; });
    m_origList.clear();
}

int Curve::GetEleListCount()
{
    int nCount = 0;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    nCount = m_ElementList.count();
    //_mutex.unlock();
    return nCount;
}

ElementBase* Curve::GetEleListNode(int tIndex) {
    ElementBase* pBase;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    if (tIndex < 0 || m_ElementList.empty() || tIndex >= m_ElementList.size())
    {
        //_mutex.unlock();
        return nullptr;
    }

    pBase = m_ElementList[tIndex];
    //_mutex.unlock();

    return pBase;
}

void Curve::SetEleListNode(int tIndex, ElementBase* pBase) 
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList[tIndex] = pBase;
   // _mutex.unlock();
}

void Curve::insertEleListNode(int tIndex, ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList.insert(tIndex, pBase);
    //_mutex.unlock();
}

void Curve::PushBackEleListNode(ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList.push_back(pBase);
    //_mutex.unlock();
}

void Curve::PopBackEleListNode() 
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList.pop_back();
    //_mutex.unlock();
}

ElementBase* Curve::GetEleListFirst()
{
    ElementBase* pBase;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pBase = m_ElementList.first();
    //_mutex.unlock();
    return pBase;
}

ElementBase* Curve::GetEleListLast() 
{
    ElementBase* pBase;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pBase = m_ElementList.last();
   // _mutex.unlock();
    return pBase;
}

void Curve::ClearEleList()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList.clear();
   // _mutex.unlock();
}

void Curve::RemoveAllEleList()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    std::set<ElementBase*> elementSet;
    foreach(auto ele, m_ElementList) {
        elementSet.insert(ele);
    }

    for (auto ele : elementSet)
    {
        if (ele)
        {
            delete ele;
            ele = nullptr;
        }
    }

    m_ElementList.clear();
    //_mutex.unlock();
}

void Curve::RemoveOneEleList(ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    m_ElementList.removeOne(pBase);
    //_mutex.unlock();
}

void Curve::DeleteOneEle(ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    if (m_ElementList.removeOne(pBase))
    {
        delete pBase;
    }

    //_mutex.unlock();
}

void Curve::DeleteOneEle(int idx)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    if (idx < m_ElementList.size())
    {
        auto pEle = m_ElementList[idx];

        if (m_ElementList.removeOne(pEle))
        {
            delete pEle;
        }
    }

    //_mutex.unlock();
}

void Curve::SetEleList(QList<ElementBase*> tList)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList = tList;
    //_mutex.unlock();
}

void Curve::MoveEleList(QList<ElementBase*> tList)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList = std::move(tList);
    //_mutex.unlock();
}

void Curve::InsertEleList(int nIndex, ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_ElementList.insert(m_ElementList.begin() + nIndex, pBase);
   // _mutex.unlock();
}

QList<ElementBase*>& Curve::GetEleList()
{
    return m_ElementList;
}

void Curve::standardizeEleList()
{
    QList<ElementBase*>* pEleList = nullptr;
    QList<ElementBase*> newList;
    QMutexLocker locker(&_mutex);//lxz
   // _mutex.lock();

    for (int i = 0; i < 2; ++i)
    {
        newList.clear();
        pEleList = &m_ElementList;
        if (i == 1) pEleList = &m_origList;
        for (const auto& base : *pEleList)

        {
            QList<MPoint> pts;
            if (base->getElementType() == ELEMENT_POLYLINE && base->GetAllPoint(pts) > 2)
            {
                MPoint lastPoint;
                for (int j = 0; j < pts.size(); ++j) {
                    if (j > 0)
                    {
                        auto pPolyline = new ElementPolyline();
                        if (j == 1)
                        {
                            auto leadIns = base->getLeadInElements();
                            pPolyline->setLeadInElements(leadIns);
                        }
                        if (j == pts.size() - 1)
                        {
                            auto leadOut = base->getLeadOutElements();
                            pPolyline->setLeadOutElements(leadOut);
                        }
                        pPolyline->AddPoint(lastPoint);
                        pPolyline->AddPoint(pts[j]);
                        newList.append(pPolyline);
                    }
                    lastPoint = pts[j];
                }
            }
            else
            {
                newList.append(base->Clone());
            }
            delete base;
        }
        if (i == 0)
        {
            m_ElementList = newList;
        }
        else
        {
            m_origList = newList;
        }
    }
    //_mutex.unlock();
}

void Curve::ReverseEleList()
{
    QMutexLocker locker(&_mutex);//lxz
   // _mutex.lock();
    std::reverse(m_ElementList.begin(), m_ElementList.end());
   // _mutex.unlock();
}

bool Curve::setStartEdge(int edgeId)
{
    if (edgeId == 0)
    {
        return true;
    }

    int s = (int)m_ElementList.size();
    if (edgeId >= s)
    {
        return false;
    }

    int dist = edgeId;
    std::rotate(m_ElementList.begin(), m_ElementList.begin() + dist, m_ElementList.end());

    return false;
}

void Curve::setCompensateList(QList<ElementBase*> tList)
{
    QMutexLocker lock(&this->_mutex);

    if (m_origList.empty())
    {
        m_origList = m_ElementList;
        m_ElementList = tList;
    }
    else
    {
        m_ElementList = tList;
    }
}

QList<ElementBase*> Curve::getCompensateList()
{
    QMutexLocker lock(&this->_mutex);

    if (m_origList.empty())
    {
        return {};
    }
    else
    {
        return m_ElementList;
    }
} 

void Curve::setOrigList(QList<ElementBase*> tList)
{
    QMutexLocker lock(&this->_mutex);

    m_origList = tList;
}

QList<ElementBase*> Curve::getOrigList()
{
    QMutexLocker lock(&this->_mutex);
    return m_origList;
} 

void Curve::deleteCompensateList()
{
    QMutexLocker lock(&this->_mutex);

    if (!m_origList.empty())
    {
        for (auto pEle : m_ElementList)
        {
            delete pEle;
        }

        m_ElementList = std::move(m_origList);
        m_origList.clear();
    }
}

void Curve::clear_temporary_list()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    foreach(auto ele, m_TemporaryList) {
        delete ele;
    }
    m_TemporaryList.clear();
    //_mutex.unlock();
}

void Curve::PushBackTmpListNode(ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_TemporaryList.push_back(pBase);
    //_mutex.unlock();
}

void Curve::PopBackTmpListNode()
{
    QMutexLocker locker(&_mutex);//lxz
   // _mutex.lock();
    if (!m_TemporaryList.empty())
    {
        m_TemporaryList.pop_back();
    }
    //_mutex.unlock();
}

int Curve::GetEleListCount_fastmove()
{
    int nCount = 0;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    nCount = m_FastMoveList.count();
    //_mutex.unlock();
    return nCount;
}
ElementBase* Curve::GetEleListNode_fastmove(int tIndex)
{
    ElementBase* pBase;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();

    if (tIndex >= m_FastMoveList.size())
    {
        //_mutex.unlock();
        return nullptr;
    }

    pBase = m_FastMoveList[tIndex];

    //_mutex.unlock();

    return pBase;
}
void Curve::SetEleListNode_fastmove(int tIndex, ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_FastMoveList[tIndex] = pBase;
    //_mutex.unlock();
}
void Curve::insertEleListNode_fastmove(int tIndex, ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_FastMoveList.insert(tIndex, pBase);
    //_mutex.unlock();
}
void Curve::PushBackEleListNode_fastmove(ElementBase* pBase)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_FastMoveList.push_back(pBase);
    //_mutex.unlock();
}
void Curve::PopBackEleListNode_fastmove()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_FastMoveList.pop_back();
    //_mutex.unlock();
}
ElementBase* Curve::GetEleListFirst_fastmove()
{
    ElementBase* pBase;
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    pBase = m_FastMoveList.first();
    //_mutex.unlock();
    return pBase;
}
ElementBase* Curve::GetEleListLast_fastmovet()
{
    ElementBase* pBase;
    //_mutex.lock();
    QMutexLocker locker(&_mutex);//lxz
    pBase = m_FastMoveList.last();
    //_mutex.unlock();
    return pBase;
}

void Curve::releaseFastMoveList()
{
    foreach(auto element, m_FastMoveList) {
        delete element;
    }
    m_FastMoveList.clear();
}

void Curve::clearFastMoveList()
{
    m_FastMoveList.clear();
}

void Curve::set_curve_index(int nCurveNumIndex)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    _nCurveNumIndex = nCurveNumIndex;
    //_mutex.unlock();
}

int Curve::get_curve_index()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    unsigned int  tCurveNumIndex = _nCurveNumIndex;
    //_mutex.unlock();

    return tCurveNumIndex;
}

/** 生成缩略图
 * @brief CPiece::get_thumbnail_demo  获取缩略图
 * @param twidth   缩略图像素宽度
 * @param theight  缩略图像素高度
 * @return         返回生产的QImage图片
 */
QImage Curve::get_thumbnail(int twidth, int theight, CadPaintPara* paint_para) {
    /******************** 关键位置1：设置缩略图范围 ************************/
    QPoint ptCen;            //单位为微米
    double nPageX;
    double nPageY;
    CalcRect();                                // 获取所有图形外轮廓
    ptCen = m_DrawRect.CenterPoint();            //单位为微米
    nPageX = double(m_DrawRect.Width()) / DATA_UNIT;  //单位被转为了毫米
    nPageY = double(m_DrawRect.Height()) / DATA_UNIT; //单位被转为了毫米

    /******************************************************************/

    // 缓存绘制参数
    QTransform ttransform = paint_para->m_transform;
    double     tscale = paint_para->m_scale;
    QPen       tpen = paint_para->m_pen;
    // 计算比例
    double x_ratio = twidth / nPageX;
    double y_ratio = theight / nPageY;//像素与毫米的比例
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例

    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
    // 计算偏移
    double x_offset = 500 * twidth / ratio - ptCen.x();
    double y_offset = 500 * theight / ratio - ptCen.y();
    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, -theight / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -theight / paint_para->m_scale);
    }
    // 开启绘制
    QPainter* _painter = new QPainter();
    QPixmap pic = QPixmap(twidth, theight);
    pic.fill(QColor("#FFFFFF"));
    _painter->begin(&pic);

    /********************** 关键位置2：绘制缩略图的内容 **************************/
    // 绘制刻度尺，网板
    //paint_basic(_painter);
    // 绘制图形数据部分
    _painter->setPen(paint_para->m_pen);
    _painter->setTransform(paint_para->m_transform);

    Draw(_painter, paint_para);
    // 绘制追加特性
    //paint_append(_painter);
    /************************************************************************/

    // 结束绘制
    _painter->end();
    // 删除 画笔
    delete _painter;
    // 恢复之前的绘制参数
    paint_para->m_transform = ttransform;
    paint_para->m_scale = tscale;
    paint_para->m_pen = tpen;
    // 进行解锁，将painter释放给CAD控件使用

    // 将图像写入文件中
    //pic.save("thumbnail.png");
    // 返回图像
    return pic.toImage();
}
