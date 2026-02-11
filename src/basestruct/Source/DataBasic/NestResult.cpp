#include "DataBasic/NestResult.h"

NestResultNode::NestResultNode() : m_nResultIndex(0) {
    m_bSelect = false; //是否选中，0.未选中 1.选中 用于判断是否用于排版
    m_nExportTimes = 0;
    m_strResultName = ""; //
}

NestResultNode::~NestResultNode()
{
    releaseResultNode();
}

void NestResultNode::releaseResultNode()
{
    foreach(auto pDraw, m_DrawList) {
        delete pDraw;
    }
    m_DrawList.clear();
}

bool NestResultNode::get_select_std() const {
    return m_bSelect;
}

void NestResultNode::set_select_std(bool bSelect)
{
    m_bSelect = bSelect;
}

int NestResultNode::get_result_index() const {
    return m_nResultIndex;
}

void NestResultNode::set_result_index(int nPartIndex)
{
    m_nResultIndex = nPartIndex;
}

int NestResultNode::get_export_times() const {
    return m_nExportTimes;
}

void NestResultNode::set_export_times(int nExportTimes)
{
    m_nExportTimes = nExportTimes;
}

QString NestResultNode::get_result_name()
{
    return m_strResultName;
}

void NestResultNode::set_result_name(QString strResultName)
{
    m_strResultName = strResultName;
}

NestResultNode* NestResultNode::clone()
{
    NestResultNode* pNestResultNode = new NestResultNode();
    pNestResultNode->m_bSelect = m_bSelect;
    pNestResultNode->m_nExportTimes = m_nExportTimes;
    pNestResultNode->m_strResultName = m_strResultName;
    int nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        pNestResultNode->m_DrawList.append(m_DrawList[i]);
    }
    return pNestResultNode;
}

void NestResultNode::append_draw(CDraw* pDraw)
{
    m_DrawList.append(pDraw);
}

void NestResultNode::clear_draw_list()
{
    m_DrawList.clear();
}

void NestResultNode::delete_draw_list()
{
    int nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        delete m_DrawList[i];
    }
    m_DrawList.clear();
}

void NestResultNode::copy_draw_list(QList<CDraw*>& tDrawList)
{
    int nLen = tDrawList.count();
    for (int i = 0; i < nLen; i++) {
        m_DrawList.append(tDrawList[i]->Clone());
    }
}

void NestResultNode::clone_draw_list(QList<CDraw*>& tDrawList)
{
    int nLen = tDrawList.count();
    for (int i = 0; i < nLen; i++) {
        delete tDrawList[i];
    }
    tDrawList.clear();
    nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        tDrawList.append(m_DrawList[i]->Clone());
    }
}

int NestResultNode::get_draw_list(QList<CDraw*>& tDrawList, int nType)
{
    int nLen = tDrawList.count();
    for (int i = 0; i < nLen; i++) {
        delete tDrawList[i];
    }
    tDrawList.clear();

    nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        if (nType == 0) {
            tDrawList.append(m_DrawList[i]->Clone());
        }
        else if (nType == 1 || nType == 2) {
            tDrawList.append(m_DrawList[i]);
        }
    }
    if (nType == 1) {
        m_DrawList.clear();
    }
    return nLen;
}

NestResult::NestResult()
{
}

NestResult::~NestResult()
{
    releaseList();
}

void NestResult::releaseList()
{
    QList<NestResultNode*> tPartList;
    foreach(auto pNode, m_NestResultList) {
        tPartList.append(pNode);
    }
    m_NestResultList.clear();

    foreach(auto pNode, tPartList) {
        delete pNode;
    }
    tPartList.clear();
}

void NestResult::append(NestResultNode* pNode)
{
    m_NestResultList.append(pNode);
}

void NestResult::append_draw_list(QList<CDraw*>& tDrawList, int nType)
{
    int nLen = m_NestResultList.count();
    NestResultNode* pNode = new NestResultNode();
    pNode->set_result_name("default");
    pNode->set_result_index(nLen);
    int nDrawLen = tDrawList.count();
    for (int i = 0; i < nDrawLen; i++) {
        if (nType == 0) {
            pNode->append_draw(tDrawList[i]->Clone());
        }
        else if (nType == 1) {
            pNode->append_draw(tDrawList[i]);
        }
    }
    if (nType == 1) {
        tDrawList.clear();
    }
    pNode->set_export_times(1);
    pNode->set_select_std(false);
    m_NestResultList.append(pNode);
}