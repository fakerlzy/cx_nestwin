#ifndef TECH_PARAM_H
#define TECH_PARAM_H

struct MicroParam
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

struct RingCutParam
{
    //环切不开光
    int nRingCutCloseLight = 0;
    //环切模式
    int nRingCutTypeIndex = 0;
    //环切最大夹角
    float dRingCutMaxAngle = 0;
    //环切最短边长
    float dRingCutMinSide = 0;
    //环切外引长度
    float dRingCutLength = 0;
};

struct UnderOverCutParam
{
    double dOvercutLen = 0;
    int dGapcutLen = 0;
    double nOvercutTypeIndex = 0;
    double nGapcutTypeIndex = 0;
};

struct OffsetParam
{
    double outerOffset;
    double innerOffset;
    // 1: Miter; 2:Square; 3:Bevel; 4:Round
    int cornerType = -1;
    bool enlargeOutterContour = true;
    bool shrinkInnerContour = true;
    bool offsetOpenCurve = false;
    bool keepOriginalCurve = false;
};

struct FillParam
{
    //填充间隙
    double dFillSpacing = -1;
    //内填圈数
    int nInternalFillCirclesNum = -1;
    //填充类型  0.直线填充  1.回型填充
    int nFillupType = -1;
    int cornerType = -1;
    //使能填满, 激活后, m_nInternalFillCirclesNum内填圈数不启用
    bool bEnableFillup = false;
    // tol for split arc to points.
    int nTolArcSplitToPoints = 100;
};

struct TechParameter
{
    bool hasTech = false;

    // flags
    bool hasRingCut = false;
    bool hasOverCut = false;
    bool hasUnderCut = false;
    bool hasMicroLink = false;
    bool hasLeadIn = false;
    bool hasLeadOut = false;

    RingCutParam ringCutParam{};

    UnderOverCutParam underOverCutParam{};

    MicroParam microParam{};

    OffsetParam offsetParam{};

    FillParam fillParam;
};

#endif // TECH_PARAM_H
