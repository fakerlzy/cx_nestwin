#include "DataBasic/CPiece.h"

#include "DataBasic/CCurve.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CLayer.h"
#include "DataBasic/global.h"
#include <QTime>
#include <QPainterPath>

CPiece::CPiece() {
    m_bFinished = true;
    m_cDrawType = DRAWTYPE_PIECE;
    m_bCurveNode = false;
    m_bMouseOver = false;
    m_pTmDraw = nullptr;
    m_strTemplateName = "";
}

CPiece::~CPiece() {
    // 清空图元里面基础数据类型的数据
    foreach(auto pDraw, m_CurveList) {
        delete pDraw;
    }

    m_CurveList.clear();

    foreach(auto pDraw, m_FillList) {
        delete pDraw;
    }
    m_FillList.clear();//存放填充曲线

    // 清空其它类里面的数据
    for (int i = 0; i < LAYER_TOTAL; i++) {
        m_LayerDrawListArr[i].clear();//按图层分类存放图形
        m_LayerGlueListArr[i].clear();//按图层保存点胶样条轨迹,或者画线圆弧与多线段组成的轨迹
        m_LayerGluePointArr[i].clear();//按图层保存喷胶坐标点
    }
}
void CPiece::WriteDataFile(QDataStream& dFile)
{
    CDraw::WriteDataFile(dFile);
    if (g_nWriteVersion >= 1) {
        int nLen = m_CurveList.size();
        dFile << nLen;

        for (int i = 0; i < nLen; i++) {
            unsigned char nType = m_CurveList[i]->getDrawType();
            dFile << nType;
            m_CurveList[i]->WriteDataFile(dFile);
        }

        nLen = m_FillList.size();
        dFile << nLen;

        for (int i = 0; i < nLen; i++) {
            unsigned char nType = m_FillList[i]->getDrawType();
            dFile << nType;
            m_FillList[i]->WriteDataFile(dFile);
        }

        dFile << m_strTemplateName;
    }
}
void CPiece::ReadDataFile(QDataStream& dFile)
{
    CDraw::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        int nLen = 0;
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            unsigned char nDrawType = 0;
            dFile >> nDrawType;
            if (nDrawType == DRAWTYPE_CURVE) {
                Curve* pCurve = new Curve();
                pCurve->ReadDataFile(dFile);
                m_CurveList.append((CDraw*)pCurve);
                if (pCurve->m_bTemplate) {
                    m_pTmDraw = (CDraw*)pCurve;
                }
            }
            else if (nDrawType == DRAWTYPE_GROUP) {
                CGroup* pGroup = new CGroup();
                pGroup->ReadDataFile(dFile);
                m_CurveList.append((CDraw*)pGroup);
            }
            else if (nDrawType == DRAWTYPE_PIECE) {
                CPiece* pPiece = new CPiece();
                pPiece->ReadDataFile(dFile);
                m_CurveList.append((CDraw*)pPiece);
            }
            else if (nDrawType == DRAWTYPE_LAYER) {
                CLayer* pLayer = new CLayer();
                pLayer->ReadDataFile(dFile);
                m_CurveList.append((CDraw*)pLayer);
            }
            else if (nDrawType == DRAWTYPE_TEXT) {
                Curve* pCurve = new Curve();
                pCurve->ReadDataFile(dFile);
                m_CurveList.append((CDraw*)pCurve);
            }
        }
        nLen = 0;
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            unsigned char nDrawType = 0;
            dFile >> nDrawType;
            if (nDrawType == DRAWTYPE_CURVE) {
                Curve* pCurve = new Curve();
                pCurve->ReadDataFile(dFile);
                m_FillList.append((CDraw*)pCurve);
                if (pCurve->m_bTemplate) {
                    m_pTmDraw = (CDraw*)pCurve;
                }
            }
            else if (nDrawType == DRAWTYPE_GROUP) {
                CGroup* pGroup = new CGroup();
                pGroup->ReadDataFile(dFile);
                m_FillList.append((CDraw*)pGroup);
            }
            else if (nDrawType == DRAWTYPE_PIECE) {
                CPiece* pPiece = new CPiece();
                pPiece->ReadDataFile(dFile);
                m_FillList.append((CDraw*)pPiece);
            }
        }

        dFile >> m_strTemplateName;
    }
}

/*0621
void CPiece::SaveDxfFile(vector<CADDocument::CurveObject>&pointSet)
{
    foreach(auto pDraw,m_PieceList){
        if(pDraw->m_nDrawType==DRAWTYPE_CURVE){
            Curve * pCurve = (Curve*)pDraw;
            pCurve->SaveDxfFile(pointSet);
        }
        else if(pDraw->m_nDrawType==DRAWTYPE_GROUP){
            CGroup * pGroup = (CGroup*)pDraw;
            pGroup->SaveDxfFile(pointSet);
        }
        else if(pDraw->m_nDrawType==DRAWTYPE_PIECE){
            CPiece * pPiece = (CPiece*)pDraw;
            pPiece->SaveDxfFile(pointSet);
        }
    }
}
*/

void CPiece::Draw(QPainter* painter, CadPaintPara* pPara) {
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        pDraw->Draw(painter, pPara);
    }

    QTime time;
    time.start();

    int nFillLen = m_FillList.count();
    for (int i = 0; i < nFillLen; i++) {
        CDraw* pDraw = m_FillList[i];
        pDraw->Draw(painter, pPara);
    }
    //qDebug() << "CPiece::Draw刷新耗时" << time.elapsed() << "毫秒";

    if (g_sShowPiece) {
        QPainterPath path;
        QBrush brush = pPara->m_brush;
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_CurveList[i];
            if (pDraw == m_pTmDraw) {
                Curve* pTmCurve = (Curve*)m_pTmDraw;
                QPolygonF polygon;
                QList<MPoint> ptList;
                pTmCurve->GetAllPoint(ptList);
                int curLen = ptList.count();
                for (int i = 0; i < curLen; i++) {
                    polygon.append(QPointF(ptList[i].x(), ptList[i].y()));
                }
                path.addPolygon(polygon);
                brush.setColor(pDraw->getColor());
            }
            else {
                QPainterPath holepath;
                Curve* pCurve = (Curve*)pDraw;
                QPolygonF polygon;
                QList<MPoint> ptList;
                pCurve->GetAllPoint(ptList);
                int curLen = ptList.count();
                for (int i = 0; i < curLen; i++) {
                    polygon.append(QPointF(ptList[i].x(), ptList[i].y()));
                }
                holepath.addPolygon(polygon);
                path -= holepath;
            }
        }
        if (m_bMouseOver)
            brush.setStyle(Qt::Dense1Pattern);
        else
            brush.setStyle(Qt::SolidPattern);
        painter->setBrush(brush);
        painter->drawPath(path);
        brush.setColor(QColor("#00000000"));
        painter->setBrush(brush);
    }
}
void CPiece::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void CPiece::DrawSmallImage(QImage& tImage)
{
    //m_DrawImage = get_thumbnail(60,60);
    tImage = m_DrawImage;
}

//移动绘制
void CPiece::DrawMove(QPainter* painter, int offsetx, int offsety) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->DrawMove(painter, offsetx, offsety);
    }
}

//旋转绘制
void CPiece::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->DrawRotate(painter, cx, cy, angle, ccw);
    }
}

//缩放绘制
void CPiece::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }
}

void CPiece::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->DrawGluePoint(painter, pPara);
    }
}

void CPiece::DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara)
{
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->DrawEquidisPoint(painter, pPara);
    }
}

void CPiece::SetDrawPen(QString strPen, short nLayer) {
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);

    foreach(auto pDraw, m_CurveList) {
        pDraw->SetDrawPen(strPen, nLayer);
    }
}
void CPiece::SetTechName(QString strTechName) {
    m_strTechName = strTechName;
    foreach(auto pDraw, m_CurveList) {
        pDraw->SetTechName(strTechName);
    }
}

void CPiece::SetMouseOver(bool bIsMouseOver) {
    m_bMouseOver = bIsMouseOver;

    foreach(auto pDraw, m_CurveList) {
        pDraw->SetMouseOver(bIsMouseOver);
    }
}

void CPiece::GetLayerArr(int* nLayerArr)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->GetLayerArr(nLayerArr);
    }
}

//统计
CRectEx CPiece::CalcRect(int nType) {
    if (m_pTmDraw == nullptr)
        return CRectEx();

    CRectEx tRect = m_pTmDraw->CalcRect(nType);
    foreach(auto pDraw, m_CurveList) {
        if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
            if (pDraw->m_bVisible == 0) {
                continue;
            }
        }
        tRect = m_DrawRect.UnionRect(pDraw->CalcRect(nType), tRect);
    }
    m_DrawRect = tRect;
    return m_DrawRect;
}

//判断方框是否在曲线内部
bool CPiece::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;
    foreach(auto pDraw, m_CurveList) {
        bRes = pDraw->IsIncludeRect(tRect);
        if (bRes) {
            return bRes;
        }
    }
    return  bRes;
}
bool CPiece::IsPtInCurve(QPoint point)
{
    bool bRes = false;
    bRes = m_pTmDraw->IsPtInCurve(point);
    return  bRes;
}
/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt 垂足
 * @return 0.不在曲线上  1.在曲线上
 */
int CPiece::IsPtOnCurve(QPoint point, MPoint& ppt)
{
    int bRes = 0;
    foreach(auto pDraw, m_CurveList) {
        bRes = pDraw->IsPtOnCurve(point, ppt);
        if (bRes) {
            return bRes;
        }
    }
    return  bRes;
}
//判断参数指针指向的图元是否被包含在当前图元内
int CPiece::IsCurveInCurve(CDraw* pDraw) {
    int nRes = 0;
    //    nRes = m_pTmDraw->IsCurveInCurve(pDraw);
    foreach(auto tDraw, m_CurveList) {
        int tn = tDraw->IsCurveInCurve(pDraw);
        if (tn == 1) {
            return 1;
        }
    }
    return nRes;
}
//随机取一个节点
QPoint CPiece::GetRandPoint() {
    QPoint pt;

    return pt;
}

//判断鼠标是否有在节点上 参数2.图形内图元索引，3.图元内节点索引
bool CPiece::IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex)
{
    bool bRes = false;

    int nLen = m_CurveList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        bRes = pDraw->IsRectSelDrawNode(rcSel, pDraw, listEleIndex);
        if (bRes) {
            return bRes;
        }
    }
    return bRes;
}

/** 获取曲线长度
 * @brief CPiece::GetLength
 * @return 曲线长度值
 */
unsigned int CPiece::GetLength()
{
    int nLength = 0;
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_CurveList[i]->GetLength();
    }
    return nLength;
}

unsigned int CPiece::GetLengthFastMove()
{
    int nLength = 0;
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_CurveList[i]->GetLengthFastMove();
    }
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void CPiece::TransMove(int offsetx, int offsety) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->TransMove(offsetx, offsety);
    }
    foreach(auto pDraw, m_FillList) {
        pDraw->TransMove(offsetx, offsety);
    }
}
void CPiece::TransDrag(double ratiox, double ratioy, int x, int y) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->TransDrag(ratiox, ratioy, x, y);
    }
    foreach(CDraw * pDraw, m_FillList) {
        pDraw->TransDrag(ratiox, ratioy, x, y);
    }
}

void CPiece::TransRotate(int cx, int cy, double angle, bool ccw) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->TransRotate(cx, cy, angle, ccw);
    }
    foreach(CDraw * pDraw, m_FillList) {
        pDraw->TransRotate(cx, cy, angle, ccw);
    }
}

void CPiece::TransDir()
{
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->TransDir();
    }
    foreach(CDraw * pDraw, m_FillList) {
        pDraw->TransDir();
    }
}

int CPiece::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    foreach(CDraw * pDraw, m_CurveList) {
        nErr = pDraw->mousePressEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

int CPiece::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    foreach(CDraw * pDraw, m_CurveList) {
        nErr = pDraw->mouseMoveEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

int CPiece::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    this->m_bFinished = true;
    foreach(CDraw * pDraw, m_CurveList) {
        nErr = pDraw->mouseReleaseEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

void CPiece::SetSelected(bool bSel) {
    m_bSelected = bSel;
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->SetSelected(bSel);
    }
}

void CPiece::SetVisible(bool bVisible)
{
    m_bVisible = bVisible;
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->SetVisible(bVisible);
    }
}
//此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
void CPiece::SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor) {
    tHaveLayer[m_cLayer] = true;
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->SetLayer(tHaveLayer, strColor);
    }
}

void CPiece::clear() {
    foreach(auto pDraw, m_CurveList) {
        pDraw->clear();
    }
}

void CPiece::DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str)
{
    if (m_cLayer == 0)
    {
        return;
    }

    int nLen = m_CurveList.count();

    if (nLen == 0) {
        return;
    }

    if (g_sShowNum == 1) {
        //        if(m_CurveList[0]->m_cDrawType!=DRAWTYPE_GROUP && m_CurveList[0]->m_cDrawType!=DRAWTYPE_PIECE)
        //        {
        //            m_CurveList[0]->DrawNumber(painter,pPara,str);
        //        }
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_CurveList[i];
            pDraw->m_strSortIndex = str + QString("-%1").arg(i + 1);
            pDraw->m_nSortIndex = i;
            pDraw->DrawNumber(painter, pPara, pDraw->m_strSortIndex);
        }
    }
    else if (g_sShowPieceNum == 1) {
        QPen pen = pPara->m_pen;
        g_nPieceNumIndex++;
        m_strSortIndex = QString("%1").arg(g_nPieceNumIndex);
        m_CurveList[0]->DrawNumber(painter, pPara, m_strSortIndex);
        painter->save();
        QPen tpen = painter->pen();
        tpen.setColor(QColor(0, 255, 255));
        painter->setPen(tpen);
        QFont tFont = QFont("Tahoma", 11);
        painter->setFont(tFont);
        for (int i = 1; i < nLen; i++)
        {
            continue;
            if (pPara->m_scale < 5 * 0.00001) {
                break;
            }
            CDraw* pDraw = m_CurveList[i];
            QString strNum = QString("%1").arg(i + 1);
            pDraw->DrawNumber(painter, pPara, strNum);
        }
        painter->restore();
    }
    else if (g_sShowCurveNum == 1) {
        for (auto pDraw : m_CurveList) {
            if (pDraw == m_pTmDraw) {
                continue;
            }
            pDraw->DrawNumber(painter, pPara, "");
        }

        if (m_pTmDraw)
        {
            m_pTmDraw->DrawNumber(painter, pPara, "");
        }
    }
}

void CPiece::DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str)
{
    if (m_cLayer == 0)
    {
        return;
    }

    int nLen = m_CurveList.count();

    if (nLen == 0) {
        return;
    }

    if (g_sShowNum == 1) {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_CurveList[i];
            pDraw->m_strSortIndex = str + QString("-%1").arg(i + 1);
            pDraw->m_nSortIndex = i;
            pDraw->DrawNumber_sort(painter, pPara, pDraw->m_strSortIndex);
        }
    }
    else if (g_sShowPieceNum == 1) {
        QPen pen = pPara->m_pen;
        g_nPieceNumIndex_sort++;
        m_strSortIndex = QString("%1").arg(g_nPieceNumIndex_sort);
        m_CurveList[0]->DrawNumber_sort(painter, pPara, m_strSortIndex);
        painter->save();
        QPen tpen = painter->pen();
        tpen.setColor(QColor(0, 255, 255));
        painter->setPen(tpen);
        QFont tFont = QFont("Tahoma", 11);
        painter->setFont(tFont);
        for (int i = 1; i < nLen; i++)
        {
            if (pPara->m_scale < 5 * 0.00001) {
                break;
            }
            CDraw* pDraw = m_CurveList[i];
            QString strNum = QString("%1").arg(i + 1);
            pDraw->DrawNumber_sort(painter, pPara, strNum);
        }
        painter->restore();
    }
    else if (g_sShowCurveNum == 1) {
        for (auto pDraw : m_CurveList) {
            if (pDraw == m_pTmDraw) {
                continue;
            }
            pDraw->DrawNumber_sort(painter, pPara, "");
        }

        if (m_pTmDraw)
        {
            m_pTmDraw->DrawNumber_sort(painter, pPara, "");
        }
    }
}

MPoint CPiece::GetFirstPoint() {
    MPoint pt;
    //CDraw * pDraw = m_PieceList.first();
    foreach(auto pDraw, m_CurveList) {
        if (pDraw != m_pTmDraw) {
            pt = pDraw->GetFirstPoint();
            return  pt;
        }
    }
    return pt;
}
MPoint CPiece::GetLastPoint() {
    MPoint pt;
    //CDraw * pDraw = m_PieceList.last();
    int nLen = m_CurveList.count();
    if (nLen == 1) {
        pt = m_CurveList[0]->GetLastPoint();
    }
    else if (nLen > 1) {
        for (int i = nLen - 1; i > 0; i--) {
            CDraw* pDraw = m_CurveList[i];
            if (pDraw != m_pTmDraw) {
                pt = pDraw->GetLastPoint();
                return pt;
            }
        }
    }

    return pt;
}

int CPiece::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = m_CurveList.count();
    int nPt = 0;
    for (int i = 0; i < nLen; i++) {
        nPt += m_CurveList[i]->GetAllPoint(tPtList);
    }
    return nPt;
}

int CPiece::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = m_CurveList.count();
    int nPt = 0;
    for (int i = 0; i < nLen; i++) {
        nPt += m_CurveList[i]->GetCatchPoint(tPtList);
    }

    QPoint pt = m_DrawRect.CenterPoint();
    MPoint cenPt(pt.x(),pt.y());
    cenPt.m_TechInfoList[POINT_TECH_LEN-1] = 3;//标记此节点是捕捉中点
    tPtList.append(cenPt);

    return nPt;
}
void CPiece::XMirror(int x) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->XMirror(x);
    }
}
void CPiece::YMirror(int y) {
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->YMirror(y);
    }
}

void CPiece::XMirrorLayer(int x, unsigned char cLayer)
{
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->XMirrorLayer(x, cLayer);
    }
}

void CPiece::YMirrorLayer(int y, unsigned char cLayer)
{
    foreach(CDraw * pDraw, m_CurveList) {
        pDraw->YMirrorLayer(y, cLayer);
    }
}

CDraw* CPiece::Clone(int* pNum)
{
    CPiece* pPiece = new CPiece();
    pPiece->m_cLayer = m_cLayer;
    pPiece->m_cDrawType = DRAWTYPE_PIECE;

    pPiece->m_sName = m_sName;//
    pPiece->m_npNum = m_npNum;//一套的裁片各数量
    pPiece->m_ngNum = m_ngNum;//材料套数，即每单个裁片数量为:数裁片套数*一套的裁片各数量.
    pPiece->m_ntotalNum = m_ntotalNum;//总数
    pPiece->m_dwShowColor = m_dwShowColor;//裁片显示颜色

    //排版状态
    pPiece->havePlaceNum = havePlaceNum;//havePlaceNum  placed 一定要同步
    //设置参数
    pPiece->m_nUpDownExpandType = m_nUpDownExpandType;//0 单片 1 翻转做输入 2 多一份上下镜像数据
    pPiece->m_bMirrorGroup = m_bMirrorGroup;//iMirrorType=2 时有效，是否镜像数据一起排版？
    pPiece->m_nRotateSet = m_nRotateSet;//0 任意角度 1 固定 2 可转180 3 可转90
    pPiece->m_nUpDownFlip = m_nUpDownFlip;//排版中是否允许上下翻转

    //填充参数
    pPiece->m_bSetFill = m_bSetFill;//使能填充
    pPiece->m_bEnableFram = m_bEnableFram;//使能轮廓
    pPiece->m_bRunSide = m_bRunSide;//饶边一次
    pPiece->m_bSetCrossFill = m_bSetCrossFill;//交叉填充
    pPiece->m_nEnableBlank = m_nEnableBlank;//使能留白
    pPiece->m_nFillType = m_nFillType;//填充类型
    pPiece->m_dLineSpace = m_dLineSpace;//线间距
    pPiece->m_dBlankSize = m_dBlankSize;//留白尺寸

    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        CDraw* pNewDraw = pDraw->Clone(pNum);
        if (pNewDraw->m_bTemplate == true) {
            pPiece->m_pTmDraw = pNewDraw;
        }
        pPiece->m_CurveList.append(pNewDraw);
    }
    return (CDraw*)pPiece;
}

//修改起点
bool CPiece::ModifyStartPoint(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;
    foreach(auto pDraw, m_CurveList) {
        bRes = pDraw->ModifyStartPoint(rcSel, logicPt);
    }
    return bRes;
}

bool CPiece::BreakLine(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;
    foreach(auto pDraw, m_CurveList) {
        bRes = pDraw->BreakLine(rcSel, logicPt);
    }
    return bRes;
}
/**
 * @brief CPiece::UnpackCurve 曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
 * @param ppCurve 指向图元指针的指针
 * @return
 */
int CPiece::UnpackCurve(CDraw** ppCurve)
{
    int err = 0;
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        err = pDraw->UnpackCurve(ppCurve);
        if (err == 1 && *ppCurve != nullptr) {//拆分得到新曲线存放再ppCurve，直接插入到当前链表
            m_CurveList.insert(i + 1, *ppCurve);
            *ppCurve = nullptr;
            i--;//一个图形存在可拆分线条则回退一步，下一次循环再次查看是否还有线段可才分，直到返回值不为1
        }
    }
    return err;
}

//设置坐标系参数
void CPiece::SetPaintPara(CadPaintPara* pPara)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->SetPaintPara(pPara);
    }
}

bool CPiece::IsClosed(double dErr) {
    foreach(auto pDraw, m_CurveList) {
        if (pDraw->IsClosed(dErr) == false) {
            m_bClosed = false;
            return m_bClosed;
        }
    }
    m_bClosed = true;
    return m_bClosed;
}

void CPiece::CloseDraw(double dErr)
{
    m_pTmDraw->CloseDraw(dErr);
}

//判断曲线是否为空
bool CPiece::IsCurveEmpty() {
    bool bRes = true;
    foreach(auto pDraw, m_CurveList) {
        bRes = pDraw->IsCurveEmpty();
        if (bRes == false) {
            return bRes;
        }
    }
    return bRes;
}
/**
 * @brief CPiece::ClearFlagDelete 图元再算法处理过程中需要被删除，则直接标记删除，等算法计算全部结束后再统一删除被标记的图元
 */
void CPiece::ClearFlagDelete()
{
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        if (pDraw->getDrawType() == DRAWTYPE_GROUP || pDraw->getDrawType() == DRAWTYPE_PIECE) {
            pDraw->ClearFlagDelete();
        }
        else {
            if (m_CurveList[i]->m_bNeedToBeDeleted == true) {
                m_CurveList.removeAt(i);
                delete pDraw;
                nLen--;
                i--;
            }
        }
    }
}

int CPiece::GetTotalDrawNum()
{
    int nLen = 0;
    foreach(auto pDraw, m_CurveList) {
        nLen += (pDraw->GetTotalDrawNum());
    }
    return nLen;
}

/**
 * @brief CPiece::GetTotalDrawLenght 获取图元路径总长度
 * @return
 */
int CPiece::GetTotalDrawLenght()
{
    int nCurvelen = 0;
    foreach(auto pDraw, m_CurveList) {
        nCurvelen += pDraw->GetTotalDrawLenght();
    }
    return nCurvelen;
}
void CPiece::CurveSmooth() {
    foreach(auto pDraw, m_CurveList) {
        pDraw->CurveSmooth();
    }
}

void CPiece::CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->CreateFastMoveCurve(ptLast, tAvoidanceList, strErr, nType);
        ptLast = pDraw->GetLastPoint();
    }
}
//设置填充功能
void CPiece::SetFill(int nFillCurve) {
    //模板内的图形全部设置为不填充状态，填充数据只存放再模板所在的curve
    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        pDraw->SetFill(nFillCurve);
    }
}
int CPiece::GetFill() {
    int bRes = 0;
    if (m_pTmDraw != nullptr) {
        if (m_pTmDraw->GetFill() == 1) {
            return 1;
        }
    }

    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        if (pDraw->GetFill() == 1) {
            return 1;
        }
    }

    return bRes;
}

void CPiece::CancleFill()
{
    foreach(auto pDraw, m_FillList) {
        delete pDraw;
    }
    m_FillList.clear();

    foreach(auto pDraw, m_CurveList) {
        if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
            Curve* pCurve = (Curve*)pDraw;
            foreach(auto pPiece, pCurve->m_PieceList) {
                pPiece->CancleFill();
            }
        }
    }
}

int CPiece::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    foreach(auto pDraw, m_CurveList) {
        nErr = pDraw->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList, cEnableProcess);
        if (nErr != 0) {
            return nErr;
        }
    }

    return nErr;
}

void CPiece::ClearGluePt()
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->ClearGluePt();
    }
}

void CPiece::SelDrawPen(int nLayer, QList<CDraw*>& tSelList)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->SelDrawPen(nLayer, tSelList);
    }
}

int CPiece::CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    foreach(auto pDraw, m_CurveList) {
        nErr = pDraw->CalEquidisPt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList, cEnableProcess);
        if (nErr != 0) {
            return nErr;
        }
    }
    return nErr;
}

void CPiece::ClearEquidisPt()
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->ClearEquidisPt();
    }
}

void CPiece::CreatProcessData(unsigned char cType)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->CreatProcessData(cType);
    }
}

void CPiece::ClearProcessData()
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->ClearProcessData();
    }
}

/** 生成缩略图
 * @brief CPiece::get_thumbnail_demo  获取缩略图
 * @param twidth   缩略图像素宽度
 * @param theight  缩略图像素高度
 * @return         返回生产的QImage图片
 */
QImage CPiece::get_thumbnail(int twidth, int theight, CadPaintPara* paint_para) {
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

void CPiece::apend_draw()
{
    //    foreach(auto pDraw, m_FillList) {
    //        delete pDraw;
    //    }
    //    m_FillList.clear();

        //清空裁片内部数据
    for (int j = 0; j < LAYER_TOTAL; j++) {
        m_LayerDrawListArr[j].clear();
        m_LayerGlueListArr[j].clear();
        m_LayerGluePointArr[j].clear();
    }

    int nLen = m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_CurveList[i];
        if (pDraw->getDrawType() != DRAWTYPE_GROUP && pDraw->getDrawType() != DRAWTYPE_PIECE) {
            int nLayer = pDraw->getLayer();
            m_LayerDrawListArr[nLayer].append(pDraw);
        }
    }
}

CRectEx CPiece::CalLayerRect_mDrawList(int nLayer, int& nIsNull)
{
    CRectEx tRect;
    nIsNull = 0;
    if (m_LayerDrawListArr[nLayer].isEmpty() == true)
    {
        nIsNull = 1;
        return tRect;
    }
    bool bFlag = false;
    foreach(CDraw * pDraw, m_LayerDrawListArr[nLayer]) {
        if (pDraw) {
            CRectEx DrawRect = pDraw->CalcRect();
            if (!bFlag)
            {
                tRect = DrawRect;
                bFlag = true;
            }
            else
            {
                tRect.AddRect(DrawRect);
            }
        }
    }
    return tRect;
}

void CPiece::SetCrdIndex(unsigned char cCrdIndex)
{
    m_cCrdIndex = cCrdIndex;
    foreach(auto pDraw, m_CurveList) {
        pDraw->SetCrdIndex(cCrdIndex);
    }
}

void CPiece::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    m_cProcessStd[nIndex] = cProcessStd;
    foreach(auto pDraw, m_CurveList) {
        pDraw->SetProcessStd(nIndex, cProcessStd);
    }
}

void CPiece::HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->HighLightElement(iElementIndex, iNodexIndex, ptCatch);
    }
}

void CPiece::ClearLeaderLine()
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->ClearLeaderLine();
    }
}

bool CPiece::HasLeadEdges()
{
    for (auto pDraw : m_CurveList)
    {
        if (pDraw->HasLeadEdges())
        {
            return true;
        }
    }

    return false;
}

void CPiece::OperatorLearderLine(int nType)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->OperatorLearderLine(nType);
    }
}

void CPiece::SetParaLearderLine(FiberLaserTech tLaserTech)
{
    foreach(auto pDraw, m_CurveList) {
        pDraw->SetParaLearderLine(tLaserTech);
    }
}

void CPiece::setShortBitValue(QString strValueName, char __bit, char __val)
{
    //setShortBitValue(strValueName, __bit, __val);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setShortBitValue(strValueName, __bit, __val);
    }
}

void CPiece::setCharBitValue(QString strValueName, char __bit, char __val)
{
    //setCharBitValue(strValueName, __bit, __val);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setCharBitValue(strValueName, __bit, __val);
    }
}

void CPiece::setShortValue(QString strValueName, unsigned short value, int nType)
{
    //setShortValue(strValueName, value, nType);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setShortValue(strValueName, value, nType);
    }
}

void CPiece::setCharValue(QString strValueName, unsigned char value, int nType)
{
    //setCharValue(strValueName, value, nType);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setCharValue(strValueName, value, nType);
    }
}

void CPiece::setFloatValue(QString strValueName, float value, int nType)
{
    //setFloatValue(strValueName, value, nType);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setFloatValue(strValueName, value, nType);
    }
}

void CPiece::setIntValue(QString strValueName, int value, int nType)
{
    //setIntValue(strValueName, value, nType);
    foreach(auto pDraw, m_CurveList) {
        pDraw->setIntValue(strValueName, value, nType);
    }
}

unsigned int CPiece::setPointStartIndex(unsigned int nPointStartIndex)
{
    int nTmpStartIndex = 0;
    int nTmpEndIndex = 0;
    m_nPointStartIndex = nPointStartIndex;
    nTmpStartIndex = nPointStartIndex;

    int nLen = m_CurveList.count();
    if (nLen != 0) {
        nTmpEndIndex = m_CurveList[0]->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }
    m_nPointEndIndex = nTmpEndIndex;
    return m_nPointEndIndex;
}

unsigned int CPiece::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int CPiece::getPointEndIndex()
{
    return m_nPointEndIndex;
}

TemplateLibrary* CPiece::get_template_library()
{
    return &(g_TemplateLibrary);
}

PartsLibrary* CPiece::get_parts_library()
{
    return &(g_PartsLibrary);
}

BoardLibrary* CPiece::get_board_library()
{
    return &(g_BoardLibrary);
}

NestResult* CPiece::get_nest_result()
{
    return &(g_NestResult);
}

int CPiece::get_template_list(QList<TemplateNode*>& tTemplateNodeList)
{
    TemplateLibrary* pTemplateLibrary = get_template_library();
    //清空链表
    int nLen = tTemplateNodeList.count();
    for (int i = 0; i < nLen; i++) {
        if (tTemplateNodeList[i] != nullptr) {
            delete  tTemplateNodeList[i];
        }
    }
    tTemplateNodeList.clear();
    nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pTemplateLibrary->m_TemplateList[i]->get_select_std();
        if (bSelect) {
            TemplateNode* pNewNode = pTemplateLibrary->m_TemplateList[i]->clone();
            tTemplateNodeList.append(pNewNode);
        }
    }
    return nLen;
}
int CPiece::get_part_list(QList<PartNode*>& tPartNodeList)
{
    PartsLibrary* pPartLibrary = get_parts_library();
    //清空链表
    int nLen = tPartNodeList.count();
    for (int i = 0; i < nLen; i++) {
        if (tPartNodeList[i] != nullptr) {
            delete  tPartNodeList[i];
        }
    }
    tPartNodeList.clear();
    nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pPartLibrary->m_PartList[i]->get_select_std();
        if (bSelect) {
            PartNode* pNewNode = pPartLibrary->m_PartList[i]->clone();
            tPartNodeList.append(pNewNode);
        }
    }
    return nLen;
}
int CPiece::get_board_list(QList<BoardNode*>& tBoardNodeList)
{
    BoardLibrary* pBoardLibrary = get_board_library();
    //清空链表
    int nLen = tBoardNodeList.count();
    for (int i = 0; i < nLen; i++) {
        if (tBoardNodeList[i] != nullptr) {
            delete  tBoardNodeList[i];
        }
    }
    tBoardNodeList.clear();
    nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pBoardLibrary->m_BoardList[i]->get_select_std();
        if (bSelect) {
            BoardNode* pNewNode = pBoardLibrary->m_BoardList[i]->clone();
            tBoardNodeList.append(pNewNode);
        }
    }
    return nLen;
}

int CPiece::get_nest_result_list(QList<NestResultNode*>& tNestResultList)
{
    NestResult* pNestResult = get_nest_result();
    //清空链表
    int nLen = tNestResultList.count();
    for (int i = 0; i < nLen; i++) {
        if (tNestResultList[i] != nullptr) {
            delete  tNestResultList[i];
        }
    }
    tNestResultList.clear();
    nLen = pNestResult->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pNestResult->m_NestResultList[i]->get_select_std();
        if (bSelect) {
            NestResultNode* pNewNode = pNestResult->m_NestResultList[i]->clone();
            tNestResultList.append(pNewNode);
        }
    }
    return nLen;
}

int CPiece::get_nest_result(NestResultNode* pNestResultNode, int nIndex)
{
    NestResult* pNestResult = get_nest_result();
    int nLen = pNestResult->m_NestResultList.count();
    if (nIndex >= nLen) {
        return 1;//索引值超出范围
    }
    pNestResultNode = pNestResult->m_NestResultList[nIndex]->clone();
    return 0;
}

void CPiece::add_nest_result(QList<CDraw*>& tDrawList)
{
    NestResult* pNestResult = get_nest_result();
    pNestResult->append_draw_list(tDrawList);
}
