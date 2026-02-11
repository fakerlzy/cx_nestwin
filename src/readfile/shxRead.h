#pragma once
//#include "textProcess.h"
using BYTE = unsigned char;
using CHAR = char;
using LPSTR = CHAR*;
#include <vector>
#include <string>
#include <list>
#pragma warning(disable : 4996)
#define PI		3.1415926535897932

//定义0
#define ZERO						1e-6
//判断实数是否相等
#define Equal_Float(a,b)				((BOOL)(fabs(((a)-(b)))<=ZERO))
#define Equal_Zero(a)					((BOOL)(fabs((a))<=ZERO))
#define NotEqual_Float(a,b)				(!Equal_Float(a,b))
#define NotEqual_Zero(a)				(!Equal_Zero(a))
#define Equal_Point(p1, p2)				(Equal_Float((p1.X),(p2.X)) && Equal_Float((p1.Y),(p2.Y)))
#define Equal_Point1(x1,y1,x2,y2)		(Equal_Float((x1),(x2)) && Equal_Float((y1),(y2)))
#define Equal_Point2(p1, p2)			(Equal_Float((p1.x),(p2.x)) && Equal_Float((p1.y),(p2.y)))
#define NotEqual_Point(p1, p2)			(!Equal_Float((p1.X),(p2.X)) || !Equal_Float((p1.Y),(p2.Y)))
#define NotEqual_Point1(x1,y1,x2,y2)	(!Equal_Float((x1),(x2)) || !Equal_Float((y1),(y2)))
#define NotEqual_Point2(p1, p2)			(!Equal_Float((p1.x),(p2.x)) || !Equal_Float((p1.y),(p2.y)))

#define DEL_POINT(p)	{if(p){delete p;p=NULL;}}
#define DEL_ARRAY(p)	{if(p){delete []p;p=NULL;}}
#define DOUBLE_MIN				(-1.79769E+308)

template<class T>
class CGKList {
public:
    CGKList() {}
    ~CGKList() {
        Destroy();
    }
    void push_back(T* pItem) {
        if (pItem) {
            list.push_back(pItem);
        }
    }
    void push_back(T& item) {
        T* pAdd = new T;
        *pAdd = item;
        list.push_back(pAdd);
    }
    void emplace_back(T* pItem) {
        if (pItem) {
            list.emplace_back(pItem);
        }
    }
    void pop_back() {
        list.pop_back();
    }
    void Destroy() {
        T* pItem = NULL;
        while (list.size() > 0) {
            pItem = last();
            list.pop_back();
            delete pItem;
        }
    }
    bool Delete(int nIndex) {
        T* pItem = NULL;

        if (nIndex < 0 || nIndex >= list.size()) {
            return false;
        }
        pItem = list[nIndex];
        list.erase(list.begin() + nIndex);
        delete pItem;
        return true;
    }
    bool erase(int nIndex) {
        if (nIndex < 0 || nIndex >= list.size()) {
            return false;
        }
        list.erase(list.begin() + nIndex);
        return true;
    }
    void insert(int nIndex, T& item) {
        T* pAdd = new T;
        *pAdd = item;
        if (nIndex < 0) {
            list.insert(list.begin(), pAdd);
            return;
        }
        if (nIndex >= list.size()) {
            list.push_back(pAdd);
            return;
        }
        list.insert(list.begin() + nIndex, pAdd);
    }
    void insert(int nIndex, T* item) {
        T* pAdd = item;
        if (nIndex < 0) {
            list.insert(list.begin(), pAdd);
            return;
        }
        if (nIndex >= list.size()) {
            list.push_back(pAdd);
            return;
        }
        list.insert(list.begin() + nIndex, pAdd);
    }
    void clear() {
        list.clear();
    }
    long size() const {
        return list.size();
    }

    T* operator [](long nIndex) {
        return list[nIndex];
    }

    T* first() {
        return list[0];
    }
    T* last() {
        return list[list.size() - 1];
    }
private:
    std::vector<T*>	list;
};

class CDxfBase;
//DXF原始数据结构

//文件头（环境及参变量）结构
typedef struct SDxfHeader
{
    //DXF文件中R14版本的头变量内容
    //名称与数据格式可与原来一致
    std::string szVertion;//版本号信息
    double	dAngleBase;     //	50	0 角度的基准方向
    int		dAngleDir;	    //  70	1=角为顺时针方向，0=逆时针方向
    int		nAUNITS;			//  70  0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度
    int		nMeasurement;	//  70  坐标单位 0=英制；1=公制

    SDxfHeader() {
        szVertion = "";
        dAngleBase = 0;
        dAngleDir = 0;
        nAUNITS = -1;
        nMeasurement = -1;
    };
} SDxfHeader;

//简单线形描述数据结构
typedef struct Dxf_LineType
{
    std::string  szLineName;                      //DXF文件中简单线形名
    int      szLineMentNumber;                //组成线的部分数
    std::string  szLineMec;                       //线的文字描述
    std::string  szLineDefine;                    //线定义
    double   dLineBuildLengh;                //组成线各个部分的总单位长度
} Dxf_LineDefine;
typedef std::vector<Dxf_LineDefine>	DXF_LINE_TYPE_LIST;

//大字体描述数据结构
typedef struct Dxf_FontStyle
{
    std::string   szStyleName;           //2 样式名
    std::string   szStandFontFileName;   //3 标准文件名
    std::string   szBigFontFileName;     //4 大字体文件名(形文件)
    double    dTextWidth;            //41 字的宽度比例
    Dxf_FontStyle()
    {
        szBigFontFileName = "";
        szStandFontFileName = "txt";
        szStyleName = "STANDARD";
        dTextWidth = 0.8;
    };
}Dxf_FontStyle;

//------------------------------------------------------------------------------

//1.	点坐标结构
typedef struct dxf_Point        //点坐标结构
{
    double	px, py, ph;
    long	nColor;       //点的颜色

    dxf_Point() :px(0.00), py(0.00), ph(0.00) {
        nColor = 0;
    };
    dxf_Point(double _x, double _y, double _h) :px(_x), py(_y), ph(_h) {
        nColor = 0;
    };

    void reset()
    {
        px = 0;
        py = 0;
        ph = 0;
    }
}dxf_Point;

dxf_Point operator+(const dxf_Point& p1, const dxf_Point& p2);
struct dxf_base {
    std::string	szLineTypeName;  //[30];      //线形名
    long	nColor;                //颜色
    double	dLineScale;    //线绘制时的比例
    int		nLayerNum;     //层号
    dxf_base() {
        szLineTypeName = "CONTINUOS";
        nColor = 0;
        dLineScale = 1.0;
        nLayerNum = 0;
    };
    void Set(dxf_base* src) {
        if (src) {
            szLineTypeName = src->szLineTypeName;
            nColor = src->nColor;
            dLineScale = src->dLineScale;
            nLayerNum = src->nLayerNum;
        }
    }
    void operator = (dxf_base& src) {
        Set(&src);
    }
};

//-----------------------------------------------------------------------
//2.	线段结构
typedef struct dxf_Line : public  dxf_base  //线段结构
{
    dxf_Point blp, elp;

    dxf_Line() {
    };
    dxf_Line(dxf_Point p1, dxf_Point p2)
    {
        blp = p1; elp = p2;
    }
}dxf_Line;

//-----------------------------------------------------------------------
//2.2	多行线段结构
typedef struct dxf_MLine : public  dxf_base    //线段结构
{
    dxf_Point blp;          //10 20 30 起始点坐标
    dxf_Point* lp11;        //11 21 31 节点坐标
    dxf_Point* lp12;        //12 22 32 对应11节点矢量坐标 该顶点线段开始方向矢量（多条目；每个顶点都有该条目）
    dxf_Point* lp13;        //13 23 33 对应11节点矢量坐标 该顶点的斜接方向矢量（多条目；每个顶点都有该条目）

    int** pNumberParameters;    //74  该元素的参数数目
    double*** pElementParameters;  //41  线间参数*74(code)

    int     bIsClose;           //71  是否闭合  1=open, 3=closed
    int     nNumberVertices;    //72  节点数
    int     nNumberElements;    //73  组成部分数 在MLINESTYLE中定义

    dxf_MLine() {
        bIsClose = 1;
        nNumberVertices = 0;
        nNumberElements = 2;
        lp11 = NULL;
        lp12 = NULL;
        lp13 = NULL;
        pNumberParameters = NULL;
        pElementParameters = NULL;
    };

    //===========================================================
    ~dxf_MLine() {
        DEL_ARRAY(lp11);
        DEL_ARRAY(lp12);
        DEL_ARRAY(lp13);
        DEL_ARRAY(pNumberParameters);
        DEL_ARRAY(pElementParameters);
    };

    void operator = (dxf_MLine& src) {
        int m, n, i, j, k;

        dxf_base::Set(&src);
        blp = src.blp;
        bIsClose = src.bIsClose;
        nNumberVertices = src.nNumberVertices;
        nNumberElements = src.nNumberElements;

        m = src.nNumberVertices;
        n = src.nNumberElements;
        lp11 = new dxf_Point[m];
        lp12 = new dxf_Point[m];
        lp13 = new dxf_Point[m];
        memcpy(lp11, src.lp11, sizeof(dxf_Point) * m);
        memcpy(lp12, src.lp12, sizeof(dxf_Point) * m);
        memcpy(lp13, src.lp13, sizeof(dxf_Point) * m);

        pNumberParameters = new int* [m];    //74  单元线数
        pElementParameters = new double** [m];

        for (i = 0; i < m; i++) {
            pNumberParameters[i] = new int[n];    //74  单元线数
            pElementParameters[i] = new double* [n];
        }

        for (i = 0; i < m; i++) {
            for (j = 0; j < n; j++) {
                k = src.pNumberParameters[i][j];
                pElementParameters[i][j] = new double[k];
            }
        }

        for (i = 0; i < m; i++) {
            for (j = 0; j < n; j++) {
                k = pNumberParameters[i][j] = src.pNumberParameters[i][j];
                memcpy(pElementParameters[i][j], src.pElementParameters[i][j], sizeof(double) * k);
            }
        }
    }
}dxf_MLine;

//-----------------------------------------------------------------------
//3.	折线结构
typedef struct dxf_PLine : public  dxf_base      //折线结构，存储折线点的坐标
{
    dxf_Point* dp;     //10 20 30 折线的每个点的坐标
    long		count;
    BYTE		close;       //线闭合与否，0：不闭合

    dxf_PLine() {
        dp = NULL;
        count = 0;
        close = 0;
    }

    void Set(dxf_PLine* src) {
        dxf_base::Set(src);
        close = src->close;
        count = src->count;
        DEL_ARRAY(dp);
        dp = new dxf_Point[count];
        memcpy(dp, src->dp, sizeof(dxf_Point) * count);
    }
    void operator = (dxf_PLine& src) {
        Set(&src);
    }

    //----------------------------------------------
    void AddPoint(dxf_Point* addsp);
    void AddPoint(dxf_Point addsp);
    void AddPoint(int addcount, dxf_Point* addsp);

    ~dxf_PLine() {
        DEL_ARRAY(dp);
    }
}dxf_PLine;

//-----------------------------------------------------------------------
//3.1	多义线结构
typedef struct dxf_LWPLine : public  dxf_base       //多义线结构，存储多义线点的坐标
{
    dxf_Point* dp;      //10 20 30折线的每个点的坐标
    double* Curvature;  //42 与每个节点对应的弦高
    long		count;
    BYTE		close;        //线闭合与否，0：不闭合
    //===========================================
    //转换为折线后的坐标串
    //===========================================
    dxf_LWPLine() {
        dp = NULL;  //new dxf_Point[0];
        Curvature = NULL;
        count = 0;
        close = 0;
    }

    void operator = (dxf_LWPLine& src) {
        dxf_base::Set(&src);
        close = src.close;
        count = src.count;

        if (count > 0) {
            dp = new dxf_Point[count];
            Curvature = new double[count];

            memcpy(dp, src.dp, sizeof(dxf_Point) * count);
            memcpy(Curvature, src.Curvature, sizeof(double) * count);
        }
    }
    void AddPoint(dxf_Point* addsp);

    ~dxf_LWPLine() {
        DEL_ARRAY(dp);
        DEL_ARRAY(Curvature);
        count = 0;
    };
}dxf_LWPLine;

//-----------------------------------------------------------------------
//3.2	曲线结构
typedef struct dxf_SPLine : public  dxf_base     //曲线结构，存储曲线控制点的坐标
{
    dxf_Point* Cp;            //10 20 30曲线的每个控制点的坐标
    dxf_Point* Kp;            //11 21 31曲线的每个平滑点的坐标(原始点)
    int			countC;              //73 控制点数
    int			countK;              //72 节点数
    int			cDegree;
    double* KnoteLengh;        //40   节长度（每节一个,前边为0，后边与最后一个相同）

    dxf_SPLine() {
        Cp = NULL;  //new dxf_Point[0];
        Kp = NULL;  //new dxf_Point[0];
        KnoteLengh = NULL;  //new double[0];
        countC = 0;              //73 控制点数
        countK = 0;              //72 节点数
        cDegree = 3;
    }

    ~dxf_SPLine() {
        DEL_ARRAY(Cp);
        DEL_ARRAY(Kp);
        DEL_ARRAY(KnoteLengh);
        countC = 0;
        countK = 0;
    }

    void operator = (dxf_SPLine& src) {
        dxf_base::Set(&src);
        countC = src.countC;
        countK = src.countK;
        cDegree = src.cDegree;

        Cp = new dxf_Point[countC];
        memcpy(Cp, src.Cp, sizeof(dxf_Point) * countC);
        Kp = new dxf_Point[countK];
        if (src.Kp) {
            memcpy(Kp, src.Kp, sizeof(dxf_Point) * countK);
        }
        KnoteLengh = new double[countK];
        memcpy(KnoteLengh, src.KnoteLengh, sizeof(double) * countK);
    }
}dxf_SPLine;
//-----------------------------------------------------------------------
//4.	圆结构
typedef struct dxf_Circle : public  dxf_base     //圆结构，存储圆心坐标，半径
{
    dxf_Point	dp;      //10 20 30  圆心坐标
    double		r;          //40 半径

    dxf_Circle()
    {
        dp.px = -10000000.00;
        dp.py = -10000000.00;
        dp.ph = -10000000.00;
        r = 0;
    }
    dxf_Circle(dxf_Point cen_dp, double radius)
    {
        dp.px = cen_dp.px;
        dp.py = cen_dp.py;
        dp.ph = cen_dp.ph;
        r = fabs(radius);
    };
}dxf_Circle;

//-----------------------------------------------------------------------
//4.1	椭圆结构
typedef struct dxf_Ellipse : public  dxf_base     //圆结构，存储圆心坐标，半径
{
    dxf_Point dp;      //10 20 30 圆心坐标
    dxf_Point ap;      //11 21 31 长轴相对于圆心坐标的坐标
    double Ratio;      //40 短轴与长轴的比率
    double BeAngle;    //41 起始角度(完整椭圆为0)
    double EnAngle;    //42 终止角度(完整椭圆为2PI)
    double IsAnti;                //是否逆时针

    //===========================================
    //转换为折线后的坐标串
    //===========================================

    dxf_Ellipse()
    {
        dp.px = -10000000.00;
        dp.py = -10000000.00;
        dp.ph = -10000000.00;
        Ratio = 1;
        IsAnti = 1;
    }
    dxf_Ellipse(dxf_Point cen_dp, double radius)
    {
        dp.px = cen_dp.px;
        dp.py = cen_dp.py;
        dp.ph = cen_dp.ph;
        Ratio = fabs(radius);
    };
}dxf_Ellipse;

//-----------------------------------------------------------------------
//5.	圆弧结构
typedef struct dxf_Arc : public  dxf_base       //圆弧参数结构
{
    dxf_Point dp;            //10 20 30圆心坐标
    double Radius;           //40 圆半径
    double BeAngle;          //50 起始角度()
    double EnAngle;          //51 终止角度

    int IsAnti;                //是否逆时针

    //===========================================
    //转换为折线后的坐标串
    //===========================================

    dxf_Arc() {
        Radius = 0.0;
        BeAngle = 0.0;
        EnAngle = 0.0;
        IsAnti = 1;
    }
    dxf_Arc(dxf_Point mCen_dp, double mRadius, double mBeAngle, double mEnAngle)
    {
        dp = mCen_dp;
        Radius = mRadius;
        BeAngle = mBeAngle;
        EnAngle = mEnAngle;
    };
}dxf_Arc;

//-----------------------------------------------------------------------
//6.	矩形结构
typedef struct dxf_Rect : public dxf_base        //矩形区域结构
{
    double min_x, min_y;   //矩形区域的左下角坐标
    double max_x, max_y;   //矩形区域的右上角坐标
    dxf_Rect() {}
    dxf_Rect(double minx, double miny, double maxx, double maxy)
    {
        min_x = minx; min_y = miny; max_x = maxx; max_y = maxy;
    };
}dxf_Rect;
//-----------------------------------------------------------------------
//7.	文字结构
typedef struct dxf_Text : public  dxf_base				//文字结构
{
    dxf_Point	dp;            //10 20 30 注记点基准坐标
    dxf_Point	mp;            //11 21 31 注记方向点坐标（相对于基准坐标的坐标）
    std::string		szText;          //1-文字
    double		dTextHeight;    //40 字高
    std::string		szFontName;     //字体名
    double		dRoundAngle;    //50 标记角度
    std::string		szTextStyle;  //20];     //字体样式
    int			nTextsHorizontal;	 //72 水平对齐方式
    double		dTextWidth;	         //41 X方向比例

    dxf_Text() {
        dRoundAngle = 0.0;
        dTextWidth = 1.0;
        dTextHeight = 1.0;
        szFontName = "";
        szTextStyle = "";
        szTextStyle = "STANDARD";
        nTextsHorizontal = 0;
    }
}dxf_Text;

//-----------------------------------------------------------------------
//7.1	文字结构
typedef struct dxf_MText : public  dxf_base        //文字结构
{
    dxf_Point	dp;            //10 20 30 插入注记点基准坐标
    dxf_Point	mp;            //11 21 31 X Y Z方向矢量
    std::string		szText;          //1 ,3(超过256字符时的记录) --文字

    double  dTextHeight;    //40 字高
    char	szFontName[20];     //字体名
    double  dRoundAngle;    //50 旋转角度

    std::string szTextStyle;     //[20];     //7--字体样式（字型名）

    int		nTextsHorizontal;	 //71 水平对齐方式
    int		nTextsdDirection;     //72 绘制方向

    double	dTextRec;	         //41 外框矩形宽度
    double	dTextWidth;	     //42 字水平宽度(与字高的比值)

    dxf_MText() {
        dRoundAngle = 0.0;
        szTextStyle = "STANDARD";
        nLayerNum = 0;
        mp.px = 1.0;
        mp.py = 0.0;
        mp.ph = 0.0;
        nTextsHorizontal = 1;
        nTextsdDirection = 5;
        dTextWidth = 0.0;
        dTextHeight = 0.0;
    };
}dxf_MText;

//-----------------------------------------------------------------------
//8	插入实体结构
typedef struct dxf_Insert        //结构
{
    dxf_Point	dp;            //10 20 30 插入点基准坐标
    std::string		szBlockName;   //2 插入块名
    double		dXScale;            //41  绘制时图形X比例（可选，缺省值= 1）
    double		dYScale;            //42  绘制时图形Y比例（可选，缺省值= 1）
    double		dZScale;            //43  绘制时图形Z比例（可选，缺省值= 1）
    double		dAngle;             //50	旋转角度（可选，缺省值= 0）

    dxf_Insert() {
        dXScale = 1.0; dYScale = 1.0; dZScale = 1.0; dAngle = 0.0;
    }
}dxf_Insert;

//-----------------------------------------------------------------------
//14	填充实体结构
typedef struct dxf_Hatch        //填充实体结构
{
    CGKList<dxf_LWPLine>	mLWPLine;
    CGKList<dxf_Line>		mLine;
    CGKList<dxf_Arc>		mArc;
    CGKList<dxf_Ellipse>	mEllipse;
    CGKList<dxf_SPLine>		mSPLine;

    dxf_Hatch() {
    };
    ~dxf_Hatch();
}dxf_Hatch;

//-----------------------------------------------------------------------
//15	标注实体结构
typedef struct dxf_Dimension        //结构
{
    dxf_Point	dp;            //10 20 30 标注点坐标
    dxf_Point	mp;            //11 21 31 标注文字中心点坐标
    std::string		szBlockName;   //2 插入块名

    dxf_Dimension() {
        dp.px = 0; dp.py = 0; dp.ph = 0; mp.px = 0; mp.py = 0; mp.ph = 0;
    };
}dxf_Dimension;

//-----------------------------------------------------------------------
//16	螺旋实体结构
typedef struct dxf_Helix : public dxf_base        //螺旋结构
{
    dxf_Point	centerPoint;       //10 20 30 中心点/基点坐标
    dxf_Point	axisVector;        //11 21 31 轴向量
    dxf_Point	startPoint;        //12 22 32 起始点坐标
    double		radius;            //40 螺旋半径
    double		pitch;             //41 螺旋节距（每圈的高度）
    double		turns;             //42 螺旋圈数
    int			handedness;        //290 螺旋方向（0=右手，1=左手）
    int			constRadius;       //280 恒定半径标志（0=变半径，1=恒定半径）
    
    // B样条数据
    int         splineFlag;        //70 样条标志
    int         degree;            //71 度数
    int         numKnots;          //72 节点数
    int         numControlPoints;  //73 控制点数
    int         numFitPoints;      //74 拟合点数
    double      knotTolerance;     //42 节点公差
    double      controlTolerance;  //43 控制点公差
    double*     knots;             //40 节点向量
    dxf_Point*  controlPoints;     //10 20 30 控制点坐标
    std::vector<std::string> binaryData;  //310 二进制数据
    int         majorVersion;      //90 主版本号
    int         maintVersion;      //91 维护版本号

    dxf_Helix() {
        centerPoint.px = 0; centerPoint.py = 0; centerPoint.ph = 0;
        axisVector.px = 0; axisVector.py = 0; axisVector.ph = 1;  // 默认Z方向
        startPoint.px = 0; startPoint.py = 0; startPoint.ph = 0;
        radius = 1.0;
        pitch = 1.0;
        turns = 1.0;
        handedness = 0;  // 右手螺旋
        constRadius = 1;  // 恒定半径
        
        // B样条数据初始化
        splineFlag = 0;
        degree = 3;
        numKnots = 0;
        numControlPoints = 0;
        numFitPoints = 0;
        knotTolerance = 0.0000000001;
        controlTolerance = 0.0000000001;
        knots = nullptr;
        controlPoints = nullptr;
        majorVersion = 33;
        maintVersion = 248;
    }
    
    // 拷贝构造函数
    dxf_Helix(const dxf_Helix& other) {
        // 拷贝基本数据
        centerPoint = other.centerPoint;
        axisVector = other.axisVector;
        startPoint = other.startPoint;
        radius = other.radius;
        pitch = other.pitch;
        turns = other.turns;
        handedness = other.handedness;
        constRadius = other.constRadius;
        splineFlag = other.splineFlag;
        degree = other.degree;
        numKnots = other.numKnots;
        numControlPoints = other.numControlPoints;
        numFitPoints = other.numFitPoints;
        knotTolerance = other.knotTolerance;
        controlTolerance = other.controlTolerance;
        majorVersion = other.majorVersion;
        maintVersion = other.maintVersion;
        binaryData = other.binaryData;
        
        // 深拷贝动态数组
        if (other.knots && other.numKnots > 0) {
            knots = new double[other.numKnots];
            for (int i = 0; i < other.numKnots; i++) {
                knots[i] = other.knots[i];
            }
        } else {
            knots = nullptr;
        }
        
        if (other.controlPoints && other.numControlPoints > 0) {
            controlPoints = new dxf_Point[other.numControlPoints];
            for (int i = 0; i < other.numControlPoints; i++) {
                controlPoints[i] = other.controlPoints[i];
            }
        } else {
            controlPoints = nullptr;
        }
        
        // 拷贝继承的基类数据
        nColor = other.nColor;
        nLayerNum = other.nLayerNum;
        szLineTypeName = other.szLineTypeName;
        dLineScale = other.dLineScale;
    }
    
    // 赋值操作符
    dxf_Helix& operator=(const dxf_Helix& other) {
        if (this == &other) return *this;  // 自赋值检查
        
        // 释放现有内存
        if (knots) {
            delete[] knots;
            knots = nullptr;
        }
        if (controlPoints) {
            delete[] controlPoints;
            controlPoints = nullptr;
        }
        
        // 拷贝基本数据
        centerPoint = other.centerPoint;
        axisVector = other.axisVector;
        startPoint = other.startPoint;
        radius = other.radius;
        pitch = other.pitch;
        turns = other.turns;
        handedness = other.handedness;
        constRadius = other.constRadius;
        splineFlag = other.splineFlag;
        degree = other.degree;
        numKnots = other.numKnots;
        numControlPoints = other.numControlPoints;
        numFitPoints = other.numFitPoints;
        knotTolerance = other.knotTolerance;
        controlTolerance = other.controlTolerance;
        majorVersion = other.majorVersion;
        maintVersion = other.maintVersion;
        binaryData = other.binaryData;
        
        // 深拷贝动态数组
        if (other.knots && other.numKnots > 0) {
            knots = new double[other.numKnots];
            for (int i = 0; i < other.numKnots; i++) {
                knots[i] = other.knots[i];
            }
        }
        
        if (other.controlPoints && other.numControlPoints > 0) {
            controlPoints = new dxf_Point[other.numControlPoints];
            for (int i = 0; i < other.numControlPoints; i++) {
                controlPoints[i] = other.controlPoints[i];
            }
        }
        
        // 拷贝继承的基类数据
        nColor = other.nColor;
        nLayerNum = other.nLayerNum;
        szLineTypeName = other.szLineTypeName;
        dLineScale = other.dLineScale;
        
        return *this;
    }
    
    ~dxf_Helix() {
        if (knots) {
            delete[] knots;
            knots = nullptr;
        }
        if (controlPoints) {
            delete[] controlPoints;
            controlPoints = nullptr;
        }
    }
}dxf_Helix;

//-----------------------------------------------------------------------
//文字图形线结构
typedef struct dxf_TextPLine : public  dxf_base
{
    int			PlineCount;
    dxf_PLine* m_dxf_PLine;

    dxf_TextPLine() {
        m_dxf_PLine = NULL;
    }

    ~dxf_TextPLine() {
        DEL_ARRAY(m_dxf_PLine);
    }

    void operator = (dxf_TextPLine& src) {
        PlineCount = src.PlineCount;
        m_dxf_PLine = new dxf_PLine[PlineCount];
        for (int i = 0; i < PlineCount; i++) {
            m_dxf_PLine[i] = src.m_dxf_PLine[i];
        }
    }
}dxf_TextPLine;

//-----------------------------------------------------------------------

//------------------------------------------------------------------------------
///层表数据结构
typedef struct Dxf_Layer
{
    std::string	szLayerName;  //[30];    //DXF文件中层名
    long	nColor;     //层颜色
    bool	bIsOpen = true;         //该图层是否处于打开状态
    std::string	szLineName;  //[30];       //缺省线型名
    //	… …
    //DXF的实体结构
}Dxf_Layer;

//------------------------------------------------------------------------------
struct SDxfEntity;
//表示组数据的结构
typedef struct  Dxf_Group
{
    std::string     mGroupName;    //[20]; //组名
    SDxfEntity* mEntity;  //用实体组合表示

    Dxf_Group() {
        mEntity = NULL;
        mGroupName = "";
    };

    ~Dxf_Group() {
        //
    };
}dxfGroup;

//输出数据用
typedef struct  SDxfEntity
{
    CGKList<dxf_Point>		mdxf_Point;
    CGKList<dxf_Line>			mdxf_Line;
    CGKList<dxf_Line>			mdxf_XLine;
    CGKList<dxf_PLine>		mdxf_PLine;
    CGKList<dxf_Arc>			mdxf_Arc;
    CGKList<dxf_Circle>		mdxf_Circle;
    CGKList<dxf_Ellipse>		mdxf_Ellipse;
    CGKList<dxf_Rect>			mdxf_Rect;
    CGKList<dxf_Text>			mdxf_Text;
    CGKList<dxf_MText>		mdxf_MText;
    CGKList<dxf_Insert>		mdxf_Insert;
    CGKList<dxf_Dimension>	mdxf_Dimension;
    CGKList<dxf_LWPLine>		mdxf_LWPLine;
    CGKList<dxf_SPLine>		mdxf_SPLine;
    CGKList<dxf_Helix>		mdxf_Helix;
    CGKList<dxf_TextPLine>	mdxf_TextPLine;
    CGKList<dxfGroup>			mGroup;

    SDxfEntity() {
    };

    ~SDxfEntity();
} SDxfEntity;

//---------------------------------------------------------------------------

typedef struct  SDxfLayerDataMgr
{
    long    nLayerNum;      //层号
    int		nEntityType;    //实体类型号(待定)
    long    nEntityID;      //实体在mLayerNu层，mEntityType类型中的索引
    BYTE    bIsClose;       //是否闭合实体
    long	nColor;			//实体颜色

    SDxfEntity* mdxf_Entity;        //
    //计算切口时有两个接口1-送层实体代号2.送坐标数据 返回实体结构数据
    SDxfLayerDataMgr() {
        mdxf_Entity = NULL;
        bIsClose = 0;
        nLayerNum = 0;
    };
    ~SDxfLayerDataMgr() {
        if (mdxf_Entity != NULL)
            delete  mdxf_Entity;
    }
} SDxfLayerDataMgr;

//--------------------------------------------------------------------

typedef struct  SDxfLayerDataOut
{
    std::string		mLayerName;  //[20];     //层名 (层数据)
    long			LayerColor;     //层颜色
    bool			IsOpen;         //该图层是否处于打开状态
    std::string		LineName;  //[30];       //缺省线型名

    long				nEntity;	//本层实体结构数（实体数）
    SDxfLayerDataMgr* pEntity;
    //计算切口时有两个接口1-送层实体代号2.送坐标数据 返回实体结构数据
    SDxfLayerDataOut() {
        pEntity = NULL;
        nEntity = 0;
    };

    ~SDxfLayerDataOut() {
        DEL_ARRAY(pEntity);
    };
} SDxfLayerDataOut;

//--------------------------------------------------------------------
typedef struct s_Point
{
    double px, py, ph;
    s_Point() {
        px = 0;
        py = 0;
        ph = 0;
    }
}s_Point;

//--------------------------------------------------------------------

//Dxf组结构
struct SDxfGroupData {
    int		nCode;
    std::string	szVaule;
    SDxfGroupData() :nCode(-10) {
        szVaule = "";
    }
};
//-----------------------------------------------------------------------

//------------------------------------------------------------------------------
//表示层全部数据存储结构
struct  SDxfLayerData
{
    std::string   szLayerName;	  //层名
    long      nColor;     //层颜色
    bool      bIsOpen;         //该图层是否处于打开状态
    std::string   szLineName;       //缺省线型名

    CGKList<dxf_Point>		sdxf_Point;
    CGKList<dxf_Line>		sdxf_Line;
    CGKList<dxf_Line>		sdxf_XLine;
    CGKList<dxf_MLine>		sdxf_MLine;
    CGKList<dxf_PLine>		sdxf_PLine;
    CGKList<dxf_SPLine>		sdxf_SPLine;
    CGKList<dxf_Rect>		sdxf_Rect;
    CGKList<dxf_Ellipse>	sdxf_Ellipse;
    CGKList<dxf_Circle>		sdxf_Circle;
    CGKList<dxf_Arc>		sdxf_Arc;
    CGKList<dxf_Dimension>	sdxf_Dimension;
    CGKList<dxf_Text>		sdxf_Text;
    CGKList<dxf_MText>		sdxf_MText;
    CGKList<dxf_LWPLine>	sdxf_LWPLine;
    CGKList<dxf_Insert>		sdxf_Insert;
    CGKList<dxf_Hatch>		sdxf_Hatch;
    CGKList<dxf_Helix>		sdxf_Helix;

    //增加实体
    SDxfLayerData() {
        szLayerName = "";	   //层名
        nColor = 0;     //层颜色
        bIsOpen = 0;          //该图层是否处于打开状态
        szLineName = "";       //缺省线型名
    };

    ~SDxfLayerData();
};
//------------------------------------------------------------------------------
//表示块描述数据的结构
struct  SDxfBlockData : public SDxfLayerData
{
    std::string   szBlockName;     //块名
    dxf_Point dp;             //定位点坐标

    ~SDxfBlockData()
    {
    };
};

typedef struct def_Fontline
{
    int sign;
    double x;
    double y;
    double Bul;
}Ftl;

typedef struct dxf_shx_arc
{
    double x;
    double y;
    double beAeg;
    double enAeg;
    double R;
}dxf_shx_Arc;

void CalculateRoundCoord(double x1, double y1, double& x2, double& y2, double angle);
double CalculateAzimuth(double x1, double y1, double x2, double y2);
double DegreeToRadian(double degree);
double DFMToDegree(double dfm);
class CShxRead
{
public:

public:
    CShxRead();
    CShxRead(const std::string& mShxFileName, const std::string& mTxtFileName, int dir, double abase, int atype);
    virtual ~CShxRead();
public:

public:
    std::vector<dxf_PLine*> mPlsList;      //存储图形坐标的链表
    unsigned char* mShxDefineData;
    Ftl ftl;
    std::string shx_file_name, txt_file_name;
    dxf_Point Arc[50];
    int mANGDIR;  //DXF图形角度方向定义
    double mANGBASE;  //起始角
    int mAUNITS;   //角度单位

public:

    dxf_TextPLine* GetShxGraT(dxf_Text mText, int mFontType);      //将形转换成图形坐标
    dxf_TextPLine* GetShxGraMT(dxf_MText mMtext, int mFontType);   //将形转换成图形坐标

    void GetGbcbigFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[]); //工程汉字字符转化为图形坐标
    int GetShxDefineData(char BigFont[]); //取出大字体形定义
    int FindExtendedStandardFont(char BigFont[]);  //取出TXT字的形定义数据
    void GetFsFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[]);    //仿宋体汉字转化为图形坐标

    void GetHztxtFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[]);  //文本型汉字转化为图形坐标
    void GetHtFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[]);      //黑体汉字转化为图形坐标
    void GetKhzFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[]);		//空心汉字转化为图形坐标
    void GetTxtFontLines(double a, double b, double c, double d, double h, double w, double mAng, int LNum, unsigned char FData[]);		    //TXT字转化为图形坐标
    //特殊线转化为弧线坐标
    void LineToArc(double x1, double y1, double a1, double b1, double c1);
    //<<功能及用途>>:特殊线转化为弧线坐标(已知弧的起点坐标，圆心坐标，半径，方向)
    //<<返回值>>:
    //<参数说明>:
    //double cent0_x             弧的起点坐标
    //double cent0_y
    //double x_1                 圆心坐标
    //double y_1
    //int c1                      弧方向
    //int r_0                     弧半径
    void LineToArc(double x_1, double y_1, double cent0_x, double cent0_y, int c1, int r_0);
    //解析圆弧
    void LineToArc(double a0, double b0, double a1, double b1, double c1, int& be, int en);
};
