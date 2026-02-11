#ifndef FILEMGEDATASOURCE_H
#define FILEMGEDATASOURCE_H

#include "data_source.h"
#include "BaseBuilder.h"

class FileMgeDataSource : public DataSource
{
    Q_OBJECT
public:
    FileMgeDataSource(QString id, QString module_id = "dd_");     //dd代表data_draw，需要和前面的id拼接
    ~FileMgeDataSource();

public:
    void handle_cmd(QString cmd);
    void init();

    void WriteDataFile(QDataStream& jhtCmd);
    void RemoveFillData();
    void FillLayerDraw(int nLayer, double dPresion, double dBlanksize);

    void AppendDrawList(CDraw* pDraw);
    void AppendDrawLayerList(CDraw* pDraw);

    void UpdateLayerDrawList(CDraw* pDraw);

    void ChangeAllText();
    void TextToGroup(QList<CDraw*>& tDrawList, int nIndex);

    CRectEx CalLayerRect(int nLayer);
    CRectEx CalLayerRect_mDrawList(int nLayer);
    CRectEx CalLayerRect_CPiece(int nLayer);
    void TransDrawMove(int offsetx, int offsety);
    void CreatGluePoint();

    void updateDrawLayerList();
    void get_cur_drawlist(QList<CDraw*>& tRunDrawList, int nLayer);

    QString    m_strConfigPath = QString("%1/Config/").arg(STR_MACRO(PRI_PATH));//工艺参数相关文件存放目录

    //图层相关的数据
    QList<CDraw*> m_FillListArr[LAYER_TOTAL];//存放填充曲线
    QList<CDraw*> m_LayerDrawListArr[LAYER_TOTAL];//按图层分类存放图形
    QList<CDraw*> m_LayerDibListArr[LAYER_TOTAL];//按图层分类存放位图
    QList<CDraw*> m_WorkPieceList;//单独把裁片类型存放在此链表
    QList<CDraw*> m_LayerGlueListArr[LAYER_TOTAL];//按图层保存点胶样条轨迹,或者画线圆弧与多线段组成的轨迹
    QList<QPoint> m_LayerGluePointArr[LAYER_TOTAL];//按图层保存喷胶坐标点
    //    QList<CDraw*> m_VisionPieceDrawListArr[VISION_PIECE_TOTAL];//视觉模式下存放模板图形数据
};

#endif // DATASOURCE_H
