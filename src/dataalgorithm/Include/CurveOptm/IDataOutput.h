#pragma once

#ifndef QT_VERSION
#define QT_VERSION
#endif

#include <deque>
#include <string>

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

namespace FILE_OUTPUT {
    //线段轨迹类型
    enum PathType
    {
        LINE,									//直线
        CLOCKWISE_ARC,							//顺时针圆弧
        COUNTER_CLOCKWISE_ARC,					//逆时针圆弧
        BEZIER,									//贝塞尔曲线
        DOT,									//点
        CIRCLE									//整圆
        //10+									//以上类型 + 微连
        //1000+									//以上类型 + 引入线
        //2000+									//以上类型 + 引出线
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
        PathType			pathType = PathType::DOT;		//线段类型（点，直线，顺时针圆弧，逆时针圆弧，贝塞尔曲线）
        Point				start;							//线段起点
        Point				end;							//线段终点
        Point				center;							//线段圆心（若线段是圆弧类型则须填充）
        Point				controls[4];					//贝塞尔曲线控制点
        double				longRadius = 0.0;				//圆弧长轴
        double				shortRadius = 0.0;				//圆弧短轴
    };

    //单个图形（连续轨迹）
    struct Entity {
        unsigned			layer = -1;						//图形所在图层索引
        long				color = 0;						//图形颜色
        std::deque<Section> sections;						//图形中的线段队列
        std::wstring		text;							//文字
        unsigned            textHeight = 0;
        Point               textPos;
        double              textAngle = 0.0;				//文字旋转角度(弧度)
    };

    //图层信息
    struct Layer
    {
        wchar_t* layerName = nullptr;//层名
        uint32_t layerNameLength = 0;
        long color = 0;         //层颜色
        bool isOpen = false;    //该图层是否处于打开状态
    };
}

struct FileData
{
    std::deque<FILE_OUTPUT::Entity> entities;
    std::deque<FILE_OUTPUT::Layer> layers;
};

// 零件信息结构体：包含起点、终点和闭合属性
struct PartInfo {
    FILE_OUTPUT::Point startPt;   // 零件起点
    FILE_OUTPUT::Point endPt;     // 零件终点
    bool isClosed = true;         // 是否是闭合曲线（默认闭合）

    PartInfo() {}
    PartInfo(double x, double y) : startPt(x, y), endPt(x, y), isClosed(true) {}
    PartInfo(FILE_OUTPUT::Point start, FILE_OUTPUT::Point end, bool closed)
        : startPt(start), endPt(end), isClosed(closed) {}
};

// 排序结果结构体：包含ID和是否需要反向加工
struct SortResult {
    int id = -1;
    bool reversed = false;  // 是否需要反向加工（非闭合曲线从终点开始）
};

struct Part
{
    FILE_OUTPUT::Entity ent;
    uint64_t num = 0;
};

struct NestParam
{
    double boardLength = 0.0;
    double boardHeight = 0.0;
    std::deque<Part> parts;
};
bool isDirExists(const std::wstring& __dirName);
#ifdef QT_VERSION
void openFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol);
uint64_t getFileData();
uint64_t getBezierBounds(double* controls, double epsilon);
uint64_t getColor(long color);
void mergeCurve(uint64_t entities);
uint64_t mergeCurveProgress();
void curveSmoothing(uint64_t entities);
uint64_t curveSmoothingProgress();
uint64_t getCurveSmoothingTime();
void saveFile(const wchar_t* filePath, uint64_t entities);
//extern "C" __declspec(dllexport) uint8_t isShow(uint64_t resX, uint64_t resY, uint8_t pathType, double* points);

//引线
void addLead(uint64_t entities);
uint64_t addLeadProgress();
//过切点判断
uint64_t getOverCutPoints(uint64_t entities);
//干涉检查
uint64_t ICheckCross(uint64_t entities);
//微连
void addMicro(uint64_t entities);
uint64_t addMicroProgress();
//去除重复线
void rmvDup(uint64_t entities);
uint64_t rmvDupProgress();
//去除极小图形
void rmvTiny(uint64_t entities);
uint64_t rmvTinyProgress();
//节点简化
void simplyfyNode(uint64_t entities);
uint64_t simplyfyNodeProgress();
//选择相似
void selectSimilar(uint64_t entity, uint64_t entities);
uint64_t selectSimilarProgress();
//区域焊接
uint64_t IUnionPolygons(uint64_t entities);
//摆正
void IStraighten(uint64_t entities, double angle);
uint64_t straightenProgress();
//裁剪多余
void ITrimming(uint64_t entities);
uint64_t trimmingProgress();
//由内到外排序(最底层)
uint64_t sortFromInsideToOutside(uint64_t entities);
//最短路径排序(中间层或最外层)
uint64_t sortByShortestPath(uint64_t entities, uint8_t method = 0, double Tolerance = 5.0);
//套料

//平滑
void curveSmoothingSetting(int smoothMethod, double precision, double minSmoothAngle, double iteration, double dashLength);
//去除极小图形
void removeTinySetting(double length);
//合并相连线
void mergeCurveSetting(double precision);
//去除重复线
void removeDuplicated(double precision);
//引线
void addLeadSetting(uint64_t leadSetting);
//微连
void addMicroSetting(uint64_t microSetting);

//通讯
void addFuncPtr(uint64_t ptr);
void sendCmd(uint64_t ptr);
void createData(uint64_t entities, bool isCut);
uint64_t createDataProgress();
#else
extern "C" __declspec(dllexport) void openFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol);
extern "C" __declspec(dllexport) uint64_t getFileData();
extern "C" __declspec(dllexport) uint64_t getBezierBounds(double* controls, double epsilon);
extern "C" __declspec(dllexport) uint64_t getColor(long color);
extern "C" __declspec(dllexport) void mergeCurve(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t mergeCurveProgress();
extern "C" __declspec(dllexport) void curveSmoothing(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t curveSmoothingProgress();
extern "C" __declspec(dllexport) uint64_t getCurveSmoothingTime();
extern "C" __declspec(dllexport) void saveFile(const wchar_t* filePath, uint64_t entities);

//引线
extern "C" __declspec(dllexport) void addLead(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t addLeadProgress();
//过切点判断
extern "C" __declspec(dllexport) uint64_t getOverCutPoints(uint64_t entities);
//干涉检查
extern "C" __declspec(dllexport) uint64_t ICheckCross(uint64_t entities);
//微连
extern "C" __declspec(dllexport) void addMicro(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t addMicroProgress();
//去除重复线
extern "C" __declspec(dllexport) void rmvDup(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t rmvDupProgress();
//去除极小图形
extern "C" __declspec(dllexport) void rmvTiny(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t rmvTinyProgress();
//节点简化
extern "C" __declspec(dllexport) void simplyfyNode(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t simplyfyNodeProgress();
//选择相似
extern "C" __declspec(dllexport) void selectSimilar(uint64_t entity, uint64_t entities);
extern "C" __declspec(dllexport) uint64_t selectSimilarProgress();
//区域焊接
extern "C" __declspec(dllexport) uint64_t IUnionPolygons(uint64_t entities);
//摆正
extern "C" __declspec(dllexport) void IStraighten(uint64_t entities, double angle);
extern "C" __declspec(dllexport) uint64_t straightenProgress();
//裁剪多余
extern "C" __declspec(dllexport) void ITrimming(uint64_t entities);
extern "C" __declspec(dllexport) uint64_t trimmingProgress();
//由内到外排序(最底层)
extern "C" __declspec(dllexport) uint64_t sortFromInsideToOutside(uint64_t entities);
//最短路径排序(中间层或最外层)
extern "C" __declspec(dllexport) uint64_t sortByShortestPath(uint64_t entities, uint8_t method = 0, double Tolerance = 5.0);

//套料

//平滑
extern "C" __declspec(dllexport) void curveSmoothingSetting(int smoothMethod, double precision, double minSmoothAngle, double iteration, double dashLength);
//去除极小图形
extern "C" __declspec(dllexport) void removeTinySetting(double length);
//合并相连线
extern "C" __declspec(dllexport) void mergeCurveSetting(double precision);
//去除重复线
extern "C" __declspec(dllexport) void removeDuplicated(double precision);
//引线
extern "C" __declspec(dllexport) void addLeadSetting(uint64_t leadSetting);
//微连
extern "C" __declspec(dllexport) void addMicroSetting(uint64_t microSetting);

//通讯
extern "C" __declspec(dllexport) void addFuncPtr(uint64_t ptr);
extern "C" __declspec(dllexport) void sendCmd(uint64_t ptr);
extern "C" __declspec(dllexport) void createData(uint64_t entities, bool isCut);
extern "C" __declspec(dllexport) uint64_t createDataProgress();
#endif
