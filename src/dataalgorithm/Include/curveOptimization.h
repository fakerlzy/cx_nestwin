#ifndef CURVEOPTIMIZATION_H
#define CURVEOPTIMIZATION_H

#include "GeoUtility.h"
#include "DataAlgorithm_global.h"

struct Micro
{
    //微连长度
    double microLength = 0.0;
    //按数量微连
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

class FileData;
class DATA_ALGORITHM_EXPORT CurveOptm
{
public:
    ~CurveOptm();
    //-----------------------------------------------------
    //导入文件
    void IOpenFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol);
    uint64_t IGetFileData(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //导出文件
    void ISaveFile(const wchar_t* filePath, const QList<CDraw*>& tSelList);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //干涉检查
    QList<MPoint> checkCross(const QList<CDraw*>& tSelList);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //曲线平滑设置
    void ICurveSmoothingSetting(int nSmoothType,//类型：小线段，圆弧
        double dSmoothPrecision,//精度
        double dSmoothLmtAngle,//触发角度
        double dLongLineLength,//最小直线长度
        double nPolySmoothTimes);//小线段长度
    //曲线平滑开启
    void ICurveSmoothing(const QList<CDraw*>& tSelList);
    //曲线平滑进度
    uint64_t ICurveSmoothProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //去除重复线设置
    void IRmvDupSetting(double dClearRepeatMaxDist);
    //去除重复线开启
    void IRmvDup(const QList<CDraw*>& tSelList);
    //去除重复线进度
    uint64_t IRmvDupProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //去除极小图形是设置
    void IRmvTinySetting(double dMicroCurveLength);
    //去除极小图形开启
    void IRmvTiny(const QList<CDraw*>& tSelList);
    //去除极小图形进度
    uint64_t IRmvTinyProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //合并相连线设置
    void IMergeCurveSetting(double dCombineMaxDist);
    //合并相连线开启
    void IMergeCurve(const QList<CDraw*>& tSelList);
    //合并相连线进度
    uint64_t IMergeCurveProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //自动引线
    void IAddLead(const QList<CDraw*>& tSelList, bool addToStart = false);
    uint64_t IAddLeadProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //自动微连
    void IAddMicroSetting(void* pSetting);
    void IAddMicro(const QList<CDraw*>& tSelList);
    uint64_t IAddMicroProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //节点简化开启
    void ISimplyfyNodes(const QList<CDraw*>& tSelList);
    //节点简化进度
    uint64_t ISimplyfyNodesProgress(QList<CDraw*>& retData);
    void ISimplifyCurve(Curve* pCurve);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //选择相似开启
    void ISelectSimilar(uint64_t id, const QList<CDraw*>& tSelList);
    //选择相似进度
    uint64_t ISelectSimilarProgress(QList<uint64_t>& retIds);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //区域焊接
    void UnionPolygons(const QList<CDraw *> &tSelList, QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //摆正
    void Straighten(const QList<CDraw *> &tSelList, double angle);
    //摆正进度
    uint64_t IStraightenProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //裁剪
    void Trimming(const QList<CDraw *> &tSelList);
    //裁剪进度
    uint64_t ITrimmingProgress(QList<CDraw*>& retData);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //最短路径排序
    void sortShortestPath(QList<CDraw *> &source, uint8_t method = 0, double tolerance = 5);
    void sortLoop(QList<CDraw *> &source, int &layer, uint8_t method, double tolerance);
    //-----------------------------------------------------

    //-----------------------------------------------------
    //上位机交互
    void IAddFuncPtr(uint64_t ptr);
    void ISendCmd(uint64_t ptr);
    void ICreateData(const QList<CDraw*>& tSelList, bool isCut);
    uint64_t ICreateDataProgress();
    //-----------------------------------------------------

    //-----------------------------------------------------
    //转换数据
    void convertData(uint64_t iFrom, QList<CDraw*>& to, FiberLaserTech* pTech = nullptr);
    void convertData(const QList<CDraw*>& from, FileData* to);
    uint64_t convertData(const QList<CDraw*>& from);
    void curveToEnt(CDraw* ent, FileData* to);
    void transSec(ElementBase* sec, void* pEntity);
    FileData* m_pFileData = nullptr;
    //-----------------------------------------------------
};
#endif // CURVEOPTIMIZATION_H
