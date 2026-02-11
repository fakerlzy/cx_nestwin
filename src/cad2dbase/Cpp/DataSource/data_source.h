#ifndef DATASOURCE_H
#define DATASOURCE_H

#include <QMap>
#include <BaseStruct/DataBasic/CGroup.h>
#include <BaseStruct/DataBasic/CCurve.h>
#include <BaseStruct/DataBasic/CPiece.h>
#include <BaseStruct/DataBasic/CLayer.h>
#include <BaseStruct/DataBasic/ElementBase.h>
#include <BaseStruct/DataBasic/ElementArc.h>
#include <BaseStruct/DataBasic/ElementCircle.h>
#include <BaseStruct/DataBasic/ElementEllipse.h>
#include <BaseStruct/DataBasic/ElementPoint.h>
#include <BaseStruct/DataBasic/LayerInfo.h>
#include <BaseStruct/DataBasic/ImageProvider.h>
#include "Cad2dBase_global.h"
#include <DataAlgorithm/TechParams.h>

// 前向声明,以防 ImageProvider.h 包含路径有问题
class ImageProviderNest;
class ImageProviderTemplate;
class ImageProviderThumbnali;

#define MIN_OPERATE_ICON        15
#define LAYERNUM 24 //图层数量

extern QList<CDraw*>   m_ClipList;
extern QMutex m_MutexClip;
extern int             m_ViewType;  //标记鼠标操作模式  0.选择模式  1.绘图模式  2.拖动画布模式  3.节点编辑模式  4.视觉操作模板模式
extern int             m_ViewType_tmp;  //记录鼠标中键操作时临时被修改的鼠标模式
extern QString         m_ViewSubType;     //记录绘制的类型

// 全局变量：记录 source_lock/unlock 调用次数
extern QMap<QString, int> g_mutexCallCountMap;

class CAD2DBASE_EXPORT DataSource : public QObject
{
    Q_OBJECT
public:
    DataSource(QString id, QString module_id = "dd_");     //dd代表data_draw，需要和前面的id拼接
    ~DataSource();

signals:
    void update();  //刷新CAD
    void update_region(QRegion tRegion);
    void start_timer(int nTimer, int nSimulateSpeedType);
    void stop_timer();
    void modify_speed(int nSimulateSpeedType);

    void add_new_do();
    void set_cursor(QString path); //设置在CAD控件上的鼠标外观
    //鼠标状态
    void update_mouse_std(QVariant nStd);

    void setFinishSaveFile(QString strCurSelCadId, int nFinishSaveFile);
    void update_work_path_len(double dCurveLen);
    void update_fastmove_path_len(double dFastMoveLen);
    void layer_clearall();
    void layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex = -1); //add也可以当做modify来使用
    void updata_progress_dxf(double dProcess);
    void set_text_by_cpp(QStringList textList);
    void set_image(QImage image);
    void property_type(QString strPropertyType);
    void set_algorithm_run_std(int nStd);

    void finish_draw_text();//绘制文字完成信号

public:
    /********************************** 自身功能 ************************************/
    //进行初始幅面的计算（通过缩放平移，将幅面放到正中间）
    void init_breadth();
    //显示所有cad数据范围
    void init_drawView();
    //将已选择的图形显示到中间
    void init_selectView();
    //鼠标框选范围 显示到中间
    void init_rectView(CRectEx trc);

    void RemoveAllElement(int nMode = 0);
    void RemoveAllCadData();//清空CAD图形数据
    void RemoveAllRedo();//清空回退缓存数据
    //清除指定被选图形，不注销内存，只去掉选中链表节点，不会影响CAD主链表数据
    void  ClearSelectDraw(CDraw* pDraw);
    //清除所有被选图形，只删除选中链表节点，不影响CAD主链表数据
    void ClearAllSelect(int nClearQml = 1);
    void SelectInvert();//反选
    void SelectAll();//全选
    void SelectSimilar();//选择相似
    void SelectUnClose();//选择不封闭图形
    //清除所有剪切板内的图元
    void RemoveClipElement(void);
    void AddSelectDraw(CDraw* pDraw);
    // 新建Curve
    void graph_handle(QString cmd, QString strType = "", int nDrawUseLargeLayer = 0, int nPos = 0);
    //新建图元时传递参数专用
    void NewCurvePara(CDraw* pSrc, CDraw* pDest);
    void AddDrawElement(CDraw* pDraw);
    //删除选中图，注销内存，并清空选中链表,同时注销CAD主链表标记被选中的节点内存
    void DeleteSelDraw();
    //节点编辑模式下删除选中节点
    void DeleteSelDrawPoint();
    virtual QString WriteFileAs();

    //把数据写到对应文件路径
    qint64 WriteDataFile(QString strPath);
    //从对应文件路径读取数据
    int ReadDataFile(QString strPath);
    void ReadDataFile(QString strPath, QList<CDraw*>& tDrawList);
    //把数据写入数据流
    void WriteDataFile(QDataStream& jhtCmd);
    //从数据流获取cad数据
    void ReadDataFile(QDataStream& jhtCmd);

    void SetDrawPen(QString strPen, short nLayer);

    //剪切、复制、粘贴
    bool OnEditCut();
    bool OnEditCopy();
    bool OnEditPaste(QPoint point);

    //nType.0 从SelList拷贝新内存数据加入到ClipList， nType.1 从SelList直接取节点挂到ClipList，不产生新内存
    bool OnEditCopy_import(int nType = 0);

    //复制并同时移动图形到对应坐标
    CDraw* CopyDraw(CDraw* pDraw, int Xspace, int Yspace);

    //链表对拷 复制所有数据到新的QList
    int CloneList(QList<CDraw*>& srcList, QVector<CDraw*>& destList, int Xspace = 0, int Yspace = 0);
    int CloneDrawList(QVector<CDraw*>& destList, int Xspace = 0, int Yspace = 0);
    int CloneSelList(QVector<CDraw*>& destList, int Xspace = 0, int Yspace = 0);

    //手动排序功能
    void AddSortList(CDraw* pDraw);
    void ClearSortList();
    //群组功能
    CGroup* set_sel_group();
    //打散群组
    void break_sel_group(int nUseSel = 1);
    void break_group(QList<CDraw*>& tDrawList, int nType = 0);
    //选择所有群组
    void sel_all_group();
    //炸开图形
    void explode_sel_draw(int nUseSel = 1);
    //多轮廓共切群组
    void com_edge_grouop();
    //炸开多轮廓共切群组
    void explode_com_edge_grouop();

    //打散零件
    void break_sel_piece(int nUseSel = 1);
    void break_piece(QList<CDraw*>& tDrawList, int nType = 0);
    //设置零件
    void set_sel_piece(int nMust = 0);
    //选择所有零件
    void sel_all_piece();

    void InputClipList();

    //获取图形点选状态
    short IsPtInDragRect(QPoint point);
    //主函数，判断该图元是不是应该被选中，这是从右到左的框选
    int IsRectSelDraw(CRectEx rt, CDraw* pDraw, int nCalcRectWithoutTech);
    int IsLineCrossCurve(CLineEx line, Curve* pCurve);
    //判断捕捉节点
    //参数3.图形内图元索引，4.图元内节点索引
    bool IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex);

    CRectEx CalSelectRect(void);						//计算被选中图形的外接矩形框
    CRectEx CalClipRect(void);
    CRectEx CalDrawRect(void);						//计算被选中图形的外接矩形框
    CRectEx CalDrawListRect(QList<CDraw*>& tDrawList);
    //自动筛选可组成裁片的图元并输出裁片数据，在导入图形配合使用
    CGroup* AutoPieceAndTransData(QString filename, QList<CDraw*>& tDrawList);
    CPiece* FinePiece(QList<CDraw*>& tDrawList);
    //以矩形外框方式查找包含关系 找到裁片后找被该裁片包含的曲线
    void FinePieceElement_1(QList<CDraw*>& tDrawList, CPiece* pPiece);
    void FinePieceElement_2(QList<CDraw*>& tDrawList, CPiece* pPiece);

    //阵列功能
    void make_array_rectangle(QList<CDraw*>& selList);
    QList<CDraw*> make_array_full(QList<CDraw*>& selList);
    CRectEx calcShapeListBox(QList<CDraw*>& shapeList);
    CDraw* copyDraw(CDraw* pDraw, int xOffset, int yOffset);

    QList<CDraw*> makeShapeMatrix(QList<CDraw*>& shapeList, int originPos, int nRow, int nCol,
        int xOffset, int yOffset,
        int xSpace, int ySpace,
        bool bShapeGap, bool toTheRight, bool toTheTop, bool copyOrigin = false);

    QList<CDraw*> placeFullyOrthogonally(QList<CDraw*>& shapeList,
        int originPos, int positionX, int positionY, int containerWidth, int containerHeight,
        int componentGap, int margin, bool bCombinationFreely, bool bAllowRotation, bool bDeleteOriginShape);

    //排序功能
    void manualSort_forward();//选中图形向前移一位
    void manualSort_back();//选中图形向后移一位
    void manualSort_index(int nIndex);//按序号排序

    void fresh_FastMoveData();//重新计算空走数据
    //前进后退功能，通过读取0~19号yzt格式文件 实现前进后退功能
    void AddNewDo(QString strCurSelCadId, int nSendSignals = 1);
    void MoveBake();
    void MoveForward();
    /** 获取是否可以执行重做的状态
     * @brief DataSource::GetForwardStd
     * @return 0.不能重做 1.可以重做
     */
    int  GetForwardStd();
    //变换(平移、旋转、缩放、镜向，反向)
    void TransMove(int offsetx, int offsety);
    void TransMoveDraw(int offsetx, int offsety);
    void TransDrag(QPoint ptFirst, QPoint ptMouseMove);
    void TransRotate(QPoint ptFirst, QPoint ptMouseMove, QPoint ptPre);
    void TransDir();//反向
    void TransDrawMove(int offsetx, int offsety);

    //X方向镜像
    void XMirror(void);
    //Y方向镜像
    void YMirror(void);

    //图形对齐///////////////////////////////////////////////
    //移动到XY最小坐标
    void OnMovePageYminXmin();
    void OnMovePageYminXmax();
    void OnMovePageYmaxXmin();
    void OnMovePageYmaxXmax();
    //移动到中心
    void OnRbnMovetocenter();
    //
    void OnRbnMovetomovepos(QPoint ptMovePos);
    //居中对齐
    void ArrangeDataCenter(void);
    //左对齐
    void ArrangeXmin(void);
    //右对齐
    void ArrangeXmax(void);
    //顶部对齐
    void ArrangeYmax(void);
    //底部对齐
    void ArrangeYmin(void);
    //X方向居中
    void ArrangeXCenter(void);
    //Y方向居中
    void ArrangeYCenter(void);
    //X方向等间距排列
    void ArrangeSameDisX(void);
    //Y方向等间距排列
    void ArrangeSameDisY(void);
    //所有图形等宽
    void ArrangeSameWidth(void);
    //所有图形等高
    void ArrangeSameHeight(void);
    //所有图形等尺寸
    void ArrangeSameSize(void);

    ////////////////////////////////////////////////////////
    //切换鼠标绘制的基础数据类型，绘制折线、圆弧、方框、样条线等鼠标子类型，主类型为DRAW类型
    void change_style(QString style);
    void SetViewType(int tViewtype, QString strSubType = "SelNull");
    //处理选中功能
    int HandleSelptPic(CRectEx& tselRect);

    QImage* GetImageFromDraw(CDraw* pDraw);
    //位图处理界面上点确定时，修改当前选中的图形
    void GetNewDibFromQml(QImage& tImage);

    void CreatFastMovePath(MPoint ptStart = MPoint(0, 0));
    void SearchAvoidCurve(QList<CDraw*>& tAvoidanceList, QList<CDraw*> tDrawList);

    void ChangeSelAngle(double dAngle);
    //处理键盘按键操作
    void OnKeyLeft(double dDist);
    void OnKeyRight(double dDist);
    void OnKeyUp(double dDist);
    void OnKeyDown(double dDist);

    //更新图层信息
    void updateLayerList();
    void GetQmlSelLayer(QVariantList tindex);
    void MoveLayerPosition(int nPType, QVariantList tindex);

    //合并相连线
    void CombineDraw(QList<CDraw*>& tDrawList, double dErr = 0.01);
    //用于递归群组和裁片数据合并
    void _combineGroup(QList<CDraw*>& tDrawList, double dErr = 0.01);

    QStringList get_all_file(QString path, QString filter);

    //文字数据转曲线数组
    void SelTextToGroup();
    void ChangeAllText();
    void TextToGroup(QList<CDraw*>& tDrawList, int nIndex);
    void ChangeTextInfo(QStringList textList);
    void ChangeTextTmpInfo(QStringList textList);
    void UpdateTextInfo();
    void UpdateTextTmpInfo();
    void CreatProcessData(unsigned char cType);
    void ClearProcessData();
    void CreatSimulatePoint(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint);
    void CreatSimulatePoint_sel(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint);
    void CreatComparePoint(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint);
    void ClearGluePoint();

    void TellQmlStateChange();
    void SetCheckDrawType();

    void GetDrawCatchPt();
    void SetPropertyType(QString strPropertyType);
    void SetOrigin(int nOrigin);

    void SimplifyNode(CDraw* pDraw);
    //****************************填充功能********************************
    //以裁片为单位填充图形
    void ExcFill(CPiece* pPiece, double dPresion, double dBlanksize);
    void ExcFill(CGroup* pGroup, double dPresion, double dBlanksize);
    //用于填充功能归类裁片数据，需要增加计算被包含次数
    CGroup* AutoPieceForFillFunc(QString filename, QList<CDraw*>& tDrawList);
    CPiece* FinePiece_fill(QList<CDraw*>& tDrawList);

    //*****************最短路径排序处理******************************
    MPoint autoSort_lessFastMove(QList<CDraw*>& t_DrawList, MPoint ptStart);
    MPoint lessMove_layer(MPoint ptStart, QList<CDraw*>& t_LayerDrawList, QList<CDraw*>& t_DestDrawList);
    void UpdateLayerDrawList(CDraw* pDraw, QList<CDraw*> t_LayerDrawListArr[], QList<CDraw*> t_LayerDibListArr[], int nFirstLayer, int nLastLayer);

    //*************** 轨迹跟踪显示功能***************************
    int CreatLocusData(unsigned char cCrdIndex, QList<CDraw*>& tDrawList);
    int _setCurrentProcessStd(unsigned char cCrdIndex, unsigned int nCurrentPointIndex, QList<CDraw*>& tDrawList, int* pCurrentPos, int nAxisNum);
    int SetCurrentProcessStd_Single(unsigned char cCrdIndex, unsigned int nCurrentPointIndex, int* pCurrentPos, int nAxisNum);
    int SetCurrentEquidisStd_Single(unsigned char cCrdIndex, int nCurrentPointIndex);
    void SetSystemProcessStd(int nSystemProcessStd);
    int GetSystemProcessStd();
    void _clearTemporaryList(CDraw* pDraw);
    static QList<CDraw*> GetClipList();
    static int GetClipListCount();
    static void AppendClip(CDraw* pDraw);
    static CDraw* GetClipNode(int nIndex);
    static void ClearClipList();
    static void DeleteClipList();
    static int GetViewType();
    static QString GetViewSubType();

    //*************** 私有变量资源接口***************************
    int GetDrawListCount();
    int GetSelListCount();
    int GetSortListCount();
    CDraw* GetDrawListNode(int nIndex);
    CDraw* GetSelListNode(int nIndex);
    CDraw* GetSortListNode(int nIndex);
    const QList<CDraw*>& GetDrawList() const;
    QList<CDraw*>& GetDrawList_unlock();
    const QList<CDraw*>& GetSelList() const;
    const QList<CDraw*>& GetSortList() const;
    QList<CDraw*>& GetSortList_unlock();

    void RemoveDrawListNode(CDraw* pDraw);
    void DeleteDrawListNode(CDraw* pDraw);
    void RemoveSelListNode(CDraw* pDraw);

    void AppendDrawListNode(CDraw* pDraw);
    void source_lock(QString strFuncName = "");
    void source_unlock(QString strFuncName = "");
    bool source_try_lock(QString strFuncName = "");
    //*************** 套料功能***************************
    static ImageProviderNest* get_nest_img_provider();
    static ImageProviderTemplate* get_vision_img_provider();
    static ImageProviderThumbnali* get_thumbnali_img_provider();
    static void set_nest_img_provider(ImageProviderNest* pImageProviderNest);
    static void set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate);
    static void set_thumbnali_img_provider(ImageProviderThumbnali* pImageProviderThumbnali);

    static void set_template_name(int nTemplateIndex, QString strTemplateName);
    static void set_template_process(int nTemplateIndex, int nEnableProcess);
    static void set_template_all_mirror(int nTemplateIndex, int nEnableMirror);
    static void set_template_shape(int nTemplateIndex, int nChangeShape);
    static void set_template_mirror(int nTemplateIndex, int nMustMirror);
    static void set_template_lmt_angle(int nTemplateIndex, int nLimitAngle);
    static void set_template_select_std(int nTemplateIndex, bool bSelect);
    static void set_template_select_all();
    static void set_template_select_null();
    static void set_template_select_reverse();
    static void delete_select_template();
    static void delete_all_template();

    static void set_part_name(int nPartIndex, QString strPartName);
    static void set_part_total_num(int nPartIndex, int nNestTotalNum);
    static void set_part_remain_num(int nPartIndex, int nNestRemainNum);
    static void set_part_select_std(int nPartIndex, bool bSelect);
    static void set_part_select_all();
    static void set_part_select_null();
    static void set_part_select_reverse();
    static void delete_select_part();
    static void delete_all_part();

    static void set_board_name(int nBoardIndex, QString strBoardName);
    static void set_board_total_num(int nBoardIndex, int nNestTotalNum);
    static void set_board_remain_num(int nBoardIndex, int nNestRemainNum);
    static void set_board_select_std(int nBoardIndex, bool bSelect);
    static void set_board_select_all();
    static void set_board_select_null();
    static void set_board_select_reverse();
    static void delete_select_board();
    static void delete_all_board();

    static void set_result_name(int nResultIndex, QString strResultName);
    static void set_result_export_times(int nResultIndex, int nNestTotalNum);
    static void set_result_select_std(int nPartIndex, bool bSelect);
    static void set_result_select_all();
    static void set_result_select_null();
    static void set_result_select_reverse();
    static void delete_select_result();
    static void delete_all_result();

    //初始化绘制参数
    template<typename ELE_T>
    ELE_T* create_element(int nLayer, int nElementType) {                   //在总的数据结构里面，追加创建一个基础的数据
        Curve* pCurve = new Curve();
        //        pCurve->m_cLayer = nLayer;
        //        pCurve->m_cDrawType = DRAWTYPE_CURVE;
        //        pCurve->m_crColor = QColor(CDraw::GetCadColor(nLayer));
        ELE_T* ele = new ELE_T();
        pCurve->append(ele);

        m_DrawList.append(pCurve);
        return ele;
    }
    template<typename DRAW_T>
    DRAW_T* create_draw(int nLayer, int nDrawType, int nStorePos = 0) {                   //在总的数据结构里面，追加创建一个基础的数据
        DRAW_T* pDraw = new DRAW_T();
        pDraw->m_nDrawType = nDrawType;
        pDraw->m_nLayer = nLayer;
        pDraw->m_crColor = QColor(CDraw::GetCadColor(nLayer));
        if (nStorePos == 0) {
            m_DrawList.append(pDraw);
        }
        else if (nStorePos == 1) {
            DataSource::AppendClip(pDraw);
        }
        return pDraw;
    }

    int m_nCurveMeasure = 0;
    struct CatchInfo
    {
        int iDrawIndex;
        int iElementIndex;
        int iNodeIndex;
        QPoint ptCatch;
    };
    CatchInfo m_infMeasureStart;
    CatchInfo m_infMeasureEnd;
    double m_dMeasureLen = 0;

    int CatchPoint(CRectEx rt, CDraw* pDraw, MPoint* ptCatch = nullptr, int* iNodeIndex = nullptr, bool catchEleWithTech = true);

    ElementArc* CreateChamferArc(double dChamferR, QPoint pt1, QPoint pt2, QPoint pt3);
    void CamTech_Chamfer(double dChamferR, bool bStartChamfer);

    void CreateLeadLine(Curve* pCurCurve);
    void CamTech_LeadLine();
    void CalDrawListLengthInfo();

    int CircleToPoint(QList<CDraw*>& tDrawList, double dRadius);

    //获取节点编辑模式下是否有节点被选中
    int CheckEditSelPoint();
    int _check_edit_sel_point(CDraw* pDraw);
    int GetEditPointTechInfo(QList<MPoint>& tPointList);
    int _get_edit_point_tech_info(CDraw* pDraw, QList<MPoint>& tPointList);
    int SetEditPointTechInfo(int nLaserLdcType, int nIndex);
    int _set_edit_point_tech_info(CDraw* pDraw, int nLaserLdcType, int nIndex);
    int ResetAllPointTechInfo(int nLaserLdcType, int nIndex);
    int _reset_all_edit_point_tech_info(CDraw* pDraw, int nLaserLdcType, int nIndex);

public:

    /******************************* 功能1：日志打印部 ********************************/
public:
    qreal _width, _height;                             //记录CAD屏幕尺寸(单位像素)
    QString _id; //ID号
    //绘制图形临时变量
    int  m_rect_x, m_rect_y, m_rect_w, m_rect_h;
    int  m_move_x, m_move_y;

    QString m_strPropertyType = "vector";

    //图层相关的数据
    QList<CDraw*> m_FillListArr[LAYER_TOTAL];//存放填充曲线

    TechParameter m_techParam;
    mutable QMutex _sourct_mutex;
    int m_nMutexIndex = 0;
    int m_nPtDrawLock = 0;

private:

public:
    QList<CDraw*>        m_DrawList;                          //记录当前控件的总数据
    QList<CDraw*>        m_SelList;                          //记录当前选中的图形
    QList<CDraw*>        m_SortList;                         //记录手动排序时被点击选中的
    QList<MPoint>        m_CrossPointList;

public:
    /********************************** 自身数据 ************************************/
    QList<CDraw*>        m_SrcDrawList;                          //记录当前控件的总数据
    CadPaintPara* paint_para;                        //记录绘制过程中的共性参数
    CRectEx              m_SelRect;
    CRectEx              m_ClipRect;
    CRectEx              m_DrawRect;
    QImage               m_imgThumbnali;
    SKeyStatus           m_KeySts;					//鼠标按键状态

    //手动引线功能
    bool m_bManualLeaderLine = false;
    MPoint m_ptLeaderLineStartPos;
    //绘图时捕捉节点功能
    bool m_bIsCurveNode;
    QList<MPoint> m_ptMouseCurveNode;
    QList<GluePoint*> m_pGluePointList;

    QVector<MPoint> m_ptGrid;//网格节点
    int m_nEnableCreatGridPt = 0;//使能创建网格节点，只有网格发生变化时才需要再创建
    int m_nEnableCatchGridPt;//使能捕捉网格节点
    bool m_bIsGridNode = false;//在ESC键盘按键响应也需要置为false
    QPoint m_ptCatchGridNode;
    int m_nGridCatchWidth;//捕捉像素范围

    QList<MPoint> m_ptDrawList;//CAD图形上所有图形的节点
    int m_nEnableCatchDrawPt;//使能捕捉图形端点
    int m_nEnableCatchLineCenterPt;//使能捕捉图形线段中点
    bool m_bIsDrawNode = false;//在ESC键盘按键响应也需要置为false
    QPoint m_ptCatchDrawNode;//端点坐标
    int m_nDrawCatchWidth;//捕捉像素范围

    //极轴功能
    bool m_bIsDrawAxisX = false;//在ESC键盘按键响应也需要置为false
    bool m_bIsDrawAxisY = false;//在ESC键盘按键响应也需要置为false
    QPoint m_ptLastLogic;//记录上一次鼠标点击的逻辑坐标
    int m_nDrawAxisWidth;//极轴捕捉像素范围

    CDraw* m_pDrawCatch;
    //    int m_nEleIndex;//记录被铺捉到节点的图形在list的索引
    int m_nPtIndex;
    LayerInfo* m_pLayerInfo;

    ElementBase* m_tCurve;      //临时的基础数据指针
    QMap<QString, ElementBase*> m_curve_type;  //记录基础数据类型
    CDraw* m_pCurDraw;		//当前图元(主要在绘制图元时使用)
    CRectEx                      m_SelPtPicture[9];//有选中时9个选中状态图标位置

    int m_nFinishSaveFile = 0;//每次变化图形都设置为0，点保存按钮设置为1
    QString m_strCurSelCadId = "";//记录当前source的cad名称
    //前进后退功能
    int m_nCurStepIndex;//文件数量是20个，每一步%20计算后得到的数值就是文件号
    int m_nMaxBackStep = 20;
    int m_nKeyboardMoveLen;//键盘方向键按下移动的距离
    int m_nCoorType;//CAD原点模式  0.在四周  1.再中心
    int m_nOrigin;
    int m_nPageX;
    int m_nPageY;
    int m_nPageZ;

    int             m_ViewSelPoint;//记录当选中时，鼠标又点击选中的图形边框，点中边框特殊点则记录对应的索引值，不选中默认为0
    QString         m_strAddDoDir;
    CRectEx         m_PageRect;//幅面方框数据
    QString         m_clrCurSel;// 当前选中颜色， 默认为黑色
    short             m_nCurLayer = 1;//记录CAD绘图当前选中颜色
    //鼠标经过图形时，图形加粗显示
    int m_nMouseHoverEnable;
    int m_nShowWorkFrame;//显示工作幅面外框
    int m_nShowGrid;

    int m_nHideRuler = 0;
    int m_nDefaultColorType = 0;

    //参数设置
    int m_nCalcRectWithoutTech = 0;
    int m_nCopyCurveSerial = 0;
    int m_nModifyStartSerial = 0;
    int m_nModifyCutCurveSerial = 0;
    double m_dBridgeWidth = 1.0;
    int m_nBreakCurveSerial = 0;
    int m_nManualChamferSerial = 0;
    int m_nCoolPointSerial = 0;
    double m_dRectArcRadius = 1.0;
    int m_nDrawPointSerial = 0;
    int m_nEnableAlignSingleCurve = 0;
    int m_nEnableSelCurveIcon = 0;
    int m_nTextLayerType = 0;
    int m_nTextDefaultLayer = 0;
    int m_nEnableVisionTemplate = 0;
    int m_nEnableNest = 0;
    int m_nDrawUseLargeLayer = 0;
    int m_nUnprocessedDisableSort = 0;//非加工图层禁止排序
    int m_nEnableSortExtract = 0;//排序后把群组和零件打散成曲线
    int m_nMachType = 0;//机型
    int m_nAvoidLayer = 12;//避让线图层
    int m_nEnableAvoidLine = 0;//是否启用避让功能
    int m_nGlueMachType = 0;
    int m_nShowBkPhoto = 0;//0.不显示拍照图片，1.显示拍照图片
    double m_dKey_WASD_MoveCurveStep = 10.0;
    double m_dKeyDir_MoveCurveStep = 1.0;
    double m_dKey_R_RotateStep = 15.0;
    double m_dKey_CR_RotateStep = 45.0;
    int m_nScalePictureSize = 0;//缩略图放大分辨率
    int m_nCursorType = 0;//0.浅色图标 1.深色图标

    //幅面参数
    double m_dPage_Mach0_0;
    double m_dPage_Mach0_1;
    double m_dPage_Mach0_2;
    //视觉参数
    int m_nGlueUseVision = 0;
    double m_dGlueGridOffsetX = 0;
    double m_dGlueGridOffsetY = 0;
    double m_dVisionOffsetX = 0;
    double m_dVisionOffsetY = 0;
    //旋转轴参数
    int m_nUseAxisW = 0;
    double m_dMaterialDiameter;//材料直径
    //阵列参数-矩形阵列
    int m_nArrayRowNum = 2;
    int m_nArrayColumnNum = 2;
    int m_nArraySpaceType = 2;
    double m_dArrayRowSpace = 2;
    double m_dArrayColumnSpace = 2;
    double m_dArrayRowOffset = 2;
    double m_dArrayColumnOffset = 2;
    int m_nArrayRowDir = 0;
    int m_nArrayColumnDir = 0;
    //阵列参数-布满阵列
    int m_nArrayAutoGroup = 0;
    int m_nArrayDisableRotate = 0;
    int m_nArrayDelSrcCurve = 1;
    double m_dPanelWidth = 100;
    double m_dPanelHeight = 100;
    double m_dPieceSpace = 5;
    double m_dPanelEdgeSize = 5;
};

#endif // DATASOURCE_H
