#pragma once
#include <deque>
#include <string>
#include <Windows.h>

struct LeadSetting
{
    //引入线类型
    //0无 1直线 2圆弧 3直线+圆弧
    uint8_t leadInType = 0;
    //是否在引入线添加小圆孔
    double leadInCircle = 0;
    //引出线类型
    //0无 1直线 2圆弧 3直线+圆弧
    uint8_t leadOutType = 0;
    //引出线是否关光
    uint8_t leadOutOffLight = 0;

    //引入线长度
    double leadInLineLength = 0.0;
    //引入线角度
    double leadInLineAngle = 0.0;
    //引入弧半径
    double leadInArcRadius = 0.0;

    //引出线长度
    double leadOutLineLength = 0.0;
    //引出线角度
    double leadOutLineAngle = 0.0;
    //引出弧半径
    double leadOutArcRadius = 0.0;

    //引线位置
    //0-100 按照图形总长设定统一的位置
    //101 优先从顶点引入
    //102 优先从长边引入
    //103 不改变引线位置，只改变类型
    uint8_t leadInPos = 0;

    //是否仅作用于封闭图形
    uint8_t activatedOnClosedCurve = 0;

    //是否仅作用于内外模图形
    //0内外模都启用 1仅作用于外膜图形 2仅作用于内模图形
    uint8_t activatedType = 0;

    //是否执行引线干涉检查
    uint8_t checkCross = 0;

    //引线不合法时
    //是否调整引线位置
    uint8_t adjustPos = 0;
    //是否调整引线长度
    uint8_t adjustLength = 0;
};

struct Micro
{
    //微连长度
    double microLength = 0.0;
    //按数量微连(UINT64_MAX 按最长边中点微连，0 关闭，1+ 开启)
    uint64_t microNums = 0;
    //微连间距（上面参数为0时候才启用）
    double spanLength = 0.0;
    //自动修改微连至起点处
    uint8_t microToStart = 0;
    //微连处添加引线
    uint8_t addLead = 0;
    //避让角度
    double cornerAngle = 0.0;
    //避让长度(上面参数非零才启用)
    double cornerLength = 0.0;
    //小轮廓范围
    double smallHeight = 0.0;
    double smallLength = 0.0;
    //大轮廓范围
    double bigHeight = 0.0;
    double bigLength = 0.0;
    //内轮廓应用范围
    uint8_t innerSmall = 0;
    uint8_t innerMid = 0;
    uint8_t innerBig = 0;
    //外轮廓应用范围
    uint8_t frameSmall = 0;
    uint8_t frameMid = 0;
    uint8_t frameBig = 0;
};

namespace FILE_OUTPUT {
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
                z(__z) {}
        double x = DBL_MAX;
        double y = DBL_MAX;
        double z = DBL_MAX;
    };

    //线段
    struct Section {
        PathType                pathType = PathType::DOT;    //线段类型（点，直线，顺时针圆弧，逆时针圆弧，贝塞尔曲线）
        Point                   start;			     //线段起点
        Point                   end;			     //线段终点
        Point                   center;			     //线段圆心（若线段是圆弧类型则须填充）
        Point                   controls[4];		     //贝塞尔曲线控制点
        double                  longRadius = 0.0;	     //圆弧长轴
        double                  shortRadius = 0.0;	     //圆弧短轴
    };

    //单个图形（连续轨迹）
    struct Entity {
        unsigned		layer = -1;		     //图形所在图层索引
        long			color = 0;		     //图形颜色
        std::deque<Section>     sections;		     //图形中的线段队列
    };

    //图层信息
    struct Layer
    {
        wchar_t*                layerName = nullptr;         //层名
        uint32_t                layerNameLength = 0;
        long                    color = 0;                   //层颜色
        bool                    isOpen = false;              //该图层是否处于打开状态
    };
}

struct FileData
{
	std::deque<FILE_OUTPUT::Entity> entities;
	std::deque<FILE_OUTPUT::Layer> layers;
};

typedef void(*OpenFilePtr)(const wchar_t*, bool, double, int, double);
typedef uint64_t(*GetFileData)();
typedef uint64_t(*GetBezierBounds)(double*, double);
typedef uint64_t(*GetColor)(long);
typedef void(*MergeCurve)(uint64_t);
typedef uint64_t(*MergeCurveProgress)();
typedef void(*CurveSmoothing)(uint64_t);
typedef uint64_t(*CurveSmoothingProgress)();
typedef uint64_t(*GetCurveSmoothingTime)();
typedef void(*SaveFile)(const wchar_t*, uint64_t);
typedef uint8_t(*IsShow)(uint64_t, uint64_t, uint8_t, double*);


typedef void(*AddLead)(uint64_t);
typedef uint64_t(*AddLeadProgress)();
typedef uint64_t(*GetOverCutPoints)(uint64_t);
typedef uint64_t(*CheckCross)(uint64_t);
typedef void(*AddMicro)(uint64_t);
typedef uint64_t(*AddMicroProgress)();
typedef void(*RmvDup)(uint64_t);
typedef uint64_t(*RmvDupProgress)();
typedef void (*RmvTiny)(uint64_t);
typedef uint64_t(*RmvTinyProgress)();

//参数设置
typedef void(*CurveSmoothingSetting)(int, double, double, double, double);//平滑
typedef void(*RemoveTinySetting)(double);//去除极小图形
typedef void(*MergeCurveSetting)(double);//合并相连线
typedef void(*RemoveDuplicated)(double);//去除重复线
typedef void(*AddLeadSetting)(uint64_t);//引线
typedef void(*AddMicroSetting)(uint64_t);//微连
//通讯
//回调函数指针: typedef void(*CmdFuncPtr)(int32_t, const std::vector<std::wstring>&);
typedef void(*AddFuncPtr)(uint64_t);
typedef void(*SendCmd)(uint64_t);
typedef void(*CreateData)(uint64_t);
typedef uint64_t(*CreateDataProgress)();




/*
FileData* ret = nullptr;
	HMODULE m_module = LoadLibrary(L"FileHandler.dll");
	if (m_module) ret = (FileData*)((OpenFilePtr)GetProcAddress(m_module, "openFile"))(L"path", true, 0.01, 0);

    合并相连线
    ((MergeCurve)GetProcAddress(m_module, "mergeCurve"))((uint64_t)ret, 0.1);

    平滑
    ((CurveSmoothing)GetProcAddress(m_module, "curveSmoothing"))((uint64_t)ret, 0.001);
*/
