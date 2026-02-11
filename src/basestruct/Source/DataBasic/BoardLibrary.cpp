#include "DataBasic/BoardLibrary.h"

BoardNode::BoardNode()
{
    m_bSelect = false;//是否选中，0.未选中 1.选中 用于判断是否用于排版
    m_nBoardIndex = 0;//零件编号
    m_nNestTotalNum = 0;//用于排版的零件总数量
    m_nNestRemainNum = 0;//剩余数量
    m_pNestBoardDraw = nullptr;//零件原图
    m_strBoardName = "";//零件名称
}

BoardNode::~BoardNode()
{
    relaseBoardNode();
}

BoardNode* BoardNode::clone()
{
    BoardNode* pNewNode = new BoardNode();
    pNewNode->m_strBoardName = m_strBoardName;
    pNewNode->m_nBoardIndex = m_nBoardIndex;
    pNewNode->m_bSelect = m_bSelect;
    pNewNode->m_nNestTotalNum = m_nNestTotalNum;
    pNewNode->m_nNestRemainNum = m_nNestRemainNum;
    pNewNode->m_pNestBoardDraw = m_pNestBoardDraw->Clone();
    return pNewNode;
}

void BoardNode::relaseBoardNode()
{
    if (m_pNestBoardDraw != nullptr) {
        delete m_pNestBoardDraw;
        m_pNestBoardDraw = nullptr;
    }
}

bool BoardNode::get_select_std()
{
    return m_bSelect;
}
void BoardNode::set_select_std(bool bSelect)
{
    m_bSelect = bSelect;
}
int BoardNode::get_board_index()
{
    return m_nBoardIndex;
}
void BoardNode::set_board_index(int nBoardIndex)
{
    m_nBoardIndex = nBoardIndex;
}
int BoardNode::get_nest_total_num()
{
    return m_nNestTotalNum;
}
void BoardNode::set_nest_total_num(int nNestTotalNum)
{
    m_nNestTotalNum = nNestTotalNum;
}
int BoardNode::get_nest_remain_num()
{
    return m_nNestRemainNum;
}
void BoardNode::set_nest_remain_num(int nNestRemainNum)
{
    m_nNestRemainNum = nNestRemainNum;
}
QString BoardNode::get_board_name()
{
    return m_strBoardName;
}
void BoardNode::set_board_name(QString strBoardName)
{
    m_strBoardName = strBoardName;
}

void BoardNode::set_board_draw(CDraw* pDraw)
{
    m_pNestBoardDraw = pDraw;
}

CDraw* BoardNode::get_board_draw()
{
    return m_pNestBoardDraw;
}

CDraw* BoardNode::clone_board_draw()
{
    CDraw* pDraw = m_pNestBoardDraw->Clone();
    return pDraw;
}

BoardLibrary::BoardLibrary()
{
}

BoardLibrary::~BoardLibrary()
{
    releaseList();
}

void BoardLibrary::refreshList(QList<BoardNode*>& tPartList)
{
    releaseList();
    foreach(auto tNode, tPartList) {
        m_BoardList.append(tNode->clone());
    }
}

void BoardLibrary::releaseList()
{
    QList<BoardNode*> tBoardList;
    foreach(auto pNode, m_BoardList) {
        tBoardList.append(pNode);
    }
    m_BoardList.clear();

    foreach(auto pNode, tBoardList) {
        delete pNode;
    }
    tBoardList.clear();
}

void BoardLibrary::append(BoardNode* pNode)
{
    m_BoardList.append(pNode);
}

/**
 * @brief BoardLibrary::append_draw
 * @param pDraw
 * @return 返回当前新加入零件的编号
 */
int BoardLibrary::append_draw(CDraw* pDraw, int nNum)
{
    int nLen = m_BoardList.count();
    CDraw* pNewDraw = pDraw->Clone();
    CRectEx tOldRect = pDraw->CalcRect();
    QPoint ptCenter = tOldRect.CenterPoint();
    pNewDraw->TransMove(-ptCenter.x(), -ptCenter.y());

    BoardNode* pNode = new BoardNode();
    pNode->set_board_name("default");
    pNode->set_board_draw(pNewDraw);
    pNode->set_board_index(nLen);
    pNode->set_nest_total_num(nNum);
    pNode->set_nest_remain_num(nNum);
    append(pNode);
    return nLen;
}