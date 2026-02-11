#include "DataBasic/PartsLibrary.h"

PartNode::PartNode()
{
    m_bSelect = false;//是否选中，0.未选中 1.选中 用于判断是否用于排版
    m_nPartIndex = 0;//零件编号
    m_nNestTotalNum = 0;//用于排版的零件总数量
    m_nNestRemainNum = 0;//剩余数量
    m_pNestPartDraw = nullptr;//零件原图
    m_strPartName = "";//零件名称
}

PartNode::~PartNode()
{
    releasePartNode();
}

PartNode* PartNode::clone()
{
    PartNode* pNewNode = new PartNode();
    pNewNode->m_strPartName = m_strPartName;
    pNewNode->m_nPartIndex = m_nPartIndex;
    pNewNode->m_bSelect = m_bSelect;
    pNewNode->m_nNestTotalNum = m_nNestTotalNum;
    pNewNode->m_nNestRemainNum = m_nNestRemainNum;
    pNewNode->m_pNestPartDraw = m_pNestPartDraw->Clone();
    return pNewNode;
}

void PartNode::releasePartNode()
{
    if (m_pNestPartDraw != nullptr) {
        delete m_pNestPartDraw;
        m_pNestPartDraw = nullptr;
    }
}

bool PartNode::get_select_std() const {
    return m_bSelect;
}

void PartNode::set_select_std(bool bSelect)
{
    m_bSelect = bSelect;
}
int PartNode::get_part_index()
{
    return m_nPartIndex;
}
void PartNode::set_part_index(int nPartIndex)
{
    m_nPartIndex = nPartIndex;
}
int PartNode::get_nest_total_num()
{
    return m_nNestTotalNum;
}
void PartNode::set_nest_total_num(int nNestTotalNum)
{
    m_nNestTotalNum = nNestTotalNum;
}
int PartNode::get_nest_remain_num()
{
    return m_nNestRemainNum;
}
void PartNode::set_nest_remain_num(int nNestRemainNum)
{
    m_nNestRemainNum = nNestRemainNum;
}
QString PartNode::get_part_name()
{
    return m_strPartName;
}
void PartNode::set_part_name(QString strPartName)
{
    m_strPartName = strPartName;
}

void PartNode::set_part_draw(CDraw* pDraw)
{
    m_pNestPartDraw = pDraw;
}

CDraw* PartNode::get_part_draw()
{
    return m_pNestPartDraw;
}

CDraw* PartNode::clone_part_draw()
{
    CDraw* pDraw = m_pNestPartDraw->Clone();
    return pDraw;
}

PartsLibrary::PartsLibrary()
{
}

PartsLibrary::~PartsLibrary()
{
    releaseList();
}

void PartsLibrary::refreshList(QList<PartNode*>& tPartList)
{
    releaseList();
    foreach(auto tNode, tPartList) {
        m_PartList.append(tNode->clone());
    }
}

void PartsLibrary::releaseList()
{
    QList<PartNode*> tPartList;
    foreach(auto pNode, m_PartList) {
        tPartList.append(pNode);
    }
    m_PartList.clear();

    foreach(auto pNode, tPartList) {
        delete pNode;
    }
    tPartList.clear();
}

void PartsLibrary::append(PartNode* pNode)
{
    m_PartList.append(pNode);
}

/**
 * @brief PartsLibrary::append_draw
 * @param pDraw
 * @return 返回当前新加入零件的编号
 */
int PartsLibrary::append_draw(CDraw* pDraw, int nNum)
{
    int nLen = m_PartList.count();
    CDraw* pNewDraw = pDraw->Clone();
    CRectEx tOldRect = pDraw->CalcRect();
    QPoint ptCenter = tOldRect.CenterPoint();
    //    double dRadian = CadMath::AngleToRadian(90);
    //    pNewDraw->TransRotate(ptCenter.x(), ptCenter.y(), dRadian, true);

    pNewDraw->TransMove(-ptCenter.x(), -ptCenter.y());//平移

    PartNode* pNode = new PartNode();
    pNode->set_part_name("default");
    pNode->set_part_draw(pNewDraw);

    pNode->set_part_index(nLen);
    pNode->set_nest_total_num(nNum);
    pNode->set_nest_remain_num(nNum);
    append(pNode);
    return nLen;
}