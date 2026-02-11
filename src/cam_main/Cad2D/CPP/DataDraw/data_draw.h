#ifndef DATADRAW_H
#define DATADRAW_H

#include "DataSource/data_source.h"
#include "Cad2dBase_global.h"

class  CAD2DBASE_EXPORT DataDraw : public QObject
{
    Q_OBJECT
public:
    DataDraw(QString id = "id_", QString module_id = "dd_");     //dd代表data_draw，需要和前面的id拼接
    ~DataDraw();

    /******************************** 初始化部分 **********************************/
public:
    void handle_cmd(QString cmd);
    void init();

    //进行初始幅面的计算（通过缩放平移，将幅面放到正中间）
    void init_breadth();
    //显示所有cad数据范围
    void init_drawView();
    //将已选择的图形显示到中间
    void init_selectView();
    //鼠标框选范围 显示到中间
    void init_rectView();

    /********************************** 对外部分 ************************************/
public:
    DataSource* m_source;                              //记录数据对象
public:
    //子类重装函数，用于增加绘制主数据前的绘制任务
    virtual void paint_front(QPainter* painter, CadPaintPara* pPara);
    virtual void paint_after(QPainter* painter, CadPaintPara* pPara);
    virtual void paint(QPainter* painter);                     //交给子类去绘制的函数
    void paint_ruler(QPainter* painter);               //绘制网板
    void DrawCurve(QPainter* painter, CDraw* pDraw, unsigned char groupType = GT_NONE);

    //绘制辅助图像
    void paint_append(QPainter* painter);
    void paint_cross(QPainter* painter, CadPaintPara* pPara);
    //子类重装函数，用于增加绘制主数据后的绘制任务

    //绘制缩略图时使用
    void paint_clipdata(QPainter* painter);
    void paint_seldata(QPainter* painter);

    //绘制被选图形边框
    void DrawSelCurveRect(QPainter* painter);
    //绘制CAD上面辅助图标
    void DrawAssistImage(QPainter* painter);
    //绘制鼠标选择模式下框选动作的虚线的矩形框
    void DrawSelectRect(QPainter* painter);
    //绘制临时显示曲线 例如：拖动、旋转、缩放图形时会有一个临时显示的图元虚线外观
    void DrawTempCurve(QPainter* painter);
    //移动图形时，移动过程中动态显示图形移动状态
    void DrawMove(QPainter* painter, int offsetx, int offsety);
    //复制时，能够动态显示复制的内容跟随鼠标移动
    void DrawClipMove(QPainter* painter, int offsetx, int offsety);
    void DrawListMove(QPainter* painter, QList<CDraw*>& tDrawList, int offsetx, int offsety);
    //旋转绘制
    void DrawRotate(QPainter* painter, QPoint ptFirst, QPoint ptCur, QPoint ptPre);
    //缩放绘制
    void DrawDrag(QPainter* painter, QPoint ptFirst, QPoint ptMouseMove);
    //绘制空走路径
    void DrawJumpArrow(QPainter* painter, QPoint pt1, QPoint pt2, CadPaintPara* pPara);

    //添加模板******************************
    void AddNewTemplate(CDraw* pDraw, int nNum = 1);
    void updateQmlTemplatePage();
    void showTemplateScalePicture(int nIndex);
    //添加零件******************************
    void AddNewPart(CDraw* pDraw, int nNum = 1);
    void updateQmlPartPage();
    //添加板材******************************
    void AddNewBoard(CDraw* pDraw, int nNum = 1);
    void updateQmlBoardPage();

    //添加排样结果******************************
    //添加底图
    void AddResultBaseDrawList(QList<CDraw*>& tDrawList, int nNum = 1);
    //添加排样结果
    void AddNewNestResult(QList<CDraw*>& tDrawList, int nNum = 1);
    //刷新排样结果页面
    void updateQmlResultPage();

    //生成缩略图
    //0.整个CAD图 1.剪切板内的曲线  2.选中图形
    QImage get_thumbnail(int twidth, int theight, int bClip = 0); //生成对应长宽的缩略图
    QImage get_thumbnail(int twidth, int theight, int bClip, double nPageX, double nPageY, QPoint ptCen);
    QImage get_part_image(CDraw* pDraw, int picW, int picH);
    QImage get_board_image(CDraw* pDraw, int picW, int picH);
    QImage get_nest_image(QList<CDraw*>& tDrawList, int picW, int picH);
    //生成喷墨需要的高分辨率的bmp
    //0.整个CAD图 1.剪切板内的曲线  2.选中图形
    QImage get_thumbnail_Print(int twidth, int theight, double lineWidth = 1.0); //生成对应长宽的缩略图
    //生成1毫米一个像素的CAD整图
    QImage GetCadImage(CRectEx& tRect);
    QImage GetElementImage(CDraw* pDraw);
    QImage GetClipImage(CRectEx& tRect);
    QImage GetSelImage(CRectEx& tRect);

    void DrawMeasureCurve(QPainter* pPainter);
    void DrawMeasureDist(QPainter* pPainter, CadPaintPara* paint_para);
    void DrawMousePos(QPainter* pPainter, CadPaintPara* paint_para);
    void DrawBridge(QPainter* pPainter, CadPaintPara* paint_para);
    void DrawBreakLine(QPainter* pPainter, CadPaintPara* paint_para);

    void SetProcessIndex(int nCmdIndex, int nCrdIndex);
    /***************************** 区域1：QML绘制部分 ******************************/

    void SetCurLaserPos(MPoint curPt);
    MPoint GetCurLaserPos();
public:
    QPixmap m_paint_pic;                               //将所有的内容绘制在该图片上
    QMutex  m_paint_mutex;                             //用于绘制过程的互斥量
    void resize(qreal w, qreal h);                     //更新CAD画面尺寸
    void change_size(qreal w, qreal h);                     //更新CAD画面尺寸
public:
    qreal _width, _height;                             //记录CAD屏幕尺寸(单位像素)
public:
    void paint_all();                                  //真正的绘制函数，在子线程绘制
    //    QFuture<void> _draw_state;                         //对子绘制线程的监控

public:
    /********************************** 自身部分 ************************************/
private:
    MPoint          m_ptCurCoorPos[4];//当前坐标
public:
    QString         _id; //ID号
    //    int             m_ViewType;  //标记鼠标操作模式  0.选择模式  1.绘图模式  2.拖动画布模式  3.节点编辑模式  4.视觉操作模板模式
    //    int             m_ViewSelPoint;//记录当选中时，鼠标又点击选中的图形边框，点中边框特殊点则记录对应的索引值，不选中默认为0
    //    QString         m_ViewSubType;     //记录绘制的类型
    //    CRectEx         m_SelPtPicture[9];//有选中时9个选中状态图标位置
    MPoint          m_ptLocation;//定位点坐标
    MPoint          m_ptStopPos;//停靠点坐标
    //绘制虚线选择框需要用到的临时变量
//    int             m_rect_x, m_rect_y, m_rect_w, m_rect_h;
    bool            isDrawSelectRect = false;
    //    int             m_move_x,m_move_y;

    QMutex          m_draw_mutex;    //用于绘制到缩略图的Mutex
    QPainter* _painter;       //绘制指针对象

    //    QColor m_clrRulerBk = QColor(0, 0, 0);
    //    QColor m_clrRulerSide = QColor("white");
    //    QColor m_clrGrid = QColor(50, 50, 50);
    //    QColor m_clrCadFrameBk = QColor(0, 0, 0);
    //    QColor m_clrRulerText = QColor("white");
    //    QColor m_clrCadWorkBk = QColor("black");
    int m_nImageTransparent = 255;//背景图透明度

    QTimer* m_timer = nullptr;
    int m_nTimerIndex = 0;
    int m_nSimulateSpeed = 0;
    int m_nTotalGluePoint = 0;

signals:
    void show_pic();                                   //通知QML将图片显示出来

    void template_clearall();
    void template_add(int nEnableProcess, int nEnableAllMirror, int nMustMirror, int nChangeShape, QString strTemplateName, int nTemplateIndex, int nLimitAngle, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void template_delete(int tindex);
    void template_setName(int nEnableProcess, int nTemplateIndex, int nEnableAllMirror, int nMustMirror, int nChangeShape, int nLimitAngle, QString strTemplateName, QString strSize, bool bSelect);

    void part_clearall();
    void part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void part_delete(int tindex);
    void part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect);

    void board_clearall();
    void board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void board_delete(int tindex);
    void board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect);

    void result_clearall();
    void result_add(int nNestExportTimes, int nNestRemainNum, int nResultIndex, QString strResultName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void result_delete(int tindex);
    void result_setName(int nResultIndex, int nNestExportTimes, int nNestRemainNum, QString strResultName, QString strSize, bool bSelect);

public slots:
    void draw_all();                                   //架构调用的绘制槽函数
    void draw_all_region(QRegion tRegion);                                   //架构调用的绘制槽函数
    void update_timer();
    void start_timer(int nTimer, int nSimulateSpeedType);
    void stop_timer();
    void modify_speed(int nSimulateSpeedType);
};

#endif // DATADRAW_H
