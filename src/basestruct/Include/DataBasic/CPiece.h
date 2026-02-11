#ifndef CPiece_H
#define CPiece_H

#include "CDraw.h"
#include "TemplateLibrary.h"
#include "PartsLibrary.h"
#include "BoardLibrary.h"
#include "NestResult.h"

#define LAYER_TOTAL 24  //12
#define VISION_PIECE_TOTAL 30  //视觉裁片模版总数

class BASESTRUCT_EXPORT CPiece :public CDraw
{
public:
    CPiece();
    virtual ~CPiece();
    void clear();
    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);
    //void SaveDxfFile(vector<CADDocument::CurveObject>&pointSet);
    template<typename DRAW_T>
    DRAW_T* create_draw(int nLayer) {                   //在总的数据结构里面，追加创建一个基础的数据
        DRAW_T* pDraw = new DRAW_T();
        pDraw->m_nLayer = nLayer;
        pDraw->m_crColor = QColor(CDraw::GetCadColor(nLayer));
        m_CurveList.append(pDraw);
        return pDraw;
    }

    // 数据结构
    virtual CPiece* New() { return new CPiece(); }
    // 图形绘制
    void Draw(QPainter* painter, CadPaintPara* pPara);
    void DrawTemplate(QPainter* painter, CadPaintPara* pPara);
    //移动绘制
    void DrawMove(QPainter* painter, int offsetx, int offsety);
    //旋转绘制
    void DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw);
    //缩放绘制
    void DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy);
    void DrawGluePoint(QPainter* painter, CadPaintPara* pPara);
    void DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara);

    //设置群组里所有图形的颜色
    void SetDrawPen(QString strPen, short nLayer);
    void SetMouseOver(bool bIsMouseOver);

    //统计
    void GetLayerArr(int* nLayerArr);
    CRectEx CalcRect(int nType = 0);

    //判断方框是否在曲线内部
    bool IsIncludeRect(CRectEx& tRect);
    //判断点是否再曲线内
    bool IsPtInCurve(QPoint point);
    int IsPtOnCurve(QPoint point, MPoint& ppt);
    //判断参数指针指向的图元是否被包含在当前图元内
    int IsCurveInCurve(CDraw* pDraw);
    //随机取一个节点
    QPoint GetRandPoint();

    //判断鼠标是否有在节点上 参数2.被获取到节点的图形 参数3.图形内图元索引，4.图元内节点索引
    bool IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex);

    //获取曲线长度
    unsigned int GetLength();
    unsigned int GetLengthFastMove();

    //变换(平移、旋转、缩放、镜向)
    void TransMove(int offsetx, int offsety);
    void TransDrag(double ratiox, double ratioy, int x, int y);
    void TransRotate(int cx, int cy, double angle, bool ccw);
    void TransDir();//反向

    // 鼠标操作
    virtual int mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);
    virtual int mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);
    virtual int mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);

    void DrawSmallImage(QImage& tImage);

    void SetSelected(bool bSel);
    void SetVisible(bool bVisible);
    //此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
    void SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor);

    MPoint GetFirstPoint();
    MPoint GetLastPoint();
    int GetAllPoint(QList<MPoint>& tPtList);
    int GetCatchPoint(QList<MPoint>& tPtList);

    void DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str);
    void DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str);
    void SetTechName(QString strTechName);

    void XMirror(int x);
    void YMirror(int y);
    void XMirrorLayer(int x,unsigned char cLayer);
    void YMirrorLayer(int y,unsigned char cLayer);

    CDraw* Clone(int* pNum = nullptr);
    bool ModifyStartPoint(CRectEx& rcSel, QPoint logicPt);
    //打断曲线
    bool BreakLine(CRectEx& rcSel, QPoint logicPt);
    //曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
    int UnpackCurve(CDraw** ppCurve);
    //设置坐标系参数
    void SetPaintPara(CadPaintPara* pPara);
    //判断曲线是否闭合，并且把结果设置到状态变量
    bool IsClosed(double dErr = 0.01);
    void CloseDraw(double dErr = 0.01);

    //判断曲线是否为空
    bool IsCurveEmpty();
    //删除标记需要删除的图元
    void ClearFlagDelete();
    //用于统计图元数量
    int GetTotalDrawNum();
    //用于统计路径长度
    int GetTotalDrawLenght();

    //平滑功能
    void CurveSmooth();
    //创建空走路径 ptLast 上一个点坐标  tAvoidanceList.cad里的所有避让线数据   nType 0.创建直线路径  1.创建样条曲线路径
    void CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType = 0);

    //设置填充功能
    void SetFill(int nFillCurve);
    int GetFill();

    void CancleFill();
    int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0);
    void ClearGluePt();
    int CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0);
    void ClearEquidisPt();
    virtual void CreatProcessData(unsigned char cType);
    virtual void ClearProcessData();

    void SelDrawPen(int nLayer, QList<CDraw*>& tSelList);

    QImage get_thumbnail(int twidth, int theight, CadPaintPara* paint_para);

    void apend_draw();
    CRectEx CalLayerRect_mDrawList(int nLayer, int& nIsNull);

    void SetCrdIndex(unsigned char cCrdIndex);
    void SetProcessStd(int nIndex, unsigned char cProcessStd);

    virtual void HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch);
    virtual void ClearLeaderLine();
    virtual bool HasLeadEdges();
    virtual void OperatorLearderLine(int nType);
    virtual void SetParaLearderLine(FiberLaserTech tLaserTech);

    /************************** 工艺参数设置 *******************************/
    void setShortBitValue(QString strValueName, char __bit, char __val);
    void setCharBitValue(QString strValueName, char __bit, char __val);
    void setShortValue(QString strValueName, unsigned short value, int nType);
    void setCharValue(QString strValueName, unsigned char value, int nType);
    void setFloatValue(QString strValueName, float value, int nType);
    void setIntValue(QString strValueName, int value, int nType);

    //图形加工轨迹显示功能
    virtual unsigned int setPointStartIndex(unsigned int nPointStartIndex);
    virtual unsigned int getPointStartIndex();
    virtual unsigned int getPointEndIndex();

    static TemplateLibrary* get_template_library();//获取模板库指针
    static PartsLibrary* get_parts_library();//获取零件库指针
    static BoardLibrary* get_board_library();//获取板材库指针
    static NestResult* get_nest_result();//获取排样结果指针

    /** 复制一份界面上CheckBox为勾选状态的零件数据，存放到QList，零件编号以TemplateNode::m_nTemplateIndex为准
     * @brief get_template_list 获取时零件原始数据不会被修改
     * @param tTemplateNodeList
     * @return 返回被选中的零件数量
     */
    static int get_template_list(QList<TemplateNode*>& tTemplateNodeList);

    /** 复制一份界面上CheckBox为勾选状态的零件数据，存放到QList，零件编号以PartNode::m_nPartIndex为准
     * @brief get_part_list 获取时零件原始数据不会被修改
     * @param tPartNodeList
     * @return 返回被选中的零件数量
     */
    static int get_part_list(QList<PartNode*>& tPartNodeList);

    /** 复制一份界面上勾选的板材数据，存放到形参的QList容器
     * @brief get_board_list 获取时板材原始数据不会被修改
     * @param tBoardNodeList
     * @return 返回被选中的板材数量
     */
    static int get_board_list(QList<BoardNode*>& tBoardNodeList);

    /** 复制一份界面上勾选的排样结果数据，存放到形参的QList
     * @brief get_nest_result_list
     * @param tNestResultList
     * @return 返回被选中的排样结果数量
     */
    static int get_nest_result_list(QList<NestResultNode*>& tNestResultList);

    /** 复制一份排样结果,得到pNestResultNode是由clone得到的新数据，排样结果的数据不会发生改变
     * @brief get_nest_result
     * @param pNestResultNode
     * @param nIndex 排样列表索引
     * @return 0.获取成功  非0.获取异常
     */
    static int get_nest_result(NestResultNode* pNestResultNode, int nIndex);

    /** 创建一个新的排样结果项，把CDraw链表加入到排样结果
     * @brief add_nest_result
     * @param tDrawList 链表在添加到排样结果之后，会被清空，链表节点会被转移到排样结果数据里
     */
    static void add_nest_result(QList<CDraw*>& tDrawList);

    QList<CDraw*> m_CurveList;//裁片矢量图数据,自动群组(pDraw,qualityZones的数量指针不用释放，由pGroup释放)
    QString     m_strTemplateName;      //记录当前图形作为模板时的模板名称

    QList<CDraw*> m_FillList;//存放填充曲线
    QList<CDraw*> m_LayerDrawListArr[LAYER_TOTAL];//按图层分类存放图形
    QList<CDraw*> m_LayerGlueListArr[LAYER_TOTAL];//按图层保存点胶样条轨迹,或者画线圆弧与多线段组成的轨迹
    QList<QPoint> m_LayerGluePointArr[LAYER_TOTAL];//按图层保存喷胶坐标点

    QString			m_sName;//
    CDraw* m_pTmDraw;//外轮廓
    int				m_npNum;//一套的裁片各数量
    int				m_ngNum;//材料套数，即每单个裁片数量为:数裁片套数*一套的裁片各数量.
    int				m_ntotalNum;//总数
    QColor			m_dwShowColor;//裁片显示颜色

    QVector<CDraw*>  qualityZones;//质量区域定义
    QVector<int>		qualityLevel;//质量区域等级
    QVector<int>		isNeedDeleteZones;//ZYK_TODO 记录是否需要delete的质量区域,后续再处理
    QVector<CDraw*>  locPosHoles;//定位孔

    //排版状态
    int				havePlaceNum;//havePlaceNum  placed 一定要同步
    QVector<int>		placed;
    QVector<int>		surfaceIdx;
    QVector<int>		flip;
    QVector<double>	rotate;
    QVector<double>	x_translation;
    QVector<double>	y_translation;
    QVector<int>		pgIdx;//place group 索引

    //设置参数
    //
    int         m_nUpDownExpandType;//0 单片 1 翻转做输入 2 多一份上下镜像数据
    bool        m_bMirrorGroup;//iMirrorType=2 时有效，是否镜像数据一起排版？
    QList<CDraw*> m_pMirrorPiece;//储存镜像后的数据
    CDraw* m_pMirrorpDraw;//储存镜像后的数据的外轮廓
    //    vector<CDraw*>  mirror_qualityZones;//储存镜像后的质量区域定义
    //    vector<CDraw*>  mirror_locPosHoles;//储存镜像后得到定位孔

    int         m_nRotateSet;//0 任意角度 1 固定 2 可转180 3 可转90
    int         m_nUpDownFlip;//排版中是否允许上下翻转

    //填充参数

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

    //模板参数
    int m_nEnableMirror = 0;//是否需要左右镜像
    int m_nChangeShape = 0;//启用微变形
    QString m_strPieceName = "";//裁片名称
    int m_nPieceIndex = 0;//裁片编号
    int m_nLimitAngle = 0;//启用匹配角度限制
    int m_nMustMirror = 0;//强制镜像
    bool m_bSelectWork = false;//是否选中，用于判断是否用于生成模版
};

#endif // CPiece_H
