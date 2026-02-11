#ifndef PARTSLIBRARY_H
#define PARTSLIBRARY_H

#include <QObject>
#include "CDraw.h"

class BASESTRUCT_EXPORT PartNode
{
public:
    PartNode();
    ~PartNode();
    PartNode* clone();
    void releasePartNode();

    bool get_select_std() const;
    void set_select_std(bool bSelect);
    int get_part_index();
    void set_part_index(int nPartIndex);
    int get_nest_total_num();
    void set_nest_total_num(int nNestTotalNum);
    int get_nest_remain_num();
    void set_nest_remain_num(int nNestRemainNum);
    QString get_part_name();
    void set_part_name(QString strPartName);
    void set_part_draw(CDraw* pDraw);
    CDraw* get_part_draw();
    CDraw* clone_part_draw();

private:
    bool m_bSelect;//是否选中，0.未选中 1.选中 用于判断是否用于排版
    int m_nPartIndex;//零件编号
    int m_nNestTotalNum;//用于排版的零件总数量
    int m_nNestRemainNum;//剩余数量
    CDraw* m_pNestPartDraw;//零件原图
    QString m_strPartName;//零件名称
};

class BASESTRUCT_EXPORT PartsLibrary : public QObject
{
    Q_OBJECT
public:
    PartsLibrary();
    ~PartsLibrary();

    void refreshList(QList<PartNode*>& tPartList);
    void releaseList();
    void append(PartNode* pNode);
    int append_draw(CDraw* pDraw, int nNum = 1);

public:
    QList<PartNode*> m_PartList;
};

#endif // PARTSLIBRARY_H
