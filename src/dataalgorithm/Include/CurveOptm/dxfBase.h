#pragma once
#include "shxRead.h"
#include "IDataOutput.h"
#include <Eigen>
#include <comdef.h>
#include <objidlbase.h>
#include <thread>

#ifndef QT_VERSION
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#endif // QT_VERSION
constexpr auto TOL = 0.001;

struct BlockInfo
{
    std::string name = "";
    std::string fatherName = "";
    dxf_Point	dp;
    std::vector<std::string> subBlockNames;
    int start = 0;
    int end = 0;
};

struct InsertInfo
{
    std::string name = "";
    std::string fatherName = "";
    dxf_Point dp;
    int posInSting = 0;
};

static std::string ws2s(const std::wstring& ws)
{
    std::string curLocale = setlocale(LC_ALL, NULL);     //curLocale="C"
    setlocale(LC_ALL, "chs");

    const wchar_t* wcs = ws.c_str();
    size_t dByteNum = sizeof(wchar_t) * ws.size() + 1;
    //cout << "ws.size():" << ws.size() << endl;

    char* dest = new char[dByteNum];
    wcstombs_s(NULL, dest, dByteNum, wcs, _TRUNCATE);
    std::string result = dest;
    delete[] dest;
    setlocale(LC_ALL, curLocale.c_str());

    return result;
}

namespace INNER {
    //线段轨迹类型
    enum PathType
    {
        LINE,			//直线
        CLOCKWISE_ARC,		//顺时针圆弧
        COUNTER_CLOCKWISE_ARC,	//逆时针圆弧
        BEZIER,			//贝塞尔曲线
        DOT,			//点
        CIRCLE			//整圆
    };

    //点
    class Point {
    public:
        Point() {}
        Point(double __x, double __y, double __z = DBL_MAX) :
            x(__x),
            y(__y),
            z(__z) {
        }

        bool operator== (Point& other)
        {
            if (fabs(z - other.z) < TOL)
            {
                if (sqrt(pow(x - other.x, 2) + pow(y - other.y, 2)) < TOL) return true;
            }
            return false;
        }
        bool operator== (const Point& other)
        {
            if (fabs(z - other.z) < TOL)
            {
                if (sqrt(pow(x - other.x, 2) + pow(y - other.y, 2)) < TOL) return true;
            }
            return false;
        }
        bool operator!= (Point& other)
        {
            if (*this == other) return false;
            return true;
        }
        bool operator!= (const Point& other)
        {
            if (*this == other) return false;
            return true;
        }
        Point& operator= (const FILE_OUTPUT::Point& other)
        {
            x = other.x;
            y = other.y;
            z = other.z;
            return *this;
        }
        double x = DBL_MAX;
        double y = DBL_MAX;
        double z = DBL_MAX;
    };

    //线段
    class Section {
    public:
        Section(){}
        PathType getPathType() const
        {
            int iPathType = (int)pathType;
            iPathType %= 10;
            return (PathType)iPathType;
        }
        PathType                pathType = PathType::DOT;    //线段类型（点，直线，顺时针圆弧，逆时针圆弧，贝塞尔曲线）
        Point                   start;			     //线段起点
        Point                   end;			     //线段终点
        Point                   center;			     //线段圆心（若线段是圆弧类型则须填充）
        Point                   controls[4];		     //贝塞尔曲线控制点
        double                  longRadius = 0.0;	     //圆弧长轴
        double                  shortRadius = 0.0;	     //圆弧短轴

        Point					ptBottomLeft;
        Point					ptUpperRight;
        double					dAngleStart = 0.0;
        double					dAngleEnd = 0.0;
        double					dRotateAngle = 0.0;
        double					dLength = 0.0;
        uint8_t					dReserved[64]{ 0 };
    };

    //单个图形（连续轨迹）
    struct Entity {
        unsigned		layer = -1;		     //图形所在图层索引
        long			color = 0;		     //图形颜色
        std::deque<Section>     sections;	 //图形中的线段队列

        Point		ptBottomLeft;
        Point		ptUpperRight;
        int32_t		iImgFlag = -1;			 //图形编号
        std::vector<std::pair<uint64_t, uint64_t>> vecMapBlkData;//网格图表
        uint8_t					dReserved[64]{ 0 };
        uint64_t    id = 0;
    };

    //图层信息
    struct Layer
    {
        wchar_t* layerName = nullptr;         //层名
        uint32_t                layerNameLength = 0;
        long                    color = 0;                   //层颜色
        bool                    isOpen = false;              //该图层是否处于打开状态
    };

    struct FileData
    {
        std::deque<INNER::Entity> entities;

        FILE_OUTPUT::Point		ptBottomLeft;
        FILE_OUTPUT::Point		ptUpperRight;
    };
}

//点旋转
template<typename _Point>
_Point rotatePoint(const _Point& p, const _Point& center, double angle) {
    const double rad = angle * PI / 180.0; // 角度转弧度
    const double s = sin(rad);
    const double c = cos(rad);

    const double x = p.x - center.x;
    const double y = p.y - center.y;

    double x_new = x * c - y * s + center.x;
    double y_new = x * s + y * c + center.y;

    return { x_new, y_new };
}

#ifdef QT_VERSION
#include "QPainter"
#include <QPainterPath>
namespace Gdiplus
{
    using REAL = double;
    enum PathPointType
    {
        PathPointTypeStart = 0,    // move
        PathPointTypeLine = 1,    // line
        PathPointTypeBezier = 3,    // default Bezier (= cubic Bezier)
        PathPointTypePathTypeMask = 0x07, // type mask (lowest 3 bits).
        PathPointTypeDashMode = 0x10, // currently in dash mode.
        PathPointTypePathMarker = 0x20, // a marker for the path.
        PathPointTypeCloseSubpath = 0x80, // closed flag

        // Path types used for advanced path.

        PathPointTypeBezier3 = 3,         // cubic Bezier
    };

    class PointF
    {
    public:
        PointF() {}
        PointF(REAL __x, REAL __y) : X(__x), Y(__y) {}
        ~PointF() {}

        REAL X = 0.0;
        REAL Y = 0.0;
        REAL Z = 0.0;
        PointF& operator=(const QPointF& other) {
            X = other.x();
            Y = other.y();
            return *this;
        }
    };

    class Matrix
    {
    public:
        Matrix() {}
        ~Matrix() {}
        void RotateAt(REAL __rotateAngle, const PointF& __center)
        {
            rotate = __rotateAngle;
            center.setX(__center.X);
            center.setY(__center.Y);
            //            QPointF center(__center.X, __center.Y);
            //            // 步骤 1: 平移，将旋转中心移到原点
            //            m_transform.translate(center.x(), center.y());

            //            // 步骤 2: 旋转
            //            m_transform.rotate(__rotateAngle);

            //            // 步骤 3: 反向平移，将原点恢复到原始位置
            //            m_transform.translate(-center.x(), -center.y());
        }
        //QTransform m_transform;
        REAL rotate = 0.0;
        QPointF center;
    };

    struct PathData {
        INT Count = 0;           // 路径中的点数
        PointF* Points = nullptr;      // 点坐标数组（浮点型）
        BYTE* Types = nullptr;         // 点类型数组
    };

    class GraphicsPath
    {
    public:
        GraphicsPath() {}
        ~GraphicsPath()
        {
            if (m_pd.Points != nullptr)
            {
                //                delete[] m_pd.Points;
                //                m_pd.Points = nullptr;
                //                delete[] m_pd.Types;
            }
        }
        GraphicsPath(PointF* points, BYTE* types, INT count)
        {
            if (m_pd.Points != nullptr)
            {
                delete[] m_pd.Points;
                m_pd.Points = nullptr;
                delete[] m_pd.Types;
            }
            m_pd.Count = count;
            m_pd.Types = types;
            m_pd.Points = points;
        }
        void GetPathData(PathData* pathData)
        {
            *pathData = m_pd;
        }
        void AddArc(REAL x, REAL y, REAL width, REAL height, REAL startAngle, REAL sweepAngle)
        {
            m_isArc = 1;
            if (m_pd.Points != nullptr)
            {
                delete[] m_pd.Points;
                m_pd.Points = nullptr;
                delete[] m_pd.Types;
            }
            m_path.arcTo(x, y, width, height, startAngle, sweepAngle);
            m_pd.Count = m_path.elementCount() - 1;
            m_pd.Points = new PointF[m_pd.Count];
            m_pd.Types = new BYTE[m_pd.Count];
            //            for (int i = 0; i < m_path.elementCount(); i++) {
            //                m_pd.Points[i] = m_path.elementAt(i);
            //                qDebug() << m_pd.Points[i].X << m_pd.Points[i].Y;
            //                m_pd.Types[i] = PathPointTypeLine;
            //            }

            for (int ix = 0; ix < m_path.elementCount() - 1; ix++) {
                m_pd.Points[ix].X = m_path.elementAt(ix + 1).x;
                m_pd.Types[ix] = PathPointTypeBezier;
            }
            int ij = m_path.elementCount() * 0.5;
            int extra = 0;
            for (int i = 0; i < m_path.elementCount(); i++) {
                if (ij == 0)
                {
                    ij = m_path.elementCount() - 1;
                    i -= 1;
                    extra = -1;
                    continue;
                }
                else
                {
                    m_pd.Points[i + extra].Y = m_path.elementAt(ij).y;
                    ij -= 1;
                    if (i == m_path.elementCount() - 2)
                    {
                        m_pd.Points[i].Y = m_path.elementAt(ij).y;
                        break;
                    }
                }
            }
            //            for (int i = 0; i < m_path.elementCount() - 1; i++) {
            //                qDebug() << m_pd.Points[i].X << m_pd.Points[i].Y;
            //            }
            m_pd.Types[0] = PathPointTypeStart;
            m_pd.Types[m_pd.Count - 1] = PathPointTypeCloseSubpath | PathPointTypeBezier;
            //qDebug() << "=======================";
        }
        void AddEllipse(REAL x, REAL y, REAL width, REAL height)
        {
            m_isArc = 0;
            if (m_pd.Points != nullptr)
            {
                delete[] m_pd.Points;
                m_pd.Points = nullptr;
                delete[] m_pd.Types;
            }
            m_path.addEllipse(x, y, width, height);
            m_pd.Count = m_path.elementCount();
            m_pd.Points = new PointF[m_pd.Count];
            m_pd.Types = new BYTE[m_pd.Count];
            for (int i = 0; i < m_path.elementCount(); i++) {
                m_pd.Points[i] = m_path.elementAt(i);
                m_pd.Types[i] = PathPointTypeBezier;
            }
            m_pd.Types[0] = PathPointTypeStart;
            m_pd.Types[m_pd.Count - 1] = PathPointTypeCloseSubpath | PathPointTypeBezier;
        }
        void rotatePath(const QPointF& centerPoint, double angle)
        {
            INNER::Point inPt;
            INNER::Point center(centerPoint.x(), centerPoint.y());
            for (int i = 0; i < m_pd.Count; i++) {
                inPt.x = m_pd.Points[i].X;
                inPt.y = m_pd.Points[i].Y;
                rotatePoint(inPt, center, angle);
                //m_path.setElementPositionAt(i, inPt.x, inPt.y);
                m_pd.Points[i] = QPointF(inPt.x, inPt.y);
            }
        }
        void Transform(Matrix* pMatrix)
        {
            QPointF centerPoint = pMatrix->center;
            double angle = pMatrix->rotate;
            //rotatePath(centerPoint, angle);
        }
        QPainterPath m_path;
        PathData m_pd;
        uint8_t m_isArc = 0;
    };

    class GdiplusStartupInput
    {
    public:
        GdiplusStartupInput() {}
        ~GdiplusStartupInput() {}
    };
};
#endif

using namespace Gdiplus;
#define BLOCKSYSTEM_USE

//------------------------------------------------------------------------------
//结构基类：文件实体的基类
class CDxfBase
{
public:
    CDxfBase();
    virtual ~CDxfBase();
public:
    void	ReadFile(char* szBuffer, ULONG nBufferSize);
    ULONG	MoveTo(char* DxfData, ULONG nDxfDataSize, ULONG nStartPos, const char* szFlag);
public:
    //读一个DXF组
    void ReadDxfGroup(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, SDxfGroupData& ReGroup);
    //DXF文件中读点
    dxf_Point* ReadDxfPoint(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中LINE实体  //线段
    dxf_Line* ReadDxfLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中XLINE实体
    dxf_Line* ReadDxfXLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中MLINE实体
    dxf_MLine* ReadDxfMLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中PLINE实体
    dxf_LWPLine* ReadDxfPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中LWPLINE实体
    dxf_LWPLine* ReadDxfLWPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中SPLINE实体
    dxf_SPLine* ReadDxfSPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中CIRCLE实体
    dxf_Circle* ReadDxfCircle(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中INSERT实体
    dxf_Insert* ReadDxfInsert(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中Dimension实体
    dxf_Dimension* ReadDxfDimension(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中ELLIPSE实体
    dxf_Ellipse* ReadDxfEllipse(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中ARC实体
    dxf_Arc* ReadDxfArc(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中TEXT实体
    dxf_Text* ReadDxfText(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中MTEXT实体
    dxf_MText* ReadDxfMText(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);
    //读DXF文件中填充实体
    dxf_Hatch* ReadDxfHatch(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo);

    //========================================================================================================

    //在实体转换过程中，根据线型对实体进行分解，最后返回折线组,同时返回原型
    //转换点,包括点实体
    void TrDxfPoint();
    //转换线段
    void TrDxfLine();
    void TrDxfXLine();
    void TrDxfMLine();
    //转换折线
    void TrDxfPLine();
    void TrDxfLWPLine();
    //转换曲线
    void TrDxfSPline();
    //转换弧
    void TrDxfArc();
    //转换圆
    void TrDxfCircle();
    void TrDxfEllipse();
    //转换插入块
    void TrDxfInsert();
    //转换标注
    void TrDxfDimension();
    //转换填充
    void TrDxfHatch();
    //将块转换为组合实体
    dxfGroup* InsertToGroup(dxf_Insert* cInsert);
    //将填充转换为组合实体
    dxfGroup* HatchToGroup(dxf_Hatch* cHatch);
    //将标注转换为组合实体
    dxfGroup* DimensionToGroup(dxf_Dimension* cDimension);
    //将MLINE转换为组实体
    dxfGroup* MlineToGroup(dxf_MLine* mMLine);
    //转换矩形
    void TrDxfRect();
    //转换文本
    void TrDxfText();
    void TrDxfMText();

    void blockToEntity(SDxfBlockData* pBlockData, SDxfEntity* pEntity, dxf_Point dp);
    //转换复杂线形及大字体
    void TrDxfShx();
    //拷贝lwpline

    //============================================================================================================
    //取得层表信息
    Dxf_Layer* GetLayerTable(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos);
    //取得简单线形描述数据
    Dxf_LineDefine* GetLineType(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos);
    //取得块描述数据
    SDxfBlockData* GetBlockData(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos);
    //取得字样式描述数据
    Dxf_FontStyle* GetStyleTable(char* tempBuffer, ULONG DxfDataSize, ULONG& DxfDataPos);
    //取得R14头中有用的变量
    BOOL GetR14Header(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos);
    //取得实体层结构/层全部数据存储结构
    SDxfLayerData* GetLayerData(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos);
    //============================================================================================================

    //根据字体样式查是否有对应的大字库
    std::string GetBigFont(std::string mTextStyle, double& mWidth);
    //根据大字库名查系统中是否有该字库，有则返回含文件名的全路经，无则返回空
    std::string GetFilePath(const std::string& mBigFontName, std::string& mTxtFontName);
    std::string GetOnlyFilePath(const std::string& mBigFontName, std::string& mTxtFontName);

public:
    //查找图层ID
    int GetLayerID(const std::string& layername);
    //返回图层数
    int GetLayerNumber();
    //返回图层颜色
    long GetLayerColor(int index);
    //返回图层线型
    std::string GetLayerLineType(int index);
    //返回图层名
    std::string GetLayerName(int index);
    //返回图层开闭状态
    bool GetLayerOpenClose(int index);

    //protected:
public:

    int					DefLayerNumber;		//DXF文件中的层数
    Dxf_Layer* mDxf_Layer;			//层信息数据
    int					DefLineNumber;		//DXF文件中的线形数
    Dxf_LineDefine* mDxf_LineDefine;	//线定义数据
    int					DxfFontStyleNumber;	//字样式数量
    Dxf_FontStyle* mDxf_FontStyle;		//字样式结构
    SDxfLayerData* mDxf_LayerData;		//实体数据
    int					m_nBlockCount;		//文件中包含的块数

    SDxfBlockData* m_blockDataArr;		//块描述数据
    std::vector<SDxfBlockData> m_blockDataVec;		//块描述数据

    SDxfHeader			mDxfR14Header;		//R14头文件变量数据
    SDxfLayerDataOut* mDxfLayerDataOut;	//输出数据结构
    int* EntitesNumber;		//输出实体个数统计

    std::map<std::string, BlockInfo> m_infoMap;
    std::map<std::string, InsertInfo> m_insertInfoMap;
};

/*-----------------------------------------------
   SMidGroup 结构定义中 shapeDataType
   为MID_SHAPE_DATA_LINE 则 所属的SMidGroup
   结构中 SMidLine * line有效,反之void*Data有效
------------------------------------------------*/
enum MID_SHAPE_DATA_TYPE {
    MID_SHAPE_DATA_LINE = 0,
    MID_SHAPE_DATA_IMAGE
};

/*-----------------------------------------------
    SMidShape  结构定义中  property
    MID_SHAPE_PROPERTY_LINE  表明所跟数据为线段数据
    MID_SHAPE_PROPERTY_POINT 表明所跟数据为打点数据
    注意在打点数据模式下线结构里首尾点
    坐标相同，另外打点坐标一个SMidShape
    结构只能容纳一个点。
------------------------------------------------*/
enum MID_SHAPE_PROPERTY {
    MID_SHAPE_PROPERTY_LINE = 0,
    MID_SHAPE_PROPERTY_POINT,
    MID_SHAPE_PROPERTY_ELIPSE,
    MID_SHAPE_PROPERTY_BEZLINE,
    MID_SHAPE_PROPERTY_ARC
};

/*----------------------------------------------
   线段结构property，定义线段结构的属性
   MID_LINE_PROPERTY_NORMAL 普通线段
   MID_LINE_PROPERTY_INCLINE    坡度方式，则StartPro表示线段开始光强
                            EndPro表示线段结束光强

   MID_LINE_PROPERTY_CHANGE_LIGHT 把当前光强立即改变为StartPro表示的光强大小
-----------------------------------------------*/
enum MID_LINE_PROPERTY {
    MID_LINE_PROPERTY_NORMAL = 0,
    MID_LINE_PROPERTY_INCLINE,
    MID_LINE_PROPERTY_CHANGE_LIGHT,
    MID_LINE_PROPERTY_NO_LIGHT
};

/*----------------------------------------------
    组定义中的WorkMethod
    Mac_Forbid禁止输出
    Mac_Border勾边
    Mac_OriBorder原线输出，在位图模式下有效
    Mac_MaleCaver阳刻
    Mac_FemaleCaver阴刻
-----------------------------------------------*/
enum GROUP_WORK_METHOD {
    Mac_Forbid = 0,			//禁止输出
    Mac_Border,				//勾边
    Mac_SweepCaver
};

/*********************************************
本结构用于记录位图的头信息
*********************************************/
struct SMidBitmapInfo {     //
    char	 szPathName[260];                 //位图决对路径和文件名字
    long     TWidth;                       //每行所占实际字节宽度
    long     pixWidth;                     //图象像素宽
    long     pixHeight;                    //图象高
    long     mapBitCount;                  //图象位数
    long     fileSize;                     //文件总长度
    long     xPelsPerMeter;                //水平分辨率
    long     yPelsPerMeter;                //垂直分辨率
    long     RGBQUADNum;                   //RGBQUAD个数
    RGBQUAD* pRgb;
    long     dataSize;                     //图像数据长度
    long     errorCode;                    //暂时保留
    long     reserve;                      //保留

    SMidBitmapInfo() :
        TWidth(0),
        pixWidth(0),
        pixHeight(0),
        mapBitCount(0),
        fileSize(0),
        xPelsPerMeter(0),
        yPelsPerMeter(0),
        RGBQUADNum(0),
        pRgb(NULL),
        dataSize(0),
        errorCode(0),
        reserve(0) {
        memset(szPathName, 0, 260);
    }
};

/*********************************************
本结构用于记录一个完整位图
*********************************************/
struct SMidBitmap {             //位图数据保存结构
    BYTE* lpMapData;                //位图的数据
    SMidBitmapInfo	info;                //位图信息

    double		startx;
    double		starty;
    double		width;
    double		height;
    int			blockNum;

    SMidBitmap* next;

    SMidBitmap() :
        next(NULL),
        lpMapData(NULL),
        startx(0),
        starty(0),
        width(0),
        height(0),
        blockNum(0) {
    }
};

//文件的位置消息
struct PICPOS {          //位图数据保存结构
    double width;
    double height;
    double xStart;
    double yStart;  //左下角
    PICPOS() {
        width = 0;
        height = 0;
        xStart = 0;
        yStart = 0;
    }
};

#define PICPOS_SIZE  sizeof(PICPOS) //(sizeof(long)+4*sizeof(double))

/*********************************************
本结构为线段结构定义
在通常情况下StartPro，EndPro均无意义
*********************************************/
typedef struct SMidLine {
    MID_LINE_PROPERTY	nProperty;      //指明本结构属性，如定义StartPro含义等（参阅ymBasicMacro.h宏定义
    short int	StartPro;				//线段开始属性，比如用于渐变色
    short int	EndPro;					//线段结束属性

    double		x1;
    double		y1;
    double		z1;

    double		x2;
    double		y2;
    double		z2;
    double		startAngle;
    double		endAngle;
    SMidLine* prev;
    SMidLine* next;
public:
    static SMidLine* Instance();
    static void		Release(SMidLine* pMidLine);
    BOOL IsLine();
private:
    SMidLine();
    ~SMidLine();
    void Init();
}*PSMidLine;

/******************************************
组属性设置
相关定义可参阅ymBasicMacro.h宏定义
记录各种雕刻参数
它是下面SMidGroup结构的一个成员
******************************************/
enum SWEEP_TYPE {
    SWEEP_SingleHori = 0,
    SWEEP_DoubleHori,
    SWEEP_SingleVert,
    SWEEP_DoubleVert
};
//激光功率
struct SLaserPower {
    BOOL	bEnable;
    double	dLightMax;	//最大功率，值0~100以内
    double	dLightMin;	//最小功率，值0~100以内
    SLaserPower() {
        bEnable = TRUE;
        dLightMax = 0;
        dLightMin = 0;
    }
};
struct SMidGroupInfo {
    GROUP_WORK_METHOD	workMethod;		//工作方式，勾边 清扫 禁止输出等
    int			nGroupNum;				//组号
    SWEEP_TYPE	sweepType;				//清扫方式，水平双向，垂直单向等
    double		dSpeedBig;				//最大运行速度 (mm/s)毫米每秒<=0 默认速度
    double		dSpeedSmall;				//最小运行速度 (mm/s)

    SLaserPower	laser1;
    SLaserPower	laser2;
    SLaserPower	laser3;
    SLaserPower	laser4;

    double		dHitPointTime;			//如果能打点，则打点时间毫秒为单位
    double		dLaserOpenDelay;		//激光开延长 ,单位:mss
    double		dLaserCloseDelay;		//激光关延时

    BOOL		bBlow;					//是否吹气

    int			nBreakupIndex;			//超幅面的索引
    SMidGroupInfo() {
        nGroupNum = 0;
        workMethod = Mac_Border;
        sweepType = SWEEP_SingleHori;
        dSpeedBig = 0;
        dSpeedSmall = 0;
        dHitPointTime = 0;
        dLaserCloseDelay = 0;
        dLaserOpenDelay = 0;
        bBlow = FALSE;
        nBreakupIndex = 0;
    }
};

/******************************************
SMidDxfText
中间文字结构

******************************************/
struct SMidDxfText {			//文字结构
    char* pszText;				 //1-文字  *

    double	dxf_X;
    double	dxf_Y;

    double  dTextHeight;			//40 字高
    double  dTextWidth;				//41 X方向比例
    double  dRoundAngle;			//50 标记角度
    long    nColor;					//颜色号
    char* pszTextStyle;			//字体样式
    int     nTextsHorizontal;		//72 水平对齐方式

    SMidDxfText* next;

    SMidDxfText() {
        dxf_X = 0.0;
        dxf_Y = 0.0;

        next = NULL;
        pszText = NULL;

        dRoundAngle = 0.0;
        dTextWidth = 1.0;
        dTextHeight = 1.0;
        nTextsHorizontal = 0;
        nColor = 0;					//RGB(255,255,255);
        pszTextStyle = NULL;
        SetTextStyle("STANDARD");
    };
    void SetTextStyle(const std::string& szText) {
        if (pszTextStyle) {
            delete[]pszTextStyle;
            pszTextStyle = NULL;
        }
        pszTextStyle = new char[szText.size() + 1];
        strcpy(pszTextStyle, szText.c_str());
    }
    void SetText(const std::string& szText) {
        if (pszText) {
            delete[]pszText;
            pszText = NULL;
        }
        pszText = new char[szText.size() + 1];
        strcpy(pszText, szText.c_str());
    }
    std::string	GetText() {
        if (pszText) {
            return pszText;
        }
        return "";
    }
    std::string	GetTextStyle() {
        if (pszTextStyle) {
            return pszTextStyle;
        }
        return "";
    }
    void Release() {
        if (pszText) {
            delete[]pszText;
            pszText = NULL;
        }
        if (pszTextStyle) {
            delete[]pszTextStyle;
            pszTextStyle = NULL;
        }
    }
};

typedef struct SMidShape {
    MID_SHAPE_PROPERTY	nProperty;      //属性 看宏定义
    uint64_t	layerId = 0;			//层号
    long		nColor = 0;				//实体颜色
    double		smallx;					//最小x
    double		smally;					//最小y
    double		smallz;					//最小z
    double		bigx;					//最大x
    double		bigy;					//最大y
    double		bigz;					//最大z
    BOOL		bOutLayer;				//是否是外层(用于由内到外排序时存放内外层关系)

    SMidLine* line;
    void* data;		//位图数据
    SMidShape* prev;
    SMidShape* next;
    void* pShape;		//图形对象

public:
    static SMidShape* Instance();
    static void		Release(SMidShape* pMidShape);

    BOOL IsClosed();
private:
    SMidShape();
    ~SMidShape();
    void Init();
}*PSMidShape;

/****************************************
struMidGroup定义
****************************************/
typedef struct SMidGroup {
public:
    SMidGroupInfo		info;
    void* reserve;       //预留
    MID_SHAPE_DATA_TYPE	shapeDataType;
    SMidShape* shape;
    SMidGroup* prev;
    SMidGroup* next;

public:
    static SMidGroup* Instance();
    static void			Release(SMidGroup* pMidGroup);
private:
    SMidGroup();
    ~SMidGroup();
    void Init();
}*PSMidGroup;

//文件的其他消息
struct SMidFilesOldInfo {
    PICPOS* pPicPos;
    int				uPicCount;
    COLORREF* pAiColorPen; //pVectorFileData中的每个组的颜色值对应pAiColorPen[pVectorFileData->Param.GroupNum]
    int				uPenCount;

    SMidFilesOldInfo() {
        pPicPos = NULL;
        uPicCount = 0;
        pAiColorPen = NULL;
        uPenCount = 0;
    }
};

struct SMidFilesData {
    SMidGroup* pMidGroup;
    SMidBitmap* pMidBitmap;
    SMidDxfText* pMidDxfText;
    SMidFilesOldInfo	OddInfo;
    char				szVer[64];
    SMidFilesData() {
        pMidGroup = NULL;
        pMidBitmap = NULL;
        pMidDxfText = NULL;
        memset(szVer, 0, 64);
    }
};

//两个宏同时修改
//#define DIVIDECOUNT  10    //2的10次方等于1024
#define COUNT_PER_CIRCLE	 1024  //把圆周分成多少等份
class CRWDxf
{
public:
    CRWDxf();
    virtual ~CRWDxf();

    void GetEntitydata(SDxfEntity* mEntity, SMidGroup** ppParamGroup, BOOL bOutNote, BOOL bOutText, SMidDxfText*& pMidText);
    void GetOutData(SMidGroup** group, BOOL bOutNote, BOOL bOutText, SMidDxfText*& pMidText);
    void SaveDxfPLineToGroup(dxf_Point* dp, long count, long color, SMidGroup** pParamGroup);
    void SaveDxfXLineToGroup(dxf_Point* pParamDxfPoint1, dxf_Point* pParamDxfPoint2, long color,
        SMidGroup** ppParamGroup, SMidShape* pParamShape,
        SMidShape** ppReturnShape);
    void SaveDxfPointToGroup(dxf_Point* pParamDxfPoint, SMidGroup** ppParamGroup);
    int GetPenNum(long Color);
    BOOL Loaddxffile(const std::wstring& Dxf_Filename, double duLinePresion);
    void InsertGroup(SMidGroup** inGroup, SMidGroup** insertGroup);
    void LWPConvert(dxf_LWPLine* dxf_lwp, dxf_PLine* Line, double Precision);
    void convert(double x1, double y1, double x2, double y2, double AngleL,
        double* Centx, double* Centy, double* stAngle, double* edAngle, double* r);

    double CalculateAzimuth(double x1, double y1, double x2, double y2);
    double CalculateAzimuth0(double x1, double y1, double x2, double y2);
    inline double StampLength(double value);
    inline double AllPointLength(int PointNumber, dxf_Point* mPoint);

    inline void LengthRadian(dxf_Point beginpoint, dxf_Point endpoint, double& length, double& radian);
    inline double RowLength(double lvalue, double mGrapScale);
    inline void Multiple(double PointLength, double RowLength, int& multiple, double& difference);
    inline void EndPoint(dxf_Point BeginPoint, double Length, double Radian, dxf_Point& EndPoint);
    inline double FirstStampLength(double value, double difference);

    void AnalyzeLine(int PointNumber, dxf_Point* mPoint, int mMentNumber, std::string mLineDefine,
        double mTLineLengh, int LineColor, SMidGroup** ppParamGroup, double duLineRatio);
    std::string IsSingLine(std::string LineName, int& mType, int& mMentNumber, double& mTLineLengh, DXF_LINE_TYPE_LIST& list);

public:

    double m_duLinePresion; // 曲线精度, 0～100, 百分比

    SDxfHeader			m_DxfHeader;
    DXF_LINE_TYPE_LIST	m_dxfLineDefList;

    CDxfBase			m_dxfTrim;

protected:
    void EllipseLine(double stAngle, double edAngle, double precision,
        double Ratio, double Lcoorx, double Lcoory,  //长轴坐标相对中心点
        double CentX, double CentY, dxf_PLine* Line, BOOL Dir);//返回
    void CircleLine(double stAngle, double edAngle, double precision, //角度
        double Radius, double CentX,
        double CentY, dxf_PLine* Line, BOOL Dir);//返回坐标点数
    void FindGroup(SMidGroup* const CurGroup, int PenNum, SMidGroup** FindedGroup);

    void  SaveAnalyzedLineToGroup(dxf_PLine* pLine, SMidGroup** ppParamGroup, double duLineRatio);

    //////////////////////////////////增加/////////////////////////////////////////////////
    void SaveBSLineToGroup(dxf_SPLine* pSPline, SMidGroup** ppParamGroup);
    void SaveLWPLineToGroup(dxf_LWPLine* dxf_lwp, SMidGroup** ppParamGroup);
    void DivideEllipseToLine(dxf_Ellipse* pEllipse, SMidShape** ppGonShape);
    void DivideOneCirIntoLine(double duCenterX, double duCenterY, double duRaius,
        double duSAngle, double duEAngle,
        SMidShape** ppGonShape, BOOL Dir);

    void DivideCircleToLine(double duCenterX, double duCenterY, double duRaius, SMidShape** ppGonShape);
    //////////////////////////////////////////////////////////////////////////////////////

    void SaveLinesToGroup(SMidGroup** pParamGroup, SMidShape** pGonShape, long color);
    /*void DivideOneCirIntoLine(double duCenterX, double duCenterY, double duRaius,
        double duSAngle, double duEAngle,
        SMidShape** ppGonShape, double duMaxLen, BOOL Dir);*/

    inline double	CosValue(int i);
    inline double	SinValue(int i);
};

namespace MAX_PHOTONICS {
    //线段轨迹类型
    enum PathType
    {
        DOT,									//点
        LINE,									//直线
        CLOCKWISE_ARC,							//顺时针圆弧
        COUNTER_CLOCKWISE_ARC					//逆时针圆弧
    };

    //线段工艺类型
    enum TechType {
        NONE,									//无工艺
        LEAD_IN,								//引入线
        LEAD_MID,								//轮廓中引线
        LEAD_OUT,								//引出线
        MICRO,									//微连
        COLD_POINT,								//冷却点
        GROOVE,									//坡口
        SHARE_EDGE,								//共边
        FLY_CUT_ON,                             //飞切开光段
        FLY_CUT_OFF,                            //飞切关光段
        LOCATION,                               //空移
        OVER_CUT								//过切
    };

    //点
    class Point {
    public:
        Point() {}
        Point(double __x, double __y, double __z = DBL_MAX) :
            x(__x),
            y(__y),
            z(__z) {
        }
        double x = DBL_MAX;
        double y = DBL_MAX;
        double z = DBL_MAX;
    };

    //线段
    struct Section {
        Point				start;							//线段起点
        Point				end;							//线段终点
        Point				center;							//线段圆心（若线段是圆弧类型则须填充）
        PathType			pathType = PathType::DOT;		//线段类型（点，直线，顺时针圆弧，逆时针圆弧）
        TechType			techType = TechType::NONE;		//线段工艺（无工艺，引线，微连）
        unsigned	        lineNum;                        //轨迹跟踪用
    };

    //单个图形（连续轨迹）
    struct Entity {
        bool				close = true;					//是否是封闭图形
        bool				activated = false;				//是否激活
        unsigned			layer = 0xffffffff;				//图形所在图层索引
        Point				minPoint;						//图形所在边框左下角顶点（走边框用）
        Point				maxPoint;						//图形所在边框右上角顶点（走边框用）
        std::deque<Section> sections;						//图形中的线段队列
    };
}

template<typename _Point>
double GetAngle(const _Point& point, const _Point& center) {
    // 计算向量OP的x、y分量
    double dx = point.x - center.x;
    double dy = point.y - center.y;

    // 计算角度theta (弧度)
    double theta = atan2(dy, dx);

    // 将弧度转换为角度，并调整到0-360度范围内
    double angle = theta * 180 / PI;
    if (angle < 0) {
        angle += 360;
    }

    return angle;
}

#define FIT_LNE 0
#define FIT_ARC_FOR 1
#define FIT_ARC_REV 2
class FitLineArc
{
public:
    FitLineArc() {}
    FitLineArc(uint8_t __type, const FILE_OUTPUT::Point& __start, const FILE_OUTPUT::Point& __end, const FILE_OUTPUT::Point& __center = FILE_OUTPUT::Point()) :
        pathType(__type), start(__start), end(__end), center(__center) {
    }
    FitLineArc(uint8_t __type, const PointF& __start, const PointF& __end, const PointF& __center = PointF()) :
        pathType(__type), start({ __start.X, __start.Y }), end({ __end.X, __end.Y }), center({ __center.X, __center.Y }) {
    }
    FitLineArc(uint8_t __type, const INNER::Point& __start, const INNER::Point& __end, const INNER::Point& __center = INNER::Point()) :
        pathType(__type)
    {
        memcpy(&start, &__start, sizeof(INNER::Point));
        memcpy(&end, &__end, sizeof(INNER::Point));
        memcpy(&center, &__center, sizeof(INNER::Point));
    }
    FILE_OUTPUT::Point start;
    FILE_OUTPUT::Point end;
    FILE_OUTPUT::Point center;
    uint8_t pathType = FIT_LNE;
    uint64_t reserved[3]{ 0 };

	FitLineArc& operator= (const INNER::Section& other)
	{
		memcpy(&start, &other.start, sizeof(FILE_OUTPUT::Point));
		memcpy(&end, &other.end, sizeof(FILE_OUTPUT::Point));
		memcpy(&center, &other.center, sizeof(FILE_OUTPUT::Point));
		pathType = other.pathType;
		reserved[0] = other.controls[0].x;
		reserved[1] = other.controls[1].x;
		return *this;
	}

	uint8_t getPathType() const
	{
		return pathType % 10;
	}

    void autoSetDir()
    {
        double angle1 = GetAngle(start, center);
        double angle2 = GetAngle(end, center);
        double delta = 0.0;
        if (angle1 < angle2) pathType = FIT_ARC_REV;
        if (pathType == FIT_ARC_REV)
        {
            delta = angle2 - angle1;
            if (delta > 180)
            {
                pathType = FIT_ARC_FOR;
            }
        }
        else
        {
            delta = angle1 - angle2;
            if (delta > 180)
            {
                pathType = FIT_ARC_REV;
            }
        }
    }
    void shiftPos(double shiftX, double shiftY)
    {
        start.x += shiftX;
        start.y += shiftY;
        end.x += shiftX;
        end.y += shiftY;
        center.x += shiftX;
        center.y += shiftY;
    }
};
std::vector<FitLineArc> bezier_to_lines_arcs(const FILE_OUTPUT::Point& p0, const FILE_OUTPUT::Point& p1, const FILE_OUTPUT::Point& p2, const FILE_OUTPUT::Point& p3, double epsilon);
std::vector<FitLineArc> bezier_to_lines_arcs(const PointF& __p0, const PointF& __p1, const PointF& __p2, const PointF& __p3, double epsilon);
std::vector<FitLineArc> bezier_to_lines_arcs(const INNER::Point& __p0, const INNER::Point& __p1, const INNER::Point& __p2, const INNER::Point& __p3, double epsilon);
bool ConvertToLines(GraphicsPath* pGP, std::vector<FitLineArc>& __sections, double epsilon);
std::vector<FitLineArc> points_to_lines_arcs(const std::vector<FILE_OUTPUT::Point> __points, double epsilon);
std::vector<FitLineArc> getBoundsEx(const std::vector<FitLineArc>& sections);
template<typename _FileData>
void transformLineArcs(_FileData* __data, double epsilon, uint64_t low = SIZE_MAX, uint64_t high = SIZE_MAX)
{
	if (low == SIZE_MAX) low = 0;
	if (high == SIZE_MAX) high = __data->entities.size() - 1;
	using ElementType = decltype(__data->entities[0].sections);
	FitLineArc lineArc;
	std::vector<FitLineArc> lineArcs;
	FILE_OUTPUT::Entity entity;
	FILE_OUTPUT::Section sec;
	int8_t isBezier = -1;
	for (size_t i = low; i <= high; i++)
	{
		isBezier = -1;
		entity.layer = __data->entities[i].layer;
		entity.sections.clear();
		lineArcs.clear();
		for (size_t j = 0; j < __data->entities[i].sections.size(); j++)
		{
			if ((int)__data->entities[i].sections[j].pathType % 10 == (int)FILE_OUTPUT::BEZIER)
			{
				if (isBezier == -1) isBezier = 1;
				auto bezierFit = bezier_to_lines_arcs(
					__data->entities[i].sections[j].controls[0],
					__data->entities[i].sections[j].controls[1],
					__data->entities[i].sections[j].controls[2],
					__data->entities[i].sections[j].controls[3],
					epsilon);
				if (bezierFit.size() == 1)
				{
					if (Equal_Point2(bezierFit[0].start, bezierFit[0].end))
					{
						bezierFit.clear();
					}
				}
				lineArcs.insert(lineArcs.end(), bezierFit.begin(), bezierFit.end());
			}
			else
			{
				//整圆
				if ((int)__data->entities[i].sections[j].pathType % 10 == (int)FILE_OUTPUT::CIRCLE)
				{
					double centerx = __data->entities[i].sections[j].center.x;
					double centery = __data->entities[i].sections[j].center.y * -1;
					double width = __data->entities[i].sections[j].longRadius * 2;
					double height = __data->entities[i].sections[j].shortRadius * 2;

                    GraphicsPath* CurPath = new GraphicsPath;
                    CurPath->AddEllipse((REAL)(centerx - width / 2), (REAL)(centery - height / 2),
                        (REAL)width, (REAL)height);

					std::vector<FitLineArc> arcSections;
					ConvertToLines(CurPath, arcSections, epsilon);
					lineArcs.insert(lineArcs.end(), arcSections.begin(), arcSections.end());
				}
				else
				{
					isBezier = 0;
					lineArc.pathType = __data->entities[i].sections[j].pathType;
					lineArc.start.x = __data->entities[i].sections[j].start.x;
					lineArc.start.y = __data->entities[i].sections[j].start.y;
					lineArc.start.z = __data->entities[i].sections[j].start.z;
					lineArc.end.x = __data->entities[i].sections[j].end.x;
					lineArc.end.y = __data->entities[i].sections[j].end.y;
					lineArc.end.z = __data->entities[i].sections[j].end.z;
					lineArc.center.x = __data->entities[i].sections[j].center.x;
					lineArc.center.y = __data->entities[i].sections[j].center.y;
					lineArc.center.z = __data->entities[i].sections[j].center.z;
					lineArc.reserved[0] = __data->entities[i].sections[j].controls[0].x;
					lineArc.reserved[1] = __data->entities[i].sections[j].controls[1].x;
					lineArc.reserved[2] = __data->entities[i].sections[j].shortRadius;
					lineArcs.push_back(lineArc);
				}
			}
		}
		//如果贝塞尔拟合结果全是直线，则尝试直接用直线终点拟合
		if (isBezier == 1)
		{
			bool allLine = true;
			for (const auto& item : lineArcs)
			{
				if (item.getPathType() != FIT_LNE)
				{
					allLine = false;
					break;
				}
			}
			if (allLine && lineArcs.size() > 5)
			{
				std::vector<FILE_OUTPUT::Point> points;
				points.push_back(lineArcs[0].start);
				for (const auto& item : lineArcs)
				{
					points.push_back(item.end);
				}
				lineArcs = points_to_lines_arcs(points, epsilon);
			}
		}
		for (const auto& fit : lineArcs)
		{
			sec.pathType = (FILE_OUTPUT::PathType)fit.pathType;
			sec.start = fit.start;
			sec.end = fit.end;
			sec.center = fit.center;
			sec.controls[0].x = fit.reserved[0];
			sec.controls[1].x = fit.reserved[1];
			sec.controls[0].x += 0.1;
			sec.controls[1].x += 0.1;
			sec.shortRadius = fit.reserved[2];
			entity.sections.push_back(sec);
		}

        typename ElementType::value_type section;
        if (entity.sections.empty())
        {
            if (!__data->entities[i].sections.empty())
            {
                section.start = __data->entities[i].sections[0].start;
                section.end = section.start;
                __data->entities[i].sections.clear();
                __data->entities[i].sections.push_back(section);
            }
        }
        else
        {
            __data->entities[i].sections.clear();
            for (const auto& sec : entity.sections)
            {
                memcpy(&section, &sec, sizeof(sec));
                __data->entities[i].sections.push_back(section);
            }
        }
    }
}

class Line
{
public:
    Line() {}
    Line(const INNER::Point& __start, const INNER::Point& __end) :
        start(__start),
        end(__end) {
    }
    INNER::Point start;
    INNER::Point end;
};

//三点画圆
template<typename _Point>
bool circleFromThreePoints(const _Point& p1, const _Point& p2, const _Point& p3,
    double& cx, double& cy, double& r) {
    // 判断三点是否共线
    if (Equal_Zero((p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x))) {
        return false; // 三点共线，无法确定唯一圆
    }

    // 构造系数矩阵和常数向量
    Eigen::Matrix3d A;
    Eigen::Vector3d b;
    A << p1.x, p1.y, 1,
        p2.x, p2.y, 1,
        p3.x, p3.y, 1;
    b << -(p1.x * p1.x + p1.y * p1.y),
        -(p2.x * p2.x + p2.y * p2.y),
        -(p3.x * p3.x + p3.y * p3.y);

    // 解线性方程组
    Eigen::Vector3d x = A.colPivHouseholderQr().solve(b);

    // 计算圆心和半径
    cx = -x(0) / 2;
    cy = -x(1) / 2;
    r = sqrt(cx * cx + cy * cy - x(2));

    return true;
}

// 计算两点之间的距离
template<typename _Point>
double distance(const _Point& p1, const _Point& p2) {
    return std::sqrt(std::pow(p1.x - p2.x, 2) + std::pow(p1.y - p2.y, 2));
}

//求弧长
template<typename _Point, typename _PathType>
double calculateArcLength(const _Point& center, const _Point& p1, const _Point& p2, _PathType pathType)
{
    bool isClockwise = true;
    if ((int)pathType == 2)
    {
        isClockwise = false;
    }
    // 计算半径
    double radius = sqrt(pow(p1.x - center.x, 2) + pow(p1.y - center.y, 2));

    // 计算两条半径与x轴的夹角（弧度）
    double angle1 = GetAngle(p1, center);
    double angle2 = GetAngle(p2, center);

    // 计算圆心角
    double centralAngle = fabs(angle2 - angle1);

    if (!isClockwise)
    {
        if (angle1 > angle2)
        {
            centralAngle = 360 - centralAngle;
        }
    }
    else
    {
        if (angle1 < angle2)
        {
            centralAngle = 360 - centralAngle;
        }
    }
    centralAngle = centralAngle * PI / 180;

    // 计算弧长
    return radius * centralAngle;
}

//计算弓高
template<typename _Point>
double calculateArcHeight(const _Point& center, const _Point& p1, const _Point& p2, bool isClockwise) {
    // 计算半径向量
    double vector1x = p1.x - center.x;
    double vector1y = p1.y - center.y;
    double vector2x = p2.x - center.x;
    double vector2y = p2.y - center.y;

    // 计算向量夹角的余弦值
    double cosTheta = (vector1x * vector2x + vector1y * vector2y) /
        (sqrt(vector1x * vector1x + vector1y * vector1y) *
            sqrt(vector2x * vector2x + vector2y * vector2y));

    // 计算圆心角（弧度）
    double centralAngle = acos(cosTheta);

    // 根据顺逆时针方向调整圆心角
    if (!isClockwise && centralAngle > PI) {
        centralAngle = 2 * PI - centralAngle;
    }
    else if (isClockwise && centralAngle < PI) {
        centralAngle = 2 * PI - centralAngle;
    }

    // 计算半径
    double radius = sqrt(vector1x * vector1x + vector1y * vector1y);

    // 计算弦长
    double chordLength = sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2));

    // 计算弓高
    double arcHeight = radius - sqrt(radius * radius - pow(chordLength / 2, 2));

    // 优弧处理
    INNER::PathType pathType = INNER::COUNTER_CLOCKWISE_ARC;
    if (isClockwise) pathType = INNER::CLOCKWISE_ARC;
    double arcLength = calculateArcLength(center, p1, p2, pathType);
    if (arcLength > radius * PI)
    {
        arcHeight = 2 * radius - arcHeight;
    }

    return arcHeight;
}

bool doubleEqualTo(double __val, double __ref);

// 计算直线的斜率
template<typename _Point>
double lineSlope(const _Point& p1, const _Point& p2, double tol = 0.001) {
    if (fabs(p1.x - p2.x) < tol) {
        // 如果两点横坐标相等，则直线垂直于x轴，斜率不存在
        return DBL_MAX;
    }
    else {
        return (p2.y - p1.y) / (p2.x - p1.x);
    }
}

// 判断向量是否共线 (向量叉积为0)
template<typename _Point>
bool isCollinear(const _Point& a, const _Point& b, const _Point& c) {
    return fabs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) < 1e-3;
}

// 用于表示直线和圆弧
typedef struct LineAndArc
{
    int type;	// 类型
    INNER::Point p1;	// 直线的起点或者圆弧的起点
    INNER::Point p2_O;	// 直线的终点或者圆弧的圆心点
    double angle;
}strLineAndArc, * pStrLineAndArc;

#define LAAI_LINE	1
#define LAAI_ARC	2

// 求2点的最大值和最小值
#define MAX_VAR(a, b)	((a) > (b) ? (a) : (b))
#define MIN_VAR(a, b)	((a) < (b) ? (a) : (b))
bool fnPointOnArc(const strLineAndArc& laa, const INNER::Point& p);
void writeArcInfo(INNER::Section& sec);
// 判断点P是否在弧段AB上
template<typename _Point>
bool isPointOnArc(const _Point& __point, const _Point& __arcStart, const _Point& __arcEnd, const _Point& __arcCenter, int __pathType, double tol = 1e-3)
{
    INNER::Point point;
    memcpy(&point, &__point, sizeof(INNER::Point));
    strLineAndArc arc;
    arc.type = LAAI_ARC;
    INNER::Point center;
    double radius = 0.0;
    INNER::Section sec;
    memcpy(&sec.start, &__arcStart, sizeof(INNER::Point));
    memcpy(&sec.end, &__arcEnd, sizeof(INNER::Point));
    memcpy(&sec.center, &__arcCenter, sizeof(INNER::Point));
    sec.pathType = (INNER::PathType)__pathType;
    writeArcInfo(sec);
    radius = sec.longRadius;
    center = sec.center;
    arc.angle = sec.dAngleStart - sec.dAngleEnd;
    arc.p1 = sec.start;
    arc.p2_O = center;
    if (fabs(distance(point, center) - radius) > tol)
    {
        return false;
    }
    return fnPointOnArc(arc, point);
}

// 判断点P是否在线段AB上
template<typename _Point>
bool isPointOnLine(const _Point& __point, const Line& __line, double tol = 1e-3)
{
    _Point p = __point;
    _Point a;
    _Point b;
    a.x = __line.start.x;
    a.y = __line.start.y;
    b.x = __line.end.x;
    b.y = __line.end.y;
    // 特殊情况：线段AB垂直于x轴
    if (fabs(a.x - b.x) < tol) {
        return (fabs(p.x - a.x) < tol) && ((a.y < p.y || fabs(a.y - p.y) < tol) && (p.y < b.y || fabs(p.y - b.y) < tol) || (b.y < p.y || fabs(b.y - p.y) < tol) && (p.y < a.y || fabs(p.y - a.y) < tol));
    }
    // || fabs( - ) < tol
    // 特殊情况：线段AB平行于x轴
    if (fabs(a.y - b.y) < tol) {
        return (fabs(p.y - a.y) < tol) && ((a.x < p.x || fabs(a.x - p.x) < tol) && (p.x < b.x || fabs(p.x - b.x) < tol) || (b.x < p.x || fabs(b.x - p.x) < tol) && (p.x < a.x || fabs(p.x - a.x) < tol));
    }
    // 一般情况：使用向量法
    return isCollinear(a, b, p) &&
        ((a.x < p.x || fabs(a.x - p.x) < tol) && (p.x < b.x || fabs(p.x - b.x) < tol) || (b.x < p.x || fabs(b.x - p.x) < tol) && (p.x < a.x || fabs(p.x - a.x) < tol)) &&
        ((a.y < p.y || fabs(a.y - p.y) < tol) && (p.y < b.y || fabs(p.y - b.y) < tol) || (b.y < p.y || fabs(b.y - p.y) < tol) && (p.y < a.y || fabs(p.y - a.y) < tol));
}

// 判断点P是否在线段(直线或圆弧)上
template<typename _Point, typename _Section>
bool isPointOnSection(const _Point& __point, const _Section& __section, double tol = 1e-3)
{
	bool ret = false;
	if (__section.pathType % 10 == INNER::LINE)
	{
		Line line;
		line.start = __section.start;
		line.end = __section.end;
		ret = isPointOnLine(__point, line, tol);
	}
	else if (__section.pathType % 10 == INNER::CLOCKWISE_ARC || __section.pathType % 10 == INNER::COUNTER_CLOCKWISE_ARC)
	{
		ret = isPointOnArc(__point, __section.start, __section.end, __section.center, __section.pathType % 10, tol);
	}
	return ret;
}

// 判断点P是否在轮廓上
template<typename _Point, typename _Entity>
uint64_t isPointOnEntity(const _Point& __point, const _Entity& __entity, double tol = 1e-3)
{
    uint64_t ret = UINT64_MAX;
    uint64_t secIdx = 0;
    if (!__entity.sections.empty())
    {
        for (const auto& sec : __entity.sections)
        {
            if (isPointOnSection(__point, sec, tol))
            {
                ret = secIdx;
                break;
            }
            ++secIdx;
        }
    }
    return ret;
}

// 求两条直线的交点
template<typename _Point>
_Point twoLineIntersection(const _Point& l1p1, const _Point& l1p2, const _Point& l2p1, const _Point& l2p2) {
    _Point ret;
    double A1 = l1p1.y - l1p2.y;
    double B1 = l1p2.x - l1p1.x;
    double C1 = l1p1.x * l1p2.y - l1p2.x * l1p1.y;
    double A2 = l2p1.y - l2p2.y;
    double B2 = l2p2.x - l2p1.x;
    double C2 = l2p1.x * l2p2.y - l2p2.x * l2p1.y;
    double x = 0.0;
    double y = 0.0;
    bool special = false;
    if (Equal_Float(A1, 0.0))
    {
        y = l1p1.y;
        x = (C2 + B2 * y) / A2 * -1;
        special = true;
    }
    if (Equal_Float(l1p1.x, l1p2.x))
    {
        x = l1p1.x;
        y = (C2 + A2 * x) / B2 * -1;
        special = true;
    }
    if (Equal_Float(l2p1.x, l2p2.x))
    {
        x = l2p1.x;
        y = (C1 + A1 * x) / B1 * -1;
        special = true;
    }
    if (!special)
    {
        double x1 = l1p1.x;
        double y1 = l1p1.y;
        double x2 = l1p2.x;
        double y2 = l1p2.y;
        double x3 = l2p1.x;
        double y3 = l2p1.y;
        double x4 = l2p2.x;
        double y4 = l2p2.y;

        double t = ((x3 - x1) * (y4 - y3) - (y3 - y1) * (x4 - x3)) / ((x2 - x1) * (y4 - y3) - (y2 - y1) * (x4 - x3));
        x = x1 + t * (x2 - x1);
        y = y1 + t * (y2 - y1);
    }
    ret.x = x;
    ret.y = y;
    return ret;
}

template<typename _Point>
void getOutPoint(const Line& __line, /*const*/_Point& __crossPoint, double __perpLength, _Point* __outPoint)
{
    _Point points[2];
    double x1 = __line.start.x, y1 = __line.start.y;
    double x2 = __line.end.x, y2 = __line.end.y;
    double xc = __crossPoint.x, yc = __crossPoint.y;
    bool special = false;
    if (Equal_Float(x1, x2))
    {
        points[0].x = xc + __perpLength;
        points[0].y = yc;
        points[1].x = xc - __perpLength;
        points[1].y = yc;
        special = true;
    }
    if (Equal_Float(y1, y2))
    {
        points[0].x = xc;
        points[0].y = yc + __perpLength;
        points[1].x = xc;
        points[1].y = yc - __perpLength;
        special = true;
    }
    if (!special)
    {
        double k = (y1 - y2) / (x1 - x2);
        double x = std::sin(std::atan(std::abs(k))) * __perpLength;
        double y = std::cos(std::atan(std::abs(k))) * __perpLength;
        if (k > 0)
        {
            points[0].x = xc + x;
            points[0].y = yc - y;
            points[1].x = xc - x;
            points[1].y = yc + y;
        }
        else
        {
            points[0].x = xc + x;
            points[0].y = yc + y;
            points[1].x = xc - x;
            points[1].y = yc - y;
        }
    }
    memcpy(__outPoint, points, sizeof(points));
}

// 计算两点构成的直线与 x 轴的夹角（单位：度）
template<typename _Point>
double getAngleWithXAxis(const _Point& p1, const _Point& p2) {
    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;

    double radians = std::atan2(dy, dx);  // 返回 [-π, π]
    double degrees = radians * 180.0 / PI;

    // 转换为非负角度 [0, 360)
    if (degrees < 0) {
        degrees += 360.0;
    }

    return degrees;
}

//求段长
template<typename _Section>
double distance(const _Section& __sec)
{
    double ret = 0.0;
    int pathType = __sec.pathType;
    pathType %= 10;
    if (pathType == 0)
    {
        ret = distance(__sec.start, __sec.end);
    }
    else if (pathType == 1 || pathType == 2)
    {
        if (distance(__sec.start, __sec.end) < 1e-4)
        {
            ret = 0;
        }
        else
        {
            ret = calculateArcLength(__sec.center, __sec.start, __sec.end, pathType);
        }
    }
    return ret;
}

//求轮廓长
template<typename _Section>
double distance(const std::vector<_Section>& __secs)
{
    double ret = 0.0;
    for (const auto& sec : __secs)
    {
        ret += distance(sec);
    }
    return ret;
}

//求轮廓长
template<typename _Section>
double distance(const std::deque<_Section>& __secs)
{
    double ret = 0.0;
    for (const auto& sec : __secs)
    {
        ret += distance(sec);
    }
    return ret;
}

//求一条线段上两点间的长度
template<typename _Section, typename _Point>
double distance(const _Point& pt1, const _Point& pt2, const _Section& sec)
{
    int pathType = sec.pathType;
    pathType %= 10;
    if (pathType == 0)
    {
        return distance(pt1, pt2);
    }
    else if (pathType == 1 || pathType == 2)
    {
        if (distance(sec.start, sec.end) < 1e-4)
        {
            return 0;
        }
        else
        {
            return calculateArcLength(sec.center, pt1, pt2, pathType);
        }
    }
}
uint8_t isCross(const INNER::Section& sec1, const INNER::Section& sec2, std::vector<INNER::Point>& __crossPoints);
uint8_t isCross(const INNER::Section& sec, const INNER::Entity& entity, std::vector<INNER::Point>& __crossPoints, double tol = 1e-4);
uint8_t isCross(const INNER::Entity& entity1, const INNER::Entity& entity2, std::vector<INNER::Point>& __crossPoints, double tol = 1e-4);
//射线法判定点是否在轮廓内
template<typename _Point>
bool isPointInEnt(const _Point& __point, const INNER::Entity& __ent)
{
    std::vector<INNER::Point> crossPointsTol;
    std::vector<INNER::Point> crossPoints;
    INNER::Section section;
    //向上射线
    _Point checkEndPoint = __point;
    checkEndPoint.y += 10000000;
    section.start = __point;
    section.end = checkEndPoint;
    section.pathType = INNER::LINE;
    bool samePoint = false;
    INNER::Section lastSec;
    for (const auto& sec : __ent.sections)
    {
        if (isCross(section, sec, crossPoints))
        {
            for (const auto& pt1 : crossPoints)
            {
                samePoint = false;
                for (const auto& pt2 : crossPointsTol)
                {
                    if (distance(pt1, pt2) < 1e-3)
                    {
                        samePoint = true;
                        lastSec = sec;
                        break;
                    }
                }
                if (!samePoint)
                {
                    if (distance(pt1, __point) > 1e-3)
                    {
                        crossPointsTol.push_back(pt1);
                        if (crossPointsTol.size() > 1)
                        {
                            if (lastSec.pathType == INNER::PathType::DOT)
                            {
                                lastSec = sec;
                            }
                            if (lastSec.pathType == INNER::PathType::LINE)
                            {
                                bool done = false;
                                if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.start) < 1e-3)
                                {
                                    if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.end) < 1e-3)
                                    {
                                        crossPointsTol.pop_back();
                                        done = true;
                                    }
                                }
                                if (!done)
                                {
                                    if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.start) < 1e-3)
                                    {
                                        if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.end) < 1e-3)
                                        {
                                            crossPointsTol.pop_back();
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (crossPointsTol.size() > 1)
    {
        if (lastSec.pathType == INNER::PathType::DOT)
        {
            lastSec = __ent.sections.back();
        }
        if (lastSec.pathType == INNER::PathType::LINE)
        {
            bool done = false;
            if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.start) < 1e-3)
            {
                if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.end) < 1e-3)
                {
                    crossPointsTol.pop_back();
                    done = true;
                }
            }
            if (!done)
            {
                if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.start) < 1e-3)
                {
                    if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.end) < 1e-3)
                    {
                        crossPointsTol.pop_back();
                    }
                }
            }
        }
    }
    if (crossPointsTol.size() == 0 || crossPointsTol.size() % 2 == 0)
    {
        return false;
    }

    //向右射线
    crossPointsTol.clear();
    crossPoints.clear();
    checkEndPoint = __point;
    checkEndPoint.x += 10000000;
    section.start = __point;
    section.end = checkEndPoint;
    section.pathType = INNER::LINE;
    samePoint = false;
    lastSec.pathType = INNER::PathType::DOT;
    for (const auto& sec : __ent.sections)
    {
        if (isCross(section, sec, crossPoints))
        {
            for (const auto& pt1 : crossPoints)
            {
                samePoint = false;
                for (const auto& pt2 : crossPointsTol)
                {
                    if (distance(pt1, pt2) < 1e-3)
                    {
                        samePoint = true;
                        lastSec = sec;
                        break;
                    }
                }
                if (!samePoint)
                {
                    if (distance(pt1, __point) > 1e-3)
                    {
                        crossPointsTol.push_back(pt1);
                        if (crossPointsTol.size() > 1)
                        {
                            if (lastSec.pathType == INNER::PathType::DOT)
                            {
                                lastSec = sec;
                            }
                            if (lastSec.pathType == INNER::PathType::LINE)
                            {
                                bool done = false;
                                if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.start) < 1e-3)
                                {
                                    if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.end) < 1e-3)
                                    {
                                        crossPointsTol.pop_back();
                                        done = true;
                                    }
                                }
                                if (!done)
                                {
                                    if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.start) < 1e-3)
                                    {
                                        if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.end) < 1e-3)
                                        {
                                            crossPointsTol.pop_back();
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (crossPointsTol.size() > 1)
    {
        if (lastSec.pathType == INNER::PathType::DOT)
        {
            lastSec = __ent.sections.back();
        }
        if (lastSec.pathType == INNER::PathType::LINE)
        {
            bool done = false;
            if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.start) < 1e-3)
            {
                if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.end) < 1e-3)
                {
                    crossPointsTol.pop_back();
                    done = true;
                }
            }
            if (!done)
            {
                if (distance(crossPointsTol[crossPointsTol.size() - 1], lastSec.start) < 1e-3)
                {
                    if (distance(crossPointsTol[crossPointsTol.size() - 2], lastSec.end) < 1e-3)
                    {
                        crossPointsTol.pop_back();
                    }
                }
            }
        }
    }
    if (crossPointsTol.size() == 0 || crossPointsTol.size() % 2 == 0)
    {
        return false;
    }
    return true;
}

//射线法判定点是否是外轮廓的点
template<typename _Point, typename _Entity>
bool isOutterPoint(const _Point& __point, const _Entity& __ent, double tol = 1e-3)
{
	INNER::Section section;
	//向上射线
	_Point checkEndPoint = __point;
	checkEndPoint.y += 10000000;
	section.start = __point;
	section.end = checkEndPoint;
	section.pathType = INNER::LINE;
	std::vector<INNER::Point> crossPoints;
	isCross(section, __ent, crossPoints);
	if (crossPoints.size() == 1) return true;

	//向右射线
	checkEndPoint = __point;
	checkEndPoint.x += 10000000;
	section.start = __point;
	section.end = checkEndPoint;
	section.pathType = INNER::LINE;
	isCross(section, __ent, crossPoints);
	if (crossPoints.size() == 1) return true;

	//向下射线
	checkEndPoint = __point;
	checkEndPoint.y -= 10000000;
	section.start = __point;
	section.end = checkEndPoint;
	section.pathType = INNER::LINE;
	isCross(section, __ent, crossPoints);
	if (crossPoints.size() == 1) return true;

	//向左射线
	checkEndPoint = __point;
	checkEndPoint.x -= 10000000;
	section.start = __point;
	section.end = checkEndPoint;
	section.pathType = INNER::LINE;
	isCross(section, __ent, crossPoints);
	if (crossPoints.size() == 1) return true;
	return false;
}
extern SMidFilesData g_DxfFilesData;
bool ReadDxfFile(CDxfBase& dxfTrim, const std::wstring& Dxf_Filename);
std::string convert(const wchar_t* __wstr);
std::wstring convert(const char* __str);
template<typename _Type, typename _Key>
struct acend {
    inline bool operator() (const _Type& __lft, const _Type& __rgt) {
        return (*((_Key*)(&__lft)) < *((_Key*)(&__rgt)));
    }
};

struct ClossElem
{
    INNER::Point clossPoint;
    std::pair<uint64_t, uint64_t> secs[2];
};

struct TrimTarget
{
	uint64_t trimEntIdx = UINT64_MAX;
	uint64_t keepEntIdx = UINT64_MAX;
	std::vector<std::pair<uint64_t, INNER::Point>> secIdxs;
};


//NC
#define MAX_AXIS_NUM                32
#define MOVE_MODE_DEFINITE          0
#define MOVE_MODE_RELATIVE          1
#define MOVE_TYPE_LOCA              0
#define MOVE_TYPE_LINE              1
#define MOVE_TYPE_CLOK              2
#define MOVE_TYPE_CNTR              3
#define MOVE_TYPE_NONE              9
#define UNIT_MILIMITRE              1
#define UNIT_INCH                   25.4

#define MCodeParSize				5
#define MCodeArraySize				5

typedef void(*ErrorHandleFunc)(int errId, int lineId, const std::string& code);

#pragma pack(1)
struct MCodeInfo
{
    int64_t	iMCode = 0;
    bool	bWaitFuncFinshed = false;

    double	aGeneralPar[MCodeParSize];
    int16_t iValidLength = 0;
};

struct MCodeInfoV2
{
    int16_t	iMCode = 0;
    bool	bWaitFuncFinshed = false;

    double	aGeneralPar[MCodeParSize];
    int16_t iValidLength = 0;
};
#pragma pack()

#pragma pack(1)
enum class BlockType : int16_t
{
    NONE = -1,
    PATH = 0,				//路径类型BLOCK
    TECHNIQUE = 1,				//工艺类型BLOCK
    //DELAY,					//时间延迟BLOCK
    MULTIPLE_PATH = 2          //M代码跟随轨迹执行
    //RESERVED
};

enum class Path_Type
{
    LOCATION = 0,
    LINE = 1,
    CLOCKWISE_ARC = 2,
    COUNTER_CLOCKWISE_ARC = 3,
    SPLINE = 4,
    NONE = -1
};

#define MAX_IPO_AXIS 6
#define MAX_AUX_AXIS 15
#define DIMENSION 2
struct Block_T  //需要精简
{
    struct ModalData
    {
        uint32_t		uiPlaneVector = 0;		//插补平面向量
        Path_Type		iPathType = Path_Type::NONE;		//Value defining the geometrical type of the object. MOVTYP (ENUM)
        double			fVel = 0;			//Target velocity to be reached (in path units/sec)?
        double			fAcc = 0;
        double			fDec = 0;
    };

    struct NonmodalData
    {
        int32_t			iObjNo = -1;					//block--id, 1-based
        int32_t			iSourceLineNo = -1;			//图元ID
        BlockType		eBlockType = BlockType::NONE;
        uint32_t		uiIPOVector = 0;			// If Z interpolation detected, NOT processed, transfer to Z Movement Mode.
        double			fStartPos[MAX_IPO_AXIS];			// start position (coordinates or angles) info for 32 axes.
        double			fDestPos[MAX_IPO_AXIS];			// dest position (coordinates or angles) info for 32 axes.
        double			fCircleCenter[DIMENSION];			// X - coordinate of circle center
        double			fAuxAxisDest[MAX_AUX_AXIS];
        double			fIpoAxisOffsetValue[MAX_IPO_AXIS];
        double			fAuxAxisOffsetValue[MAX_AUX_AXIS];
        //double			fCircleRadius = 0;			// Circle radius
        //double			fStartAngle = 0;			// Start angle in degree, oriented mathematically(0 = east, 90 = north, 180 = west, 270 = south)
        double			fApexAngle = 0;				// Apex angle of circle in degree(e.g. 90 = quarter of circle, 180 = semicircle)
        //double          fControlPoint[CONTROL_NUM][DIMENSION] = {0};  //控制点参数
        int16_t			iMCodeLength = 0;		//M代码长度， use the MCode of Interpolation as switch, if ON, check this array and process.
        MCodeInfo		iMCode[MCodeArraySize];	//M代码数据
    };

    ModalData			stModalData;
    NonmodalData		stNonmodalData;
};

struct BlockV2  //需要精简
{
    struct ModalData
    {
        uint32_t		uiPlaneVector = 0;		//插补平面向量
        Path_Type		iPathType = Path_Type::NONE;		//Value defining the geometrical type of the object. MOVTYP (ENUM)
        double			fVel = 0;			//Target velocity to be reached (in path units/sec)?
        double			fAcc = 0;
        double			fDec = 0;
    };

    struct NonmodalData
    {
        int32_t			iObjNo = -1;					//block--id, 1-based
        int32_t			iSourceLineNo = -1;			//图元ID
        BlockType		eBlockType = BlockType::NONE;
        uint32_t		uiIPOVector = 0;			// If Z interpolation detected, NOT processed, transfer to Z Movement Mode.
        double			fStartPos[MAX_IPO_AXIS];			// start position (coordinates or angles) info for 32 axes.
        double			fDestPos[MAX_IPO_AXIS];			// dest position (coordinates or angles) info for 32 axes.
        double			fCircleCenter[DIMENSION];			// X - coordinate of circle center
        double			fAuxAxisDest[MAX_AUX_AXIS];
        double			fIpoAxisOffsetValue[MAX_IPO_AXIS];
        double			fAuxAxisOffsetValue[MAX_AUX_AXIS];
        //double			fCircleRadius = 0;			// Circle radius
        //double			fStartAngle = 0;			// Start angle in degree, oriented mathematically(0 = east, 90 = north, 180 = west, 270 = south)
        double			fApexAngle = 0;				// Apex angle of circle in degree(e.g. 90 = quarter of circle, 180 = semicircle)
        //double          fControlPoint[CONTROL_NUM][DIMENSION] = {0};  //控制点参数
        int16_t			iMCodeLength = 0;		//M代码长度， use the MCode of Interpolation as switch, if ON, check this array and process.
        MCodeInfoV2		iMCode[MCodeArraySize];	//M代码数据
    };

    ModalData			stModalData;
    NonmodalData		stNonmodalData;
    uint8_t layer = 0;
    uint8_t cycle = 0;
    uint8_t techType = 0;
};
#pragma pack()

struct Block : Block_T
{
    uint8_t layer = 0;
    uint8_t cycle = 0;
    uint8_t techType = 0;
};

bool getPerpCrossPoint(const Line& __line, const INNER::Point& __point, INNER::Point& __crossPoint);
uint8_t getCirPoint(const Line& __line, double __radius, const INNER::Point& __center, bool __fixLength, INNER::Point* __outPoints);
//寻找点P离线段AB最近一点
template<typename _Point, typename _Section>
double getNearestPoint(const _Point& __point, const _Section& __sec, double& fixX, double& fixY)
{
	double dist1 = 0.0;
	double dist2 = 0.0;
	double retDist = DBL_MAX;
	INNER::Point breakPoint;
	INNER::Section sec;
	memcpy(&breakPoint, &__point, sizeof(FILE_OUTPUT::Point));
	memcpy(&sec, &__sec, sizeof(FILE_OUTPUT::Section));
	if (sec.getPathType() == INNER::LINE)
	{
		Line line(sec.start, sec.end);

		INNER::Point cross;
		auto ret = getPerpCrossPoint(line, breakPoint, cross);
		if (ret)
		{
			retDist = distance(breakPoint, cross);
			fixX = cross.x;
			fixY = cross.y;
		}
		else
		{
			INNER::Point start = sec.start;
			INNER::Point end = sec.end;
			dist1 = distance(start, breakPoint);
			dist2 = distance(end, breakPoint);
			if (dist1 < dist2)
			{
				retDist = dist1;
				fixX = start.x;
				fixY = start.y;
			}
			else
			{
				retDist = dist2;
				fixX = end.x;
				fixY = end.y;
			}
		}
	}
	else if (sec.getPathType() == INNER::CLOCKWISE_ARC || sec.getPathType() == INNER::COUNTER_CLOCKWISE_ARC)
	{
		Line line(sec.center, breakPoint);
		double radius = distance(sec.center, sec.start);
		INNER::Point center = sec.center;
		INNER::Point crossPoints[2];
		auto ret = getCirPoint(line, radius, center, false, crossPoints);
		if (ret)
		{
			dist1 = distance(crossPoints[0], breakPoint);
			dist2 = distance(crossPoints[1], breakPoint);
			INNER::Point start = sec.start;
			INNER::Point end = sec.end;
			INNER::Point center = sec.center;
			INNER::PathType pathType = INNER::CLOCKWISE_ARC;
			INNER::Point crossPt[2];
			crossPt[0].x = crossPoints[0].x;
			crossPt[0].y = crossPoints[0].y;
			crossPt[1].x = crossPoints[1].x;
			crossPt[1].y = crossPoints[1].y;
			INNER::Point nearestPoint = crossPoints[0];
			if (dist2 < dist1)
			{
				nearestPoint = crossPoints[1];
			}
			if (sec.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
			{
				pathType = INNER::COUNTER_CLOCKWISE_ARC;
			}
			if (isPointOnArc(nearestPoint, start, end, center, pathType))
			{
				retDist = distance(nearestPoint, breakPoint);
				fixX = nearestPoint.x;
				fixY = nearestPoint.y;
			}
			else
			{
				dist1 = distance(nearestPoint, start);
				dist2 = distance(nearestPoint, end);
				if (dist1 < dist2)
				{
					retDist = distance(start, breakPoint);
					fixX = start.x;
					fixY = start.y;
				}
				else
				{
					retDist = distance(end, breakPoint);
					fixX = end.x;
					fixY = end.y;
				}
			}
		}
	}
	return retDist;
}

struct NearestInfo
{
    double dist = 0.0;
    uint64_t idx = 0;
    double x = 0.0;
    double y = 0.;
};

//缩放，偏置，旋转
template<typename _Entity, typename _Point>
_Entity shiftRotateEnt(const _Entity& __ent, double zoom, double shiftX, double shiftY, double rotate, const _Point& rPoint)
{
	_Entity ret = __ent;
	ret.sections.clear();
	using ElementType = decltype(__ent.sections);
	typename ElementType::value_type section;
	_Point basePoint;
	_Point checkPoint;
	_Point orgPoint;
	double deltaX = 0.0;
	double deltaY = 0.0;
	_Point lastEnd;
	basePoint = rPoint;
	orgPoint = __ent.sections[0].start;
	for (const auto& sec : __ent.sections)
	{
		section = sec;
		//缩放
		if ((int)section.pathType % 10 == 0)
		{
			section.center.x = section.start.x + (section.end.x - section.start.x) * 0.5;
			section.center.y = section.start.y + (section.end.y - section.start.y) * 0.5;
		}
		section.start.x = section.center.x + (section.start.x - section.center.x) * zoom;
		section.start.y = section.center.y + (section.start.y - section.center.y) * zoom;
		section.end.x = section.center.x + (section.end.x - section.center.x) * zoom;
		section.end.y = section.center.y + (section.end.y - section.center.y) * zoom;
		if (Equal_Float(lastEnd.x, DBL_MAX))
		{
			deltaX = orgPoint.x - section.start.x;
			deltaY = orgPoint.y - section.start.y;
		}
		else
		{
			deltaX = lastEnd.x - section.start.x;
			deltaY = lastEnd.y - section.start.y;
		}
		section.start.x += deltaX;
		section.start.y += deltaY;
		section.end.x += deltaX;
		section.end.y += deltaY;
		section.center.x += deltaX;
		section.center.y += deltaY;
		lastEnd = section.end;

        //偏置
        section.start.x += shiftX;
        section.start.y += shiftY;
        section.end.x += shiftX;
        section.end.y += shiftY;
        section.center.x += shiftX;
        section.center.y += shiftY;

        //旋转
        if (NotEqual_Float(rotate, ZERO))
        {
            section.start = rotatePoint(section.start, basePoint, rotate);
            section.end = rotatePoint(section.end, basePoint, rotate);
            section.center = rotatePoint(section.center, basePoint, rotate);
        }
        ret.sections.push_back(section);
    }
    return ret;
}

class PointInfo
{
public:
	std::string name; //点名称
	uint8_t type = 0; //0-外点 1-内点 2-十字交点 3-特殊的交点(在边或顶点上)
	INNER::Point point; //点坐标
	std::vector<std::string> nextPts; //可能的下一个点
};

//通讯模块
//============================== ObjMgr ==================================
#define DERF(ptr) *(ptr)
typedef unsigned char Byte;

#define LOCK_BYTE 1
class MemoInfo
{
public:
	MemoInfo() {}
	MemoInfo(size_t __addr, unsigned __memoSize, unsigned __dataSize) :
		_M_MemoAddr(__addr),
		_M_MemoSize(__memoSize),
		_M_DataSize(__dataSize),
		_M_MaxDataNum(__memoSize / (LOCK_BYTE + __dataSize))
	{
		_M_PushPtr = __addr;
		_M_TakePtr = __addr;
	}

	size_t		_M_MemoAddr = 0;
	unsigned	_M_MemoSize = 0;
	unsigned	_M_DataSize = 0;
	unsigned	_M_MaxDataNum = 0;
	unsigned	_M_CurDataNum = 0;
	size_t		_M_PushPtr = 0;
	size_t		_M_TakePtr = 0;
};

#define MEMO_ARRAY_SIZE	 4
struct LockPack
{
	HANDLE hMutex[MEMO_ARRAY_SIZE];
};
class ObjMgr
{
public:
	ObjMgr() {}
	bool enroll(const std::wstring& __memName, const Byte& __memoId, const size_t& __memoAddr, const unsigned& __memoSize, const unsigned& __dataSize);
	bool push(const unsigned& __memoId, void* __dataPtr);
	bool take(const unsigned& __memoId, void* __dataPtr);
	wchar_t _M_Data[40]{ 0 };
	uint8_t _M_DataSize = 0;
	size_t _M_LockPackSize = 0;

private:
	MemoInfo _M_MemoArray[MEMO_ARRAY_SIZE];
};

ObjMgr* setObjMgr(Byte* __mgrAddr);

ObjMgr* getObjMgr(Byte* __mgrAddr);
//============================================================================
