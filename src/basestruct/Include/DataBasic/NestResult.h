#ifndef NESTRESULT_H
#define NESTRESULT_H

#include <QObject>
#include "CDraw.h"

class BASESTRUCT_EXPORT NestResultNode
{
public:
    NestResultNode();
    ~NestResultNode();
    void releaseResultNode();

    bool get_select_std() const;
    void set_select_std(bool bSelect);
    int get_result_index() const;
    void set_result_index(int nPartIndex);
    int get_export_times() const;
    void set_export_times(int nExportTimes);
    QString get_result_name();
    void set_result_name(QString strResultName);
    NestResultNode* clone();
    void append_draw(CDraw* pDraw);
    void clear_draw_list();//单纯清空链表节点，不删除内存数据
    void delete_draw_list();//删除结果链表数据
    void copy_draw_list(QList<CDraw*>& tDrawList);//外部拷贝数据到结果链表
    void clone_draw_list(QList<CDraw*>& tDrawList);//拷贝数据给外部
    /** 获取排样结果的曲线数据，存放到tDrawList
     * @brief get_draw_list
     * @param tDrawList
     * @param nType 0.把m_DrawList里的节点clone到tDrawList，m_DrawList数据不发生改变
     *              1.把m_DrawList里的数据转移到tDrawList，m_DrawList会被清空
     *              2.把m_DrawList节点存放的指针复制给新链表，m_DrawList数据不发生变化
     * @return
     */
    int get_draw_list(QList<CDraw*>& tDrawList, int nType = 0);
private:
    bool m_bSelect;//是否选中，0.未选中 1.选中 用于判断是否用于排版
    int m_nExportTimes;//导出次数
    int m_nResultIndex;//排样结果索引
    QList<CDraw*> m_DrawList;//排样结果
    QString m_strResultName;//排样结果名称
};

class BASESTRUCT_EXPORT NestResult : public QObject
{
    Q_OBJECT
public:
    NestResult();
    ~NestResult();

    void releaseList();
    void append(NestResultNode* pNode);
    //nType=0 复制数据到排样结果,nType=1:把CDraw链表加入到排样结果之后，tDrawList会被自动清空
    void append_draw_list(QList<CDraw*>& tDrawList, int nType = 0);

public:
    QList<NestResultNode*> m_NestResultList;
};

#endif // NESTRESULT_H
