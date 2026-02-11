#ifndef VISIONDATASOURCE_H
#define VISIONDATASOURCE_H

#include "../../Cad2D/CPP/DataSource/data_source.h"
#include "BaseBuilder.h"

class VisionDataSource : public DataSource
{
    Q_OBJECT
public:
    VisionDataSource(QString id, QString module_id = "dd_");     //dd代表data_draw，需要和前面的id拼接
    ~VisionDataSource();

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
    //    FillAlg         m_fillAlg;

    QList<CDraw*> m_LayerDrawListArr[LAYER_TOTAL];//按图层分类存放图形
    QList<CDraw*> m_LayerDibListArr[LAYER_TOTAL];//按图层分类存放位图
    QList<CDraw*> m_WorkPieceList;//单独把裁片类型存放在此链表
    QList<CDraw*> m_LayerGlueListArr[LAYER_TOTAL];//按图层保存点胶样条轨迹,或者画线圆弧与多线段组成的轨迹
    QList<QPoint> m_LayerGluePointArr[LAYER_TOTAL];//按图层保存喷胶坐标点
    //    QList<CDraw*> m_VisionPieceDrawListArr[VISION_PIECE_TOTAL];//视觉模式下存放模板图形数据

     //*************** 套料功能***************************
    void nest_test();

    //填充参数
    int m_nEnableFill;//记录该群组是否执行填充，执行填充后暂时转换成图片来加工数据
    CDraw* m_pCurveFillImage;
    //图层填充参数
    double m_dStartIndent;//开始缩进
    double m_dEndIndent;//结束缩进
    double m_dStartOffset;//开始偏移
    double m_dEndOffset;//结束偏移

    int m_bSetFill;//使能填充
    int m_bEnableFram;//使能轮廓
    int m_bRunSide;//饶边一次
    int m_bSetCrossFill;//交叉填充
    int m_nEnableBlank;//使能留白
    int m_nFillType;//填充类型

    double m_dLineSpace;//线间距
    double m_dBlankSize;//留白尺寸
};

#endif // VISIONDATASOURCE_H
