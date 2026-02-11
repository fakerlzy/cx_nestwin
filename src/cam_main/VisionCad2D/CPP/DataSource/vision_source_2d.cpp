#include "vision_source_2d.h"

#include "../vision_cad_2d.h"

#include "DataBasic/ElementText.h"
#include "DataBasic/ElementPolyline.h"

VisionDataSource::VisionDataSource(QString id, QString module_id)
    : DataSource(module_id + id)
{
    _id = id;
    qDebug() << "DataSource Construct" << _id;

    QString pathConfig = qApp->applicationDirPath() + "/Config";
    QFileInfo infoConfig(pathConfig);
    if (infoConfig.exists()) {
        m_strConfigPath = pathConfig + "/";
    }

    //填充参数
    m_nEnableFill = 0;
    m_pCurveFillImage = nullptr;
    //图层填充参数
    m_dStartIndent = 0;//开始缩进
    m_dEndIndent = 0;//结束缩进
    m_dStartOffset = 0;//开始偏移
    m_dEndOffset = 0;//结束偏移

    m_bSetFill = 0;//使能填充
    m_bEnableFram = 0;//使能轮廓
    m_bRunSide = 0;//饶边一次
    m_bSetCrossFill = 0;//交叉填充
    m_nEnableBlank = 0;//使能留白
    m_nFillType = 0;//填充类型

    m_dLineSpace = 0.5;//线间距
    m_dBlankSize = 0;//留白尺寸
}

VisionDataSource::~VisionDataSource()
{
    RemoveFillData();
    m_DrawList.clear();
    qDebug() << "DataSource Release" << _id;
}

void VisionDataSource::handle_cmd(QString cmd)
{
}

void VisionDataSource::init()
{
}

void VisionDataSource::WriteDataFile(QDataStream& jhtCmd)
{
    //    int nLayerNum = PreviewCad2D::m_pLayerInfo->m_LayerList.count();

    int nLen = m_DrawList.size();
    jhtCmd << nLen;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_DrawList[i];
        jhtCmd << pDraw->getDrawType();
        pDraw->WriteDataFile(jhtCmd);
    }
}

void VisionDataSource::RemoveFillData()
{
    for (int i = 0; i < LAYER_TOTAL; i++) {
        int nLen = m_FillListArr[i].count();
        for (int j = 0; j < nLen; j++) {
            delete m_FillListArr[i][j];
        }
        m_FillListArr[i].clear();
        m_LayerDrawListArr[i].clear();
        m_LayerDibListArr[i].clear(); //230706

        m_LayerGluePointArr[i].clear();
        nLen = m_LayerGlueListArr[i].count();
        for (int n = 0; n < nLen; n++) {
            delete m_LayerGlueListArr[i][n];
        }
        m_LayerGlueListArr[i].clear();
    }
    m_WorkPieceList.clear();
}

/** 填充图层
 * @brief PreviewDataSource::FillLayerDraw
 * @param nLayer 图层号
 * @param dPresion 填充间距
 * @param dBlanksize 留白尺寸
 */
void VisionDataSource::FillLayerDraw(int nLayer, double dPresion, double dBlanksize)
{
    CGroup* pGroup = AutoPieceForFillFunc("", m_LayerDrawListArr[nLayer]);
    //上一句引用变量后，m_LayerDrawListArr数据被清空了，需要重新赋值
    UpdateLayerDrawList((CDraw*)pGroup);
    //真正填充的函数
    ExcFill(pGroup, dPresion, dBlanksize);
}

void VisionDataSource::AppendDrawList(CDraw* pDraw)
{
    m_DrawList.append(pDraw);
    UpdateLayerDrawList(pDraw);//把各个图形Curve按照图层分配到对应位置
}
void VisionDataSource::AppendDrawLayerList(CDraw* pDraw)
{
    UpdateLayerDrawList(pDraw);//把各个图形Curve按照图层分配到对应位置
}

//分类添加到对应的m_LayerDrawListArr、m_LayerDibListArr里
void VisionDataSource::UpdateLayerDrawList(CDraw* pDraw)
{
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        auto items = pGroup->getGroupList();
        foreach(auto tDraw, items) {
            UpdateLayerDrawList(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        int nlayer = pPiece->getLayer();
        m_WorkPieceList.append(pDraw);
        pPiece->apend_draw();
        //        foreach(auto tDraw,pPiece->m_PieceList){
        //            UpdateLayerDrawList(tDraw);
        //        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        int nLayer = pDraw->getLayer();
        m_LayerDrawListArr[nLayer].append(pDraw);
    }
    else if (pDraw->getDrawType() == DRAWTYPE_DIB) {
        int nLayer = pDraw->getLayer();
        m_LayerDibListArr[nLayer].append(pDraw);
    }
    else {    //
        int nLayer = pDraw->getLayer();
        m_LayerDrawListArr[nLayer].append(pDraw);
    }
}

void VisionDataSource::ChangeAllText()
{
    int nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        TextToGroup(m_DrawList, i);
    }
}

/** 递归转换文字
 * @brief CadMgr2D::TextToGroup
 * @param pDraw
 * @param tDrawList
 * @param nIndex
 */
void VisionDataSource::TextToGroup(QList<CDraw*>& tDrawList, int nIndex) {
    CDraw* pDraw = tDrawList[nIndex];
    if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
        // 文字类型现在使用 m_TextPath 保存，不再转换为 CGroup
    }
    else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* tGroup = (CGroup*)pDraw;

        auto groupList = tGroup->getGroupList();
        int tgrouplen = groupList.count();
        for (int i = 0; i < tgrouplen; i++) {
            TextToGroup(groupList, i);
        }

        tGroup->setGroupList(groupList);
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* tPiece = (CPiece*)pDraw;
        int tpiecelen = tPiece->m_CurveList.count();
        for (int i = 0; i < tpiecelen; i++) {
            TextToGroup(tPiece->m_CurveList, i);
        }
    }
}

CRectEx VisionDataSource::CalLayerRect(int nLayer)
{
    CRectEx tRect;
    if (m_FillListArr[nLayer].isEmpty() == true)
    {
        return tRect;
    }
    bool bFlag = false;
    foreach(CDraw * pDraw, m_FillListArr[nLayer]) {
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

CRectEx VisionDataSource::CalLayerRect_mDrawList(int nLayer)
{
    CRectEx tRect;
    if (m_LayerDrawListArr[nLayer].isEmpty() == true)
    {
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

CRectEx VisionDataSource::CalLayerRect_CPiece(int nLayer)
{
    CRectEx tRect;
    if (m_WorkPieceList.isEmpty() == true)
    {
        return tRect;
    }
    bool bFlag = false;
    int nIsNull = 0;
    foreach(CDraw * pDraw, m_WorkPieceList) {
        if (pDraw) {
            CRectEx DrawRect;
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                CPiece* pPiece = (CPiece*)pDraw;
                DrawRect = pPiece->CalLayerRect_mDrawList(nLayer, nIsNull);
            }
            if (!nIsNull) {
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
    }
    if (m_LayerDrawListArr[nLayer].isEmpty() == true)
    {
        return tRect;
    }
    bool bFlag1 = false;
    foreach(CDraw * pDraw, m_LayerDrawListArr[nLayer]) {
        if (pDraw) {
            CRectEx DrawRect = pDraw->CalcRect();
            if (!bFlag1)
            {
                tRect = DrawRect;
                bFlag1 = true;
            }
            else
            {
                tRect.AddRect(DrawRect);
            }
        }
    }

    return tRect;
}

void VisionDataSource::TransDrawMove(int offsetx, int offsety)
{
    for (int i = 0; i < LAYERNUM; i++) { //12
        foreach(auto pDraw, m_FillListArr[i]) {
            if (pDraw == nullptr) {
                continue;
            }
            pDraw->TransMove(offsetx, offsety);
        }
    }

    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->TransMove(offsetx, offsety);
    }

    CalSelectRect();
    if (m_DrawList.count() != 0) {
        AddNewDo(m_strCurSelCadId);
    }
}

void VisionDataSource::updateDrawLayerList()
{
    for (int i = 0; i < LAYERNUM; i++) {  //12
        m_LayerDrawListArr[i].clear();
    }
    foreach(auto pDraw, m_DrawList) {
        AppendDrawLayerList(pDraw);
    }
}

void VisionDataSource::get_cur_drawlist(QList<CDraw*>& tRunDrawList, int nLayer)
{
    foreach(auto pDraw, m_LayerDrawListArr[nLayer]) {
        tRunDrawList.append(pDraw);
    }

    foreach(auto pDraw, m_WorkPieceList) {
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            foreach(auto tDraw, pPiece->m_LayerDrawListArr[nLayer]) {
                tRunDrawList.append(tDraw);
            }
        }
    }
}

void VisionDataSource::nest_test()
{
}