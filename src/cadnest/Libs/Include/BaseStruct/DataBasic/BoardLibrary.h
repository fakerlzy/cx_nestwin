#ifndef BOARDLIBRARY_H
#define BOARDLIBRARY_H

#include <QObject>
#include "CDraw.h"

class BASESTRUCT_EXPORT BoardNode
{
public:
    BoardNode();
    ~BoardNode();
    BoardNode* clone();
    void relaseBoardNode();
    bool get_select_std();
    void set_select_std(bool bSelect); 
    int get_board_index();
    void set_board_index(int nBoardIndex);
    int get_nest_total_num();
    void set_nest_total_num(int nNestTotalNum);
    int get_nest_remain_num();
    void set_nest_remain_num(int nNestRemainNum);
    QString get_board_name();
    void set_board_name(QString strBoardName);
    void set_board_draw(CDraw* pDraw);
    CDraw* get_board_draw();
    CDraw* clone_board_draw();
private:
    bool m_bSelect;//是否选中，0.未选中 1.选中 用于判断是否用于排版
    int m_nBoardIndex;//零件编号
    int m_nNestTotalNum;//用于排版的板材总数量
    int m_nNestRemainNum;//剩余数量
    CDraw* m_pNestBoardDraw;//零件原图
    QString m_strBoardName;//零件名称
};

class BASESTRUCT_EXPORT BoardLibrary : public QObject
{
    Q_OBJECT
public:
    BoardLibrary();
    ~BoardLibrary();

    void refreshList(QList<BoardNode*>& tPartList);
    void releaseList();
    void append(BoardNode* pNode);
    int append_draw(CDraw* pDraw, int nNum = 1);

public:
    QList<BoardNode*> m_BoardList;
};

#endif // BOARDLIBRARY_H
