#ifndef VISIONDATADRAW_H
#define VISIONDATADRAW_H

#include "BaseModule.h"
#include "../../Cad2D/CPP/DataDraw/data_draw.h"

#include <QPainter>
#include <QFuture>

class VisionDataDraw : public DataDraw
{
    Q_OBJECT
public:
    VisionDataDraw(QString id, QString module_id = "dd_");     //dd代表data_draw，需要和前面的id拼接
    ~VisionDataDraw();

    /******************************** 初始化部分 **********************************/
public:
    void handle_cmd(QString cmd);
    void init();

    virtual void paint_front(QPainter* painter, CadPaintPara* pPara) override;
    virtual void paint_after(QPainter* painter, CadPaintPara* pPara) override;
    void paint_all();                                  //真正的绘制函数，在子线程绘制
    void paint_append(QPainter* painter);
    void DrawAssistImage(QPainter* painter);
    void DrawCurve(QPainter* painter, CadPaintPara* pPara, CDraw* pDraw, int nfill_line = 0);
    void paint_ruler(QPainter* painter);               //绘制网板
    QImage GetPrintCadImage(double dGridOffsetX, double dGridOffsetY, int nDPI, double dGluePageX, double dGluePageY, double dLineWidth);
    //    QImage get_thumbnail_demo(int twidth, int theight, int bClip=0);
    void SetVisionData(QString cmd);
signals:
    void show_pic();                                   //通知QML将图片显示出来
public slots:
    void draw_all();                                   //架构调用的绘制槽函
public:
    QMutex m_mutex;
    int m_nMachineType = 0;
    int m_nShowWorkCadType = 0;

    QString    m_strVisionPath = QString("%1/Vision/").arg(STR_MACRO(PRO_PATH));//视觉相关文件存放目录

    //幅面
    int m_nPageX;//微米为单位的幅面
    int m_nPageY;
    double m_dPageX;//毫米为单位的幅面
    double m_dPageY;
    double m_dPageZ;

    double m_dGlueOffsetX = 0; //网格偏移量X
    double m_dGlueOffsetY = 0; //网格偏移量Y

    QImage m_cameraImage;//拍照图片
    int m_nImageTransparent = 0;//值越小越透明

    QString m_sVisionPos; //重心坐标
    QString m_sVisionAngle; //匹配角度
    QString m_sVisionWidth; //布料宽
    QString m_sVisionHeight; //布料高
    QString m_sVisionResult; //视觉处理结果
    QString m_sVisionModelArea; //模板面积
    QString m_sVisionClothArea; //布料面积
    QString m_sVisionAreaPercent; //布料和模板的面积差值比例
    QString m_sVisionScore; //匹配分数
    QString m_sVisionModelName; //模板名称

    QString m_sTemplateNameTital;
    QString m_sTemplateNameValue;
    QString m_sTemplateIndexTital;
    QString m_sTemplateIndexValue;

    int m_nReturnStd = 0;//-1执行失败 0正常 1句柄为空 2匹配失败 3存在异物(视觉循环才启用)
    int m_nDiffeArea = 0;//异物面积
    int m_nVisionPartitionSide = -1; //0-右边  1-左侧  -1-不显示
};

#endif // VISIONDATADRAW_H
