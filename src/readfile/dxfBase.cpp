#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "nurbs.h"
#include "midDataOut.h"
#include "vbscript.h"
#include <algorithm>
#include "enhanced_logging.h"

#define DXF_CODE_LINE_TYPE_NAME	6	//绘制使用的线型名
#define DXF_CODE_LAYER_NAME		8	//实体所在图层名
#define DXF_CODE_X				10	//X座标
#define DXF_CODE_Y				20	//Y座
#define DXF_CODE_Z				30	//Z座
#define DXF_CODE_RADIUS			40	//半径
#define DXF_CODE_CURVATURE		42	//弯曲
#define DXF_CODE_LINE_SCALE		48	//线比例
#define DXF_CODE_VISIBLE		60	//对象是否可见 0-可见 1-不可见
#define DXF_CODE_COLOR			62	//颜色
#define DXF_CODE_CLOSE			70	//是否闭合
#define DXF_CODE_FILL_TYPE		75	//填充形式

#define DXF_FLAG_HEAER			"HEADER"
#define DXF_FLAG_VERSION		"$ACADVER"
#define DXF_FLAG_STYLE			"STYLE"
#define DXF_FLAG_TABLES			"TABLES"
#define DXF_FLAG_END_TABLE		"ENDTAB"
#define DXF_FLAG_END_SECTION	"ENDSEC"
#define DXF_FLAG_LAYER			"LAYER"
#define	DXF_FLAG_ENTITIES		"ENTITIES"

#define DXF_FLAG_BLOCKS			"BLOCKS"
#define DXF_FLAG_BLOCK			"BLOCK"
#define DXF_FLAG_END_BLOCK		"ENDBLK"
#define DXF_FLAG_BLOCK_RECORD	"BLOCK_RECORD"

#define DXF_FLAG_POINT			"POINT"
#define DXF_FLAG_LINE			"LINE"
#define DXF_FLAG_XLINE			"XLINE"
#define DXF_FLAG_MLINE			"MLINE"
#define DXF_FLAG_POLYLINE		"POLYLINE"
#define DXF_FLAG_LWPOLYLINE		"LWPOLYLINE"
#define DXF_FLAG_SPLINE			"SPLINE"
#define DXF_FLAG_CIRCLE			"CIRCLE"
#define DXF_FLAG_ELLIPSE		"ELLIPSE"
#define DXF_FLAG_ARC			"ARC"
#define DXF_FLAG_TEXT			"TEXT"
#define DXF_FLAG_MTEXT			"MTEXT"
#define DXF_FLAG_INSERT			"INSERT"
#define DXF_FLAG_HATCH			"HATCH"
#define DXF_FLAG_DIMENSION		"DIMENSION"
#define DXF_FLAG_HELIX			"HELIX"

#define DXF_FLAG_BLOCK_TABLE_RECORD "ACDBBLOCKTABLERECORD"

#define DXF_FLAG_LTYPE			"LTYPE"

#define DXF_FLAG_VERTEX			"VERTEX"
#define DXF_FLAG_SPLINETYPE		"$SPLINETYPE"
#define DXF_FLAG_SPLINESEGS		"$SPLINESEGS"
#define DXF_FLAG_EXTMIN			"$EXTMIN"
#define DXF_FLAG_EXTMAX			"$EXTMAX"
#define DXF_FLAG_ANGBASE		"$ANGBASE"
#define DXF_FLAG_ANGDIR			"$ANGDIR"
#define DXF_FLAG_AUNITS			"$AUNITS"
#define DXF_FLAG_MEASUREMENT	"$MEASUREMENT"
#define DXF_FLAG_LTSCALE		"$LTSCALE"
#define DXF_FLAG_SEQEND			"SEQEND"

#define ISZERO(a)	(fabs((a))<1e-6)

SMidFilesData g_DxfFilesData;

bool isspace(char c) {
    // 定义一个包含空白字符的数组
    static const char whitespace[] = " \t\n\r\f\v";

    // 使用 std::find 在数组中查找字符
    return std::find(std::begin(whitespace), std::end(whitespace), c) != std::end(whitespace);
}

// trim from start (in place) - 优化版本
inline void trimLeft(std::string& s) {
    if (s.empty()) return;
    
    size_t start = 0;
    size_t len = s.length();
    
    // 使用简单循环替代 find_if，避免迭代器开销
    while (start < len && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    
    if (start > 0) {
        s.erase(0, start);
    }
}

// trim from end (in place) - 优化版本
inline void trimRight(std::string& s) {
    if (s.empty()) return;
    
    size_t len = s.length();
    size_t end = len;
    
    // 使用简单循环替代反向迭代器，避免迭代器开销
    while (end > 0 && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    
    if (end < len) {
        s.erase(end);
    }
}

// 组合 trim 函数 - 一次性去除首尾空白，避免两次遍历
inline void trimBoth(std::string& s) {
    if (s.empty()) return;
    
    size_t len = s.length();
    size_t start = 0;
    size_t end = len;
    
    // 找到第一个非空白字符
    while (start < len && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    
    // 如果全是空白字符
    if (start == len) {
        s.clear();
        return;
    }
    
    // 从末尾找到最后一个非空白字符
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    
    // 只有在需要时才进行字符串操作
    if (start > 0 || end < len) {
        s = s.substr(start, end - start);
    }
}

// 功能：转换DXF文本中的特殊字符
// ==========================================================
// DXF 使用 %% 转义序列表示特殊字符:
//   %%p -> ± (正负号, plus-minus)
//   %%d -> ° (度数, degree)
//   %%c -> ⌀ (直径, diameter)
//   %%% -> % (百分号)
//   %%u -> 下划线开关 (移除)
//   %%o -> 上划线开关 (移除)
// ==========================================================
void convertDxfSpecialChars(std::string& text)
{
    if (text.empty()) return;
    
    std::string result;
    result.reserve(text.size());
    
    size_t i = 0;
    size_t len = text.size();
    
    while (i < len) {
        // 检查是否是 %% 转义序列
        if (i + 2 < len && text[i] == '%' && text[i + 1] == '%') {
            char code = text[i + 2];
            // 不区分大小写
            char codeLower = (code >= 'A' && code <= 'Z') ? (code + 32) : code;
            
            switch (codeLower) {
            case 'p':  // %%p -> ± (正负号)
                result += "\xC2\xB1";  // UTF-8 编码的 ±
                i += 3;
                break;
            case 'd':  // %%d -> ° (度数)
                result += "\xC2\xB0";  // UTF-8 编码的 °
                i += 3;
                break;
            case 'c':  // %%c -> ⌀ (直径符号)
                result += "\xE2\x8C\x80";  // UTF-8 编码的 ⌀
                i += 3;
                break;
            case '%':  // %%% -> %
                result += '%';
                i += 3;
                break;
            case 'u':  // %%u -> 下划线开关，移除
            case 'o':  // %%o -> 上划线开关，移除
                i += 3;
                break;
            default:
                // 未知的转义序列，保留原样
                result += text[i];
                i++;
                break;
            }
        } else {
            result += text[i];
            i++;
        }
    }
    
    text = result;
}

//功能：获取DXF文件的线型定义
//==========================================================
//入口参数：无
//出口参数：无
//返回值：线型定义结构指针
//========================================================
void GetDxfLineTypeDefine(CDxfBase* pDxfR14Trim, DXF_LINE_TYPE_LIST& list)
{
    if (pDxfR14Trim)
    {
        list.clear();
        for (int i = 0; i < pDxfR14Trim->DefLineNumber; i++)
        {
            list.push_back(pDxfR14Trim->mDxf_LineDefine[i]);
        }
    }
}

//功能：获取DXF文件的头变量
//==========================================================
//入口参数：无
//出口参数：无
//返回值：头结构指针
//========================================================
void GetDxfHeader(CDxfBase* pDxfR14Trim, SDxfHeader& header)
{
    if (pDxfR14Trim) {
        header.szVertion = pDxfR14Trim->mDxfR14Header.szVertion;
        //		header.CurveSPlineType = pDxfR14Trim->mDxfR14Header.CurveSPlineType;
        //		header.SPLineInsertNum = pDxfR14Trim->mDxfR14Header.SPLineInsertNum;
        //		header.MaxX = pDxfR14Trim->mDxfR14Header.MaxX;
        //		header.MinX = pDxfR14Trim->mDxfR14Header.MinX;
        //		header.MaxY = pDxfR14Trim->mDxfR14Header.MaxY;
        //		header.MinY = pDxfR14Trim->mDxfR14Header.MinY;
        header.dAngleBase = pDxfR14Trim->mDxfR14Header.dAngleBase;
        header.dAngleDir = pDxfR14Trim->mDxfR14Header.dAngleDir;
        header.nAUNITS = pDxfR14Trim->mDxfR14Header.nAUNITS;
        header.nMeasurement = pDxfR14Trim->mDxfR14Header.nMeasurement;
    }
}

//功能：获取DXF文件的点信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：点结构数
//返回值：点信息结构指针
void GetDxfPointInfoOri(CDxfBase* pDxfR14Trim, int Index, CGKList<dxf_Point>& el)
{
    SDxfLayerData* mDxf_LayerData;

    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_Point.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Point[i]);
    }
}

//功能：获取DXF文件的线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：线结构数
//返回值：点信息结构指针
void GetDxfLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Line>& el)
{
    int				number;
    SDxfLayerData* mDxf_LayerData;

    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    number = (mDxf_LayerData + Index)->sdxf_Line.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Line[i]);
    }
}

//功能：获取DXF文件的线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：线结构数
//返回值：点信息结构指针
void GetDxfXLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Line>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_XLine.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_XLine[i]);
    }
}

//功能：获取DXF文件的线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：线结构数
//返回值：点信息结构指针
void GetDxfMLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_MLine>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_MLine.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_MLine[i]);
    }
}

//功能：获取DXF文件的折线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：折线结构数
//返回值：折线信息结构指针
void GetDxfPLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_PLine>& el)
{
    SDxfLayerData* mDxf_LayerData = NULL;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_PLine.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_PLine[i]);
    }
}

//功能：获取DXF文件的折线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：折线结构数
//返回值：折线信息结构指针
void GetDxfLWPLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_LWPLine>& el)
{
    SDxfLayerData* mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_LWPLine.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_LWPLine[i]);
    }
}

//功能：获取DXF文件的曲线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：曲线结构数
//返回值：曲线信息结构指针
void GetDxfSPLineInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_SPLine>& el)
{
    SDxfLayerData* mDxf_LayerData = NULL;

    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_SPLine.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_SPLine[i]);
    }
}

//功能：获取DXF文件的弧信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：弧结构数
//返回值：弧信息结构指针
void GetDxfArcInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Arc>& el)
{
    int				number;
    SDxfLayerData* mDxf_LayerData = NULL;

    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;
    number = (mDxf_LayerData + Index)->sdxf_Arc.size();

    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Arc[i]);
    }
}

//功能：获取DXF文件的圆信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：圆结构数
//返回值：圆信息结构指针
void GetDxfCircleInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Circle>& el)
{
    SDxfLayerData* mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_Circle.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Circle[i]);
    }
}
//功能：获取DXF文件的插入点信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：插入点结构数
//返回值：插入点信息结构指针
void GetDxfInsertInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Insert>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int	number = (mDxf_LayerData + Index)->sdxf_Insert.size();

    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Insert[i]);
    }
}
//功能：获取DXF文件的标注信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：插入点结构数
//返回值：插入点信息结构指针
void GetDxfDimensionInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Dimension>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_Dimension.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Dimension[i]);
    }
}
//功能：获取DXF文件的螺旋线信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：螺旋线结构数
//返回值：螺旋线信息结构指针
void GetDxfHelixInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Helix>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_Helix.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Helix[i]);
    }
}
//功能：获取DXF文件的填充信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：填充结构数
//返回值：填充信息结构指针
void GetDxfHatchInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Hatch>& el)
{
    dxf_Hatch* mHatch, * mDxfHatch;
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;
    int i = 0;

    int number = (mDxf_LayerData + Index)->sdxf_Hatch.size();

    for (int j = 0; j < number; j++) {
        mDxfHatch = (mDxf_LayerData + Index)->sdxf_Hatch[j];
        mHatch = new dxf_Hatch;

        for (i = 0; i < mDxfHatch->mLWPLine.size(); i++) {
            mHatch->mLWPLine.push_back(*mDxfHatch->mLWPLine[i]);
        }
        for (i = 0; i < mDxfHatch->mLine.size(); i++) {
            mHatch->mLine.push_back(*mDxfHatch->mLine[i]);
        }
        for (i = 0; i < mDxfHatch->mArc.size(); i++) {
            mHatch->mArc.push_back(*mDxfHatch->mArc[i]);
        }
        for (i = 0; i < mDxfHatch->mEllipse.size(); i++) {
            mHatch->mEllipse.push_back(*mDxfHatch->mEllipse[i]);
        }
        for (i = 0; i < mDxfHatch->mSPLine.size(); i++) {
            mHatch->mSPLine.push_back(*mDxfHatch->mSPLine[i]);
        }
        el.push_back(mHatch);
    }
}
//功能：获取DXF文件的椭圆信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：椭圆结构数
//返回值：椭圆信息结构指针
void GetDxfEllipseInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Ellipse>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_Ellipse.size();

    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Ellipse[i]);
    }
}

//功能：获取DXF文件的文本信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：文本结构数
//返回值：文本信息结构指针
void GetDxfTextInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Text>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_Text.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Text[i]);
    }
}

//功能：获取DXF文件的文本信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：文本结构数
//返回值：文本信息结构指针
void GetDxfRectInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_Rect>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_Rect.size();
    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_Rect[i]);
    }
}

//功能：获取DXF文件的M文本信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引
//出口参数：文本结构数
//返回值：文本信息结构指针
void GetDxfMTextInfoOri(CDxfBase* pDxfR14Trim, int  Index, CGKList<dxf_MText>& el)
{
    SDxfLayerData* mDxf_LayerData;
    mDxf_LayerData = pDxfR14Trim->mDxf_LayerData;

    int number = (mDxf_LayerData + Index)->sdxf_MText.size();

    for (int i = 0; i < number; i++) {
        el.push_back(*(mDxf_LayerData + Index)->sdxf_MText[i]);
    }
}
//==========================================================
//取转换后数据

//功能：获取DXF文件的转换后的实体信息
//==========================================================
//入口参数：Index-- DXF文件的图层索引，    -1 -所有图层数据
//                                         -2 -所有可见图层
//出口参数：所取图层数
//返回值：输出实体信息结构指针
SDxfLayerDataOut* GetDxfDataCon(CDxfBase* pDxfR14Trim, int Index, int& number)
{
    //
    SDxfLayerDataOut* pLayerDataOut = NULL;
    int					LayerNumber, ko = 0, i;

    number = LayerNumber = pDxfR14Trim->GetLayerNumber();
    if (Index != -1 && Index != -2 && (Index < 0 || Index > LayerNumber))
        return NULL;

    switch (Index)
    {
    case -1:  //所有图层
        pLayerDataOut = new SDxfLayerDataOut[LayerNumber];
        for (i = 0; i < LayerNumber; i++)
        {
            pLayerDataOut[i] = pDxfR14Trim->mDxfLayerDataOut[i];
        }
        break;

    case -2:  //所有可见图层
        pLayerDataOut = new SDxfLayerDataOut[LayerNumber];
        for (i = 0; i < LayerNumber; i++)
        {
            if (pDxfR14Trim->mDxfLayerDataOut[i].IsOpen)
            {
                pLayerDataOut[ko] = pDxfR14Trim->mDxfLayerDataOut[i];
                ko++;
            }
        }
        number = ko;
        break;
    default:  //要求的索引图层
        number = 1;
        pLayerDataOut = new SDxfLayerDataOut;
        *pLayerDataOut = pDxfR14Trim->mDxfLayerDataOut[Index];
        break;
    }

    return pLayerDataOut;
}

//功能：取插点区段的长度
//入口参数：i--控制点号  n--总控制点  k--样条阶数(在计算中可变)
//          sl--各段平滑点长度
double GetKnoteLengh(int i, int n, int k, double* sl)
{
    int knote = 0;
    if (i < k) knote = 0;
    else
    {
        if (i > n)
        {
            knote = n - k + 2;
        }
        else knote = i - k + 1;
    }
    return (double)sl[knote];
}

//-------------------------------张力样条插值拟合-----------------------
//入口参数：n           节点数
//          IsClose     是否闭合：0--不闭合、1--闭合
//          Node        结点坐标
//          ULTFR       单位长度张力系数(Unit Logth Tensile Force Ratio)
//                      数值单位：1/cm      取值范围：0.01～1.00	缺省数值：1.50
//出口参数：Smooth      插值点坐标
//
//函数功用：使用张力样条插值拟合等高线
//
//此函数适合所有三维空间曲线的张力样条拟合计算，对于二维曲线须设置 *.ph 为等值
//

//------------------------
//功能：求每个点的权重
//入口参数：i--控制点号  n--总控制点  kk, k--样条阶数
//          u--插点区域  sl--各段平滑点长度
double GetNblendKnote(int i, int n, int kk, int k, double u, double* sl)
{
    double t = 0;
    //可计算1--9次样条
    double v[10] = { 0,0,0,0,0,0,0,0,0,0 };

    double t1, t2;

    if (k == 1)  //1次
    {
        v[kk] = 0.0;
        if ((GetKnoteLengh(i, n, kk, sl) < u) && (u < GetKnoteLengh(i + 1, n, kk, sl))) v[kk] = 1.0;
    }
    else
    {
        v[kk] = 0.0;
        t1 = GetKnoteLengh(i + k - 1, n, kk, sl);
        t2 = GetKnoteLengh(i, n, kk, sl);
        t = t1 - t2;
        if (t != 0)
        {
            t1 = GetKnoteLengh(i, n, kk, sl);
            t2 = GetNblendKnote(i, n, kk, k - 1, u, sl);
            v[kk] = (double)((u - t1) * t2) / t;
        }

        t1 = GetKnoteLengh(i + k, n, kk, sl);
        t2 = GetKnoteLengh(i + 1, n, kk, sl);
        t = t1 - t2;
        if (t != 0)
        {
            t1 = GetKnoteLengh(i + k, n, kk, sl);
            t2 = GetNblendKnote(i + 1, n, kk, k - 1, u, sl);
            v[kk] = v[kk] + (double)((t1 - u) * t2) / t;
        }
    }

    return v[kk];
}

//-----------------------------------------------------------------------------
//<<功能及用途>>：方位角计算
//<<返回值>>    ：点（x2,y2)至点(x1,y1)的坐标方位角,单位为弧度
//<<参数说明>>  ：x1,y1,x2,y2分别为起讫点的实际横纵坐标值
double CalculateAzimuth(double x1, double y1, double x2, double y2)
{
    double dx, dy, db;
    long   dxL, dyL;       //临时变量

    dx = x2 - x1;
    dy = y2 - y1;
    dxL = (long)(dx * 1000.00);     //系数1000.00表明在长度单位是m时，精确到实际坐标1mm
    dyL = (long)(dy * 1000.00);

    //零矢量方位角的处理
    if ((dxL == 0) && (dyL == 0))      //坐标差小于1mm，则返回方位角为0度
    {
        db = 0.00;  return db;
    }
    //坐标轴上特别角的处理
    else if ((dxL == 0) && (dyL > 0))      //矢量方向与y轴（大地坐标系的X轴）正方向相同，正北方向
    {
        db = 0.00;      return db;
    }
    else if ((dxL == 0) && (dyL < 0))      //矢量方向与y轴（大地坐标系的X轴）负方向相同，正南方向
    {
        db = 1.00 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL > 0))      //矢量方向与x轴（大地坐标系的Y轴）正方向相同，正东方向
    {
        db = 0.50 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL < 0))      //矢量方向与x轴（大地坐标系的Y轴）负方向相同，正西方向
    {
        db = 1.50 * PI;   return db;
    }
    else  db = fabs(atan(dy / dx));   //求出数学坐标系下角度的绝对值
    //特别角已经处理，没有分母为0.00的情况出现
    //一般方位角的处理
    if ((dxL > 0) && (dyL > 0))            //第一象限：东北方向区
    {
        db = 0.50 * PI - db;  return db;
    }
    if ((dxL > 0) && (dyL < 0))            //第四象限：东南方向区
    {
        db = 0.50 * PI + db;  return db;
    }
    if ((dxL < 0) && (dyL < 0))            //第三象限：西南方向区
    {
        db = 1.50 * PI - db;  return db;
    }
    if ((dxL < 0) && (dyL > 0))            //第二象限：西北方向区
    {
        db = 1.50 * PI + db;  return db;
    }
    return db;
}
//===========================================================================
//<<功能及用途>>：旋转后坐标计算
//<<返回值>>    ：旋转后坐标相对于x1,y1的X2，Y2新坐标
//<<参数说明>>  ：x1,y1,x2,y2分别为旋转基点的坐标值和相对于基点的旋转点的坐标
void CalculateRoundCoord(double x1, double y1, double& x2, double& y2, double angle)
{
    double Azimuth = CalculateAzimuth(x1, y1, x2, y2);
    double dl = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
    Azimuth -= angle;
    x2 = x1 + dl * sin(Azimuth);
    y2 = y1 + dl * cos(Azimuth);
}

//======================================================================================
//<<功能及用途>>：度转为度分秒
//<<返回值>>    ：度.分秒毫秒(如100度8分20.15秒表示为100.082015)
//<<参数说明>>  ：degree为小数度
double DegreeToDFM(double degree)
{
    int d, f;	//度，分
    double m;	//秒

    d = (int)degree;
    degree = (degree - d) * 60;
    f = (int)degree;
    m = (degree - f) * 60;
    degree = d + f / 100.0 + m / 10000.0;
    return degree;
}
//======================================================================================
//<<功能及用途>>：度分秒转为度
//<<返回值>>    ：小数度
//<<参数说明>>  ：dfm为度.分秒值
double DFMToDegree(double dfm)
{
    int d, f;
    double degree, m;

    d = (int)dfm;
    f = (int)((dfm - d) * 100 + 0.000000001);
    m = ((dfm - d) * 100 - f) * 100;
    degree = d + f / 60.0 + m / 3600.0;
    return degree;
}
//======================================================================================
//<<功能及用途>>：度转为弧度
//<<返回值>>    ：弧度
//<<参数说明>>  ：degree为度
double DegreeToRadian(double degree)
{
    double radian;
    radian = degree * PI / 180.00;
    return radian;
}

// 块内坐标变换：将点从块内坐标变换到插入后的全局坐标
inline void TransformBlockCoord(
    const dxf_Point& src,         // 原始点
    const dxf_Point& base,        // 块基点
    const dxf_Point& insert,      // 插入点
    double dXScale, double dYScale, double dZScale,
    double Angle,
    dxf_Point& out                // 输出点
)
{
    // 1. 先转为块内局部坐标
    double px = src.px - base.px;
    double py = src.py - base.py;
    double ph = src.ph - base.ph;

    // 2. 缩放
    double x = px * dXScale;
    double y = py * dYScale;
    double h = ph * dZScale;

    // 3. 旋转
    CalculateRoundCoord(0, 0, x, y, Angle);

    // 4. 平移到插入点
    out.px = x + insert.px;
    out.py = y + insert.py;
    out.ph = h + insert.ph;
}

//===============================================================================================

//功能：将大字体转换为线,读取并处理DXF文件中的形及汉字
//<<返回值>>:
//<<参数说明>>:mMtext MTEXT 结构
dxf_TextPLine* MTHZToPline(CDxfBase* pDxfR14Trim, dxf_MText mMtext, const std::string& mFontName, const std::string& mTxtFileName, int FontType)
{
    dxf_TextPLine* mTextPLine;
    CShxRead mShxTr(mFontName, mTxtFileName, pDxfR14Trim->mDxfR14Header.dAngleDir,
        pDxfR14Trim->mDxfR14Header.dAngleBase, pDxfR14Trim->mDxfR14Header.nAUNITS);
    mTextPLine = mShxTr.GetShxGraMT(mMtext, FontType);
    return mTextPLine;
}

//===============================================================================================
//功能：将大字体转换为线,读取并处理DXF文件中的形及汉字
//<<返回值>>:
//<<参数说明>>:mText TEXT 结构   CString mFontName    字库名
dxf_TextPLine* THZToPline(CDxfBase* pDxfR14Trim, dxf_Text mText, const std::string& mFontName, const std::string& mTxtFileName, int FontType)
{
    dxf_TextPLine* mTextPLine;
    CShxRead mShxTr(mFontName, mTxtFileName, pDxfR14Trim->mDxfR14Header.dAngleDir,
        pDxfR14Trim->mDxfR14Header.dAngleBase, pDxfR14Trim->mDxfR14Header.nAUNITS);
    mTextPLine = mShxTr.GetShxGraT(mText, FontType);
    return mTextPLine;
}

CDxfBase::CDxfBase()
{
    DefLayerNumber = 0;
    DefLineNumber = 0; //DXF文件中的线形数
    DxfFontStyleNumber = 0;//字样式结构数
    mDxf_Layer = NULL;
    mDxf_LineDefine = NULL;
    mDxf_FontStyle = NULL;
    mDxf_LayerData = NULL;
    m_blockDataArr = NULL;
    mDxfLayerDataOut = NULL;
    EntitesNumber = NULL;
    m_nBlockCount = 0;
}

CDxfBase::~CDxfBase()
{
    DEL_ARRAY(mDxf_LineDefine);
    DEL_ARRAY(mDxf_LayerData);
    DEL_ARRAY(mDxf_FontStyle);
    DEL_ARRAY(mDxf_Layer);
    DEL_ARRAY(mDxfLayerDataOut);
    DEL_ARRAY(EntitesNumber);
    DEL_ARRAY(m_blockDataArr);
}

void CDxfBase::ReadFile(char* szBuffer, ULONG nBufferSize) {
    SDxfGroupData	dxfGroup;
    ULONG			DxfDataPos = 0;

    while (1) {
        if (DxfDataPos >= nBufferSize) {
            break;
        }
        ReadDxfGroup(szBuffer, nBufferSize, DxfDataPos, dxfGroup);
        if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_HEAER) {
            GetR14Header(szBuffer, nBufferSize, DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_LAYER) {
            GetLayerTable(szBuffer, nBufferSize, DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_LTYPE) {
            GetLineType(szBuffer, nBufferSize, DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_STYLE) {
            GetStyleTable(szBuffer, nBufferSize, DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_BLOCK_RECORD) {
            GetBlockData(szBuffer, nBufferSize, DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_ENTITIES) {
            GetLayerData(szBuffer, nBufferSize, DxfDataPos);
        }
    }
}

ULONG CDxfBase::MoveTo(char* DxfData, ULONG nDxfDataSize, ULONG nStartPos, const char* szFlag)
{
    ULONG			nDxfDataPos = nStartPos;
    SDxfGroupData	dxfGroup;

    while ((dxfGroup.nCode != 2 || dxfGroup.szVaule != szFlag) && nDxfDataPos < nDxfDataSize) {
        ReadDxfGroup(DxfData, nDxfDataSize, nDxfDataPos, dxfGroup);
    }

    return nDxfDataPos;
}

//////////////////////////////////////////////////////////////////////
//功能：读DXF文件的组
//入口参数：DxfData--DXF文件全部内容的块
//mDxfDataSize--文件大小
//DxfDataPos--当前位置
//返回值: 组结构(错误时组代码为-10,值为空)
void CDxfBase::ReadDxfGroup(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, SDxfGroupData& ReGroup)
{
	ULONG	StreamPos = DxfDataPos;
	int		L = 0, L1;
	char* pszTmp = NULL;

	ReGroup.nCode = -10;
	ReGroup.szVaule = "";

	DxfData += StreamPos;
	if (StreamPos < mDxfDataSize)
	{
		char* pNewline = strchr(DxfData, '\n');
		L = pNewline ? (int)(pNewline - DxfData + 1) : -1;
		if (L < 0 || !pNewline)
		{
			DxfData += 1;
			StreamPos += 1;
			DxfDataPos = StreamPos;
			ReGroup.nCode = -10;
			ReGroup.szVaule = "";
			return;
		}
		pszTmp = new char[L];
		memcpy(pszTmp, DxfData, L - 1);
		pszTmp[L - 1] = '\0';
		DxfData += L;
		StreamPos += L;
		DxfDataPos = StreamPos;
		ReGroup.nCode = atoi(pszTmp);
		delete[]pszTmp;
	}

	if (StreamPos < mDxfDataSize) {
		char* pNewline = strchr(DxfData, '\n');
		L1 = pNewline ? (int)(pNewline - DxfData + 1) : -1;
		if (L1 < 0 || !pNewline) {
			DxfData += 1;
			StreamPos += 1;
			DxfDataPos = StreamPos;
			ReGroup.nCode = -10;
			ReGroup.szVaule = "";
			return;
		}
		pszTmp = new char[L1];
		memcpy(pszTmp, DxfData, L1 - 1);
		pszTmp[L1 - 1] = '\0';
		ReGroup.szVaule = pszTmp;
		delete[]pszTmp;
		trimBoth(ReGroup.szVaule);  // 使用组合函数，一次性去除首尾空白

		DxfData += L1;
		StreamPos += L1;
		DxfDataPos = StreamPos;
	}
}

//===================================================================
//DXF文件中读点
dxf_Point* CDxfBase::ReadDxfPoint(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData	dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Point* mPoint = new dxf_Point;       //点结构
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mPoint->nColor = GetLayerColor(mLayerNo);
            break;
        case DXF_CODE_X:  //X坐标
            mPoint->px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mPoint->py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mPoint->ph = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_COLOR:  //颜色
            mPoint->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case 50:  //方向
            //			mPoint->Angle=atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mPoint->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }

        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }
    DxfDataPos = PosOld;
    return mPoint;
}

//===================================================================================================
//读DXF文件中LINE实体  //线段
dxf_Line* CDxfBase::ReadDxfLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Line* mLine = new dxf_Line;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mLine->nLayerNum = mLayerNo;
            mLine->nColor = GetLayerColor(mLayerNo);
            mLine->szLineTypeName = GetLayerLineType(mLayerNo);

            break;
        case DXF_CODE_X:  //X坐标
            mLine->blp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mLine->blp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mLine->blp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 11:  //X坐标
            mLine->elp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //Y坐标
            mLine->elp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标
            mLine->elp.ph = atof(dxfGroup.szVaule.c_str());
            break;
            //以下为实体通用组码
        case DXF_CODE_COLOR:  //颜色
            mLine->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mLine->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mLine->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mLine->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }
    DxfDataPos = PosOld;

    return mLine;
}

//===================================================================================================
//读DXF文件中XLINE实体
dxf_Line* CDxfBase::ReadDxfXLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Line* mXLine = new dxf_Line;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mXLine->nLayerNum = mLayerNo;
            mXLine->nColor = GetLayerColor(mLayerNo);
            mXLine->szLineTypeName = GetLayerLineType(mLayerNo);

            break;
        case DXF_CODE_X:  //X坐标
            mXLine->blp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mXLine->blp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mXLine->blp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 11:  //X坐标
            mXLine->elp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //Y坐标
            mXLine->elp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标
            mXLine->elp.ph = atof(dxfGroup.szVaule.c_str());
            break;
            //以下为实体通用组码
        case DXF_CODE_COLOR:  //颜色
            mXLine->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mXLine->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mXLine->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mXLine->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }
    DxfDataPos = PosOld;

    return mXLine;
}
//===================================================================================================
//读DXF文件中MLINE实体
dxf_MLine* CDxfBase::ReadDxfMLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_MLine* mMLine = new dxf_MLine;       //多行线结构
    
    ULONG PosOld = DxfDataPos;
    int k1 = 0, k2 = 0, k3 = 0;
    int k74 = 0, k75 = 0;
    int k41 = 0, k42 = 0;
    int MentNumber = 0;
    int i = 0;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mMLine->nLayerNum = mLayerNo;
            mMLine->nColor = GetLayerColor(mLayerNo);
            mMLine->szLineTypeName = GetLayerLineType(mLayerNo);
            break;
        case 40:  //线间距宽
            //			mMLine->LineWidth=atof(dxfGroup.szVaule.c_str());
            break;
        case 70://70 辅助线方向  0=top, 1=zero, 2=bottom
            //			mMLine->Justification=atoi(dxfGroup.szVaule.c_str());
            break;
        case 71://71  是否闭合  1=open, 3=closed
            mMLine->bIsClose = atoi(dxfGroup.szVaule.c_str());
            break;
        case 72://72  节点数
            mMLine->nNumberVertices = atoi(dxfGroup.szVaule.c_str());
            if (mMLine->nNumberVertices <= 0) {
                LOG_WARNING("Invalid nNumberVertices: " << mMLine->nNumberVertices);
                break;
            }
            
            mMLine->lp11 = new dxf_Point[mMLine->nNumberVertices];  //11 21 31 节点坐标
            mMLine->lp12 = new dxf_Point[mMLine->nNumberVertices];  //12 22 32 对应11节点矢量坐标
            mMLine->lp13 = new dxf_Point[mMLine->nNumberVertices];  //13 23 33 对应11节点矢量坐标
            mMLine->pNumberParameters = new int* [mMLine->nNumberVertices];    //74  单元线数
            mMLine->pElementParameters = new double** [mMLine->nNumberVertices];

            break;
        case 73://73  组成部分数 在MLINESTYLE中定义
            MentNumber = mMLine->nNumberElements = atoi(dxfGroup.szVaule.c_str());
            for (i = 0; i < mMLine->nNumberVertices; i++)
            {
                mMLine->pNumberParameters[i] = new int[MentNumber];    //74  单元线数
                mMLine->pElementParameters[i] = new double* [MentNumber];
            }
            break;

        case DXF_CODE_X:  //起始点X坐标
            mMLine->blp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //起始点Y坐标
            mMLine->blp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //起始点Z坐标
            mMLine->blp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 11:  //X坐标
            mMLine->lp11[k1].px = atof(dxfGroup.szVaule.c_str());
            k74 = k75 = 0;
            break;
        case 21:  //Y坐标
            mMLine->lp11[k1].py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标
            mMLine->lp11[k1].ph = atof(dxfGroup.szVaule.c_str());
            k1++;
            break;
        case 12:  //X坐标  对应11节点矢量坐标 该顶点线段开始方向矢量（多条目；每个顶点都有该条目）
            mMLine->lp12[k2].px = atof(dxfGroup.szVaule.c_str());
            break;
        case 22:  //Y坐标
            mMLine->lp12[k2].py = atof(dxfGroup.szVaule.c_str());
            break;
        case 32:  //Z坐标
            mMLine->lp12[k2].ph = atof(dxfGroup.szVaule.c_str());
            k2++;
            break;
        case 13:  //X坐标  对应11节点矢量坐标 该顶点的斜接方向矢量（多条目；每个顶点都有该条目）
            mMLine->lp13[k3].px = atof(dxfGroup.szVaule.c_str());
            break;
        case 23:  //Y坐标
            mMLine->lp13[k3].py = atof(dxfGroup.szVaule.c_str());
            break;
        case 33:  //Z坐标
            mMLine->lp13[k3].ph = atof(dxfGroup.szVaule.c_str());
            k3++;
            break;
        case 74:  //该元素的参数数目
            //k75=0;
            k41 = 0;
            mMLine->pNumberParameters[k1 - 1][k74] = atoi(dxfGroup.szVaule.c_str());
            //是否与线数有关
            mMLine->pElementParameters[k1 - 1][k74] = new double[atoi(dxfGroup.szVaule.c_str())];  //41  线间参数*74(code)
            k74++;
            break;
        case 41:  //线间参数*74(code)
            mMLine->pElementParameters[k1 - 1][k74 - 1][k41] = atof(dxfGroup.szVaule.c_str());
            k41++;
            break;
        case 75:  //75  该元素的区域填充参数的数目
            //k74=0;
            k42 = 0;
            //是否与线数有关
            k75++;
            break;
        case 42:  // 填充参数，基于75code
            //			mMLine->AreaFillParameters[k1-1][k75-1][k42]=atoi(dxfGroup.szVaule.c_str());
            k42++;
            break;
            //以下为实体通用组码
        case DXF_CODE_COLOR:  //颜色
            mMLine->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mMLine->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case 2:  //绘制使用的MLINE线样式名
            mMLine->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mMLine->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mMLine;
}
//===================================================================================================
//读DXF文件中PLINE实体
dxf_LWPLine* CDxfBase::ReadDxfPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_LWPLine* mPLine = new dxf_LWPLine;
    ULONG PosOld = DxfDataPos;
    ULONG PosOld1 = DxfDataPos;
    std::vector<dxf_Point> points;
    std::vector<double> curvature;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_SEQEND) && DxfDataPos < mDxfDataSize)
    {
        if (dxfGroup.nCode == 0 && dxfGroup.szVaule == DXF_FLAG_VERTEX)
        {
            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
            dxf_Point mPoint;
            curvature.push_back(0.0);
            while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
            {
                if (dxfGroup.nCode == DXF_CODE_X)  //X坐标
                {
                    mPoint.px = atof(dxfGroup.szVaule.c_str());
                }
                else if (dxfGroup.nCode == DXF_CODE_Y)  //Y坐标
                {
                    mPoint.ph = 0.0;
                    mPoint.py = atof(dxfGroup.szVaule.c_str());
                }
                //else if (dxfGroup.nCode == DXF_CODE_Z)  //Z坐标
                //{
                //	mPoint.ph = atof(dxfGroup.szVaule.c_str());

                //}
                else if (dxfGroup.nCode == DXF_CODE_CURVATURE)  //弯曲
                {
                    curvature.back() = atof(dxfGroup.szVaule.c_str());
                }
                PosOld1 = DxfDataPos;
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
            }
            points.push_back(mPoint);
            DxfDataPos = PosOld1;
        }

        if (dxfGroup.nCode == DXF_CODE_LAYER_NAME)  //实体所在图层名
        {
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mPLine->nLayerNum = mLayerNo;
            mPLine->nColor = GetLayerColor(mLayerNo);
            mPLine->szLineTypeName = GetLayerLineType(mLayerNo);
        }
        else if (dxfGroup.nCode == DXF_CODE_CLOSE)   //是否闭合
        {
            mPLine->close = atoi(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_FILL_TYPE)   //填充形式
        {
            //			mPLine->fill=atoi(dxfGroup.szVaule.c_str());
        }
        //以下为实体通用组码
        else if (dxfGroup.nCode == DXF_CODE_COLOR)  //颜色
        {
            mPLine->nColor = atol(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_VISIBLE)  //对象是否可见 0-可见 1-不可见
        {
            //			mPLine->Visibility=atoi(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_LINE_TYPE_NAME)  //绘制使用的线型名
        {
            mPLine->szLineTypeName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == DXF_CODE_LINE_SCALE)  //线比例
        {
            mPLine->dLineScale = atof(dxfGroup.szVaule.c_str());
        }
        PosOld = DxfDataPos;
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    mPLine->count = points.size();
    mPLine->dp = new dxf_Point[mPLine->count];
    mPLine->Curvature = new double[mPLine->count + 1];
    for (int nn = 0; nn < mPLine->count + 1; nn++)
    {
        mPLine->Curvature[nn] = 0.0;
    }
    for (size_t i = 0; i < points.size(); i++)
    {
        mPLine->dp[i] = points[i];
    }
    for (size_t i = 0; i < curvature.size(); i++)
    {
        mPLine->Curvature[i] = curvature[i];
    }

    DxfDataPos = PosOld;
    return mPLine;
}
//===================================================================================================
//读DXF文件中LWPLINE实体
dxf_LWPLine* CDxfBase::ReadDxfLWPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_LWPLine* mLWPLine = new dxf_LWPLine;
    //return mLWPLine;
    ULONG PosOld = DxfDataPos;
    //dxf_Point *mPoint;
    int i = 0;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        if (dxfGroup.nCode == 90)
        {
            mLWPLine->count = atoi(dxfGroup.szVaule.c_str());
            mLWPLine->dp = new dxf_Point[mLWPLine->count];
            mLWPLine->Curvature = new double[mLWPLine->count + 1];
            for (int nn = 0; nn < mLWPLine->count + 1; nn++)
            {
                mLWPLine->Curvature[nn] = 0.0;
            }
        }
        else if (dxfGroup.nCode == DXF_CODE_X)  //X坐标
        {
            mLWPLine->dp[i].px = atof(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_Y)  //Y坐标
        {
            mLWPLine->dp[i].ph = 0.0;
            mLWPLine->dp[i].py = atof(dxfGroup.szVaule.c_str());
            i++;
        }
        else if (dxfGroup.nCode == DXF_CODE_CURVATURE)  //弯曲
        {
            mLWPLine->Curvature[i - 1] = atof(dxfGroup.szVaule.c_str());
            //ik++;
        }
        else if (dxfGroup.nCode == DXF_CODE_LAYER_NAME)  //实体所在图层名
        {
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mLWPLine->nLayerNum = mLayerNo;
            mLWPLine->nColor = GetLayerColor(mLayerNo);
            mLWPLine->szLineTypeName = GetLayerLineType(mLayerNo);
        }
        else if (dxfGroup.nCode == DXF_CODE_CLOSE)  //是否闭合
        {
            mLWPLine->close = atoi(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_COLOR)  //颜色
        {
            mLWPLine->nColor = atol(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_VISIBLE)  //对象是否可见 0-可见 1-不可见
        {
            //			mLWPLine->Visibility=atoi(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == DXF_CODE_FILL_TYPE)  //绘制使用的线型名
        {
            mLWPLine->szLineTypeName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == DXF_CODE_LINE_SCALE)  //线比例
        {
            mLWPLine->dLineScale = atof(dxfGroup.szVaule.c_str());
        }
        PosOld = DxfDataPos;
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;

    return mLWPLine;
}
//===================================================================================================
//读DXF文件中SPLINE实体
dxf_SPLine* CDxfBase::ReadDxfSPLine(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_SPLine* mSPLine = new dxf_SPLine;
    ULONG PosOld = DxfDataPos;
    int ki = 0, kj = 0, kk = 0;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;

        switch (dxfGroup.nCode)
        {
        case DXF_CODE_X:  //控制点X坐标
            mSPLine->Cp[kj].px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //控制点Y坐标
            mSPLine->Cp[kj].py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //控制点Z坐标
            mSPLine->Cp[kj].ph = atof(dxfGroup.szVaule.c_str());
            kj++;
            break;
        case 11:  //节点X坐标
            mSPLine->Kp[kk].px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //节点Y坐标
            mSPLine->Kp[kk].py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //节点Z坐标
            mSPLine->Kp[kk].ph = atof(dxfGroup.szVaule.c_str());
            kk++;
            break;
        case 12:  //起始点X坐标矢量
            //			mSPLine->bp.px=atof(dxfGroup.szVaule.c_str());
            break;
        case 22:  //起始点Y坐标矢量
            //			mSPLine->bp.py=atof(dxfGroup.szVaule.c_str());
            break;
        case 32:  //起始点Z坐标矢量
            //			mSPLine->bp.ph=atof(dxfGroup.szVaule.c_str());

            break;
        case 13:  //结束点X坐标矢量
            //			mSPLine->ep.px=atof(dxfGroup.szVaule.c_str());
            break;
        case 23:  //结束点Y坐标矢量
            //			mSPLine->ep.py=atof(dxfGroup.szVaule.c_str());
            break;
        case 33:  //结束点Z坐标矢量
            //			mSPLine->ep.ph=atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mSPLine->nLayerNum = mLayerNo;
            mSPLine->nColor = GetLayerColor(mLayerNo);
            mSPLine->szLineTypeName = GetLayerLineType(mLayerNo);
            break;
        case 70:  //曲线类型 1闭合 2周期 4有理 8平面 16直线
            //			mSPLine->SpType=atoi(dxfGroup.szVaule.c_str());
            break;
        case 71:  //曲线弯曲个数
            mSPLine->cDegree = atoi(dxfGroup.szVaule.c_str());
            break;
        case 72:  //节点数
            mSPLine->countK = atoi(dxfGroup.szVaule.c_str());
            DEL_ARRAY(mSPLine->KnoteLengh);
            mSPLine->KnoteLengh = new double[mSPLine->countK];
            break;
        case 73:  //控制点数
            mSPLine->countC = atoi(dxfGroup.szVaule.c_str());
            DEL_ARRAY(mSPLine->Cp);
            mSPLine->Cp = new dxf_Point[mSPLine->countC];
            break;
        case 74:  //需平滑的实际点数
            //			mSPLine->FitNumber=atoi(dxfGroup.szVaule.c_str());
            DEL_ARRAY(mSPLine->Kp);
            mSPLine->Kp = new dxf_Point[mSPLine->countK];
            break;
        case 40:  //节长度（每节一个）
            mSPLine->KnoteLengh[ki] = atof(dxfGroup.szVaule.c_str());
            ki++;
            break;
        case 42:  //节点误差
            //			mSPLine->Ktolerance=atof(dxfGroup.szVaule.c_str());

            break;
        case 43:  //控制点误差
            //			mSPLine->Ctolerance=atof(dxfGroup.szVaule.c_str());

            break;
        case 44:  //平滑点误差
            //			mSPLine->Ftolerance=atof(dxfGroup.szVaule.c_str());

            break;
        case 210:  //X方向法向量(app 3d向量)
            //			mSPLine->Nvector.px=atof(dxfGroup.szVaule.c_str());

            break;
        case 220:  //Y方向法向量
            //			mSPLine->Nvector.py=atof(dxfGroup.szVaule.c_str());

            break;
        case 230:  //Z方向法向量
            //			mSPLine->Nvector.ph=atof(dxfGroup.szVaule.c_str());

            break;
        case DXF_CODE_COLOR:  //颜色
            mSPLine->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mSPLine->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mSPLine->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mSPLine->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mSPLine;
}
//===================================================================================================
//读DXF文件中CIRCLE实体
dxf_Circle* CDxfBase::ReadDxfCircle(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    int		nValue230 = 0;
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Circle* mCircle = new dxf_Circle;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mCircle->nLayerNum = mLayerNo;
            mCircle->nColor = GetLayerColor(mLayerNo);
            mCircle->szLineTypeName = GetLayerLineType(mLayerNo);

            break;
        case DXF_CODE_X:  //X坐标
            mCircle->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mCircle->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mCircle->dp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_RADIUS:  //半径
            mCircle->r = atof(dxfGroup.szVaule.c_str());
            break;
        case 230://解决X镜像问题
            nValue230 = atoi(dxfGroup.szVaule.c_str());
            if (nValue230 == -1) {
                mCircle->dp.px = -mCircle->dp.px;
            }
            break;
            //通用组玛
        case DXF_CODE_COLOR:  //颜色
            mCircle->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mCircle->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mCircle->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mCircle->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mCircle;
}
//===================================================================================================
//读DXF文件中Dimension实体
dxf_Dimension* CDxfBase::ReadDxfDimension(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Dimension* mDimension = new dxf_Dimension;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_X:  //X坐标
            mDimension->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mDimension->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mDimension->dp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 2:  //块名
            mDimension->szBlockName = dxfGroup.szVaule;
            break;
        case 11:  //X坐标
            mDimension->mp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //Y坐标
            mDimension->mp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标
            mDimension->mp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 70:  //标注类型
            //			mDimension->DimensionType=atoi(dxfGroup.szVaule.c_str());
            break;
            //通用组玛
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mDimension->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_COLOR:  //颜色
            //mDimension->nColor=DxfColorPalette[atol(dxfGroup.szVaule.c_str())];
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mDimension;
}

//===================================================================================================
//读DXF文件中HELIX实体  //螺旋
dxf_Helix* CDxfBase::ReadDxfHelix(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Helix* mHelix = new dxf_Helix;
    ULONG PosOld = DxfDataPos;
    int knotIndex = -1;
    int controlPointIndex = -1;
    bool inSplineSection = false;
    bool inHelixSection = false;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case 100:  // 子类标记
            if (dxfGroup.szVaule == "AcDbSpline") {
                inSplineSection = true;
                inHelixSection = false;
            }
            else if (dxfGroup.szVaule == "AcDbHelix") {
                inSplineSection = false;
                inHelixSection = true;
            }
            break;
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mHelix->nColor = GetLayerColor(mLayerNo);
            break;
        case DXF_CODE_X:  //第一个坐标组（螺旋中心点或控制点X）
            if (inHelixSection) {
                mHelix->centerPoint.px = atof(dxfGroup.szVaule.c_str());
            }
            else if (inSplineSection && mHelix->controlPoints && controlPointIndex >= 0 && controlPointIndex < mHelix->numControlPoints) {
                mHelix->controlPoints[controlPointIndex].px = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case DXF_CODE_Y:  //第一个坐标组Y
            if (inHelixSection) {
                mHelix->centerPoint.py = atof(dxfGroup.szVaule.c_str());
            }
            else if (inSplineSection && mHelix->controlPoints && controlPointIndex >= 0 && controlPointIndex < mHelix->numControlPoints) {
                mHelix->controlPoints[controlPointIndex].py = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case DXF_CODE_Z:  //第一个坐标组Z
            if (inHelixSection) {
                mHelix->centerPoint.ph = atof(dxfGroup.szVaule.c_str());
            }
            else if (inSplineSection && mHelix->controlPoints && controlPointIndex >= 0 && controlPointIndex < mHelix->numControlPoints) {
                mHelix->controlPoints[controlPointIndex].ph = atof(dxfGroup.szVaule.c_str());
                controlPointIndex++;
            }
            break;
        case 11:  //第二个坐标组X（起始点或轴向量）
            if (inHelixSection) {
                mHelix->startPoint.px = atof(dxfGroup.szVaule.c_str());
            }
            else {
                mHelix->axisVector.px = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case 21:  //第二个坐标组Y
            if (inHelixSection) {
                mHelix->startPoint.py = atof(dxfGroup.szVaule.c_str());
            }
            else {
                mHelix->axisVector.py = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case 31:  //第二个坐标组Z
            if (inHelixSection) {
                mHelix->startPoint.ph = atof(dxfGroup.szVaule.c_str());
            }
            else {
                mHelix->axisVector.ph = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case 12:  //第三个坐标组X（轴向量）
            mHelix->axisVector.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 22:  //第三个坐标组Y
            mHelix->axisVector.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 32:  //第三个坐标组Z
            mHelix->axisVector.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case 40:  //双精度浮点数（半径或节点值）
            if (inSplineSection && mHelix->knots && knotIndex >= 0 && knotIndex < mHelix->numKnots) {
                mHelix->knots[knotIndex] = atof(dxfGroup.szVaule.c_str());
                knotIndex++;
            }
            else if (inHelixSection) {
                mHelix->radius = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case 41:  //螺旋圈数
            mHelix->turns = atof(dxfGroup.szVaule.c_str());
            break;
        case 42:  //螺旋节距或公差
            if (inSplineSection) {
                mHelix->knotTolerance = atof(dxfGroup.szVaule.c_str());
            }
            else {
                mHelix->pitch = atof(dxfGroup.szVaule.c_str());
            }
            break;
        case 43:  //控制点公差
            mHelix->controlTolerance = atof(dxfGroup.szVaule.c_str());
            break;
        case 70:  //样条标志
            mHelix->splineFlag = atoi(dxfGroup.szVaule.c_str());
            break;
        case 71:  //度数
            mHelix->degree = atoi(dxfGroup.szVaule.c_str());
            break;
        case 72:  //节点数
            mHelix->numKnots = atoi(dxfGroup.szVaule.c_str());
            if (mHelix->numKnots > 0 && mHelix->numKnots < 10000) {  // 添加合理性检查
                // 如果已经分配过内存，先释放
                if (mHelix->knots) {
                    delete[] mHelix->knots;
                    mHelix->knots = nullptr;
                }
                mHelix->knots = new double[mHelix->numKnots];
                knotIndex = 0;
            }
            break;
        case 73:  //控制点数
            mHelix->numControlPoints = atoi(dxfGroup.szVaule.c_str());
            if (mHelix->numControlPoints > 0 && mHelix->numControlPoints < 10000) {  // 添加合理性检查
                // 如果已经分配过内存，先释放
                if (mHelix->controlPoints) {
                    delete[] mHelix->controlPoints;
                    mHelix->controlPoints = nullptr;
                }
                mHelix->controlPoints = new dxf_Point[mHelix->numControlPoints];
                controlPointIndex = 0;
            }
            break;
        case 74:  //拟合点数
            mHelix->numFitPoints = atoi(dxfGroup.szVaule.c_str());
            break;
        case 90:  //主版本号
            mHelix->majorVersion = atoi(dxfGroup.szVaule.c_str());
            break;
        case 91:  //维护版本号
            mHelix->maintVersion = atoi(dxfGroup.szVaule.c_str());
            break;
        case 280:  //恒定半径标志
            mHelix->constRadius = atoi(dxfGroup.szVaule.c_str());
            break;
        case 290:  //螺旋方向
            mHelix->handedness = atoi(dxfGroup.szVaule.c_str());
            break;
        case 310:  //二进制数据
            mHelix->binaryData.push_back(dxfGroup.szVaule);
            break;
        case DXF_CODE_COLOR:  //颜色
            mHelix->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            // 可以在这里处理可见性
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mHelix;
}

//===================================================================================================
//读DXF文件中INSERT实体
dxf_Insert* CDxfBase::ReadDxfInsert(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Insert* mInsert = new dxf_Insert;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            //			mInsert->nLayerNum=mLayerNo;
            break;
        case DXF_CODE_X:  //X坐标
            mInsert->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mInsert->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mInsert->dp.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 2:  //块名
            mInsert->szBlockName = dxfGroup.szVaule;

            break;
        case 41:  //41  绘制时图形X比例（可选，缺省值= 1）
            mInsert->dXScale = atof(dxfGroup.szVaule.c_str());

            break;
        case 42:  //绘制时图形Y比例（可选，缺省值= 1）
            mInsert->dYScale = atof(dxfGroup.szVaule.c_str());

            break;
        case 43:  //绘制时图形Z比例（可选，缺省值= 1）
            mInsert->dZScale = atof(dxfGroup.szVaule.c_str());

            break;
        case 50:  //旋转角度（可选，缺省值= 0）
            mInsert->dAngle = atof(dxfGroup.szVaule.c_str());

            break;
            //通用组玛
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mInsert->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_COLOR:  //颜色
            //mInsert->nColor=DxfColorPalette[atol(dxfGroup.szVaule.c_str())];
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mInsert;
}
//=======================================================================================================
//读DXF文件中填充实体
dxf_Hatch* CDxfBase::ReadDxfHatch(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";
    int i = 0, j, k, ki;
    int kk = 0, dx = 0, mp = 0, ny = 0, nSideType;

    dxf_Hatch* mHatch = new dxf_Hatch;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            //			mHatch->nColor=GetLayerColor(mLayerNo);
            break;
        case 2:  //2 填充图案名
            //			mHatch->mHatchName=dxfGroup.szVaule;
            break;
        case 70:  //70	实体填充标志（实体填充= 1；图案填充= 0）
            //			mHatch->mHatchFlag=atoi(dxfGroup.szVaule.c_str());
            break;
        case 71:    //71	关联填充标志（关联的= 1；不关联的= 0）
            //			mHatch->mHatchLink=atoi(dxfGroup.szVaule.c_str());
            break;
        case 91:    //91	边界路径（环）的数目
            //			mHatch->mSideNumber=atoi(dxfGroup.szVaule.c_str());
            break;
        case 75:  //75	填充样式
            //0 = 填充"奇数"区域（"普通"样式）；
            //1 = 只填充最外面的区域（"外部"样式）；
            //2 = 填充整个区域（"忽略"样式）；
            //			mHatch->mHatchSty=atoi(dxfGroup.szVaule.c_str());
            break;
        case 52:  //52	填充图案角度（只用于图案填充）
            //			mHatch->mHatchAngle=atof(dxfGroup.szVaule.c_str());
            break;
        case 41:  //41	填充图案比例或间距（只用于图案填充）

            //			mHatch->mHatchWidth=atof(dxfGroup.szVaule.c_str());
            break;
        case 92: //92	边界路径类型标志（位码）
            //0 = 缺省设置；
            //1 = 外部的；
            //2 = 多段线；
            //4 = 导出的
            //8 = 文本框；
            //16 = 最外部的
            nSideType = atoi(dxfGroup.szVaule.c_str());
            if (nSideType & 0x0002)
                dx = 1;  //多段线
            //根据该数确定如何读取
            if (dx == 1)  //多线段
            {
                //mHatch->
                dxf_LWPLine* mLWPLine = new dxf_LWPLine;
                //mHatch->LWPLineNumber=1;
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

                while (mp != 1)
                {
                    PosOld = DxfDataPos;
                    switch (dxfGroup.nCode)
                    {
                    case 72:  //有无圆弧部分
                        //
                        break;
                    case 73:  //是否闭合
                        //						mLWPLine->close=mHatch->mCloseType=atoi(dxfGroup.szVaule.c_str());
                        break;
                    case 93:  //节点数
                        //mHatch->
                        mLWPLine->count = atoi(dxfGroup.szVaule.c_str());
                        //mHatch->
                        //delete []  mLWPLine->dp;
                        mLWPLine->dp = new dxf_Point[mLWPLine->count];
                        //mHatch->
                        //delete []  mLWPLine->Curvature;
                        mLWPLine->Curvature = new double[mLWPLine->count];
                        for (ny = 0; ny < mLWPLine->count; ny++)
                        {
                            mLWPLine->Curvature[ny] = 0;
                        }
                        i = kk = 0;
                        break;
                    case DXF_CODE_X:  //X
                        //mHatch->
                        mLWPLine->dp[i].px = atof(dxfGroup.szVaule.c_str());
                        break;
                    case DXF_CODE_Y:  //Y
                        //mHatch->
                        mLWPLine->dp[i].py = atof(dxfGroup.szVaule.c_str());
                        mLWPLine->dp[i].ph = 0;

                        i++; //mHatch->
                        if (i == mLWPLine->count && kk == 0) mp = 1;
                        break;
                    case 42:  //曲率
                        //mHatch->
                        mLWPLine->Curvature[i - 1] = atof(dxfGroup.szVaule.c_str());
                        kk++; //mHatch->
                        if (i == mLWPLine->count) mp = 1;
                        break;
                    }
                    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                }
                DxfDataPos = PosOld;
                mHatch->mLWPLine.push_back(mLWPLine);
            }
            else   //组合边
            {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                PosOld = DxfDataPos;
                while (dxfGroup.nCode != 93 && DxfDataPos < mDxfDataSize)
                {
                    if (dxfGroup.nCode == 93)  //93	边界路径中的边数（当边界不只是多段线时）
                    {
                        i = atoi(dxfGroup.szVaule.c_str());
                        break;
                    }
                    else
                    {
                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                        PosOld = DxfDataPos;
                    }
                }
                DxfDataPos = PosOld;
                i = atoi(dxfGroup.szVaule.c_str());

                for (j = 0; j < i; j++)
                {
                    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                    PosOld = DxfDataPos;
                    if (dxfGroup.nCode == 72)
                    {
                        k = atoi(dxfGroup.szVaule.c_str());
                        if (k == 4)  //样条
                        {
                            //mHatch->
                            dxf_SPLine* mSPLine = new dxf_SPLine;
                            //mHatch->SPLineNumber=1;
                            //DxfDataPos=PosOld;
                            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            do
                            {
                                switch (dxfGroup.nCode)
                                {
                                case 95:   //	结点数
                                    //mHatch->
                                    mSPLine->countK = atoi(dxfGroup.szVaule.c_str());
                                    DEL_ARRAY(mSPLine->KnoteLengh);
                                    mSPLine->KnoteLengh = new double[mSPLine->countK];
                                    break;
                                case 96:  //控制点数
                                    //mHatch->
                                    mSPLine->countC = atoi(dxfGroup.szVaule.c_str());
                                    //delete[] mHatch->mSPLine->Cp;
                                    //mHatch->mHatch->
                                    mSPLine->Cp = new dxf_Point[mSPLine->countC];
                                    //无含义
                                    mSPLine->Kp = new dxf_Point[mSPLine->countC * 2];
                                    break;
                                case 40:   //路经长mHatch->
                                    for (ki = 0; ki < mSPLine->countK; ki++)
                                    {
                                        PosOld = DxfDataPos;
                                        //mHatch->
                                        mSPLine->KnoteLengh[ki] = atof(dxfGroup.szVaule.c_str());
                                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                                    }
                                    DxfDataPos = PosOld;
                                    break;
                                case 10:  //XmHatch->
                                    for (ki = 0; ki < mSPLine->countC; ki++)
                                    {
                                        //mHatch->
                                        mSPLine->Cp[ki].px = atof(dxfGroup.szVaule.c_str());
                                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                                        PosOld = DxfDataPos;
                                        //mHatch->
                                        mSPLine->Cp[ki].py = atof(dxfGroup.szVaule.c_str());
                                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                                    }
                                    DxfDataPos = PosOld;

                                    break;
                                    //case 20:  //Y
                                default:
                                    break;
                                }
                                PosOld = DxfDataPos;
                                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            } while (dxfGroup.nCode != 72 && dxfGroup.nCode != 97);  //j<=i-1);
                            DxfDataPos = PosOld;
                            mHatch->mSPLine.push_back(mSPLine);
                        }
                        else if (k == 1)  //直线
                        {
                            //if(mHatch->LineNumber == 0) mHatch->
                            dxf_Line* mLine = new dxf_Line;
                            //mHatch->LineNumber=1;
                            //DxfDataPos=PosOld;
                            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            do
                            {
                                switch (dxfGroup.nCode)
                                {
                                case DXF_CODE_X:  //X
                                    //mHatch->
                                    mLine->blp.px = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case DXF_CODE_Y:  //Y
                                    //mHatch->
                                    mLine->blp.py = atof(dxfGroup.szVaule.c_str());
                                    mLine->blp.ph = 0;
                                    break;
                                case 11:  //X
                                    //mHatch->
                                    mLine->elp.px = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 21:  //Y
                                    //mHatch->
                                    mLine->elp.py = atof(dxfGroup.szVaule.c_str());
                                    mLine->elp.ph = 0;
                                    break;
                                }
                                PosOld = DxfDataPos;
                                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            } while (dxfGroup.nCode != 72 && dxfGroup.nCode != 97);  //j<=i-1);
                            DxfDataPos = PosOld;
                            mHatch->mLine.push_back(mLine);
                        }

                        else if (k == 2) //圆弧
                        {
                            //mHatch->
                            dxf_Arc* mArc = new dxf_Arc;
                            //mHatch->ArcNumber=1;
                            //DxfDataPos=PosOld;
                            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            do
                            {
                                switch (dxfGroup.nCode)
                                {
                                case DXF_CODE_X:  //X
                                    //mHatch->
                                    mArc->dp.px = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case DXF_CODE_Y:  //Y
                                    //mHatch->
                                    mArc->dp.py = atof(dxfGroup.szVaule.c_str());
                                    mArc->dp.ph = 0;
                                    break;
                                case DXF_CODE_RADIUS:  //r
                                    //mHatch->
                                    mArc->Radius = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 50:  //ba
                                    //mHatch->
                                    mArc->BeAngle = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 51:  //ea
                                    //mHatch->
                                    mArc->EnAngle = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 73:  //逆时针标志
                                    //mHatch->
                                    mArc->IsAnti = atoi(dxfGroup.szVaule.c_str());
                                    break;
                                }
                                PosOld = DxfDataPos;
                                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

                                //Reading=true;
                            } while (dxfGroup.nCode != 72 && dxfGroup.nCode != 97);  //j<=i-1);
                            DxfDataPos = PosOld;
                            mHatch->mArc.push_back(mArc);
                        }
                        else if (k == 3)  //椭圆弧
                        {
                            //mHatch->
                            dxf_Ellipse* mEllipse = new dxf_Ellipse;
                            //mHatch->EllipseNumber=1;
                            //DxfDataPos=PosOld;
                            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                            do
                            {
                                switch (dxfGroup.nCode)
                                {
                                case DXF_CODE_X:  //X
                                    //mHatch->
                                    mEllipse->dp.px = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case DXF_CODE_Y:  //Y
                                    //mHatch->
                                    mEllipse->dp.py = atof(dxfGroup.szVaule.c_str());
                                    mEllipse->dp.ph = 0;
                                    break;
                                case 11:  //X
                                    //mHatch->
                                    mEllipse->ap.px = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 21:  //Y
                                    //mHatch->
                                    mEllipse->ap.py = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 40:  //b/a
                                    //mHatch->
                                    mEllipse->Ratio = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 50:  //ba
                                    //mHatch->
                                    mEllipse->BeAngle = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 51:  //ea
                                    //mHatch->
                                    mEllipse->EnAngle = atof(dxfGroup.szVaule.c_str());
                                    break;
                                case 73:  //逆时针标志
                                    //mHatch->
                                    mEllipse->IsAnti = atoi(dxfGroup.szVaule.c_str());
                                    break;
                                }
                                PosOld = DxfDataPos;
                                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                                //Reading=true;
                            } while (dxfGroup.nCode != 72 && dxfGroup.nCode != 97);  //j<=i-1);
                            //Reading=false;
                            DxfDataPos = PosOld;
                            mHatch->mEllipse.push_back(mEllipse);
                        }
                    }
                    else
                    {
                        j--;
                    }
                }
            }
            break;
        case 97: //97  源边界引用为0时不引用（边界可能已删除）

            //			mHatch->mSourceSide=atoi(dxfGroup.szVaule.c_str());
            break;
            //============================================================================
            //通用组玛
        case DXF_CODE_COLOR:  //颜色
            //			mHatch->nColor=atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mHatch->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mHatch;
}
//===================================================================================================
//读DXF文件中ELLIPSE实体
dxf_Ellipse* CDxfBase::ReadDxfEllipse(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Ellipse* mEllipse = new dxf_Ellipse;
    ULONG PosOld = DxfDataPos;
    mEllipse->IsAnti = 1;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mEllipse->nLayerNum = mLayerNo;
            mEllipse->nColor = GetLayerColor(mLayerNo);
            mEllipse->szLineTypeName = GetLayerLineType(mLayerNo);
            break;
        case DXF_CODE_X:  //X坐标
            mEllipse->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mEllipse->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mEllipse->dp.ph = atof(dxfGroup.szVaule.c_str());
        case 11:  //长轴端点Y坐标(相对于中心点)
            mEllipse->ap.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //长轴端点Y坐标
            mEllipse->ap.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //长轴端点Z坐标
            mEllipse->ap.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 40:  //短轴与长轴的比率
            mEllipse->Ratio = atof(dxfGroup.szVaule.c_str());
            break;
        case 41:  //起始角度(完整椭圆为0)
            mEllipse->BeAngle = atof(dxfGroup.szVaule.c_str());
            break;
        case 42:  //终止角度(完整椭圆为2PI)
            mEllipse->EnAngle = atof(dxfGroup.szVaule.c_str());

            break;
        case 230:  //角度的方向>0逆时针  <0 顺时针
            mEllipse->IsAnti = atof(dxfGroup.szVaule.c_str());

            break;
            //通用组码
        case DXF_CODE_COLOR:  //颜色
            mEllipse->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mEllipse->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mEllipse->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mEllipse->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mEllipse;
}
//===================================================================================================
//读DXF文件中ARC实体
dxf_Arc* CDxfBase::ReadDxfArc(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Arc* mArc = new dxf_Arc;
    ULONG PosOld = DxfDataPos;

    int		nIsAnti = 0;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mArc->nLayerNum = mLayerNo;
            mArc->nColor = GetLayerColor(mLayerNo);
            mArc->szLineTypeName = GetLayerLineType(mLayerNo);

            break;
        case DXF_CODE_X:  //X坐标
            mArc->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标
            mArc->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标
            mArc->dp.ph = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_RADIUS:  //半径
            mArc->Radius = atof(dxfGroup.szVaule.c_str());
            break;
        case 50:  //起始角
            mArc->BeAngle = atof(dxfGroup.szVaule.c_str());
            //mArc->BeAngle = mArc->BeAngle * PI / 180;
            break;
        case 51:  //结尾角
            mArc->EnAngle = atof(dxfGroup.szVaule.c_str());
            if (nIsAnti < 0) {
                double dSweepAngle = mArc->EnAngle - mArc->BeAngle;
                mArc->BeAngle = 180 - mArc->BeAngle;
                mArc->EnAngle = (mArc->BeAngle - dSweepAngle);
                if (mArc->EnAngle < 0) {
                    mArc->EnAngle += 360;
                }
                else {
                    mArc->EnAngle -= 360;
                }
                mArc->IsAnti = -1;
            }
            //mArc->EnAngle = mArc->EnAngle * PI / 180;
            break;
        case 230:
            nIsAnti = atoi(dxfGroup.szVaule.c_str());
            if (nIsAnti < 0) {
                mArc->dp.px = -mArc->dp.px;
            }
            //			mArc->IsAnti = atoi(dxfGroup.szVaule.c_str());
            break;
            //通用组玛
        case DXF_CODE_COLOR:  //颜色
            mArc->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mArc->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_LINE_TYPE_NAME:  //绘制使用的线型名
            mArc->szLineTypeName = dxfGroup.szVaule;
            break;
        case DXF_CODE_LINE_SCALE:  //线比例
            mArc->dLineScale = atof(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    return mArc;
}
//===================================================================================================
//读DXF文件中TEXT实体
dxf_Text* CDxfBase::ReadDxfText(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_Text* mText = new dxf_Text;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mText->nLayerNum = mLayerNo;
            mText->nColor = GetLayerColor(mLayerNo);
            break;
        case DXF_CODE_X:  //X坐标基准位置坐标
            mText->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //Y坐标基准位置坐标
            mText->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //Z坐标基准位置坐标
            mText->dp.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 11:  //X坐标标记方向坐标
            mText->mp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //Y坐标标记方向坐标
            mText->mp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标标记方向坐标
            mText->mp.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 50:   //字符角度（相对于标记角度）
            mText->dRoundAngle = atof(dxfGroup.szVaule.c_str());
            break;
        case 51:   //文字倾斜角
            //			mText->markerAngle=atof(dxfGroup.szVaule.c_str());
            break;
        case 1:  //字体文本等
            mText->szText = dxfGroup.szVaule;

            break;
        case 3:  //字体文本等
            mText->szText += "\n" + dxfGroup.szVaule;

            break;
        case 7:  //字体样式
            mText->szTextStyle = dxfGroup.szVaule;
            break;
        case 71:  //字体排列方式 0正常  2-- X的镜像 4-- Y的镜像
            //			mText->TextsMirrored =atoi(dxfGroup.szVaule.c_str());
            break;
        case 72:  //水平对齐方式
            mText->nTextsHorizontal = atoi(dxfGroup.szVaule.c_str());
            break;
        case 73:  //垂直对齐方式
            //			mText->TextsVertical =atoi(dxfGroup.szVaule.c_str());
            break;
        case 40:  //字高
            mText->dTextHeight = atof(dxfGroup.szVaule.c_str());
            break;
        case 41:  //X方向比例
            mText->dTextWidth = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_COLOR:  //颜色
            mText->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mText->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    
    // 转换DXF特殊字符 (%%p -> ±, %%d -> ° 等)
    convertDxfSpecialChars(mText->szText);
    
    return mText;
}
//===================================================================================================
//读DXF文件中MTEXT实体
dxf_MText* CDxfBase::ReadDxfMText(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos, int& mLayerNo)
{
    SDxfGroupData dxfGroup;
    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    dxf_MText* mMText = new dxf_MText;
    ULONG PosOld = DxfDataPos;

    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    while (dxfGroup.nCode != 0 && DxfDataPos < mDxfDataSize)
    {
        PosOld = DxfDataPos;
        switch (dxfGroup.nCode)
        {
        case DXF_CODE_LAYER_NAME:  //实体所在图层名
            //根据图层名查图层ID
            mLayerNo = GetLayerID(dxfGroup.szVaule.c_str());
            mMText->nLayerNum = mLayerNo;
            mMText->nColor = GetLayerColor(mLayerNo);
            break;
        case DXF_CODE_X:  //插入点X坐标基准位置坐标
            mMText->dp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Y:  //插入点Y坐标基准位置坐标
            mMText->dp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_Z:  //插入点Z坐标基准位置坐标
            mMText->dp.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 11:  //X坐标标记方向矢量(相对插入点)
            mMText->mp.px = atof(dxfGroup.szVaule.c_str());
            break;
        case 21:  //Y坐标标记方向矢量(相对插入点)
            mMText->mp.py = atof(dxfGroup.szVaule.c_str());
            break;
        case 31:  //Z坐标标记方向矢量(相对插入点)
            mMText->mp.ph = atof(dxfGroup.szVaule.c_str());

            break;
        case 50:   //旋转角度
            mMText->dRoundAngle = atof(dxfGroup.szVaule.c_str());
            break;
        case 1:  //字体文本等
            mMText->szText = dxfGroup.szVaule;

            break;
        case 3:  //字体文本等
            mMText->szText += "\n" + dxfGroup.szVaule;

            break;
        case 7:  //字体样式
            mMText->szTextStyle = dxfGroup.szVaule;
            break;
        case 71:  //附着点(attachmentPoint): 1-3上对齐, 4-6中对齐, 7-9下对齐
            mMText->nTextsHorizontal = atoi(dxfGroup.szVaule.c_str());
            break;
        case 72:  //绘制方向
            mMText->nTextsdDirection = atoi(dxfGroup.szVaule.c_str());
            break;
        case 40:  //字高
            mMText->dTextHeight = atof(dxfGroup.szVaule.c_str());
            break;
        case 41:  //X方向外矩型宽度
            mMText->dTextRec = atof(dxfGroup.szVaule.c_str());
            break;
        case 42:  //X方向宽度
            mMText->dTextWidth = atof(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_COLOR:  //颜色
            mMText->nColor = atol(dxfGroup.szVaule.c_str());
            break;
        case DXF_CODE_VISIBLE:  //对象是否可见 0-可见 1-不可见
            //			mMText->Visibility=atoi(dxfGroup.szVaule.c_str());
            break;
        default:
            break;
        }
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
    }

    DxfDataPos = PosOld;
    
    // 转换DXF特殊字符 (%%p -> ±, %%d -> ° 等)
    convertDxfSpecialChars(mMText->szText);
    
    return mMText;
}
//===============================================================================================
//转换点,包括点实体
void CDxfBase::TrDxfPoint()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int			i = 0, j = 0, kk;

    CGKList<dxf_Point>	el;

    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfPointInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            //将数据写入输出结构
            kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 0;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Point.push_back(el[j]);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = el[j]->nColor;
        }
        el.clear();
    }
}
//===============================================================================================
//转换线段
void CDxfBase::TrDxfLine()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int		i = 0, j = 0, kk;
    CGKList<dxf_Line>	el;

    dxf_Line* cLine = NULL;
    //CDxfLineStruct *mCLine=NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfLineInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cLine = el[j];

            //将数据写入输出结构
            kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 1;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线线不是简单实线，则应放在组中
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Line.push_back(cLine);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cLine->nColor;
        }
        el.clear();
    }
}
//===============================================================================================
void CDxfBase::TrDxfXLine()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Line>	el;

    dxf_Line* cXLine = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfXLineInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cXLine = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 2;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线不是简单实线，则应放在组中

            cXLine->elp.px = cXLine->elp.px * 10.0 + cXLine->blp.px;
            cXLine->elp.py = cXLine->elp.py * 10.0 + cXLine->blp.py;

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_XLine.push_back(cXLine);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cXLine->nColor;
        }
        el.clear();
    }
}
void CDxfBase::TrDxfMLine()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_MLine>	el;

    dxf_MLine* cMLine = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfMLineInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cMLine = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 3;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = cMLine->bIsClose;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //将MLINE直接放入组结构
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mGroup.push_back(MlineToGroup(cMLine));

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cMLine->nColor;
        }
        el.Destroy();
    }
}
//转换折线
void CDxfBase::TrDxfPLine()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_PLine>	el;

    dxf_PLine* cPLine = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfPLineInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cPLine = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 4;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = cPLine->close;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线线不是简单实线，则应放在组中

            if ((cPLine->close & 0x01) == 1)
            {
                dxf_Point nPoint = cPLine->dp[0];
                cPLine->AddPoint(&nPoint);
            }

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_PLine.push_back(cPLine);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cPLine->nColor;
        }
        el.clear();
    }
}

void CDxfBase::TrDxfLWPLine()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_LWPLine>	el;

    dxf_LWPLine* cLWPLine = NULL;
    //CDxfLWPLineStruct *mCLWPLine=NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfLWPLineInfoOri(this, i, el);

        for (j = 0; j < el.size(); j++)
        {
            cLWPLine = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 5;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = cLWPLine->close;//是否闭合实体

            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线不是简单实线，则应放在组中

            if ((cLWPLine->close & 0x01) == 1) {
                dxf_Point nPoint = cLWPLine->dp[0];
                cLWPLine[0].AddPoint(&nPoint);
            }

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_LWPLine.push_back(cLWPLine);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cLWPLine->nColor;
        }
        el.clear();
    }
}

//转换曲线
void CDxfBase::TrDxfSPline()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    int bIsClose = 0;

    dxf_SPLine* cspline;
    CGKList<dxf_SPLine>	el;

    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfSPLineInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cspline = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 6;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = bIsClose;  //是否闭合实体

            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_SPLine.push_back(cspline);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cspline->nColor;
        }
        el.clear();
    }
}

//===============================================================================================
//转换弧
void CDxfBase::TrDxfArc()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Arc>	el;

    dxf_Arc* cArc = NULL;

    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfArcInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cArc = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 7;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线不是简单实线，则应放在组中

            double a10 = cArc[0].BeAngle;
            double a20 = cArc[0].EnAngle;

            //如果角度单位为度，则计算时化为弧度
            //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

            if (mDxfR14Header.nAUNITS <= 0)
            {
                a10 = a10 * PI / 180.000000;
                a20 = a20 * PI / 180.000000;
            }
            else if (mDxfR14Header.nAUNITS == 1)
            {
                a10 = DegreeToRadian(DFMToDegree(a10));
                a20 = DegreeToRadian(DFMToDegree(a20));
            }
            else if (mDxfR14Header.nAUNITS == 2)
            {
                a10 = a10 * PI / 1.80000000;
                a20 = a20 * PI / 1.80000000;
            }
            cArc[0].BeAngle = a10;
            cArc[0].EnAngle = a20;

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Arc.push_back(cArc);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cArc->nColor;
        }
        el.clear();
    }
}

//===============================================================================================
//转换圆
//===============================================================================================
void CDxfBase::TrDxfCircle()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Circle>	el;

    dxf_Circle* cCircle = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfCircleInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cCircle = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 8;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 1;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线线不是简单实线，则应放在组中
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Circle.push_back(cCircle);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cCircle->nColor;
        }
        el.clear();
    }
}
//============================================
void CDxfBase::TrDxfEllipse()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Ellipse>	el;

    dxf_Ellipse* cEllipse = NULL;
    double a10, a20;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfEllipseInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cEllipse = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 9;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 1;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线线不是简单实线，则应放在组中

            a10 = cEllipse[0].BeAngle;
            a20 = cEllipse[0].EnAngle;

            //如果角度单位为度，则计算时化为弧度
            //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度
            /*
            if(mDxfR14Header.nAUNITS==0)
            {
            a10=a10*PI/180.000000;
            a20=a20*PI/180.000000;
            }
            else if(mDxfR14Header.nAUNITS==1)
            {
            a10=DegreeToRadian(DFMToDegree(a10));
            a20=DegreeToRadian(DFMToDegree(a20));
            }
            else if(mDxfR14Header.nAUNITS==2)
            {
            a10=a10*PI/1.80000000;
            a20=a20*PI/1.80000000;
            }
            */
            cEllipse[0].BeAngle = a10;
            cEllipse[0].EnAngle = a20;

            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Ellipse.push_back(cEllipse);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cEllipse->nColor;
        }
        el.clear();
    }
}

//===============================================================================================
//转换插入块
void CDxfBase::TrDxfInsert()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Insert>	el;

    dxf_Insert* cInsert = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfInsertInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cInsert = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 13;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //将插入的块直接放入组结构
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mGroup.push_back(InsertToGroup(cInsert));

            //其他元素赋值
        }

        el.Destroy();
    }
}

//===============================================================================================
//转换注记
void CDxfBase::TrDxfDimension()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Dimension>	el;

    dxf_Dimension* cDimension = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfDimensionInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cDimension = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 15;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //将插入的块直接放入组结构
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mGroup.push_back(DimensionToGroup(cDimension));

            //其他元素赋值
        }

        el.Destroy();
    }
}
//===============================================================================================
//转换螺旋线
void CDxfBase::TrDxfHelix()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Helix>	el;

    dxf_Helix* cHelix = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfHelixInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cHelix = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 16;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //将螺旋线转换为线段组并放入组结构
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mGroup.push_back(HelixToGroup(cHelix));

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cHelix->nColor;
        }

        el.Destroy();
    }
}
//===============================================================================================
//转换填充
void CDxfBase::TrDxfHatch()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Hatch>	el;

    dxf_Hatch* cHatch = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfHatchInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cHatch = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 14;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //将插入的块直接放入组结构
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mGroup.push_back(HatchToGroup(cHatch));

            //其他元素赋值
        }

        el.Destroy();
    }
}

void CDxfBase::blockToEntity(SDxfBlockData* pBlockData, SDxfEntity* pEntity, dxf_Insert* cInsert)
{
    if (!cInsert || !pBlockData) return;

    double	x1, y1, h1;
    double	x, y, h;
    int		n, i, j = 0;

    double	mANGBASE = mDxfR14Header.dAngleBase;
    int		mANGDIR = mDxfR14Header.dAngleDir;

    dxf_Point		mPoint;
    dxf_Line		mLine;
    dxf_Line		mXLine;

    auto name = pBlockData->szBlockName;
    bool hasFather = false;
    if (m_insertInfoMap.find(name) != m_insertInfoMap.end())
    {
        auto fatherName = m_insertInfoMap[name].fatherName;
        if (fatherName != "")
        {
            if (m_insertInfoMap.find(fatherName) != m_insertInfoMap.end())
            {
                hasFather = true;
            }
        }
    }

    dxf_Point localDp = cInsert->dp;

    double	dXScale = cInsert->dXScale;
    double	dYScale = cInsert->dYScale;
    double	dZScale = cInsert->dZScale;
    double	Angle = cInsert->dAngle;
    Angle = Angle * PI / 180.000000;

    n = pBlockData->sdxf_Point.size();
    for (i = 0; i < n; i++)
    {
        mPoint = *pBlockData->sdxf_Point[i];
		TransformBlockCoord(mPoint, pBlockData->dp, localDp,
			dXScale, dYScale, dZScale, Angle, mPoint);

        pEntity->mdxf_Point.push_back(mPoint);
    }

    //====================================================
    n = pBlockData->sdxf_Line.size();
    for (i = 0; i < n; i++)
    {
        mLine = *pBlockData->sdxf_Line[i];

		TransformBlockCoord(mLine.blp, pBlockData->dp, localDp,
			dXScale, dYScale, dZScale, Angle, mLine.blp);

		TransformBlockCoord(mLine.elp, pBlockData->dp, localDp,
			dXScale, dYScale, dZScale, Angle, mLine.elp);

        pEntity->mdxf_Line.push_back(mLine);
    }

    //====================================================
    n = pBlockData->sdxf_XLine.size();
    for (i = 0; i < n; i++)
    {
        mXLine = *pBlockData->sdxf_XLine[i];
        //坐标计算
        x = mXLine.blp.px * dXScale;
        y = mXLine.blp.py * dYScale;
        h = mXLine.blp.ph * dZScale;

        x1 = mXLine.blp.px;
        y1 = mXLine.blp.py;
        h1 = mXLine.blp.ph;

        CalculateRoundCoord(0, 0, x, y, Angle);

        mXLine.blp.px = x +  localDp.px - pBlockData->dp.px;
        mXLine.blp.py = y +  localDp.py - pBlockData->dp.py;
        mXLine.blp.ph = h +  localDp.ph - pBlockData->dp.ph;

        x = (mXLine.elp.px * 10.0 + x1) * dXScale;
        y = (mXLine.elp.py * 10.0 + y1) * dYScale;
        h = mXLine.elp.ph * dZScale;
        CalculateRoundCoord(0, 0, x, y, Angle);

        mXLine.elp.px = x + localDp.px - pBlockData->dp.px;
        mXLine.elp.py = y + localDp.py - pBlockData->dp.py;
        mXLine.elp.ph = h + localDp.ph - pBlockData->dp.ph;

        pEntity->mdxf_XLine.push_back(mXLine);
    }

    //====================================================
    n = pBlockData->sdxf_MLine.size();
    //先判断出填充的个数
    int hn = pBlockData->sdxf_Hatch.size();

    //pEntity->MLineNumber=n;       //线结构数

    dxf_MLine* mMLine = NULL, * nMLine = NULL;
    dxfGroup* tGroup = NULL;
    if (n > 0)
    {
        mMLine = new dxf_MLine[n];
    }
    if (n + hn > 0)
    {
        tGroup = new dxfGroup[n + hn];
        pEntity->mGroup.push_back(tGroup);
    }
    for (i = 0; i < n + hn; i++)
    {
        tGroup[i].mEntity = new SDxfEntity;
    }
    hn = n;  //将MLINE的数量记录备用
    if (n > 0)
    {
        nMLine = new dxf_MLine;
    }

    int nn, mm, ii;
    double x2, y2, h2, x3, y3, h3, x4, y4, h4, dl, ds;
    for (ii = 0; ii < n; ii++)
    {
        mMLine[ii] = *pBlockData->sdxf_MLine[ii];

        //坐标计算
        //====================================================
        nn = mMLine[ii].nNumberElements;     //单元数，线条数
        mm = mMLine[ii].nNumberVertices;             //节点数

        for (i = 0; i < mm; i++)   //点循环
        {
            x = mMLine[ii].lp11[i].px * dXScale;
            y = mMLine[ii].lp11[i].py * dYScale;
            h = mMLine[ii].lp11[i].ph * dZScale;

            x1 = mMLine[ii].lp11[i].px;
            y1 = mMLine[ii].lp11[i].py;
            h1 = mMLine[ii].lp11[i].ph;

            CalculateRoundCoord(0, 0, x, y, Angle);

            mMLine[ii].lp11[i].px = x + localDp.px - pBlockData->dp.px;
            mMLine[ii].lp11[i].py = y + localDp.py - pBlockData->dp.py;
            mMLine[ii].lp11[i].ph = h + localDp.ph - pBlockData->dp.ph;

            x2 = (x1 + mMLine[ii].lp12[i].px) * dXScale;
            y2 = (y1 + mMLine[ii].lp12[i].py) * dYScale;
            h3 = h2 = (h1 + mMLine[ii].lp12[i].ph) * dYScale;
            CalculateRoundCoord(0, 0, x2, y2, Angle);
            x3 = x2;
            y3 = y2;
            mMLine[ii].lp12[i].px = x2 - x;
            mMLine[ii].lp12[i].py = y2 - y;
            mMLine[ii].lp12[i].ph = h2 - h;

            x2 = (x1 + mMLine[ii].lp13[i].px) * dXScale;
            y2 = (y1 + mMLine[ii].lp13[i].py) * dYScale;
            h4 = h2 = (h1 + mMLine[ii].lp13[i].py) * dYScale;
            CalculateRoundCoord(0, 0, x2, y2, Angle);
            x4 = x2;
            y4 = y2;
            mMLine[ii].lp13[i].px = x2 - x;
            mMLine[ii].lp13[i].py = y2 - y;
            mMLine[ii].lp13[i].ph = h2 - h;

            //坐标计算
            for (j = 0; j < nn; j++)  //线循环
            {
                dl = mMLine[ii].pElementParameters[i][j][1];
                mMLine[ii].pElementParameters[i][j][1] = dl * dXScale;
                ds = mMLine[ii].pElementParameters[i][j][0];
                mMLine[ii].pElementParameters[i][j][0] = ds * dXScale;
            }
        }

        nMLine[0] = mMLine[ii];

        (tGroup + ii)->mGroupName = "MLINE";//[20]; //组名
        (tGroup + ii)->mEntity->mGroup.push_back(MlineToGroup(nMLine)); //用实体组合表示 ->mEntity
    }
    //pEntity->mGroup=tGroup;
    //==================================================
    //先转换为折线，然后根据线型转换为多实体集合
    //块中的填充计算

    n = pBlockData->sdxf_Hatch.size();
    int kk;

    dxf_Hatch* mHatch = NULL, * nHatch = NULL, * mDxfHatch = NULL;

    if (n > 0)
    {
        mHatch = new dxf_Hatch[n];
        nHatch = new dxf_Hatch;
    }

    for (i = 0; i < n; i++)
    {
        mDxfHatch = pBlockData->sdxf_Hatch[i];
        mHatch[i] = *mDxfHatch;

        nn = mDxfHatch->mLine.size();

        for (ii = 0; ii < nn; ii++)
        {
            dxf_Line* mLine = mDxfHatch->mLine[ii];
			TransformBlockCoord(mLine->blp, pBlockData->dp, localDp,
				dXScale, dYScale, dZScale, Angle, mLine->blp);

			TransformBlockCoord(mLine->elp, pBlockData->dp, localDp,
				dXScale, dYScale, dZScale, Angle, mLine->elp);

            mHatch[i].mLine.push_back(*mLine);
        }

        nn = mDxfHatch->mLWPLine.size();
        for (ii = 0; ii < nn; ii++)
        {
            dxf_LWPLine* mLWPLine = mDxfHatch->mLWPLine[ii];
            mm = mLWPLine->count;

            for (kk = 0; kk < mm; kk++)
            {
				TransformBlockCoord(mLWPLine->dp[kk], pBlockData->dp, localDp,
					dXScale, dYScale, dZScale, Angle, mLWPLine->dp[kk]);

                mLWPLine->Curvature[kk] = mLWPLine->Curvature[kk] * dXScale;
            }

            mHatch[i].mLWPLine.push_back(*mLWPLine);
        }
        //============================
        nn = mDxfHatch->mSPLine.size();
        for (ii = 0; ii < nn; ii++)
        {
            dxf_SPLine* mSPLine = mDxfHatch->mSPLine[ii];

            for (kk = 0; kk < mSPLine->countK; kk++)
            {
				TransformBlockCoord(mSPLine->Kp[kk], pBlockData->dp, localDp,
					dXScale, dYScale, dZScale, Angle, mSPLine->Kp[kk]);

                mSPLine->KnoteLengh[kk] = mSPLine->KnoteLengh[kk] * dXScale;
            }

            for (kk = 0; kk < mSPLine->countC; kk++)
            {
				TransformBlockCoord(mSPLine->Cp[kk], pBlockData->dp, localDp,
					dXScale, dYScale, dZScale, Angle, mSPLine->Cp[kk]);
            }

            mHatch[i].mSPLine.push_back(*mSPLine);
        }

        //==========================================
        nn = mDxfHatch->mArc.size();
        for (ii = 0; ii < nn; ii++)
        {
            dxf_Arc* mArc = mDxfHatch->mArc[ii];
            mArc->Radius = mArc->Radius * dXScale;

			TransformBlockCoord(mArc->dp, pBlockData->dp, localDp,
				dXScale, dYScale, dZScale, Angle, mArc->dp);
            mHatch[i].mArc.push_back(*mArc);
        }

        //====================================================

        nHatch[0] = mHatch[i];

        (tGroup + i + hn)->mGroupName = "HATCH";//[20]; //组名
        (tGroup + i + hn)->mEntity->mGroup.push_back(HatchToGroup(nHatch)); //用实体组合表示 ->mEntity
    }

    //====================================================
    n = pBlockData->sdxf_PLine.size();
    dxf_PLine mPLine;

    for (i = 0; i < n; i++)
    {
        mPLine = *pBlockData->sdxf_PLine[i];
        //坐标计算
        for (j = 0; j < mPLine.count; j++)
        {
			TransformBlockCoord(mPLine.dp[j], pBlockData->dp, localDp,
				dXScale, dYScale, dZScale, Angle, mPLine.dp[j]);
        }

        if (mPLine.close == 1)
        {
            dxf_Point nPoint = mPLine.dp[0];
            mPLine.AddPoint(&nPoint);
        }
        pEntity->mdxf_PLine.push_back(mPLine);
    }

    //====================================================
    n = pBlockData->sdxf_LWPLine.size();
    dxf_LWPLine* mLWPLine = NULL;
    for (i = 0; i < n; i++)
    {
        mLWPLine = pBlockData->sdxf_LWPLine[i];

        //坐标计算
        for (j = 0; j < mLWPLine->count; j++)
        {
            TransformBlockCoord(mLWPLine->dp[j], pBlockData->dp, localDp, 
                dXScale, dYScale, dZScale, Angle, mLWPLine->dp[j]);
        }

        if (mLWPLine->close == 1)
        {
            dxf_Point nPoint = mLWPLine->dp[0];
            mLWPLine->close = 1;
            mLWPLine->AddPoint(&nPoint);
        }

        pEntity->mdxf_LWPLine.push_back(*mLWPLine);
    }

    //====================================================
    n = pBlockData->sdxf_SPLine.size();
    for (i = 0; i < n; i++) 
    {
        dxf_SPLine* p_SPLine = pBlockData->sdxf_SPLine[i];
        if(!p_SPLine) continue;

        // 创建新的SPLine对象并进行深拷贝
        dxf_SPLine* transformedSPLine = new dxf_SPLine;
        *transformedSPLine = *p_SPLine;  // 使用重载的赋值操作符进行深拷贝

        // 变换控制点
        for (int j = 0; j < transformedSPLine->countC; j++)
        {
            TransformBlockCoord(transformedSPLine->Cp[j], pBlockData->dp, localDp,
                dXScale, dYScale, dZScale, Angle, transformedSPLine->Cp[j]);
        }

        // 变换节点
        for (int j = 0; j < transformedSPLine->countK; j++)
        {
            TransformBlockCoord(transformedSPLine->Kp[j], pBlockData->dp, localDp,
                dXScale, dYScale, dZScale, Angle, transformedSPLine->Kp[j]);
        }

        // 变换节点长度
        for (int j = 0; j < transformedSPLine->countK; j++)
        {
            transformedSPLine->KnoteLengh[j] = transformedSPLine->KnoteLengh[j] * dXScale;
        }

        pEntity->mdxf_SPLine.push_back(*transformedSPLine);
        delete transformedSPLine;  // 清理临时对象
    }

    n = pBlockData->sdxf_Arc.size();
    dxf_Arc	mArc;
    double	a10, a20;

    for (i = 0; i < n; i++)
    {
        mArc = *pBlockData->sdxf_Arc[i];
        //坐标计算

        x = mArc.dp.px * dXScale;
        y = mArc.dp.py * dYScale;
        h = mArc.dp.ph * dZScale;
        CalculateRoundCoord(0, 0, x, y, Angle);

        a10 = mArc.BeAngle;
        a20 = mArc.EnAngle;

        //如果角度单位为度，则计算时化为弧度
        //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

        if (mDxfR14Header.nAUNITS == 0)
        {
            a10 = a10 * PI / 180.000000;
            a20 = a20 * PI / 180.000000;
        }
        else if (mDxfR14Header.nAUNITS == 1)
        {
            a10 = DegreeToRadian(DFMToDegree(a10));
            a20 = DegreeToRadian(DFMToDegree(a20));
        }
        else if (mDxfR14Header.nAUNITS == 2)
        {
            a10 = a10 * PI / 1.80000000;
            a20 = a20 * PI / 1.80000000;
        }

        x1 = mArc.dp.px + mArc.Radius * sin(a10);
        y1 = mArc.dp.py + mArc.Radius * cos(a10);

        x2 = mArc.dp.px + mArc.Radius * sin(a20);
        y2 = mArc.dp.py + mArc.Radius * cos(a20);

        mArc.dp.px = x + localDp.px - pBlockData->dp.px;
        mArc.dp.py = y + localDp.py - pBlockData->dp.py;
        mArc.dp.ph = h + localDp.ph - pBlockData->dp.ph;

        x3 = x1 * dXScale;
        y3 = y1 * dYScale;
        h3 = 0.0;
        CalculateRoundCoord(0, 0, x3, y3, Angle);

        if (x3 == x && y3 > y) a10 = 0.0;
        else {
            a10 = CalculateAzimuth(x, y, x3, y3);
            if (mANGDIR == 1) a10 = 2.0 * PI - a10;

            if (a10 < 0) a10 = a10 + 2.0 * PI;
            else if (a10 > 2.0 * PI) a10 = a10 - 2.0 * PI;
        };  //a10=atan((x3-x)/(y3-y));
        //换算为原单位

        x3 = x2 * dXScale;
        y3 = y2 * dYScale;
        h3 = 0.0;
        CalculateRoundCoord(0, 0, x3, y3, Angle);

        if (x3 == x && y3 > y) a20 = 2.0 * PI;
        else {
            a20 = CalculateAzimuth(x, y, x3, y3);
            if (mANGDIR == 1) a20 = 2.0 * PI - a20;

            if (a20 < 0) a20 = a20 + 2.0 * PI;
            else if (a20 > 2.0 * PI) a20 = a20 - 2.0 * PI;
        };  //a20=atan((x3-x)/(y3-y));
        //换算为原单位
        //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度
        mArc.BeAngle = a10;
        mArc.EnAngle = a20;

        mArc.Radius = mArc.Radius * dXScale;
        pEntity->mdxf_Arc.push_back(mArc);
    }

    //====================================================
    n = pBlockData->sdxf_Circle.size();
    dxf_Circle mCircle;
    for (i = 0; i < n; i++)
    {
        mCircle = *pBlockData->sdxf_Circle[i];
        //坐标计算

		TransformBlockCoord(mCircle.dp, pBlockData->dp, localDp, 
            dXScale, dYScale, dZScale, Angle, mCircle.dp);
        mCircle.r = mCircle.r * dXScale;
        pEntity->mdxf_Circle.push_back(mCircle);
    }

    //====================================================
    n = pBlockData->sdxf_Ellipse.size();
    dxf_Ellipse mEllipse;
    for (i = 0; i < n; i++)
    {
        mEllipse = *pBlockData->sdxf_Ellipse[i];
        //坐标计算
        //中心坐标
        x = mEllipse.dp.px * dXScale;
        y = mEllipse.dp.py * dYScale;
        h = mEllipse.dp.ph * dZScale;
        CalculateRoundCoord(0, 0, x, y, Angle);

        x2 = mEllipse.dp.px;  //原圆心坐标
        y2 = mEllipse.dp.py;
        h2 = mEllipse.dp.ph;

        mEllipse.dp.px = x + localDp.px - pBlockData->dp.px;
        mEllipse.dp.py = y + localDp.py - pBlockData->dp.py;
        mEllipse.dp.ph = h + localDp.ph - pBlockData->dp.ph;

        //长半轴坐标
        x1 = (x2 + mEllipse.ap.px) * dXScale;
        y1 = (y2 + mEllipse.ap.py) * dYScale;
        h1 = (h2 + mEllipse.ap.ph) * dXScale;
        CalculateRoundCoord(0, 0, x1, y1, Angle);
        x3 = x2 + mEllipse.ap.px;  //长半轴坐标
        y3 = y2 + mEllipse.ap.py;
        h3 = h2 + mEllipse.ap.ph;

        mEllipse.ap.px = x1 - x;
        mEllipse.ap.py = y1 - y;
        mEllipse.ap.ph = h1 - h;
        //==========================================
        //计算角度
        a10 = mEllipse.BeAngle;
        a20 = mEllipse.EnAngle;

        if (a10 == 0 && a20 == 360.0)
        {
            a10 = 0.0;
            a20 = 2.0 * PI;
        }

        int pin1 = 0, pin2 = 0;

        do
        {
            if (a10 > 2.0 * PI)
            {
                pin1++;
                a10 -= 2.0 * PI;
            }
        } while (a10 >= 2.0 * PI);
        do
        {
            if (a20 > 2.0 * PI)
            {
                pin2++;
                a20 -= 2.0 * PI;
            }
        } while (a10 >= 2.0 * PI);

        x1 = x2 + sqrt((x3 - x2) * (x3 - x2) + (y3 - y2) * (y3 - y2)) * sin(a10);
        y1 = y2 + sqrt((x3 - x2) * (x3 - x2) + (y3 - y2) * (y3 - y2)) * cos(a10);

        x4 = x2 + sqrt((x3 - x2) * (x3 - x2) + (y3 - y2) * (y3 - y2)) * sin(a20);
        y4 = y2 + sqrt((x3 - x2) * (x3 - x2) + (y3 - y2) * (y3 - y2)) * cos(a20);

        x3 = x1 * dXScale;
        y3 = y1 * dYScale;
        h3 = 0.0;
        CalculateRoundCoord(0, 0, x3, y3, Angle);

        if (fabs(y3 - y) < 0.000001) mEllipse.BeAngle = 0.0;
        else {
            a10 = CalculateAzimuth(x, y, x3, y3);
            if (mANGDIR == 1) a10 = 2.0 * PI - a10;

            if (a10 < 0) a10 = a10 + 2.0 * PI;
            //	  else if(a10>2.0*PI) a10 =a10-2.0*PI;
        };

        //a20=atan((x3-x)/(y3-y));
        //mEllipse[i].BeAngle=a10;  //atan((x3-x)/(y3-y));

        x3 = x4 * dXScale;
        y3 = y4 * dYScale;
        h3 = 0.0;

        CalculateRoundCoord(0, 0, x3, y3, Angle);

        if (fabs(y3 - y) < 0.000001) mEllipse.EnAngle = 6.283185307179586;
        else {
            a20 = CalculateAzimuth(x, y, x3, y3);
            if (mANGDIR == 1) a20 = 2.0 * PI - a20;

            if (a20 < 0) a20 = a20 + 2.0 * PI;
            //	  else if(a20>2.0*PI) a20 =a20-2.0*PI;
        };

        //换算为原单位
        //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

        mEllipse.BeAngle = a10 + double(pin1 * 2.0 * PI);
        mEllipse.EnAngle = a20 + double(pin2 * 2.0 * PI);

        pEntity->mdxf_Ellipse.push_back(mEllipse);
    }

    //==================================================
    //n=pBlockData->sdxf_Rect.GetUpperBound()+1;
    //====================================================
    n = pBlockData->sdxf_Text.size();
    dxf_Text mText;
    for (i = 0; i < n; i++)
    {
        mText = *pBlockData->sdxf_Text[i];
        //坐标计算
        x = mText.dp.px * dXScale;
        y = mText.dp.py * dYScale;
        h = mText.dp.ph * dZScale;
        CalculateRoundCoord(0, 0, x, y, Angle);
        x1 = (mText.dp.px + mText.mp.px) * dXScale;
        y1 = (mText.dp.py + mText.mp.py) * dYScale;
        h1 = (mText.dp.ph + mText.mp.ph) * dZScale;
        CalculateRoundCoord(0, 0, x1, y1, Angle);

        mText.mp.px = x1 - x;
        mText.mp.py = y1 - y;
        mText.mp.ph = h1 - h;

        mText.dp.px = x + localDp.px - pBlockData->dp.px;
        mText.dp.py = y + localDp.py - pBlockData->dp.py;
        mText.dp.ph = h + localDp.ph - pBlockData->dp.ph;

        pEntity->mdxf_Text.push_back(mText);
    }

    //============================================================
    n = pBlockData->sdxf_MText.size();
    dxf_MText mMText;
    for (i = 0; i < n; i++)
    {
        mMText = *pBlockData->sdxf_MText[i];
        //坐标计算

        x = mMText.dp.px * dXScale;
        y = mMText.dp.py * dYScale;
        h = mMText.dp.ph * dZScale;
        CalculateRoundCoord(0, 0, x, y, Angle);

        x1 = (mMText.dp.px + mMText.mp.px) * dXScale;
        y1 = (mMText.dp.py + mMText.mp.py) * dYScale;
        h1 = (mMText.dp.ph + mMText.mp.ph) * dZScale;
        CalculateRoundCoord(0, 0, x1, y1, Angle);

        mMText.mp.px = x1 - x;
        mMText.mp.py = y1 - y;
        mMText.mp.ph = h1 - h;

        mMText.dp.px = x + localDp.px - pBlockData->dp.px;
        mMText.dp.py = y + localDp.py - pBlockData->dp.py;
        mMText.dp.ph = h + localDp.ph - pBlockData->dp.ph;

        pEntity->mdxf_MText.push_back(mMText);
    }

    //====================================================
    n = pBlockData->sdxf_Helix.size();
    dxf_Helix mHelix;
    for (i = 0; i < n; i++)
    {
        mHelix = *pBlockData->sdxf_Helix[i];
        
        // 变换中心点坐标
        TransformBlockCoord(mHelix.centerPoint, pBlockData->dp, localDp,
            dXScale, dYScale, dZScale, Angle, mHelix.centerPoint);
        
        // 变换起始点坐标
        TransformBlockCoord(mHelix.startPoint, pBlockData->dp, localDp,
            dXScale, dYScale, dZScale, Angle, mHelix.startPoint);
        
        // 轴向量不需要位移变换，只需要旋转和缩放
        dxf_Point tempAxisPoint = mHelix.axisVector;
        tempAxisPoint.px *= dXScale;
        tempAxisPoint.py *= dYScale;
        tempAxisPoint.ph *= dZScale;
        CalculateRoundCoord(0, 0, tempAxisPoint.px, tempAxisPoint.py, Angle);
        mHelix.axisVector = tempAxisPoint;
        
        // 缩放半径和节距
        mHelix.radius *= dXScale;
        mHelix.pitch *= dZScale;  // 节距通常沿Z轴方向

        pEntity->mdxf_Helix.push_back(mHelix);
    }

    n = pBlockData->sdxf_Insert.size();
    for (i = 0; i < n; i++)
    {
        auto insertData = *pBlockData->sdxf_Insert[i];
        auto name = insertData.szBlockName;

        bool found = false;
        SDxfBlockData* pNewBlockData = nullptr;

        if (m_blockDataVec.size() > 0)
        {
            for (j = 0; j < m_nBlockCount; j++)
            {
                pNewBlockData = &m_blockDataVec[j];

                if (pNewBlockData != nullptr && !pNewBlockData->szBlockName.empty() && !name.empty())
                {
                    transform(name.begin(), name.end(), name.begin(), ::toupper);
                    auto name2 = pNewBlockData->szBlockName;
                    transform(name2.begin(), name2.end(), name2.begin(), ::toupper);

                    if (name2 == name)
                    {
						insertData.dXScale = insertData.dXScale * dXScale;
						insertData.dYScale = insertData.dYScale * dYScale;
						insertData.dZScale = insertData.dZScale * dZScale;
						// 正确处理嵌套块的角度变换：累加角度
						insertData.dAngle = insertData.dAngle + cInsert->dAngle;

						// 对嵌套块的插入点进行坐标变换
						TransformBlockCoord(insertData.dp, pBlockData->dp, localDp,
							dXScale, dYScale, dZScale, Angle, insertData.dp);

                        found = true;
                        break;
                    }
                }
            }
        }

        if (found && pNewBlockData)
        {
            if (1)
            {
                blockToEntity(pNewBlockData, pEntity, &insertData);
            }
            else
            {
                //blockToEntity(pBlockData, pEntity, dp + insertData.dp);
            }
        }
    }
}

//==========================================================
//将块转换为组合实体
dxfGroup* CDxfBase::InsertToGroup(dxf_Insert* cInsert)
{
    double	x1, y1, h1;
    double	x, y, h;

    double	mANGBASE = mDxfR14Header.dAngleBase;
    int		mANGDIR = mDxfR14Header.dAngleDir;
    int		n, i, j = 0;

    double	dXScale = cInsert->dXScale;
    double	dYScale = cInsert->dYScale;
    double	dZScale = cInsert->dZScale;
    double	Angle = cInsert->dAngle;

    dxfGroup* mGroup = NULL;
    dxf_Point		mPoint;
    dxf_Line		mLine;
    dxf_Line		mXLine;

    //如果角度单位为度，则计算时化为弧度
    //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

    if (mDxfR14Header.nAUNITS == 0) {
        Angle = Angle * PI / 180.000000;
        mANGBASE = mANGBASE * PI / 180.000000;
    }
    else if (mDxfR14Header.nAUNITS == 1) {
        Angle = DegreeToRadian(DFMToDegree(Angle));
        mANGBASE = DegreeToRadian(DFMToDegree(mANGBASE));
    }
    else if (mDxfR14Header.nAUNITS == 2) {
        Angle = Angle * PI / 180.000000;
        mANGBASE = mANGBASE * PI / 180.000000;
    }
    Angle = Angle - mANGBASE;

    if (m_nBlockCount <= 0) {
        return NULL;
    }

    j = -1;

    SDxfBlockData* pBlockData = NULL;
    if (m_blockDataVec.size() > 0)
    {
        for (i = 0; i < m_nBlockCount; i++) {
            pBlockData = &m_blockDataVec[i];

            if (pBlockData != nullptr && !cInsert->szBlockName.empty() && !pBlockData->szBlockName.empty())
            {
                transform(cInsert->szBlockName.begin(), cInsert->szBlockName.end(), cInsert->szBlockName.begin(), ::toupper);
                transform(pBlockData->szBlockName.begin(), pBlockData->szBlockName.end(), pBlockData->szBlockName.begin(), ::toupper);
                if (pBlockData->szBlockName == cInsert->szBlockName) {
                    j = i;
                    break;
                }
            }
        }
    }

    if (j == -1) {
        return NULL;
    }

    mGroup = new dxfGroup;
    mGroup->mEntity = new SDxfEntity;
    mGroup->mGroupName = pBlockData->szBlockName;

    if (0)
    {
        //blockToEntity(pBlockData, mGroup->mEntity, pBlockData->dp + cInsert->dp);
    }
    else
    {
        blockToEntity(pBlockData, mGroup->mEntity, cInsert);
    }

    return mGroup;
}

//==========================================================
//将填充转换为组合实体
dxfGroup* CDxfBase::HatchToGroup(dxf_Hatch* cHatch)
{
    dxfGroup* mGroup = new dxfGroup;
    mGroup->mEntity = new SDxfEntity;
    mGroup->mGroupName = "HATCH";

    int i;
    int n;

    //====================================================
    n = cHatch->mLine.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_Line.push_back(*cHatch->mLine[i]);
    }

    //====================================================
    n = cHatch->mLWPLine.size();
    dxf_LWPLine* mLWPLine = NULL;
    for (i = 0; i < n; i++)
    {
        mLWPLine = cHatch->mLWPLine[i];
        if (mLWPLine->close == 1) {
            dxf_Point nPoint = mLWPLine->dp[0];
            mLWPLine->AddPoint(&nPoint);
        }
        mGroup->mEntity->mdxf_LWPLine.push_back(*mLWPLine);
    }

    //====================================================
    n = cHatch->mSPLine.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_SPLine.push_back(*cHatch->mSPLine[i]);
    }

    //==================================================================================

    n = cHatch->mArc.size();
    dxf_Arc	mArc;
    double	a10, a20;
    for (i = 0; i < n; i++)
    {
        mArc = *cHatch->mArc[i];
        //坐标计算
        a10 = mArc.BeAngle;
        a20 = mArc.EnAngle;

        //如果角度单位为度，则计算时化为弧度
        //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

        if (mDxfR14Header.nAUNITS == 0)
        {
            a10 = a10 * PI / 180.000000;
            a20 = a20 * PI / 180.000000;
        }
        else if (mDxfR14Header.nAUNITS == 1)
        {
            a10 = DegreeToRadian(DFMToDegree(a10));
            a20 = DegreeToRadian(DFMToDegree(a20));
        }
        else if (mDxfR14Header.nAUNITS == 2)
        {
            a10 = a10 * PI / 1.80000000;
            a20 = a20 * PI / 1.80000000;
        }

        mArc.BeAngle = a10;
        mArc.EnAngle = a20;
        mGroup->mEntity->mdxf_Arc.push_back(mArc);
    }

    //====================================================
    n = cHatch->mEllipse.size();
    dxf_Ellipse mEllipse;
    for (i = 0; i < n; i++)
    {
        mEllipse = *cHatch->mEllipse[i];
        a10 = mEllipse.BeAngle;
        a20 = mEllipse.EnAngle;

        //如果角度单位为度，则计算时化为弧度
        //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

        if (mDxfR14Header.nAUNITS == 0)
        {
            a10 = a10 * PI / 180.000000;
            a20 = a20 * PI / 180.000000;
        }
        else if (mDxfR14Header.nAUNITS == 1)
        {
            a10 = DegreeToRadian(DFMToDegree(a10));
            a20 = DegreeToRadian(DFMToDegree(a20));
        }
        else if (mDxfR14Header.nAUNITS == 2)
        {
            a10 = a10 * PI / 1.80000000;
            a20 = a20 * PI / 1.80000000;
        }

        mEllipse.BeAngle = a10;
        mEllipse.EnAngle = a20;

        mGroup->mEntity->mdxf_Ellipse.push_back(mEllipse);
    }

    //==================================================
    return mGroup;
}
//==========================================================
//将标注转换为组合实体
dxfGroup* CDxfBase::DimensionToGroup(dxf_Dimension* cDimension)
{
    dxfGroup* mGroup = new dxfGroup;
    mGroup->mEntity = new SDxfEntity;
    mGroup->mGroupName = DXF_FLAG_DIMENSION;

    int i = 0, j = 0;

    SDxfBlockData* pBlockData = NULL;

    for (i = 0; i < m_nBlockCount; i++) {
        j = 0;
        pBlockData = m_blockDataArr + i;

        transform(cDimension->szBlockName.begin(), cDimension->szBlockName.end(), cDimension->szBlockName.begin(), ::toupper);
        //transform(pBlockData->szBlockName.begin(), pBlockData->szBlockName.end(), pBlockData->szBlockName.begin(), ::toupper);
        //if (pBlockData->szBlockName == cDimension->szBlockName) { j = 1; break; }
    }
    if (j == 0)
    {
        SDxfEntity* temp_Entity = mGroup->mEntity;
        delete temp_Entity;
        delete mGroup;
        return NULL;
    }
    //mGroup->mGroupName=pBlockData->szBlockName;

    int n;

    //====================================================
    n = pBlockData->sdxf_Line.size();

    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_Line.push_back(*pBlockData->sdxf_Line[i]);
        //坐标计算
    }

    //====================================================
    n = pBlockData->sdxf_PLine.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_PLine.push_back(*pBlockData->sdxf_PLine[i]);
    }

    //====================================================
    n = pBlockData->sdxf_LWPLine.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_LWPLine.push_back(*pBlockData->sdxf_LWPLine[i]);
    }
    //==================================================================================
    n = pBlockData->sdxf_Arc.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_Arc.push_back(*pBlockData->sdxf_Arc[i]);
    }

    //========================================================
    n = pBlockData->sdxf_Text.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_Text.push_back(*pBlockData->sdxf_Text[i]);
    }
    //============================================================
    n = pBlockData->sdxf_MText.size();
    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_MText.push_back(*pBlockData->sdxf_MText[i]);
    }

    return mGroup;
}

//=================================================
//将螺旋转换为组实体  
dxfGroup* CDxfBase::HelixToGroup(dxf_Helix* cHelix)
{
    dxfGroup* mGroup = new dxfGroup;
    mGroup->mEntity = new SDxfEntity;
    mGroup->mGroupName = DXF_FLAG_HELIX;

    if (!cHelix) {
        return mGroup;
    }

    // 如果有B样条数据且控制点数据有效，优先使用B样条表示
    if (cHelix->numControlPoints > 0 && cHelix->controlPoints && 
        cHelix->degree > 0 && cHelix->numKnots > 0 && cHelix->knots) {
        
        // 直接使用已有的B样条数据创建SPLINE
        dxf_SPLine* helixSpline = new dxf_SPLine;
        helixSpline->nColor = cHelix->nColor;
        helixSpline->szLineTypeName = cHelix->szLineTypeName;
        helixSpline->dLineScale = cHelix->dLineScale;
        helixSpline->nLayerNum = cHelix->nLayerNum;
        helixSpline->cDegree = cHelix->degree; // 使用原始B样条度数
        
        // 复制控制点
        helixSpline->countC = cHelix->numControlPoints;
        helixSpline->Cp = new dxf_Point[cHelix->numControlPoints];
        for (int i = 0; i < cHelix->numControlPoints; i++) {
            helixSpline->Cp[i].px = cHelix->controlPoints[i].px;
            helixSpline->Cp[i].py = cHelix->controlPoints[i].py;
            helixSpline->Cp[i].ph = cHelix->controlPoints[i].ph;
        }
        
        // 复制节点向量
        helixSpline->countK = cHelix->numKnots;
        helixSpline->KnoteLengh = new double[cHelix->numKnots];
        for (int i = 0; i < cHelix->numKnots; i++) {
            helixSpline->KnoteLengh[i] = cHelix->knots[i];
        }
        
        // 不需要设置平滑点，让系统自动计算
        helixSpline->Kp = NULL;
        
        // 创建一个临时对象用于拷贝
        dxf_SPLine tempSpline;
        tempSpline = *helixSpline;  // 使用赋值操作符进行深拷贝
        mGroup->mEntity->mdxf_SPLine.push_back(tempSpline);
        delete helixSpline;
        
    } else {
        // 回退到参数化螺旋线方法，使用SPLINE表示
        // 生成足够的控制点来创建平滑的螺旋线
        int controlPointsPerTurn = 12; // 每圈12个控制点，适合3次B样条
        int totalControlPoints = (int)(cHelix->turns * controlPointsPerTurn);
        if (totalControlPoints < 8) totalControlPoints = 8; // 最少8个控制点
        
        dxf_SPLine* helixSpline = new dxf_SPLine;
        helixSpline->nColor = cHelix->nColor;
        helixSpline->szLineTypeName = cHelix->szLineTypeName;
        helixSpline->dLineScale = cHelix->dLineScale;
        helixSpline->nLayerNum = cHelix->nLayerNum;
        helixSpline->cDegree = 3; // 3次B样条，获得平滑效果
        
        helixSpline->countC = totalControlPoints;
        helixSpline->Cp = new dxf_Point[totalControlPoints];
        
        // 计算螺旋参数
        double totalAngle = 2.0 * PI * cHelix->turns;
        double totalHeight = cHelix->pitch * cHelix->turns;

        // 计算螺旋方向 (0=右旋, 1=左旋)
        double handednessMultiplier = (cHelix->handedness == 0) ? 1.0 : -1.0;

        // 标准化轴向量
        double axisLength = sqrt(cHelix->axisVector.px * cHelix->axisVector.px + 
                               cHelix->axisVector.py * cHelix->axisVector.py + 
                               cHelix->axisVector.ph * cHelix->axisVector.ph);
        if (axisLength < 1e-10) axisLength = 1.0; // 防止除零

        // 锥形螺旋的半径变化率
        double radiusChange = 0.1; // 10%的半径变化
        
        // 生成螺旋线上的控制点
        for (int i = 0; i < totalControlPoints; i++)
        {
            // 计算当前点的参数
            double t = (double)i / (totalControlPoints - 1);
            
            // 计算角度和高度
            double angle = t * totalAngle * handednessMultiplier;
            double height = t * totalHeight;

            // 计算半径（支持锥形螺旋）
            double radius = cHelix->radius;
            if (!cHelix->constRadius) {
                // 实现锥形螺旋：半径随高度线性变化
                radius = cHelix->radius * (1.0 - t * radiusChange);
            }

            // 计算螺旋上的3D点坐标
            double localX = radius * cos(angle);
            double localY = radius * sin(angle);
            double localZ = height;

            // 变换到实际的螺旋坐标系
            helixSpline->Cp[i].px = cHelix->centerPoint.px + localX;
            helixSpline->Cp[i].py = cHelix->centerPoint.py + localY;
            helixSpline->Cp[i].ph = cHelix->centerPoint.ph + localZ;
        }
        
        // 生成节点向量（为3次B样条创建均匀节点向量）
        int numKnots = totalControlPoints + helixSpline->cDegree + 1;
        helixSpline->countK = numKnots;
        helixSpline->KnoteLengh = new double[numKnots];
        
        // 创建开放的均匀B样条节点向量
        for (int i = 0; i < numKnots; i++) {
            if (i <= helixSpline->cDegree) {
                helixSpline->KnoteLengh[i] = 0.0; // 起始重复节点
            } else if (i >= numKnots - helixSpline->cDegree - 1) {
                helixSpline->KnoteLengh[i] = 1.0; // 结束重复节点
            } else {
                // 中间节点均匀分布
                helixSpline->KnoteLengh[i] = (double)(i - helixSpline->cDegree) / 
                                           (numKnots - 2 * helixSpline->cDegree - 1);
            }
        }
        
        // 不需要设置平滑点，让系统自动计算
        helixSpline->Kp = NULL;

        // 创建一个临时对象用于拷贝
        dxf_SPLine tempSpline;
        tempSpline = *helixSpline;  // 使用赋值操作符进行深拷贝
        mGroup->mEntity->mdxf_SPLine.push_back(tempSpline);
        delete helixSpline;
    }

    return mGroup;
}

//=================================================
//将MLINE转换为组实体
dxfGroup* CDxfBase::MlineToGroup(dxf_MLine* mMLine)
{
    dxfGroup* mGroup = new dxfGroup;
    mGroup->mEntity = new SDxfEntity;
    mGroup->mGroupName = "MLINE";
    int i, j, m, n, w;
    double ang1, ang2;  //线走向，衔接点走向
    double x, y, h, ds, dl;

    //====================================================
    n = mMLine->nNumberElements;     //单元数，线条数

    dxf_PLine* mPLine = new dxf_PLine[n];
    w = m = mMLine->nNumberVertices;             //节点数

    if (mMLine->bIsClose == 3) w += 1;

    for (i = 0; i < n; i++)
    {
        mPLine[i].dp = new dxf_Point[w];
        mPLine[i].count = w;
    }

    for (i = 0; i < m; i++)   //点循环
    {
        x = mMLine->lp11[i].px;
        y = mMLine->lp11[i].py;
        h = mMLine->lp11[i].ph;

        ang1 = CalculateAzimuth(x, y, x + mMLine->lp12[i].px, y + mMLine->lp12[i].py);
        ang2 = CalculateAzimuth(x, y, x + mMLine->lp13[i].px, y + mMLine->lp13[i].py);
        //坐标计算
        for (j = 0; j < n; j++)  //线循环
        {
            mPLine[j].dp[i].px = x + mMLine->pElementParameters[i][j][0] * sin(ang2) + mMLine->pElementParameters[i][j][1] * sin(ang1);
            mPLine[j].dp[i].py = y + mMLine->pElementParameters[i][j][0] * cos(ang2) + mMLine->pElementParameters[i][j][1] * cos(ang1);;
            dl = fabs(mMLine->pElementParameters[i][j][0]);
            ds = sqrt((mMLine->lp13[i].px * mMLine->lp13[i].px) + (mMLine->lp13[i].py * mMLine->lp13[i].py));

            if (ds != 0)
                mPLine[j].dp[i].ph = h + dl / ds * mMLine->lp13[i].ph;
            else
                mPLine[j].dp[i].ph = h;
        }
    }
    if (w > m)
    {
        for (j = 0; j < n; j++)  //线循环
        {
            mPLine[j].dp[m] = mPLine[j].dp[0];
        }
    }

    for (i = 0; i < n; i++) {
        mGroup->mEntity->mdxf_PLine.push_back(mPLine + i);
    }
    //====================================================

    return mGroup;
}
//===============================================================================================
//转换矩形
void CDxfBase::TrDxfRect()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int i = 0, j = 0;
    CGKList<dxf_Rect>	el;

    dxf_Rect* cRect = NULL;
    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfRectInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cRect = el[j];

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 10;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 1;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果线不是简单实线，则应放在组中
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Rect.push_back(cRect);

            //其他元素赋值
            mDxfLayerDataOut[i].pEntity[kk].nColor = cRect->nColor;
        }
        el.clear();
    }
}

//===============================================================================================
//转换文本
void CDxfBase::TrDxfText()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int		i = 0, j = 0;
    bool	bTextTr = true;
    std::string szBigFontName = "";
    int		FontType = -1;

    dxf_Text* cText = NULL;
    double	mWidth = 0;
    std::string mTxtFileName = "";
    CGKList<dxf_Text>	el;

    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfTextInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cText = el[j];

            //			TRACE("%.6f, %.6f, %s\n", cText->dp.px, cText->dp.py, cText->text);

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 11;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果是大字体，则转换
            //if(cText->szTextStyle=="STANDARD") bTextTr=false;
            if (bTextTr)
            {
                szBigFontName = GetBigFont(cText->szTextStyle, mWidth);
                if (szBigFontName != "")
                {
                    //是否可辨认的字库
                    transform(szBigFontName.begin(), szBigFontName.end(), szBigFontName.begin(), ::toupper);
                    if (szBigFontName == "GBCBIG.SHX") FontType = 0;  //国标
                    else if (szBigFontName == "KHZ.SHX") FontType = 1;  //空心体
                    else if (szBigFontName == "HT.SHX") FontType = 2;  //空心黑体
                    else if (szBigFontName == "FS.SHX") FontType = 3;  //仿宋
                    else if (szBigFontName == "HZTXT.SHX") FontType = 4;  //HZTXT
                    else FontType = -1;
                    //取包含路经的字库名
                    if (FontType >= 0)
                    {
                        szBigFontName = GetFilePath(szBigFontName, mTxtFileName);

                        if (szBigFontName == "") bTextTr = false;
                        else bTextTr = true;
                    }
                    else bTextTr = false;
                }
                else bTextTr = false;
            }

            if (!bTextTr)  //不做转换
            {
                mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_Text.push_back(*cText);
                mDxfLayerDataOut[i].pEntity[kk].nColor = cText->nColor;
            }
            else //转换为折线
            {
                if (ISZERO(cText[0].dTextWidth)) {
                    cText[0].dTextWidth = mWidth;
                }

                dxf_TextPLine* mTextPLine = THZToPline(this, cText[0], szBigFontName, mTxtFileName, FontType);
                if (mTextPLine) {
                    mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_TextPLine.push_back(mTextPLine);
                    mDxfLayerDataOut[i].pEntity[kk].nColor = mTextPLine->nColor;
                }
            }

            //其他元素赋值
        }

        el.Destroy();
    }
}
void CDxfBase::TrDxfMText()
{
    //先转换为折线，然后根据线型转换为多实体集合
    int		i = 0, j = 0;

    bool	bTextTr = true;
    std::string szBigFontName = "";

    int		FontType = -1;
    double	mWidth = 0;
    std::string mTxtFileName = "";

    dxf_MText* cMText = NULL;
    CGKList<dxf_MText>	el;

    for (i = 0; i < DefLayerNumber; i++)
    {
        GetDxfMTextInfoOri(this, i, el);
        for (j = 0; j < el.size(); j++)
        {
            cMText = el[j];

            //			TRACE("%.6f, %.6f, %s\n", cMText->dp.px, cMText->dp.py, cMText->text);

            bTextTr = true;

            //将数据写入输出结构
            int kk = EntitesNumber[i];

            mDxfLayerDataOut[i].pEntity[kk].nLayerNum = i;       //层号

            //如果是组，则放在组中,否则放在折线中
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = 12;    //实体类型号
            mDxfLayerDataOut[i].pEntity[kk].nEntityID = j;      //实体在nLayerNum层，nEntityID类型中的索引
            mDxfLayerDataOut[i].pEntity[kk].bIsClose = 0;        //是否闭合实体
            EntitesNumber[i] = EntitesNumber[i] + 1;
            mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity = new SDxfEntity;

            //如果是大字体，则转换
            //if(cMText->szTextStyle=="STANDARD") bTextTr=false;
            if (bTextTr)
            {
                szBigFontName = GetBigFont(cMText->szTextStyle, mWidth);
                if (szBigFontName != "")
                {
                    //是否可辨认的字库
                    transform(szBigFontName.begin(), szBigFontName.end(), szBigFontName.begin(), ::toupper);
                    if (szBigFontName == "GBCBIG.SHX") FontType = 0;  //国标
                    else if (szBigFontName == "KHZ.SHX") FontType = 1;  //空心体
                    else if (szBigFontName == "HT.SHX") FontType = 2;  //空心黑体
                    else if (szBigFontName == "FS.SHX") FontType = 3;  //仿宋
                    else if (szBigFontName == "HZTXT.SHX") FontType = 4;  //HZTXT
                    else FontType = -1;
                    //取包含路经的字库名
                    if (FontType >= 0)
                    {
                        szBigFontName = GetFilePath(szBigFontName, mTxtFileName);

                        if (szBigFontName == "") bTextTr = false;
                        else bTextTr = true;
                    }
                    else bTextTr = false;
                }
                else bTextTr = false;
            }

            if (!bTextTr)  //不做转换
            {
                mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_MText.push_back(*cMText);
                mDxfLayerDataOut[i].pEntity[kk].nColor = cMText->nColor;
            }
            else
            {
                if (ISZERO(cMText[0].dTextWidth)) {
                    cMText[0].dTextWidth = mWidth;
                }
                dxf_TextPLine* mTextPLine = MTHZToPline(this, cMText[0], szBigFontName, mTxtFileName, FontType);
                if (mTextPLine) {
                    mDxfLayerDataOut[i].pEntity[kk].mdxf_Entity->mdxf_TextPLine.push_back(mTextPLine);
                    mDxfLayerDataOut[i].pEntity[kk].nColor = mTextPLine->nColor;
                }
            }
            //其他元素赋值
        }
        el.Destroy();
    }
}
//===============================================================================================
//转换复杂线形及大字体
void CDxfBase::TrDxfShx()
{
    //dxf_PText *mdxf_PLine=new dxf_PLine[1];
    //return mdxf_PLine;
}
//////////////////////////////////////////////////////////////////////
//取得R14头中有用的变量
BOOL CDxfBase::GetR14Header(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    SDxfGroupData	dxfGroup;

    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    //定位头节
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_HEAER);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetR14Header() 定位头节失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return FALSE;
    }

    //	TRACE("GetR14Header() 开始... %d ->", DxfDataPos);
    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_SECTION) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        if (dxfGroup.nCode == 9) {
            //版本 ACADVER
            if (dxfGroup.szVaule == DXF_FLAG_VERSION) {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

                if (dxfGroup.nCode == 1) {
                    mDxfR14Header.szVertion = dxfGroup.szVaule;
                }
            }
            //曲线类型
            if (dxfGroup.szVaule == DXF_FLAG_SPLINETYPE) {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

                if (dxfGroup.nCode == 70) {
                    //5--二次B样条  6--三次B样条
                    //					mDxfR14Header.CurveSPlineType=atoi(dxfGroup.szVaule);
                }
            }
            //曲线插点数
            else if (dxfGroup.szVaule == DXF_FLAG_SPLINESEGS)
            {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

                if (dxfGroup.nCode == 70)
                {
                    //					mDxfR14Header.SPLineInsertNum=atoi(dxfGroup.szVaule);
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_EXTMIN)
            {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == DXF_CODE_X)
                {
                    //					mDxfR14Header.MinX=atof(dxfGroup.szVaule);
                }
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == DXF_CODE_Y)
                {
                    //					mDxfR14Header.MinY=atof(dxfGroup.szVaule);
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_EXTMAX)
            {
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == DXF_CODE_X)
                {
                    //					mDxfR14Header.MaxX=atof(dxfGroup.szVaule);
                }
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == DXF_CODE_Y)
                {
                    //					mDxfR14Header.MaxY=atof(dxfGroup.szVaule);
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_ANGBASE)
            {//	50	0 角度的基准方向
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == 50)
                {
                    mDxfR14Header.dAngleBase = atof(dxfGroup.szVaule.c_str());
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_ANGDIR)
            {//  70	1=角为顺时针方向，0=逆时针方向
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == 70)
                {
                    mDxfR14Header.dAngleDir = atoi(dxfGroup.szVaule.c_str());
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_AUNITS)
            {//0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == 70)
                {
                    mDxfR14Header.nAUNITS = atoi(dxfGroup.szVaule.c_str());
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_MEASUREMENT)
            {//0 = 英制  1=公制
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == 70)
                {
                    mDxfR14Header.nMeasurement = atoi(dxfGroup.szVaule.c_str());
                }
            }
            else if (dxfGroup.szVaule == DXF_FLAG_LTSCALE)
            {//0 = 英制  1=公制
                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                if (dxfGroup.nCode == 40)
                {
                    //					mDxfR14Header.GrapScale=atof(dxfGroup.szVaule);
                }
            }
        }
    }

    //	TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
    return TRUE;
}
//////////////////////////////////////////////////////////////////////
//取得层表信息
Dxf_Layer* CDxfBase::GetLayerTable(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    SDxfGroupData	dxfGroup;
    int				i = -1;

    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    //定位表节
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_TABLES);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetLayerTable() 定位表节失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //取得层表
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_LAYER);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetLayerTable() 取得层表失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //	TRACE("GetLayerTable() 开始... %d ->", DxfDataPos);

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //取得层数
        if (dxfGroup.nCode == 70) {
            DefLayerNumber = atoi(dxfGroup.szVaule.c_str());
            if (DefLayerNumber > 0) {
                mDxf_Layer = new Dxf_Layer[DefLayerNumber];
            }
            break;
        }
    }
    if (DefLayerNumber <= 0) {
        //		TRACE("GetLayerTable() 取得层数失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return mDxf_Layer;
    }

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE) && DxfDataPos < mDxfDataSize)
    {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //取得层数
        if (dxfGroup.nCode == 0 && dxfGroup.szVaule == DXF_FLAG_LAYER)
        {
            i++;
        }
        else if (dxfGroup.nCode == 2)
        {
            if (i >= 0 && i < DefLayerNumber) {
                mDxf_Layer[i].szLayerName = dxfGroup.szVaule;
            }
        }
        else if (dxfGroup.nCode == DXF_CODE_COLOR)
        {
            if (i >= 0 && i < DefLayerNumber) {
                if (mDxf_Layer[i].bIsOpen != false)
                {
                    if (atoi(dxfGroup.szVaule.c_str()) < 0)
                        mDxf_Layer[i].bIsOpen = false;
                    else
                        mDxf_Layer[i].bIsOpen = true;
                    mDxf_Layer[i].nColor = abs(atol(dxfGroup.szVaule.c_str()));
                }
            }
        }
        else if (dxfGroup.nCode == DXF_CODE_LINE_TYPE_NAME)
        {
            if (i >= 0 && i < DefLayerNumber) {
                mDxf_Layer[i].szLineName = dxfGroup.szVaule;
            }
        }
        else if (dxfGroup.nCode == 70)
        {
            /*
            * 70 代码（位掩码）用于存储多个图层属性，其中：
            第 1 位（值 = 1）：图层是否 锁定（Locked）
            第 2 位（值 = 2）：图层是否 冻结（Frozen）
            第 4 位（值 = 4）：图层是否 未使用（Unused）
            第 16 位（值 = 16）：图层是否 可打印（Plottable）（0 = 可打印，16 = 不可打印）
            */
            //如果第4位的值为1，则图层的bIsOpen值为0
            if (i >= 0 && i < DefLayerNumber) {
                auto attriVal = atoi(dxfGroup.szVaule.c_str());
                if (attriVal & 4)
                {
                    mDxf_Layer[i].bIsOpen = false;
                }
            }
        }
    }

    //	TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
    return mDxf_Layer;
}
//===============================================================================================
//取得简单线形描述数据
Dxf_LineDefine* CDxfBase::GetLineType(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    SDxfGroupData	dxfGroup;
    int				i = -1;
    std::string			kj;

    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    //定位表节
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_TABLES);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetLineType() 定位表节失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //取得线型定义表
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_LTYPE);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetLineType() 取得线型定义表失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //	TRACE("GetLineType() 开始... %d ->", DxfDataPos);

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //取得线数
        if (dxfGroup.nCode == 70) {
            DefLineNumber = atoi(dxfGroup.szVaule.c_str()) + 2;
            if (DefLineNumber > 0) {
                mDxf_LineDefine = new Dxf_LineDefine[DefLineNumber];
            }
            break;
        }
    }
    if (DefLineNumber <= 0) {
        //		TRACE("GetLineType() 取得线数失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return mDxf_LineDefine;
    }

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //确定线的开始
        if (dxfGroup.nCode == 0 && dxfGroup.szVaule == DXF_FLAG_LTYPE)
        {
            i++;
            //j=0;
        }
        else if (dxfGroup.nCode == 2)
        {
            if (i >= 0 && i < DefLineNumber)
                mDxf_LineDefine[i].szLineName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 3)
        {
            if (i >= 0 && i < DefLineNumber)
                mDxf_LineDefine[i].szLineMec = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 72)
        {
            //			if(i >= 0 && i<DefLineNumber)
            //				mDxf_LineDefine[i].LineHeaderChar=atoi(dxfGroup.szVaule);
        }
        else if (dxfGroup.nCode == 73)  //取得组成线的单元数
        {
            if (i >= 0 && i < DefLineNumber)
                mDxf_LineDefine[i].szLineMentNumber = atoi(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == 40)
        {
            if (i >= 0 && i < DefLineNumber)
                mDxf_LineDefine[i].dLineBuildLengh = atof(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == 49)
        {
            if (i >= 0 && i < DefLineNumber) {
                //kj.Format("%d", dxfGroup.nCode);
                kj = std::to_string(dxfGroup.nCode);
                mDxf_LineDefine[i].szLineDefine += kj + ",";
                mDxf_LineDefine[i].szLineDefine += dxfGroup.szVaule;

                ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                while ((dxfGroup.nCode != 0 || (dxfGroup.szVaule != DXF_FLAG_END_TABLE
                    && dxfGroup.szVaule != DXF_FLAG_LTYPE)) && DxfDataPos < mDxfDataSize)
                {
                    mDxf_LineDefine[i].szLineDefine += ",";
                    //kj.Format("%d", dxfGroup.nCode);
                    kj = std::to_string(dxfGroup.nCode);
                    mDxf_LineDefine[i].szLineDefine += kj + ",";
                    mDxf_LineDefine[i].szLineDefine += dxfGroup.szVaule;

                    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                }
                //确定线的开始
                if (dxfGroup.nCode == 0 && dxfGroup.szVaule == DXF_FLAG_LTYPE)
                {
                    i++;
                }
            }
        }
    }

    //	TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
    return mDxf_LineDefine;
}
//===============================================================================================
//取得字样式描述数据
Dxf_FontStyle* CDxfBase::GetStyleTable(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    SDxfGroupData	dxfGroup;
    int				i = -1;
    std::string			kj;

    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    //定位表节
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_TABLES);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetStyleTable() 定位表节失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //取得线型定义表
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_STYLE);
    if (DxfDataPos >= mDxfDataSize) {
        //		TRACE("GetStyleTable() 取得线型定义表失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return NULL;
    }

    //	TRACE("GetStyleTable() 开始... %d ->", DxfDataPos);

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //取得线数
        if (dxfGroup.nCode == 70) {
            DxfFontStyleNumber = atoi(dxfGroup.szVaule.c_str());
            if (DxfFontStyleNumber > 0) {
                mDxf_FontStyle = new Dxf_FontStyle[DxfFontStyleNumber];
            }
            break;
        }
    }

    if (DxfFontStyleNumber <= 0) {
        //		TRACE("GetStyleTable() 取得线数失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return mDxf_FontStyle;
    }

    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_TABLE)
        && DxfDataPos < mDxfDataSize)
    {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //确定线的开始
        if (dxfGroup.nCode == 0 && dxfGroup.szVaule == DXF_FLAG_STYLE)
        {
            i++;
            //j=0;
        }
        else if (dxfGroup.nCode == 2)
        {
            if (i >= 0 && i < DxfFontStyleNumber)
                mDxf_FontStyle[i].szStyleName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 3)
        {
            if (i >= 0 && i < DxfFontStyleNumber)
                mDxf_FontStyle[i].szStandFontFileName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 4)
        {
            if (i >= 0 && i < DxfFontStyleNumber)
                mDxf_FontStyle[i].szBigFontFileName = dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 5)   //样式指针
        {
            //			if(i >= 0 && i < DxfFontStyleNumber)
            //				mDxf_FontStyle[i].StyleID=dxfGroup.szVaule;
        }
        else if (dxfGroup.nCode == 41)
        {
            if (i >= 0 && i < DxfFontStyleNumber)
                mDxf_FontStyle[i].dTextWidth = atof(dxfGroup.szVaule.c_str());
        }
        else if (dxfGroup.nCode == 42)
        {
            //			if(i >= 0 && i < DxfFontStyleNumber)
            //				mDxf_FontStyle[i].TextHeigh=atof(dxfGroup.szVaule);
        }
        else if (dxfGroup.nCode == 50)
        {
            //			if(i >= 0 && i < DxfFontStyleNumber)
            //				mDxf_FontStyle[i].TextAngle=atof(dxfGroup.szVaule);
        }
    }

    //	TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
    return mDxf_FontStyle;
}

//===============================================================================================
//取得块描述数据
#define READ_BLOCKS_DATA 1
SDxfBlockData* CDxfBase::GetBlockData(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    SDxfGroupData	dxfGroup;
    BOOL			bBlocks = FALSE;
    BOOL			bHasTables = TRUE;
    BOOL			bHasBlockRecord = TRUE;
    int				i = -1, LayerNo = 0;

    dxfGroup.nCode = -10;
    dxfGroup.szVaule = "";

    //定位表节
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_TABLES);
    if (DxfDataPos >= mDxfDataSize) {
        bHasTables = FALSE;
        DxfDataPos = 0;
        //		return NULL;
    }

    //取得块记录BLOCK_RECORD 表
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_BLOCK_RECORD);
    if (DxfDataPos >= mDxfDataSize) {
        bHasBlockRecord = FALSE;
        DxfDataPos = 0;
        //		return NULL;
    }

    //	TRACE("GetBlockData() 开始... %d ->", DxfDataPos);

    bool bInBlockDefiniton = false;
    DxfDataPos = 0;

    std::vector<std::string> blockNames;
    std::vector<int> blockNamePositions;
    std::vector<dxf_Point> blockInsertCoordinates;
    std::vector<dxf_Insert> blockInsertData;
    std::vector<dxf_Point> blockCoordinates;
    std::vector<std::string> insertNames;
    std::vector<int> insertPositions;

    std::vector<int> blockStartPositions;
    std::vector<int> blockEndPositions;
    bool bInInsertSpan = false;

    DxfDataPos = 0;
    while (DxfDataPos < mDxfDataSize)
    {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        //取得块定义数
        if (dxfGroup.szVaule == DXF_FLAG_BLOCK) {
            m_nBlockCount++;
            bInBlockDefiniton = true;

            blockStartPositions.push_back(DxfDataPos);
        }
        else if (dxfGroup.szVaule == DXF_FLAG_END_BLOCK) {
            blockEndPositions.push_back(DxfDataPos);
        }
        else if (bInBlockDefiniton && dxfGroup.nCode == 2)
        {
            blockNames.push_back(dxfGroup.szVaule);
            blockNamePositions.push_back(DxfDataPos);

			dxf_Point* mPoint = nullptr;
			mPoint = ReadDxfPoint(DxfData, mDxfDataSize, DxfDataPos, LayerNo);
			if (mPoint) blockCoordinates.push_back(*mPoint);

            bInBlockDefiniton = false;
        }

        else if (dxfGroup.szVaule == DXF_FLAG_INSERT)  //DXF_FLAG_BLOCK
        {
            bInInsertSpan = true;
            insertPositions.push_back(DxfDataPos);
        }
        else if (dxfGroup.nCode == 2 && dxfGroup.szVaule == DXF_FLAG_BLOCKS) {
            bBlocks = TRUE;
        }
        else if (bInInsertSpan && dxfGroup.nCode == 2)
        {
            insertNames.push_back(dxfGroup.szVaule);


            dxf_Insert* insertData = ReadDxfInsert(DxfData, mDxfDataSize, DxfDataPos, LayerNo);
            if(insertData) blockInsertData.push_back(*insertData);
            bInInsertSpan = false;
        }
    }

    if (m_nBlockCount > 0 && m_nBlockCount == blockNames.size())
    {
#ifdef READ_BLOCKS_DATA
        for (int i = 0; i < m_nBlockCount; i++)
        {
            SDxfBlockData data;
            data.szBlockName = blockNames[i];
            m_blockDataVec.push_back(data);
        }
#endif // !READ_BLOCKS_DATA
    }
    else
    {
        //		TRACE("GetBlockData() 取得块定义数失败! %d\/%d\n", DxfDataPos, mDxfDataSize);
        return m_blockDataArr;
    }

    if (!bBlocks) {
        //定位块描述节
        while ((dxfGroup.nCode != 2 || dxfGroup.szVaule != DXF_FLAG_BLOCKS) && DxfDataPos < mDxfDataSize)
        {
            ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
        }
    }
    DxfDataPos = 0;
    while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_SECTION) && DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);

        if (dxfGroup.nCode == 0) {
            if (dxfGroup.szVaule == DXF_FLAG_INSERT) {
                insertPositions.push_back(DxfDataPos);
            }
            else if (dxfGroup.szVaule == DXF_FLAG_BLOCK) {
                //取得定位点
                i++;
                if (i >= m_nBlockCount) {
                    return NULL;
                }
            }
        }
        //取得描述数据
        else if (dxfGroup.nCode != 0)
        {
            if (dxfGroup.szVaule != DXF_FLAG_END_SECTION)  //取得描述数据
            {
                while ((dxfGroup.nCode != 100 || dxfGroup.szVaule != "AcDbBlockEnd") && DxfDataPos < mDxfDataSize) {
                    if (dxfGroup.nCode != 0) {
                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                        continue;
                    }

					if (dxfGroup.szVaule == DXF_FLAG_BLOCK)
                    {
						//取得定位点
						i++;
						if (i >= m_nBlockCount) {
							return NULL;
						}
					}
                    else if (i < 0)
                    {
                        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                        continue;
                    }

                    //POINT(点)实体
                    if (dxfGroup.szVaule == DXF_FLAG_POINT) {
                        dxf_Point* mPoint;       //点结构
                        mPoint = ReadDxfPoint(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存点数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Point.push_back(mPoint);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Point.push_back(mPoint);
#endif
                    }
                    //LINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_LINE) {
                        dxf_Line* mLine;       //线段结构
                        mLine = ReadDxfLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存线段数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Line.push_back(mLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Line.push_back(mLine);
#endif
                    }
                    //XLINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_XLINE) {
                        dxf_Line* mXLine;       //X线段结构
                        mXLine = ReadDxfXLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存X线段数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_XLine.push_back(mXLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_XLine.push_back(mXLine);
#endif
                    }
                    //MLINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_MLINE) {
                        dxf_MLine* mMLine;       //M线段结构
                        mMLine = ReadDxfMLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存M线段数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_MLine.push_back(mMLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_MLine.push_back(mMLine);
#endif
                    }
                    //PLINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_POLYLINE) {
                        dxf_LWPLine* mPLine;       //折线结构
                        mPLine = ReadDxfPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存折线数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_LWPLine.push_back(mPLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_LWPLine.push_back(mPLine);
#endif
                    }
                    //LWPLINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_LWPOLYLINE) {
                        dxf_LWPLine* mLWPLine;       //多义线结构
                        mLWPLine = ReadDxfLWPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存多义线数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_LWPLine.emplace_back(mLWPLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_LWPLine.push_back(mLWPLine);
#endif
                    }
                    //SPLINE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_SPLINE) {
                        dxf_SPLine* mSPLine;       //曲线结构
                        mSPLine = ReadDxfSPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存曲线数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_SPLine.push_back(mSPLine);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_SPLine.push_back(mSPLine);
#endif
                    }
                    //CIRCLE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_CIRCLE) {
                        dxf_Circle* mCircle;       //圆结构
                        mCircle = ReadDxfCircle(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存圆数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Circle.push_back(mCircle);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Circle.push_back(mCircle);
#endif
                    }
                    //ELLIPSE实体
                    else if (dxfGroup.szVaule == DXF_FLAG_ELLIPSE) {
                        dxf_Ellipse* mEllipse;       //椭圆结构
                        mEllipse = ReadDxfEllipse(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存椭圆数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Ellipse.push_back(mEllipse);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Ellipse.push_back(mEllipse);
#endif
                    }
                    //ARC实体
                    else if (dxfGroup.szVaule == DXF_FLAG_ARC) {
                        dxf_Arc* mArc;       //弧结构
                        mArc = ReadDxfArc(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存弧数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Arc.push_back(mArc);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Arc.push_back(mArc);
#endif
                    }
                    //TEXT实体
                    else if (dxfGroup.szVaule == DXF_FLAG_TEXT) {
                        dxf_Text* mText = ReadDxfText(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Text.push_back(mText);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Text.push_back(mText);
#endif
                    }
                    //MTEXT实体
                    else if (dxfGroup.szVaule == DXF_FLAG_MTEXT) {
                        dxf_MText* mMText;       //注记结构
                        mMText = ReadDxfMText(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存注记数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_MText.push_back(mMText);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_MText.push_back(mMText);
#endif
                    }
                    //HATCH实体
                    else if (dxfGroup.szVaule == DXF_FLAG_HATCH) {
                        dxf_Hatch* mHatch;       //填充结构
                        mHatch = ReadDxfHatch(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

                        //保存注记数据到容器
#ifdef READ_BLOCKS_DATA
                        m_blockDataVec[i].sdxf_Hatch.push_back(mHatch);
#else
                        (mDxf_LayerData + LayerNo)->sdxf_Hatch.push_back(mHatch);
#endif
                    }

                    ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
                    //================================	   PosOld=DxfDataPos;
                }
            }
        }
    }

    if (!bHasBlockRecord && !bHasTables) {
        m_nBlockCount = i + 1;
    }

    int nBlock = (int)blockNames.size();
    int nStart = (int)blockStartPositions.size();
    int nEnd = (int)blockEndPositions.size();

    for (int i = 0; i < nBlock; i++)
    {
        BlockInfo info;
        auto name = blockNames[i];
        info.name = name;

        info.start = blockStartPositions[i];
        info.end = blockEndPositions[i];
        info.dp = blockCoordinates[i];

        m_infoMap[name] = info;
    }

    if (insertNames.size() == insertPositions.size())
    {
        int s = (int)insertNames.size();

        for (int i = 0; i < s; i++)
        {
            std::string name = insertNames[i];
            std::string fatherName = "";
            int pos = insertPositions[i];

            for (auto& item : m_infoMap)
            {
                auto& info = item.second;
                int start = info.start;
                int end = info.end;
                if (pos > start && pos < end)
                {
                    info.subBlockNames.push_back(name);
                    fatherName = info.name;
                    break;
                }
            }

            if (m_infoMap.find(name) != m_infoMap.end())
            {
                auto& info = m_infoMap[name];
                info.fatherName = fatherName;
            }
        }
    }

    for (int i = 0; i < insertNames.size(); i++)
    {
        std::string name = insertNames[i];

        InsertInfo info;
        info.name = name;
        info.baseInfo = blockInsertData[i];

        for (auto& item : m_infoMap)
        {
            auto& blockInfo = item.second;
            if (std::find(blockInfo.subBlockNames.begin(), blockInfo.subBlockNames.end(), name) != blockInfo.subBlockNames.end())
            {
                info.fatherName = blockInfo.name;
            }
        }

        m_insertInfoMap[name] = info;
    }

    for (int i = 0; i < m_nBlockCount; i++)
    {
        SDxfBlockData& data = m_blockDataVec[i];

        std::vector<std::string> subBlockNames;

        if (m_infoMap.find(data.szBlockName) != m_infoMap.end())
        {
            auto& info = m_infoMap[data.szBlockName];

            subBlockNames = info.subBlockNames;
            data.dp = info.dp;
        }

        std::string fatherName = data.szBlockName;
        std::string origName = data.szBlockName;

        if (subBlockNames.size() > 0)
        {
            // 修复：直接使用原始的INSERT数据而不是映射中被覆盖的数据
            for (int insertIdx = 0; insertIdx < insertNames.size(); insertIdx++)
            {
                std::string insertName = insertNames[insertIdx];
                
                // 检查这个INSERT是否属于当前块的子块
                if (std::find(subBlockNames.begin(), subBlockNames.end(), insertName) != subBlockNames.end())
                {
                    dxf_Insert insertData;
                    insertData = blockInsertData[insertIdx]; // 使用原始数据，不是映射中的
                    insertData.szBlockName = insertName;
                    data.sdxf_Insert.push_back(insertData);
                }
            }
        }
        else
        {
            data.szBlockName = origName;
        }
    }

    //   TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
#ifdef READ_BLOCKS_DATA
    //m_nBlockCount = 0;
#endif
    return m_blockDataArr;
}

//===============================================================================================
//取得实体层结构/层全部数据存储结构
SDxfLayerData* CDxfBase::GetLayerData(char* DxfData, ULONG mDxfDataSize, ULONG& DxfDataPos)
{
    int				LayerNo = 0;
    SDxfGroupData	dxfGroup;

    mDxf_LayerData = new SDxfLayerData[DefLayerNumber + 30];

    //定位实体节
    ULONG prevPos = DxfDataPos;
    DxfDataPos = MoveTo(DxfData, mDxfDataSize, DxfDataPos, DXF_FLAG_ENTITIES);
    LOG_INFO("GetLayerData: MoveTo ENTITIES section - from pos=" << prevPos 
             << " to pos=" << DxfDataPos << ", fileSize=" << mDxfDataSize);

    //	TRACE("GetLayerData() 开始... %d ->", DxfDataPos);

    //开始实体数据读取
    //while ((dxfGroup.nCode != 0 || dxfGroup.szVaule != DXF_FLAG_END_SECTION) && DxfDataPos < mDxfDataSize) {
    while (DxfDataPos < mDxfDataSize) {
        ReadDxfGroup(DxfData, mDxfDataSize, DxfDataPos, dxfGroup);
        if (dxfGroup.nCode != 0) {
            continue;
        }

        //POINT(点)实体
        if (dxfGroup.szVaule == DXF_FLAG_POINT) {
            dxf_Point* mPoint;       //点结构
            mPoint = ReadDxfPoint(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存点数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Point.push_back(mPoint);
            //delete mPoint;
        }
        //LINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_LINE) {
            dxf_Line* mLine;       //线段结构
            mLine = ReadDxfLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存线段数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Line.push_back(mLine);
            //delete mLine;
        }
        //XLINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_XLINE) {
            dxf_Line* mXLine;       //X线段结构
            mXLine = ReadDxfXLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存X线段数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_XLine.push_back(mXLine);
            //delete mXLine;
        }
        //MLINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_MLINE) {
            dxf_MLine* mMLine;       //M线段结构
            mMLine = ReadDxfMLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存M线段数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_MLine.push_back(mMLine);
            //delete mMLine;
        }
        //PLINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_POLYLINE) {
            dxf_LWPLine* mPLine;       //折线结构
            mPLine = ReadDxfPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存折线数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_LWPLine.push_back(mPLine);
            //delete mPLine;
        }
        //LWPLINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_LWPOLYLINE) {
            dxf_LWPLine* mLWPLine;       //多义线结构
            mLWPLine = ReadDxfLWPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存多义线数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_LWPLine.push_back(mLWPLine);
            //delete mLWPLine;
        }
        //SPLINE实体
        else if (dxfGroup.szVaule == DXF_FLAG_SPLINE) {
            dxf_SPLine* mSPLine;       //曲线结构
            mSPLine = ReadDxfSPLine(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            if (mSPLine->countC == 2) {//add xgm 2014.04.18 只有两个控制点的SP线直接转成两点线
                dxf_Line* mLine = new dxf_Line;
                mLine->blp = mSPLine->Cp[0];
                mLine->elp = mSPLine->Cp[1];
                mLine->szLineTypeName = mSPLine->szLineTypeName;
                mLine->nColor = mSPLine->nColor;
                mLine->dLineScale = mSPLine->dLineScale;
                mLine->nLayerNum = mSPLine->nLayerNum;

                //保存曲线数据到容器
                (mDxf_LayerData + LayerNo)->sdxf_Line.push_back(mLine);
                delete mSPLine;
            }
            else if (mSPLine->countC == 8) {//add xgm 2014.04.18
                //保存曲线数据到容器
                (mDxf_LayerData + LayerNo)->sdxf_SPLine.push_back(mSPLine);

                dxf_Line* mLine = new dxf_Line;
                mLine->blp = mSPLine->Cp[6];
                mLine->elp = mSPLine->Cp[7];
                mLine->szLineTypeName = mSPLine->szLineTypeName;
                mLine->nColor = mSPLine->nColor;
                mLine->dLineScale = mSPLine->dLineScale;
                mLine->nLayerNum = mSPLine->nLayerNum;

                //保存曲线数据到容器
                (mDxf_LayerData + LayerNo)->sdxf_Line.push_back(mLine);
            }
            else {
                //保存曲线数据到容器
                (mDxf_LayerData + LayerNo)->sdxf_SPLine.push_back(mSPLine);
            }
        }
        //CIRCLE实体
        else if (dxfGroup.szVaule == DXF_FLAG_CIRCLE) {
            dxf_Circle* mCircle;       //圆结构
            mCircle = ReadDxfCircle(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存圆数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Circle.push_back(mCircle);
            //delete mCircle;
        }
        //ELLIPSE实体
        else if (dxfGroup.szVaule == DXF_FLAG_ELLIPSE) {
            dxf_Ellipse* mEllipse;       //椭圆结构
            mEllipse = ReadDxfEllipse(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存椭圆数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Ellipse.push_back(mEllipse);
            //delete mEllipse;
        }
        //ARC实体
        else if (dxfGroup.szVaule == DXF_FLAG_ARC) {
            dxf_Arc* mArc;       //弧结构
            mArc = ReadDxfArc(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存弧数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Arc.push_back(mArc);
        }
        //TEXT实体
        else if (dxfGroup.szVaule == DXF_FLAG_TEXT) {
            dxf_Text* mText;       //注记结构
            mText = ReadDxfText(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存注记数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Text.push_back(mText);
            //delete mText;
        }
        //MTEXT实体
        else if (dxfGroup.szVaule == DXF_FLAG_MTEXT) {
            dxf_MText* mMText;       //注记结构
            mMText = ReadDxfMText(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存注记数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_MText.push_back(mMText);
            //delete mMText;
        }
        //INSERT实体
        else if (dxfGroup.szVaule == DXF_FLAG_INSERT) {
            dxf_Insert* mInsert;       //插入结构
            mInsert = ReadDxfInsert(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存注记数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Insert.push_back(mInsert);
            //delete mInsert;
        }
        //HATCH实体
        else if (dxfGroup.szVaule == DXF_FLAG_HATCH) {
            dxf_Hatch* mHatch;       //填充结构
            mHatch = ReadDxfHatch(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存注记数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Hatch.push_back(mHatch);
            //delete mHatch;
        }
        //DIMENSION实体
        else if (dxfGroup.szVaule == DXF_FLAG_DIMENSION) {
            dxf_Dimension* mDimension;       //注记结构
            mDimension = ReadDxfDimension(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存注记数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Dimension.push_back(mDimension);
            //delete mDimension;
        }
        //HELIX实体
        else if (dxfGroup.szVaule == DXF_FLAG_HELIX) {
            dxf_Helix* mHelix;       //螺旋结构
            mHelix = ReadDxfHelix(DxfData, mDxfDataSize, DxfDataPos, LayerNo);

            //保存螺旋数据到容器
            (mDxf_LayerData + LayerNo)->sdxf_Helix.push_back(mHelix);
            //delete mHelix;
        }
    }

    //将层名赋予各层管理器
    for (int i = 0; i < DefLayerNumber; i++)
    {
        (mDxf_LayerData + i)->szLayerName = mDxf_Layer[i].szLayerName;
    }

    // 统计解析到的实体数量
    int totalEntities = 0;
    for (int i = 0; i < DefLayerNumber; i++) {
        int layerEntities = (mDxf_LayerData + i)->sdxf_Line.size() +
                           (mDxf_LayerData + i)->sdxf_Circle.size() +
                           (mDxf_LayerData + i)->sdxf_Arc.size() +
                           (mDxf_LayerData + i)->sdxf_PLine.size() +
                           (mDxf_LayerData + i)->sdxf_LWPLine.size();
        totalEntities += layerEntities;
    }
    LOG_INFO("GetLayerData completed: totalEntities=" << totalEntities 
             << ", DefLayerNumber=" << DefLayerNumber);

    //   TRACE(" %d\/%d\n", DxfDataPos, mDxfDataSize);
    return mDxf_LayerData;
}
std::string FontFileName;
//根据字体样式查是否有对应的大字库
std::string CDxfBase::GetBigFont(std::string mTextStyle, double& mWidth)
{
    std::string tempFontName = "", tempFontName1;
    int i = 0;
    for (i = 0; i < DxfFontStyleNumber; i++)
    {
        tempFontName1 = mDxf_FontStyle[i].szStyleName;
        transform(tempFontName1.begin(), tempFontName1.end(), tempFontName1.begin(), ::toupper);
        transform(mTextStyle.begin(), mTextStyle.end(), mTextStyle.begin(), ::toupper);
        if (mTextStyle == tempFontName1)
        {
            mWidth = mDxf_FontStyle[i].dTextWidth;
            FontFileName = mDxf_FontStyle[i].szStandFontFileName;
            return mDxf_FontStyle[i].szBigFontFileName;
        }
    }
    return tempFontName;
}
//根据大字库名查系统中是否有该字库，有则返回含文件名的全路经，无则返回空
std::string CDxfBase::GetFilePath(const std::string& mBigFontName, std::string& mTxtFontName)
{
    //在当前执行程序路经的FONT目录下查该文件
    char tempstr[256];
    memset(tempstr, 0, 256);
    GetModuleFileNameA(NULL, tempstr, 255);
    std::string FullPath, temp, temp1;
    FullPath = tempstr;
    int k = FullPath.size();
    auto lpFFD = new WIN32_FIND_DATAA;
    while (k > 0)
    {
        if (FullPath.find('\\', k) != SIZE_MAX)
        {
            temp = FullPath.substr(0, k + 1);
            break;
        }
        else
            k--;
    }
    // temp +="FONT\\";
    temp += "Template\\";
    temp1 = temp + "txt.shx";
    temp += mBigFontName;
    mTxtFontName = temp1;
    if (FindFirstFileA(temp.c_str(), lpFFD) != INVALID_HANDLE_VALUE)
    {
        delete lpFFD;
        return temp;
    }
    else
    {
        delete lpFFD;
        return "";
    }
}

std::string CDxfBase::GetOnlyFilePath(const std::string& mBigFontName, std::string& mTxtFontName)
{
    //在当前执行程序路经的FONT目录下查该文件
    char	tempstr[256];
    memset(tempstr, 0, 256);
    std::string FullPath, temp, temp1;

    GetModuleFileNameA(NULL, tempstr, 255);
    FullPath = tempstr;
    int		k = FullPath.size();
    auto lpFFD = new WIN32_FIND_DATAA;
    while (k > 0)
    {
        if (FullPath.find('\\', k) != SIZE_MAX)
        {
            temp = FullPath.substr(0, k);
            break;
        }
        else
            k--;
    }

    k = temp.size();
    while (k > 0) {
        if (temp.find('\\', k) != SIZE_MAX)
        {
            temp = temp.substr(0, k + 1);
            break;
        }
        else
            k--;
    }

    // temp +="FONT\\";

    temp += "Fonts\\";
    //temp1=temp+ "fs.shx";

    temp += mBigFontName;
    mTxtFontName = temp;
    HANDLE	hFind = FindFirstFileA(temp.c_str(), lpFFD);
    if (hFind != INVALID_HANDLE_VALUE) {
        FindClose(hFind);
        delete lpFFD;
        return temp;
    }
    else {
        delete lpFFD;
        return "";
    }
}

//===============================================================================================
//查找图层ID
int CDxfBase::GetLayerID(const std::string& layername)
{
    //int mLayerID=0;
    int i = 0;
    for (i = 0; i < DefLayerNumber; i++) {
        if (layername == mDxf_Layer[i].szLayerName)
        {
            return i;
        }
    }

    Dxf_Layer* pTmpLayers = new Dxf_Layer[DefLayerNumber];
    for (i = 0; i < DefLayerNumber; i++)
    {
        pTmpLayers[i] = mDxf_Layer[i];
    }
    delete[] mDxf_Layer;
    mDxf_Layer = new Dxf_Layer[DefLayerNumber + 1];
    for (i = 0; i < DefLayerNumber; i++)
    {
        mDxf_Layer[i] = pTmpLayers[i];
    }
    delete[]pTmpLayers;
    mDxf_Layer[DefLayerNumber].bIsOpen = 1;
    mDxf_Layer[DefLayerNumber].nColor = 7;
    mDxf_Layer[DefLayerNumber].szLayerName = layername;
    mDxf_Layer[DefLayerNumber].szLineName = "CONTINUOUS";
    DefLayerNumber++;
    return DefLayerNumber - 1;
}
//===============================================================================================
//返回图层数
int CDxfBase::GetLayerNumber()
{
    return DefLayerNumber;
}
//===============================================================================================
//返回图层颜色
long CDxfBase::GetLayerColor(int index)
{
    return mDxf_Layer[index].nColor;     //层颜色
}
//===============================================================================================
//返回图层线型
std::string CDxfBase::GetLayerLineType(int index)
{
    return mDxf_Layer[index].szLineName;
}
//===============================================================================================

//返回图层名
std::string CDxfBase::GetLayerName(int index)
{
    return mDxf_Layer[index].szLayerName;
}
//===============================================================================================

//返回图层开闭状态
bool CDxfBase::GetLayerOpenClose(int index)
{
    return mDxf_Layer[index].bIsOpen;
}

SMidLine::SMidLine() {
    Init();
}
SMidLine::~SMidLine() {
}
SMidLine* SMidLine::Instance() {
    SMidLine* pLine = new SMidLine();
    if (pLine) {
        pLine->Init();
    }
    return pLine;
}

void SMidLine::Init() {
    nProperty = MID_LINE_PROPERTY_NORMAL;
    StartPro = 0;
    EndPro = 0;

    x1 = 0;
    y1 = 0;
    z1 = 0;

    x2 = 0;
    y2 = 0;
    z2 = 0;
    prev = NULL;
    next = NULL;
}

void SMidLine::Release(SMidLine* pMidLine) {
    if (pMidLine) {
        delete pMidLine;
    }
}

BOOL SMidLine::IsLine() {
    return (NotEqual_Float(x1, x2) || NotEqual_Float(y1, y2));
}

SMidShape::SMidShape() {
    Init();
}
SMidShape::~SMidShape() {
}
SMidShape* SMidShape::Instance() {
    SMidShape* pLine = new SMidShape();
    if (pLine) {
        pLine->Init();
    }
    return pLine;
}
void SMidShape::Init() {
    pShape = NULL;
    prev = NULL;
    next = NULL;
    line = NULL;
    data = NULL;
    nProperty = MID_SHAPE_PROPERTY_LINE;
    smallx = 0;
    smally = 0;
    smallz = 0;
    bigx = 0;
    bigy = 0;
    bigz = 0;
    bOutLayer = FALSE;
}
void		SMidShape::Release(SMidShape* pMidShape) {
    if (pMidShape) {
        delete pMidShape;
    }
}

BOOL SMidShape::IsClosed() {
    if (!line)
        return FALSE;
    if (!line->prev)
        return FALSE;
    return (Equal_Float(line->x1, line->prev->x2) && Equal_Float(line->y1, line->prev->y2));
}

SMidGroup::SMidGroup() {
    Init();
}
SMidGroup::~SMidGroup() {
}
SMidGroup* SMidGroup::Instance() {
    SMidGroup* pLine = new SMidGroup();
    if (pLine) {
        pLine->Init();
    }
    return pLine;
}
void SMidGroup::Init() {
    shapeDataType = MID_SHAPE_DATA_LINE;
    reserve = NULL;
    shape = NULL;
    prev = NULL;
    next = NULL;
}
void		SMidGroup::Release(SMidGroup* pMidGroup) {
    if (pMidGroup) {
        delete pMidGroup;
    }
}

// CRWDxf.cpp: implementation of the CRWDxf class.
//
//////////////////////////////////////////////////////////////////////
enum CoordArea {//坐标区域
    COOR_AREA0 = 0,			//原点
    COOR_AREA1,				//第1象限
    COOR_AREA2,				//第2象限
    COOR_AREA3,				//第3象限
    COOR_AREA4,				//第4象限
    COOR_AREA_X_NEGATIVE,	//X负轴上
    COOR_AREA_X_POSITIVE,	//X正轴上
    COOR_AREA_Y_NEGATIVE,	//Y负轴上
    COOR_AREA_Y_POSITIVE	//X负轴上
};

BOOL IsTextUTF8(char* str, ULONGLONG length);

//将dAngle调整到-2Pi~2Pi
void AdjustAngle(double& dAngle, double dAngleMin, double dAngleMax) {
    while (dAngle < dAngleMin) {
        dAngle += 2 * PI;
    }
    while (dAngle > dAngleMax) {
        dAngle -= 2 * PI;
    }
}

void AdjValReWord(double& dValue, double dCommon) {
    if (fabs(dValue - dCommon) <= 1e-6) {
        dValue = dCommon;
    }
}

//判断点在哪个象限
CoordArea GetArea(dxf_Point p) {
    CoordArea	area = COOR_AREA0;
    if (p.py > 0) {
        if (p.px > 0) {
            area = COOR_AREA1;//1 象限
        }
        else if (p.px < 0) {
            area = COOR_AREA2;//2 象限
        }
        else {
            area = COOR_AREA_Y_POSITIVE;
        }
    }
    else if (p.py < 0) {
        if (p.px > 0) {
            area = COOR_AREA4;//4 象限
        }
        else if (p.px < 0) {
            area = COOR_AREA3;//3 象限
        }
        else {
            area = COOR_AREA_Y_NEGATIVE;
        }
    }
    else {//ptStart.py == 0
        if (p.px > 0) {
            area = COOR_AREA_X_POSITIVE;
        }
        else if (p.px < 0) {
            area = COOR_AREA_X_NEGATIVE;
        }
        else {
            area = COOR_AREA0;
        }
    }
    return area;
}

double CalAngle(CoordArea area, double dAngle) {
    switch (area) {
    case COOR_AREA1:
        break;
    case COOR_AREA2:
        dAngle = PI - dAngle;
        break;
    case COOR_AREA3:
        dAngle = PI + dAngle;
        break;
    case COOR_AREA4:
        dAngle = PI * 2 - dAngle;
        break;
    case COOR_AREA_X_NEGATIVE:
        dAngle = PI;
        break;
    case COOR_AREA_X_POSITIVE:
        dAngle = 0;
        break;
    case COOR_AREA_Y_NEGATIVE:
        dAngle = PI * 3 / 2;
        break;
    case COOR_AREA_Y_POSITIVE:
        dAngle = PI / 2;
        break;
    }
    return dAngle;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
typedef struct ArcStruct
{
    double CenterX, CenterY, Radius;
    double BeAngle, EnAngle;
}ArcStruct;
ArcStruct CalcuArc(double x10, double y10, double x11, double y11, double x12, double y12);

CRWDxf::CRWDxf()
{
}

CRWDxf::~CRWDxf()
{
    m_dxfLineDefList.clear();
}
int CRWDxf::GetPenNum(long nColor)
{
    int penNum = 0;
    penNum = nColor;//RValue+1;

    if (penNum == 0) {
        penNum = 7;
    }
    return penNum;
}

void AddLineToTail(SMidLine** ppShapeChain, SMidLine* pShape)
{
    SMidLine* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
        *ppShapeChain = pShape;
    }
}

void bezierProcessSPLine(dxf_SPLine* pSPline, SMidShape** ppShape)
{
    int i, j;
    int deg = pSPline->cDegree;

    Vector_HPoint3Dd P(pSPline->countC);

    using namespace PLib;

    for (i = 0; i < pSPline->countC; i++)
    {
        P[i] = HPoint3Dd(pSPline->Cp[i].px, pSPline->Cp[i].py, 0, 1);
    }

    double duTmp = pSPline->KnoteLengh[pSPline->countK - 1] - pSPline->KnoteLengh[0];
    Vector_DOUBLE U(pSPline->countK);
    for (i = 0; i < pSPline->countK; i++)
    {
        if (NotEqual_Zero(duTmp))
        {
            U[i] = (pSPline->KnoteLengh[i] - pSPline->KnoteLengh[0]) / duTmp;
        }
        else
        {
            U[i] = 0;
        }
    }

    SMidLine* lineHead = NULL;

    double prevx, prevy;
    prevx = P[0].x();
    prevy = P[0].y();

    Vector_HPoint3Dd clP;
    PlNurbsCurved cl, cu;
    PlNurbsCurved testCurve(P, U, deg);

    for (i = deg + 1; i < P.n(); ++i)
    {
        double u = testCurve.knot(deg + 1);
        if (NotEqual_Zero(u) && NotEqual_Float(u, 1))
        {
            testCurve.splitAt(u, cl, cu);

            clP = cl.ctrlPnts();
            for (j = 1; j < clP.n(); j++)
            {
                SMidLine* line = SMidLine::Instance();
                line->x1 = prevx;
                line->y1 = prevy;
                line->x2 = clP[j].x();
                line->y2 = clP[j].y();

                prevx = line->x2;
                prevy = line->y2;

                AddLineToTail(&lineHead, line);
            }

            testCurve = cu;
        }
    }

    clP = testCurve.ctrlPnts();
    for (j = 1; j < clP.n(); j++) {
        SMidLine* line = SMidLine::Instance();
        line->x1 = prevx;
        line->y1 = prevy;
        line->x2 = clP[j].x();
        line->y2 = clP[j].y();

        prevx = line->x2;
        prevy = line->y2;

        AddLineToTail(&lineHead, line);
    }

    if (lineHead != NULL) {
        SMidShape* shape = SMidShape::Instance();
        shape->prev = shape;
        shape->next = shape;
        shape->line = lineHead;
        shape->nProperty = MID_SHAPE_PROPERTY_BEZLINE;

        *ppShape = shape;
    }
    else {
        *ppShape = NULL;
    }
}

void CRWDxf::SaveBSLineToGroup(dxf_SPLine* pSPline, SMidGroup** ppParamGroup)
{
    SMidShape* shape = NULL;
    long		PenNum;

    if (pSPline->countC > 0 && pSPline->countK > 0) {
        bezierProcessSPLine(pSPline, &shape);
    }

    if (shape) {
        PenNum = GetPenNum(pSPline->nColor);
        SMidGroup* FindedGroup = NULL;
        FindGroup(*ppParamGroup, PenNum, &FindedGroup);

        if (FindedGroup)
        {
            shape->prev = FindedGroup->shape->prev;
            shape->next = FindedGroup->shape;

            FindedGroup->shape->prev->next = shape;
            FindedGroup->shape->prev = shape;
        }
        else
        {
            SMidGroup* group = CMidDataOpt::NewMidGroup();
            group->shapeDataType = MID_SHAPE_DATA_LINE;
            group->info.nGroupNum = PenNum;

            group->shape = shape;
            shape->next = shape;
            shape->prev = shape;
            if (*ppParamGroup)
            {
                InsertGroup(ppParamGroup, &group);
            }
            else
            {
                (*ppParamGroup) = group;
                group->next = group;
                group->prev = group;
            }
        }
    }
}

void CRWDxf::SaveLWPLineToGroup(dxf_LWPLine* dxf_lwp, SMidGroup** ppParamGroup)
{
    // 特殊处理：如果LWPOLYLINE只有2个顶点且起点终点相同，说明这是一个点实体
    if (dxf_lwp->count == 2)
    {
        double dx1 = dxf_lwp->dp[0].px;
        double dy1 = dxf_lwp->dp[0].py;
        double dx2 = dxf_lwp->dp[1].px;
        double dy2 = dxf_lwp->dp[1].py;
        
        // 判断起点和终点是否重合（使用较小的容差）
        if (fabs(dx1 - dx2) < 1e-6 && fabs(dy1 - dy2) < 1e-6)
        {
            // 这是一个点，使用SaveDxfPointToGroup来处理
            dxf_Point point;
            point.px = dx1;
            point.py = dy1;
            point.ph = dxf_lwp->dp[0].ph;
            point.nColor = dxf_lwp->nColor;
            SaveDxfPointToGroup(&point, ppParamGroup);
            return;
        }
    }

    dxf_Point* dxfpoint = new dxf_Point;
    dxf_Point fpoint, npoint;
    double CentX, CentY, stAngle, edAngle, R, tmpDouble;

    double prevx = dxf_lwp->dp[0].px;
    double prevy = dxf_lwp->dp[0].py;

    fpoint = *dxf_lwp->dp;
    double angle = 0;
    BOOL Dir;

    tmpDouble = 0;
    double tempx, tempy;

    SMidLine* lineHead = NULL;

    for (long i = 1; i < dxf_lwp->count; i++)
    {
        tmpDouble = *(dxf_lwp->Curvature + i - 1);
        //   if(i==dxf_lwp->count-1) tmpDouble=0.0;   //新加

        if (((long)(tmpDouble * 10e10) == 0.0))//接近0
        {
            *dxfpoint = *(dxf_lwp->dp + i);

            if (prevx != dxfpoint->px || prevy != dxfpoint->py)
            {
                SMidLine* line = CMidDataOpt::NewMidLine();
                line->prev = line;
                line->next = line;

                line->x1 = prevx;
                line->y1 = prevy;
                line->x2 = dxfpoint->px;
                line->y2 = dxfpoint->py;

                prevx = dxfpoint->px;
                prevy = dxfpoint->py;

                CMidDataOpt::AddLineToTail(&lineHead, line);
            }
        }
        else
        {
            angle = *(dxf_lwp->Curvature + i - 1);
            fpoint = *(dxf_lwp->dp + i);
            npoint = *(dxf_lwp->dp + (i - 1));

            prevx = fpoint.px;
            prevy = fpoint.py;

            //下函数求出的弧全以逆时针计
            tempx = fabs(fpoint.px - npoint.px);
            tempy = fabs(fpoint.py - npoint.py);
            if ((tempx < 0.0001) && (tempy < 0.0001))
            {
                continue;
            }

            convert(fpoint.px, fpoint.py, npoint.px, npoint.py,
                angle, &CentX, &CentY, &stAngle, &edAngle, &R);

            //将角度转换为前进方向计 左为顺  右为逆--不转
            if (angle < 0)
            {
                Dir = 1;

                tmpDouble = stAngle;
                stAngle = edAngle;
                edAngle = tmpDouble;
            }
            else
            {
                Dir = 0;
            }

            while (stAngle > 2 * PI)
            {
                stAngle -= 2 * PI;
            }
            while (stAngle < 0)
            {
                stAngle += 2 * PI;
            }
            while (edAngle > 2 * PI)
            {
                edAngle -= 2 * PI;
            }
            while (edAngle < 0)
            {
                edAngle += 2 * PI;
            }
            stAngle = 2 * PI - stAngle;
            edAngle = 2 * PI - edAngle;

            if (lineHead)
            {
                SMidShape* shape = CMidDataOpt::NewMidShape();
                shape->nProperty = MID_SHAPE_PROPERTY_LINE;
                shape->prev = shape;
                shape->next = shape;

                shape->line = lineHead;

                SaveLinesToGroup(ppParamGroup, &shape, dxf_lwp->nColor);

                lineHead = NULL;
            }

            SMidShape* shape = NULL;
            DivideOneCirIntoLine(CentX, CentY, R, stAngle, edAngle, &shape, Dir);
            if (shape)
            {
                SaveLinesToGroup(ppParamGroup, &shape, dxf_lwp->nColor);
            }
        }
    }

    if (lineHead)
    {
        SMidShape* shape = CMidDataOpt::NewMidShape();
        shape->nProperty = MID_SHAPE_PROPERTY_LINE;
        shape->prev = shape;
        shape->next = shape;

        shape->line = lineHead;

        SaveLinesToGroup(ppParamGroup, &shape, dxf_lwp->nColor);

        lineHead = NULL;
    }

    delete dxfpoint;
}

void CRWDxf::SaveDxfPointToGroup(dxf_Point* pParamDxfPoint, SMidGroup** ppParamGroup)
{
    SMidShape* shape = CMidDataOpt::NewMidShape();
    //	shape->IfCloseLine = TRUE;
    shape->nProperty = MID_SHAPE_PROPERTY_LINE;

    double	dx = pParamDxfPoint->px;
    double	dy = pParamDxfPoint->py;

    shape->smallx = dx;
    shape->bigx = dx;
    shape->smally = dy;
    shape->bigy = dy;

    shape->line = CMidDataOpt::NewMidLine();
    shape->line->next = shape->line;
    shape->line->prev = shape->line;
    shape->line->EndPro = 255;
    shape->line->StartPro = 255;
    shape->line->x1 = dx;
    shape->line->x2 = dx;
    shape->line->y1 = dy;
    shape->line->y2 = dy;

    shape->line->nProperty = MID_LINE_PROPERTY_NORMAL;

    long PenNum = GetPenNum(pParamDxfPoint->nColor);
    SMidGroup* FindedGroup = NULL;
    FindGroup(*ppParamGroup, PenNum, &FindedGroup);

    if (FindedGroup)
    {
        shape->prev = FindedGroup->shape->prev;
        shape->next = FindedGroup->shape;

        FindedGroup->shape->prev->next = shape;
        FindedGroup->shape->prev = shape;
    }
    else
    {
        SMidGroup* group = CMidDataOpt::NewMidGroup();
        group->shapeDataType = MID_SHAPE_DATA_LINE;
        group->info.nGroupNum = PenNum;

        group->shape = shape;
        shape->next = shape;
        shape->prev = shape;
        if (*ppParamGroup)
        {
            InsertGroup(ppParamGroup, &group);
        }
        else
        {
            (*ppParamGroup) = group;
            group->next = group;
            group->prev = group;
        }
    }
}

void CRWDxf::SaveDxfXLineToGroup(dxf_Point* pParamDxfPoint1, dxf_Point* pParamDxfPoint2, long color,
    SMidGroup** ppParamGroup, SMidShape* pParamShape,
    SMidShape** ppReturnShape)
{
    if (!pParamShape)
    {
        SMidShape* shape = CMidDataOpt::NewMidShape();
        //		shape->IfCloseLine = TRUE;
        shape->nProperty = MID_SHAPE_PROPERTY_LINE;
        if (pParamDxfPoint1->px < pParamDxfPoint2->px)
        {
            shape->smallx = pParamDxfPoint1->px;
            shape->bigx = pParamDxfPoint2->px;
        }
        else
        {
            shape->smallx = pParamDxfPoint2->px;
            shape->bigx = pParamDxfPoint1->px;
        }
        if (pParamDxfPoint1->py < pParamDxfPoint2->py)
        {
            shape->smally = pParamDxfPoint1->py;
            shape->bigy = pParamDxfPoint2->py;
        }
        else
        {
            shape->smally = pParamDxfPoint2->py;
            shape->bigy = pParamDxfPoint1->py;
        }

        shape->line = CMidDataOpt::NewMidLine();
        shape->line->next = shape->line;
        shape->line->prev = shape->line;
        shape->line->EndPro = 255;
        shape->line->StartPro = 255;
        shape->line->x1 = pParamDxfPoint1->px;
        shape->line->x2 = pParamDxfPoint2->px;
        shape->line->y1 = pParamDxfPoint1->py;
        shape->line->y2 = pParamDxfPoint2->py;

        shape->line->nProperty = MID_LINE_PROPERTY_NORMAL;

        long PenNum = GetPenNum(color);
        SMidGroup* FindedGroup = NULL;
        FindGroup(*ppParamGroup, PenNum, &FindedGroup);

        if (FindedGroup)
        {
            shape->prev = FindedGroup->shape->prev;
            shape->next = FindedGroup->shape;

            FindedGroup->shape->prev->next = shape;
            FindedGroup->shape->prev = shape;
        }
        else
        {
            SMidGroup* group = CMidDataOpt::NewMidGroup();
            group->shapeDataType = MID_SHAPE_DATA_LINE;
            group->info.nGroupNum = PenNum;

            group->shape = shape;
            shape->next = shape;
            shape->prev = shape;
            if (*ppParamGroup)
            {
                InsertGroup(ppParamGroup, &group);
            }
            else
            {
                (*ppParamGroup) = group;
                group->next = group;
                group->prev = group;
            }
        }

        *ppReturnShape = shape;
    }
    else
    {
        SMidLine* line = CMidDataOpt::NewMidLine();
        line->x1 = pParamDxfPoint1->px;
        line->x2 = pParamDxfPoint2->px;
        line->y1 = pParamDxfPoint1->py;
        line->y2 = pParamDxfPoint2->py;
        line->EndPro = 0;
        line->StartPro = 0;
        line->nProperty = MID_LINE_PROPERTY_NORMAL;

        pParamShape->smallx = (pParamShape->smallx < line->x1) ? pParamShape->smallx : line->x1;
        pParamShape->smally = (pParamShape->smally < line->y1) ? pParamShape->smally : line->y1;
        pParamShape->bigx = (pParamShape->bigx > line->x1) ? pParamShape->bigx : line->x1;
        pParamShape->bigy = (pParamShape->bigy > line->y1) ? pParamShape->bigy : line->y1;

        pParamShape->smallx = (pParamShape->smallx < line->x2) ? pParamShape->smallx : line->x2;
        pParamShape->smally = (pParamShape->smally < line->y2) ? pParamShape->smally : line->y2;
        pParamShape->bigx = (pParamShape->bigx > line->x2) ? pParamShape->bigx : line->x2;
        pParamShape->bigy = (pParamShape->bigy > line->y2) ? pParamShape->bigy : line->y2;

        if (pParamShape->line)
        {
            line->prev = pParamShape->line->prev;
            line->next = pParamShape->line;

            pParamShape->line->prev->next = line;
            pParamShape->line->prev = line;
        }
        else
        {
            pParamShape->line = line;
            line->next = line;
            line->prev = line;
        }

        *ppReturnShape = pParamShape;
    }
}

void CRWDxf::SaveLinesToGroup(SMidGroup** pParamGroup, SMidShape** pGonShape, long color)
{
    if (!(*pGonShape)) return;

    int PenNum = GetPenNum(color);
    SMidGroup* FindedGroup = NULL;
    FindGroup(*pParamGroup, PenNum, &FindedGroup);

    if (!FindedGroup)
    {
        SMidGroup* pNewGroup = CMidDataOpt::NewMidGroup();
        pNewGroup->shape = (*pGonShape);
        pNewGroup->info.nGroupNum = PenNum;

        if (*pParamGroup)
        {
            (*pParamGroup)->prev->next = pNewGroup;
            pNewGroup->prev = (*pParamGroup)->prev;
            pNewGroup->next = (*pParamGroup);
            (*pParamGroup)->prev = pNewGroup;
        }
        else
        {
            pNewGroup->next = pNewGroup;
            pNewGroup->prev = pNewGroup;
            (*pParamGroup) = pNewGroup;
        }
    }
    else
    {
        if (!FindedGroup->shape)
        {
            FindedGroup->shape = (*pGonShape);
            (*pGonShape)->next = (*pGonShape);
            (*pGonShape)->prev = (*pGonShape);
        }
        else
        {
            (*pGonShape)->prev = FindedGroup->shape->prev;
            (*pGonShape)->next = FindedGroup->shape;

            FindedGroup->shape->prev->next = (*pGonShape);
            FindedGroup->shape->prev = (*pGonShape);
        }
    }
}

void CRWDxf::SaveDxfPLineToGroup(dxf_Point* dp, long count, long color, SMidGroup** pParamGroup, BYTE isClose)
{
    if (count < 1)
        return;

    int PenNum = GetPenNum(color);
    SMidGroup* FindedGroup = NULL;

    FindGroup(*pParamGroup, PenNum, &FindedGroup);
    if (!FindedGroup) {
        FindedGroup = CMidDataOpt::NewMidGroup();
        FindedGroup->shape = NULL;
        FindedGroup->shapeDataType = MID_SHAPE_DATA_LINE;
        FindedGroup->info.nGroupNum = PenNum;

        if (*pParamGroup)
        {
            InsertGroup(pParamGroup, &FindedGroup);
        }
        else
        {
            (*pParamGroup) = FindedGroup;
            (*pParamGroup)->next = (*pParamGroup);
            (*pParamGroup)->prev = (*pParamGroup);
        }
    }

    SMidShape* shape = CMidDataOpt::NewMidShape();
    if (!FindedGroup->shape)
    {
        FindedGroup->shape = shape;
        shape->next = shape;
        shape->prev = shape;
    }
    else
    {
        shape->prev = FindedGroup->shape->prev;
        shape->next = FindedGroup->shape;

        FindedGroup->shape->prev->next = shape;
        FindedGroup->shape->prev = shape;
    }

    //	shape->IfCloseLine = TRUE;
    shape->nProperty = MID_SHAPE_PROPERTY_LINE;
    //	shape->IfCloseLine = (BOOL)close;
    shape->line = NULL;

    double	dx = dp[0].px;
    double	dy = dp[0].py;

    shape->smallx = dx;
    shape->bigx = dx;
    shape->smally = dy;
    shape->bigy = dy;

    for (int i = 0; i < count; i++)
    {
        double	dx = dp[i].px;
        double	dy = dp[i].py;

        shape->smallx = shape->smallx < dx ? shape->smallx : dx;
        shape->smally = shape->smally < dy ? shape->smally : dy;
        shape->bigx = shape->bigx > dx ? shape->bigx : dx;
        shape->bigy = shape->bigy > dy ? shape->bigy : dy;

        SMidLine* line = CMidDataOpt::NewMidLine();
        line->x1 = dx;
        line->y1 = dy;
        line->EndPro = 0;
        line->nProperty = MID_LINE_PROPERTY_NORMAL;
        line->StartPro = 0;

        if (shape->line)
        {
            shape->line->prev->x2 = dx;
            shape->line->prev->y2 = dy;

            line->prev = shape->line->prev;
            line->next = shape->line;

            shape->line->prev->next = line;
            shape->line->prev = line;
        }
        else
        {
            shape->line = line;
            line->prev = line;
            line->next = line;
        }
    }

    /*	if(shape->IfCloseLine)
    {
    shape->line->prev->x2 = shape->line->x1;
    shape->line->prev->y2 = shape->line->y1;
    }else
    {*/
    
    // 处理闭合状态
    if (isClose && shape->line && shape->line != shape->line->next) {
        shape->line->prev->x2 = shape->line->x1;
        shape->line->prev->y2 = shape->line->y1;
    }
    else if (shape->line != shape->line->next)
    {
        SMidLine* prevLine = shape->line->prev;

        prevLine->prev->next = shape->line;
        shape->line->prev = prevLine->prev;

        CMidDataOpt::DelMidLine(prevLine);
    }
    else
    {
        shape->line->x2 = shape->line->x1;
        shape->line->y2 = shape->line->y1;
    }
}

double CRWDxf::CosValue(int i) {
    return cos((i * PI * 2) / COUNT_PER_CIRCLE);
}
double CRWDxf::SinValue(int i) {
    return sin((i * PI * 2) / COUNT_PER_CIRCLE);
}

///duLinePresion  0 ~ 100, 百分比, 值越大精度越高
BOOL CRWDxf::Loaddxffile(const std::wstring& Dxf_Filename, double duLinePresion)
{
    BOOL	bRet = TRUE;

    duLinePresion = std::min(100.0, std::max(0.0, duLinePresion));

    m_duLinePresion = duLinePresion;

    //对外接口中使用
    bRet = ::ReadDxfFile(m_dxfTrim, Dxf_Filename);
    if (bRet)
    {
        GetDxfHeader(&m_dxfTrim, m_DxfHeader);
        strcpy(g_DxfFilesData.szVer, m_DxfHeader.szVertion.c_str());
    }
    return bRet;
}

void CRWDxf::GetOutData(SMidGroup** group, BOOL bOutNote, BOOL bOutText, SMidDxfText*& pMidText)
{
    //取得输出数据
    int					Index = -1, i, j;
    int					layerNum = 0;  //全部层数
    SDxfLayerDataOut* pLayerDataOut = NULL;
    SDxfEntity* mEntity;
    long				mEntityNumber;  //本层实体结构数（实体数）

    //add
    ::GetDxfLineTypeDefine(&m_dxfTrim, m_dxfLineDefList);

    //没有线形定义则添加默认
    if (m_dxfLineDefList.empty())
    {
        Dxf_LineDefine lineDef;
        lineDef.szLineName = "ByBlock";
        lineDef.szLineMentNumber = 0;
        lineDef.szLineMec = "";
        lineDef.szLineDefine = "";
        lineDef.dLineBuildLengh = 0.0;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "ByLayer";
        lineDef.szLineMentNumber = 0;
        lineDef.szLineMec = "";
        lineDef.szLineDefine = "";
        lineDef.dLineBuildLengh = 0.0;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "Continuous";
        lineDef.szLineMentNumber = 0;
        lineDef.szLineMec = "Solid line";
        lineDef.szLineDefine = "";
        lineDef.dLineBuildLengh = 0.0;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "DASHED2";
        lineDef.szLineMentNumber = 2;
        lineDef.szLineMec = "Dashed (.5x) _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _";
        lineDef.szLineDefine = "49,0.25,74,0,49,-0.125,74,0";
        lineDef.dLineBuildLengh = 0.375;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "DASHDOT";
        lineDef.szLineMentNumber = 4;
        lineDef.szLineMec = "Dash dot __ . __ . __ . __ . __ . __ . __ . __";
        lineDef.szLineDefine = "49,0.5,74,0,49,-0.25,74,0,49,0.0,74,0,49,-0.25,74,0";
        lineDef.dLineBuildLengh = 1.0;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "DOT2";
        lineDef.szLineMentNumber = 2;
        lineDef.szLineMec = "Dot (.5x) ........................................";
        lineDef.szLineDefine = "49,0.0,74,0,49,-0.125,74,0";
        lineDef.dLineBuildLengh = 0.125;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "PTHANTOM2";
        lineDef.szLineMentNumber = 6;
        lineDef.szLineMec = "Phantom (.5x) ___ _ _ ___ _ _ ___ _ _ ___ _ _";
        lineDef.szLineDefine = "49,0.625,74,0,49,-0.125,74,0,49,0.125,74,0,49,-0.125,74,0,49,0.125,74,0,49,-0.125,74,0";
        lineDef.dLineBuildLengh = 1.25;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "CENTER2";
        lineDef.szLineMentNumber = 4;
        lineDef.szLineMec = "Center (.5x) ___ _ ___ _ ___ _ ___ _ ___ _ ___";
        lineDef.szLineDefine = "49,0.75,74,0,49,-0.125,74,0,49,0.125,74,0,49,-0.125,74,0";
        lineDef.dLineBuildLengh = 1.125;
        m_dxfLineDefList.push_back(lineDef);

        lineDef.szLineName = "CENTERX2";
        lineDef.szLineMentNumber = 4;
        lineDef.szLineMec = "Center (2x) ________  __  ________  __  _____";
        lineDef.szLineDefine = "49,1.5,74,0,49,-0.3,74,0,49,0.3,74,0,49,-0.3,74,0";
        lineDef.dLineBuildLengh = 2.4;
        m_dxfLineDefList.push_back(lineDef);
    }

    layerNum = m_dxfTrim.GetLayerNumber();
    pLayerDataOut = new SDxfLayerDataOut[layerNum];
    for (i = 0; i < layerNum; i++)
    {
        pLayerDataOut[i] = m_dxfTrim.mDxfLayerDataOut[i];
    }

    //pLayerDataOut = GetDxfDataCon(&m_dxfTrim, Index, layerNum);
    if (!pLayerDataOut) return;

    std::string layerName;
    SMidShape* startShape = nullptr;
    SMidShape* curShape = nullptr;
    SMidGroup* startGroup = nullptr;
    SMidGroup* curGroup = nullptr;
    uint64_t layerId = 0;

    SMidShape* lastShape = nullptr;
    SMidGroup* lastGroup = nullptr;

    for (i = 0; i < layerNum; i++)
    {
        SDxfLayerDataOut* pmData = pLayerDataOut + i; //得到第i层实体
        if (!pmData->IsOpen)
            continue;

        mEntityNumber = pmData->nEntity;  //本层实体结构数（实体数）

        for (j = 0; j < mEntityNumber; j++)
        {
            SDxfLayerDataMgr* mLDM = pmData->pEntity + j; //得到第i层的j个实体

            //取得转换后数据
            //原来的一个实体可分解为多种实体类型，每种类型可为多个
            //可循环取出
            mEntity = mLDM->mdxf_Entity;
            if (!mEntity)
            {
                continue;
            }

            if ((mLDM->nEntityType == 15 && bOutNote) || (mLDM->nEntityType != 14 && mLDM->nEntityType != 15))
            {
                //实体类型号
                GetEntitydata(mEntity, group, bOutNote, bOutText, pMidText);
            }

            if (lastGroup == nullptr)
            {
                lastGroup = *group;
                if (lastGroup != nullptr)
                {
                    lastShape = lastGroup->shape;
                }
            }
            else
            {
                if (lastShape->next != lastGroup->shape)
                {
                    lastShape = lastShape->next;
                }
                else
                {
                    if (lastGroup->next != lastGroup)
                    {
                        lastGroup = lastGroup->next;
                        lastShape = lastGroup->shape;
                    }
                }
            }
            while (true)
            {
                if (lastGroup == nullptr) break;
                lastShape->nColor = mLDM->nColor;
                if (lastShape->next == lastGroup->shape) break;
                lastShape = lastShape->next;
            }
        }
        if (mEntityNumber)
        {
            layerName = pmData->mLayerName;
            //所有图层
            for (size_t i = 0; i < m_dxfTrim.DefLayerNumber; i++)
            {
                if (layerName == m_dxfTrim.mDxf_Layer[i].szLayerName)
                {
                    // 根据图层名称解析layerId，如果layerName为"layer4"则layerId为4
                    if (layerName.length() > 5 && layerName.substr(0, 5) == "layer") {
                        // 提取"layer"后面的数字
                        std::string numberStr = layerName.substr(5);
                        layerId = std::stoi(numberStr);
                        layerId = layerId > 0 ? layerId -1 : layerId;
                    } else {
                        // 如果不符合"layerX"格式，使用索引作为默认值
                        layerId = i;
                    }
                    break;
                }
            }

            //赋值图层ID
            if (startGroup == nullptr)
            {
                if ((*group) != nullptr)
                {
                    startGroup = *group;
                    curGroup = *group;
                    startShape = startGroup->shape;
                    curShape = startShape;
                }
            }
            else
            {
                if (curShape->next != curGroup->shape)
                {
                    curShape = curShape->next;
                }
                else
                {
                    if (curGroup->next != startGroup)
                    {
                        curGroup = curGroup->next;
                        curShape = curGroup->shape;
                    }
                }
            }

            while (true)
            {
                if (curShape == nullptr) break;
                curShape->layerId = layerId;

                if (curShape->next == curGroup->shape)
                {
                    break;
                }
                curShape = curShape->next;
            }
        }
    }

    for (i = 0; i < layerNum; i++)
    {
        pLayerDataOut[i].pEntity = NULL;
    }
    delete[]pLayerDataOut;
}

using namespace std;

void Replace(std::string& value, const std::string& rep, const std::string& ref)
{
    if (value.empty()) return;
    auto idx = value.find(rep);
    if (idx == SIZE_MAX) return;
    value.replace(idx, rep.size(), ref);
}

void Replace(std::wstring& value, const std::string& rep, const std::string& ref)
{
    if (value.empty()) return;
    std::wstring wrep = convert(rep.c_str());
    auto idx = value.find(wrep);
    if (idx == SIZE_MAX) return;
    value.replace(idx, wrep.size(), convert(ref.c_str()));
}

std::wstring __stdcall DDX_RegExp(LPCTSTR lpszPattern, std::wstring value)
{
    try {
        static IRegExpPtr regExp(__uuidof(RegExp));
        regExp->Global = -1;
        regExp->Pattern = _bstr_t(lpszPattern);

        //now we verify it
        if (regExp->Test((LPCTSTR)value.c_str()))
        {
            IMatchCollectionPtr matches = regExp->Execute((LPCTSTR)value.c_str());
            if (matches->Count >= 1)
            {
                IMatchPtr pM;
                std::string sTxt;

                for (int i = 0; i < matches->Count; i++) {
                    pM = matches->GetItem(i);
                    sTxt = (char*)pM->GetValue();
                    Replace(value, sTxt, "");
                    //value.Replace(sTxt, "");
                }
                return value;
            }
        }
        return value;
    }
    catch (_com_error& e)
    {
    }
    return L"";
}

std::string  KS_UTF8_to_ANSI(const char* szUTF8)
{
    if (szUTF8 == NULL)
        return "";

    int     nLen = ::MultiByteToWideChar(CP_UTF8, 0, szUTF8, -1, NULL, 0);
    WCHAR* pWstr = new WCHAR[nLen + 1];
    ZeroMemory(pWstr, sizeof(WCHAR) * (nLen + 1));
    ::MultiByteToWideChar(CP_UTF8, 0, szUTF8, -1, pWstr, nLen);
    std::string     strAnsi(_bstr_t((wchar_t*)pWstr));
    delete[] pWstr;
    return strAnsi;
}

std::string UnicodeToANSI(const std::wstring& str)
{
    char* pElementText;
    int    iTextLen;
    // wide char to multi char
    iTextLen = WideCharToMultiByte(CP_ACP,
        0,
        str.c_str(),
        -1,
        NULL,
        0,
        NULL,
        NULL);
    pElementText = new char[iTextLen + 1];
    memset((void*)pElementText, 0, sizeof(char) * (iTextLen + 1));
    ::WideCharToMultiByte(CP_ACP,
        0,
        str.c_str(),
        -1,
        pElementText,
        iTextLen,
        NULL,
        NULL);
    std::string strText;
    strText = pElementText;
    delete[] pElementText;
    return strText;
}
void Utf82Ansi(std::string& szText) {
    std::string	szTmp = szText;

    string	str = KS_UTF8_to_ANSI(szText.c_str());
    szText = str.c_str();
}
std::string Right(const std::string& str, int count)
{
    int length = str.size();
    if (count > length)
    {
        // 如果截取长度大于字符串本身长度，则返回整个字符串
        return str;
    }
    else if (count <= 0)
    {
        return "";
    }

    // 计算起始位置
    int start = length - count;

    // 创建新的CString对象
    return str.substr(start, count);
}
std::string DecodeUnicodeHex(std::string sFontStr) {
    std::string	szUnicode, szText;
    std::string	szFlag = ("\\U+");
    int		nIndex = sFontStr.find(szFlag);
    if (nIndex < 0) {
        return sFontStr;
    }
    while (nIndex >= 0) {
        wstring wText;
        int		intHex;

        szUnicode += sFontStr.substr(0, nIndex);

        //sFontStr = sFontStr.Right(sFontStr.size() - nIndex - szFlag.size());
        sFontStr = Right(sFontStr, sFontStr.size() - nIndex - szFlag.size());
        szText = sFontStr.substr(0, 4);
        sscanf(szText.c_str(), "%x", &intHex); //把16进制字符转换为数字
        wText += (intHex);
        //sFontStr = sFontStr.Right(sFontStr.size() - 4);
        sFontStr = Right(sFontStr, sFontStr.size() - 4);
        szUnicode += UnicodeToANSI(wText).c_str();
        nIndex = sFontStr.find(szFlag);
    }
    szUnicode += sFontStr;
    return szUnicode;
}

void DecodeFormat(SMidDxfText* pMidText, std::string szMText) {
    std::string szFont;
    int		nIndex1 = szMText.find(("{\\f"));
    int		nIndex2 = szMText.find(("|"), nIndex1);

    if (pMidText == NULL) {
        return;
    }

    //szFont = szMText.Right(szMText.GetLength() - nIndex1);
    szFont = Right(szMText, szMText.size() - nIndex1);
    //szFont = szFont.Left(nIndex2 - nIndex1);
    szFont = szFont.substr(0, nIndex2 - nIndex1);
    //szMText.Replace(szFont, _T(""));
    Replace(szMText, szFont, "");
    //szFont.Replace(_T("{\\f"), _T(""));
    Replace(szFont, "{\\f", "");

    pMidText->SetTextStyle(szFont);	//字体
    pMidText->SetText(szMText);
}
void DecodeText(SMidDxfText* pMidText, std::string szMText)
{
    // TODO: Add your command handler code here

    //中文格式:	"\U+5F90GUO\U+6C11"
    //中文格式:	"{\fSimHei|b1|i1|c134|p2;\L徐国民}"
    //中文格式:	"{\fSimSun|b1|i1|c134|p34;\L\C2;徐国民xuguomin\P\C1;普汉科技\P\C2;深圳}"

    if (pMidText == NULL) {
        return;
    }

    std::wstring szText;
    std::wstring Pattern;

    CoInitialize(NULL);

    char* buffer = new char[szMText.size() + 1];
    memset(buffer, 0, szMText.size() + 1);
    for (size_t i = 0; i < szMText.size(); i++)
    {
        buffer[i] = szMText[i];
    }
    if (IsTextUTF8(buffer, szMText.size())) {
        Utf82Ansi(szMText);
    }
    delete[] buffer;

    szText = convert(DecodeUnicodeHex(szMText).c_str());

    if (szMText.find(("{\\f")) != SIZE_MAX) {
        DecodeFormat(pMidText, szMText);
    }

    //fontStr="\pi-34.111;{\fSimHei|b1|i0|c134|p2;abcd\P\pi241.87;ddd}";

    //删除段落缩进格式
    Pattern = L"\\\\pi(.[^;]*);";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除制表符格式
    Pattern = L"\\\\pt(.[^;]*);";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除堆迭格式
    Pattern = L"\\\\S(.[^;]*)(\\\\^|#|\\\\)(.[^;]*);";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除字体、颜色、字高、字距、倾斜、字宽、对齐格式
    Pattern = L"(\\\\f|\\\\F|\\\\C|\\\\H|\\\\T|\\\\Q|\\\\W|\\\\A)(.[^;]*);";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除下划线、删除线格式
    Pattern = L"(\\\\L|\\\\O|\\\\l|\\\\o)";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除不间断空格格式
    Pattern = L"\\\\~";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除换行符格式
    //Pattern = "\\\\P";
    //fontStr=DDX_RegExp( _T(Pattern), szMText);

    //删除换行符格式(针对Shift+Enter格式)
    Pattern = L"\\\\r\\\\n";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    //删除{}
    Pattern = L"({|})";
    szText = DDX_RegExp(Pattern.c_str(), szText);

    Replace(szText, "\\P", "\n");

    pMidText->SetText(convert(szText.c_str()));
}

std::string SpanExcluding(const std::string& str, const char* lpszCharSet)
{
    std::string result;
    int len = str.size();

    for (int i = 0; i < len; ++i)
    {
        if (strchr(lpszCharSet, str[i]))
        {
            break;
        }
        result += str[i];
    }

    return result;
}

void ChangeLine(SMidDxfText** midText, SMidDxfText* midTextTemp, double sHeight)
{
    std::string oriStr, temp1, temp2;
    oriStr = midTextTemp->GetText();

    while (true)
    {
        std::string n = SpanExcluding(oriStr, "\\P");
        SMidDxfText* tTemp = new SMidDxfText();

        (tTemp)->nColor = (*midTextTemp).nColor;
        (tTemp)->dTextHeight = (*midTextTemp).dTextHeight;
        if (midTextTemp->GetTextStyle().size() == 0) {
            (tTemp)->SetTextStyle(FontFileName);
        }
        else {
            (tTemp)->SetTextStyle(midTextTemp->GetTextStyle());
        }

        (tTemp)->dRoundAngle = (*midTextTemp).dRoundAngle;
        (tTemp)->dxf_X = (*midTextTemp).dxf_X;
        (tTemp)->dxf_Y = (*midTextTemp).dxf_Y;
        tTemp->nTextsHorizontal = midTextTemp->nTextsHorizontal;

        tTemp->SetText(n);

        if ((*midText)->GetText() == "") *midText = tTemp;
        else
        {
            SMidDxfText(*midTextT) = (*midText);
            while (1)
            {
                if ((midTextT)->next == NULL) {
                    (midTextT)->next = tTemp;
                    break;
                }
                (midTextT) = (midTextT->next);
            }
        }

        //oriStr = oriStr.Right(oriStr.GetLength() - n.GetLength() - 2);
        oriStr = Right(oriStr, oriStr.size() - n.size() - 2);
        midTextTemp->dxf_Y = midTextTemp->dxf_Y + sHeight;

        if (oriStr.empty())
        {
            break;
        }
    }
    //return TRUE;
}

void CRWDxf::GetEntitydata(SDxfEntity* mEntity, SMidGroup** ppParamGroup, BOOL bOutNote, BOOL bOutText, SMidDxfText*& pMidText)
{
    dxf_Point* mdxf_Point;      //0 用来存储点
    dxf_Line* mdxf_Line;        //1
    dxf_Line* mdxf_XLine;       //2
    dxf_PLine* mdxf_PLine;	   //4
    dxf_LWPLine* mdxf_LWPLine;	   //5
    dxf_SPLine* mdxf_SPLine;	   //6
    dxf_Arc* mdxf_Arc;		   //7
    dxf_Circle* mdxf_Circle;	   //8
    dxf_Ellipse* mdxf_Ellipse;	   //9
    dxf_TextPLine* mdxf_TextPLine;   //50

    int				k;
    dxf_PLine		dxf_tmpPLine;

    for (k = 0; k < mEntity->mdxf_Point.size(); k++) {
        //取点
        mdxf_Point = mEntity->mdxf_Point[k];
        SaveDxfPointToGroup(mdxf_Point, ppParamGroup);
    }

    for (k = 0; k < mEntity->mdxf_Line.size(); k++) {
        mdxf_Line = mEntity->mdxf_Line[k];

        dxf_PLine pLine;
        pLine.count = 2;

        pLine.dp = new  dxf_Point[2];
        pLine.dp[0] = mdxf_Line->blp;
        pLine.dp[1] = mdxf_Line->elp;
        pLine.close = 0;
        pLine.nColor = mdxf_Line->nColor;
        pLine.szLineTypeName = mdxf_Line->szLineTypeName;

        SaveAnalyzedLineToGroup(&pLine, ppParamGroup, mdxf_Line->dLineScale);

        delete[]pLine.dp;
        pLine.dp = NULL;
    }

    for (k = 0; k < mEntity->mdxf_XLine.size(); k++) {
        //取XLine
        mdxf_XLine = mEntity->mdxf_XLine[k];

        dxf_PLine pLine;
        pLine.count = 2;
        pLine.dp = new  dxf_Point[2];
        pLine.dp[0] = mdxf_XLine->blp;
        pLine.dp[1] = mdxf_XLine->elp;
        pLine.close = 0;
        pLine.nColor = mdxf_XLine->nColor;
        pLine.szLineTypeName = mdxf_XLine->szLineTypeName;

        SaveAnalyzedLineToGroup(&pLine, ppParamGroup, mdxf_XLine->dLineScale);

        delete[]pLine.dp;
        pLine.dp = NULL;
    }

    //取单行字体
    for (k = 0; k < mEntity->mdxf_Text.size(); k++) {
        SMidDxfText* midTextTemp = new SMidDxfText();
        dxf_Text* mText = mEntity->mdxf_Text[k];

        midTextTemp->next = NULL;

        midTextTemp->SetText(mText->szText);
        midTextTemp->nColor = mText->nColor;
        midTextTemp->dTextHeight = mText->dTextHeight;

        midTextTemp->SetTextStyle(FontFileName);
        // DXF代码50是度数，转换为弧度
        midTextTemp->dRoundAngle = mText->dRoundAngle * 3.14159265358979 / 180.0;

        midTextTemp->dxf_X = mText->dp.px;
        midTextTemp->dxf_Y = -mText->dp.py;
        midTextTemp->nTextsHorizontal = mText->nTextsHorizontal;

        if (pMidText && pMidText->GetText() == "") {
            *pMidText = *midTextTemp;
            delete midTextTemp;
        }
        else {
            SMidDxfText* pTmp = pMidText;

            if (pTmp) {
                while (1) {
                    if (pTmp->next == NULL) {
                        pTmp->next = midTextTemp;
                        break;
                    }
                    pTmp = pTmp->next;
                }
            }
            else {
                pMidText = midTextTemp;
            }
        }
    }

    //取多行字体
    for (k = 0; k < mEntity->mdxf_MText.size(); k++) {
        SMidDxfText* midTextTemp = new SMidDxfText();
        dxf_MText* mMText = mEntity->mdxf_MText[k];

        (midTextTemp)->nColor = mMText->nColor;
        (midTextTemp)->dTextHeight = mMText->dTextHeight;
        (midTextTemp)->SetTextStyle(FontFileName);
        
        // 计算旋转角度：优先使用代码50的值，否则从方向向量计算
        // DXF代码50是度数，需要转换为弧度
        if (fabs(mMText->dRoundAngle) > 1e-6) {
            // 代码50指定了角度（度数），转换为弧度
            (midTextTemp)->dRoundAngle = mMText->dRoundAngle * 3.14159265358979 / 180.0;
        } else {
            // 从方向向量计算角度：atan2(py, px)
            // 默认方向向量(1,0)表示0度，(0,1)表示90度
            (midTextTemp)->dRoundAngle = atan2(mMText->mp.py, mMText->mp.px);
        }
        
        // 根据attachmentPoint调整Y坐标
        // attachmentPoint: 1-3上对齐, 4-6中对齐, 7-9下对齐
        double adjustedY = mMText->dp.py;
        int attachmentPoint = mMText->nTextsHorizontal;
        if (attachmentPoint >= 1 && attachmentPoint <= 9) {
            int vAlign = (attachmentPoint - 1) / 3;  // 0=上, 1=中, 2=下
            if (vAlign == 0) // 上对齐：文字在插入点下方，Y需要下移一个字高
                adjustedY = adjustedY - mMText->dTextHeight;
            else if (vAlign == 1) // 中对齐：Y需要下移半个字高
                adjustedY = adjustedY - mMText->dTextHeight / 2.0;
            // vAlign == 2 (下对齐) 不需要调整
        }
        
        (midTextTemp)->dxf_X = mMText->dp.px;
        (midTextTemp)->dxf_Y = -adjustedY;
        midTextTemp->nTextsHorizontal = mMText->nTextsHorizontal;
        DecodeText(midTextTemp, mMText->szText);

        ChangeLine(&pMidText, midTextTemp, mMText->dTextHeight);

        delete midTextTemp;
    }

    //=================================
    for (k = 0; k < mEntity->mdxf_LWPLine.size(); k++) {
        mdxf_LWPLine = mEntity->mdxf_LWPLine[k];

        int		nType, nMentNumber;
        double	dTLineLengh;

        IsSingLine(mdxf_LWPLine->szLineTypeName,
            nType,
            nMentNumber,
            dTLineLengh,
            m_dxfLineDefList);

        if (nType != 1) {
            SaveLWPLineToGroup(mdxf_LWPLine, ppParamGroup);
        }
        else
        {
            double duMaxLen = 0.2 + (100 - m_duLinePresion) / 100 * 1; //0.2 ~ 1.2

            if (m_duLinePresion > 90)
            {
                duMaxLen = 0.1 + (100 - m_duLinePresion) / 100 * 4;  // 0.1 ~ 0.5
            }
            else if (m_duLinePresion > 20)
            {
                duMaxLen = 0.6 + (100 - m_duLinePresion) / 100 * 1;
            }
            else
            {
                duMaxLen = 1.4 + (100 - m_duLinePresion) / 100 * 3;
            }

            LWPConvert(mdxf_LWPLine, &dxf_tmpPLine, duMaxLen);

            dxf_tmpPLine.nColor = mdxf_LWPLine->nColor;
            dxf_tmpPLine.close = dxf_tmpPLine.close & 0x01;
            dxf_tmpPLine.szLineTypeName = mdxf_LWPLine->szLineTypeName;

            SaveAnalyzedLineToGroup(&dxf_tmpPLine, ppParamGroup, mdxf_LWPLine->dLineScale);
        }
    }

    for (k = 0; k < mEntity->mdxf_Arc.size(); k++) {
        //取 弧结构数
        mdxf_Arc = mEntity->mdxf_Arc[k];

        int mType, mMentNumber;
        double mTLineLengh;

        std::string mLineDefine = IsSingLine(mdxf_Arc->szLineTypeName,
            mType,
            mMentNumber,
            mTLineLengh,
            m_dxfLineDefList);

        double duMaxLen = 0.2 + (100 - m_duLinePresion) / 100 * 1; //0.2 ~ 1.2

        if (m_duLinePresion > 90)
        {
            duMaxLen = 0.1 + (100 - m_duLinePresion) / 100 * 4;  // 0.1 ~ 0.5
        }
        else if (m_duLinePresion > 20)
        {
            duMaxLen = 0.6 + (100 - m_duLinePresion) / 100 * 1;
        }
        else
        {
            duMaxLen = 1.4 + (100 - m_duLinePresion) / 100 * 3;
        }

        if (mType != 1)
        {
            double	duSAngle = mdxf_Arc->BeAngle;
            double	duEAngle = mdxf_Arc->EnAngle;

            duSAngle = 2 * PI - duSAngle;
            duEAngle = 2 * PI - duEAngle;

            SMidShape* ppLine = NULL;
            DivideOneCirIntoLine(mdxf_Arc->dp.px, mdxf_Arc->dp.py, mdxf_Arc->Radius,
                duSAngle, duEAngle,
                &ppLine, !(mdxf_Arc->IsAnti > 0)); //DxfHeader->ANGDIR);

            SaveLinesToGroup(ppParamGroup, &ppLine, mdxf_Arc->nColor);
        }
        else
        {
            CircleLine(mdxf_Arc->BeAngle, mdxf_Arc->EnAngle, duMaxLen, //角度
                mdxf_Arc->Radius, mdxf_Arc->dp.px,
                mdxf_Arc->dp.py, &dxf_tmpPLine, (mdxf_Arc->IsAnti > 0));//!DxfHeader->ANGDIR);//

            dxf_tmpPLine.nColor = mdxf_Arc->nColor;
            dxf_tmpPLine.close = dxf_tmpPLine.close & 0x01;
            dxf_tmpPLine.szLineTypeName = mdxf_Arc->szLineTypeName;

            AnalyzeLine(dxf_tmpPLine.count, dxf_tmpPLine.dp,
                mMentNumber, mLineDefine, mTLineLengh,
                dxf_tmpPLine.nColor,
                ppParamGroup, mdxf_Arc->dLineScale);
        }
    }

    for (k = 0; k < mEntity->mdxf_Circle.size(); k++) {
        //取圆
        mdxf_Circle = mEntity->mdxf_Circle[k];

        int mType, mMentNumber;
        double mTLineLengh;

        std::string mLineDefine = IsSingLine(mdxf_Circle->szLineTypeName,
            mType,
            mMentNumber,
            mTLineLengh,
            m_dxfLineDefList);
        double duMaxLen = 0.2 + (100 - m_duLinePresion) / 100 * 1; //0.2 ~ 1.2
        if (m_duLinePresion > 90)
        {
            duMaxLen = 0.1 + (100 - m_duLinePresion) / 100 * 4;  // 0.1 ~ 0.5
        }
        else if (m_duLinePresion > 20)
        {
            duMaxLen = 0.6 + (100 - m_duLinePresion) / 100 * 1;
        }
        else
        {
            duMaxLen = 1.4 + (100 - m_duLinePresion) / 100 * 3;
        }
        if (mType != 1)
        {
            SMidShape* ppLine = NULL;

            DivideCircleToLine(mdxf_Circle->dp.px,
                mdxf_Circle->dp.py, mdxf_Circle->r, &ppLine);
            SaveLinesToGroup(ppParamGroup, &ppLine, mdxf_Circle->nColor);
        }
        else
        {
            CircleLine(0, 0, duMaxLen, //角度
                mdxf_Circle->r, mdxf_Circle->dp.px,
                mdxf_Circle->dp.py, &dxf_tmpPLine, !m_DxfHeader.dAngleDir);//
            dxf_tmpPLine.nColor = mdxf_Circle->nColor;
            dxf_tmpPLine.close = dxf_tmpPLine.close & 0x01;
            dxf_tmpPLine.szLineTypeName = mdxf_Circle->szLineTypeName;

            AnalyzeLine(dxf_tmpPLine.count, dxf_tmpPLine.dp,
                mMentNumber, mLineDefine, mTLineLengh,
                dxf_tmpPLine.nColor,
                ppParamGroup, mdxf_Circle->dLineScale);
        }
    }

    for (k = 0; k < mEntity->mdxf_Ellipse.size(); k++) {
        //取椭圆结构数
        mdxf_Ellipse = mEntity->mdxf_Ellipse[k];

        int		mType, mMentNumber;
        double	mTLineLengh;

        std::string mLineDefine = IsSingLine(mdxf_Ellipse->szLineTypeName, mType, mMentNumber, mTLineLengh, m_dxfLineDefList);

        double	duMaxLen = 0.2 + (100 - m_duLinePresion) / 100 * 1; //0.2 ~ 1.2
        if (m_duLinePresion > 90)
        {
            duMaxLen = 0.1 + (100 - m_duLinePresion) / 100 * 4;  // 0.1 ~ 0.5
        }
        else if (m_duLinePresion > 20)
        {
            duMaxLen = 0.6 + (100 - m_duLinePresion) / 100 * 1;
        }
        else
        {
            duMaxLen = 1.4 + (100 - m_duLinePresion) / 100 * 3;
        }
        if (mType != 1) {
            SMidShape* ppLine = NULL;

            DivideEllipseToLine(mdxf_Ellipse, &ppLine);
            SaveLinesToGroup(ppParamGroup, &ppLine, mdxf_Ellipse->nColor);
        }
        else
        {
            EllipseLine(mdxf_Ellipse->BeAngle, mdxf_Ellipse->EnAngle, duMaxLen,
                mdxf_Ellipse->Ratio, mdxf_Ellipse->ap.px, mdxf_Ellipse->ap.py,  //长轴坐标相对中心点
                mdxf_Ellipse->dp.px, mdxf_Ellipse->dp.py, &dxf_tmpPLine, !(mdxf_Ellipse->IsAnti > 0));//DxfHeader->ANGDIR);

            dxf_tmpPLine.nColor = mdxf_Ellipse->nColor;
            dxf_tmpPLine.close = dxf_tmpPLine.close & 0x01;
            dxf_tmpPLine.szLineTypeName = mdxf_Ellipse->szLineTypeName;

            AnalyzeLine(dxf_tmpPLine.count, dxf_tmpPLine.dp,
                mMentNumber, mLineDefine, mTLineLengh,
                dxf_tmpPLine.nColor,
                ppParamGroup, mdxf_Ellipse->dLineScale);
        }
    }

    for (k = 0; k < mEntity->mdxf_PLine.size(); k++) {//分解线处理
        //取折线(示例中的曲线转换得来,在此写成文件演示)
        mdxf_PLine = mEntity->mdxf_PLine[k];
        mdxf_PLine->close = mdxf_PLine->close & 0x01;
        SaveAnalyzedLineToGroup(mdxf_PLine, ppParamGroup, mdxf_PLine->dLineScale);
    }

    //=======================================
    //取组（包含块中的实体），可参照普通实体
    for (k = 0; k < mEntity->mGroup.size(); k++) {
        dxfGroup* mGroup = mEntity->mGroup[k];
        std::string		groupName = mGroup->mGroupName;

        if ((groupName == "DIMENSION" && bOutNote) || (groupName != "DIMENSION" && groupName != "HATCH"))
        {
            GetEntitydata(mGroup->mEntity, ppParamGroup, bOutNote, bOutText, pMidText);
        }
    }

    //样条曲线
    for (k = 0; k < mEntity->mdxf_SPLine.size(); k++) {
        mdxf_SPLine = mEntity->mdxf_SPLine[k];
        SaveBSLineToGroup(mdxf_SPLine, ppParamGroup);
    }

    for (k = 0; k < mEntity->mdxf_TextPLine.size(); k++) {
        //取折线(示例中的曲线转换得来,在此写成文件演示)
        if (bOutText)
        {
            mdxf_TextPLine = mEntity->mdxf_TextPLine[k];

            int mk = mdxf_TextPLine->PlineCount;
            for (int nm = 0; nm < mk; nm++)
            {
                int kk;  //折线节点数
                kk = mdxf_TextPLine->m_dxf_PLine[nm].count;

                SaveDxfPLineToGroup(
                    mdxf_TextPLine->m_dxf_PLine[nm].dp,
                    mdxf_TextPLine->m_dxf_PLine[nm].count,
                    mdxf_TextPLine->nColor,
                    ppParamGroup,
                    mdxf_TextPLine->m_dxf_PLine[nm].close
                );
            }
        }
    }
}

//ptCenter	椭圆弧中心点
//ptBase	长轴相对于ptCenter坐标
void CRWDxf::DivideEllipseToLine(dxf_Ellipse* pEllipse, SMidShape** ppShape)
{
    dxf_Point	ptCenter = pEllipse->dp;
    dxf_Point	ptBase = pEllipse->ap;
    double		duSAngle = pEllipse->BeAngle;
    double		duEAngle = pEllipse->EnAngle;
    double		dRatio = pEllipse->Ratio;
    BOOL		bDir = !(pEllipse->IsAnti > 0);

    double		dAxisA = 0;		//长轴
    double		dAxisB = 0;		//短轴
    double		duRotateAngle = 0;	//当前椭圆弧由 与轴平时椭圆弧 绕圆心旋转duRotateAngle度所得
    double		startAngle;		//椭圆弧起始角度
    double		sweepAngle;		//椭圆弧扫过的角度
    CoordArea	areaBase = COOR_AREA0;
    CoordArea	areaStart = COOR_AREA0;
    CoordArea	areaEnd = COOR_AREA0;
    dxf_Point	ptStart;	//起点坐标(相对圆心)
    dxf_Point	ptEnd;

    //计算长轴与X夹角
    if (fabs(ptBase.px) > 1e-6) {
        duRotateAngle = fabs(atan(ptBase.py / ptBase.px)); //从-PI/2 到 PI/2
    }
    else {
        duRotateAngle = fabs(atan2(ptBase.py, ptBase.px)); //从-PI 到 PI
    }

    //计算轴长度
    dAxisA = sqrt(ptBase.px * ptBase.px + ptBase.py * ptBase.py);
    dAxisB = dAxisA * dRatio;

    //计算开始点与X夹角
    ptStart.px = dAxisA * cos(duSAngle);
    ptStart.py = dAxisB * sin(duSAngle);
    AdjValReWord(ptStart.px, 0);
    AdjValReWord(ptStart.py, 0);

    if (fabs(ptStart.px) <= 1e-6) {
        duSAngle = fabs(atan2(ptStart.py, ptStart.px));//从-PI 到 PI
    }
    else {
        duSAngle = fabs(atan(ptStart.py / ptStart.px));//从-PI/2 到 PI/2
    }
    AdjValReWord(duSAngle, 0);

    //计算结束点与X夹角
    ptEnd.px = dAxisA * cos(duEAngle);
    ptEnd.py = dAxisB * sin(duEAngle);
    AdjValReWord(ptEnd.px, 0);
    AdjValReWord(ptEnd.py, 0);
    if (fabs(ptEnd.px) <= 1e-6) {
        duEAngle = fabs(atan2(ptEnd.py, ptEnd.px));//从-PI 到 PI
    }
    else {
        duEAngle = fabs(atan(ptEnd.py / ptEnd.px));//从-PI/2 到 PI/2
    }
    AdjValReWord(duEAngle, 0);

    areaStart = GetArea(ptStart);
    areaEnd = GetArea(ptEnd);
    areaBase = GetArea(ptBase);
    if (areaStart == COOR_AREA0 || areaBase == COOR_AREA0 || areaEnd == COOR_AREA0) {
        return;
    }
    duSAngle = CalAngle(areaStart, duSAngle);
    duEAngle = CalAngle(areaEnd, duEAngle);
    duRotateAngle = CalAngle(areaBase, duRotateAngle);
    duRotateAngle = 2 * PI - duRotateAngle;

    if (Equal_Zero(duEAngle)) {
        duEAngle = 2 * PI;
    }

    startAngle = duSAngle;
    sweepAngle = duEAngle - duSAngle;
    if (bDir) {//顺时针
        if (sweepAngle <= 0) {
            sweepAngle = 2 * PI + sweepAngle;
        }
    }
    else {//逆时针
        if (sweepAngle <= 0) {
            sweepAngle = 2 * PI + sweepAngle;
        }
        startAngle = 2 * PI - startAngle;
        sweepAngle = -sweepAngle;
    }

#if 0
    TRACE("----------------------------------------------\n");
    TRACE3("开始点: 第%d象限(%.6f, %.6f)\n", areaStart, ptStart.px, ptStart.py);
    TRACE3("结束点: 第%d象限(%.6f, %.6f)\n", areaEnd, ptEnd.px, ptEnd.py);
    TRACE2("开始角: %.6f度, 端点角: %.6f度\n", duSAngle * 180 / PI, duEAngle * 180 / PI);
    TRACE2("开始角: %.6f度, 扫描角: %.6f度\n", startAngle * 180 / PI, sweepAngle * 180 / PI);
    TRACE("----------------------------------------------\n\n");

#endif

    SMidShape* shape = CMidDataOpt::NewMidShape();
    shape->next = shape;
    shape->prev = shape;
    shape->nProperty = MID_SHAPE_PROPERTY_ARC; // //表示的是圆弧
    shape->smallz = duRotateAngle * 180 / PI; //表示旋转的角度

    SMidLine* line = CMidDataOpt::NewMidLine();
    line->prev = line;
    line->next = line;

    shape->line = line;

    //外接矩形，和圆弧的起始角度，扫过的角度
    line->x1 = ptCenter.px - dAxisA;
    line->y1 = ptCenter.py - dAxisB;
    line->x2 = ptCenter.px + dAxisA;
    line->y2 = ptCenter.py + dAxisB;
    line->z1 = startAngle * 180 / PI;
    line->z2 = sweepAngle * 180 / PI;

    *ppShape = shape;
}

//duCenterX, duCenterY, duRaius 圆心, 半径
//ppGonLine - 得到的线断
//duMaxLen - 分解后的线段长度不能长于此值
void CRWDxf::DivideCircleToLine(double duCenterX, double duCenterY, double duRaius, SMidShape** ppGonShape)
{
    double left, top, right, bottom;  //与轴平行时 的外接矩形
    left = duCenterX - duRaius;
    right = duCenterX + duRaius;
    top = duCenterY - duRaius;
    bottom = duCenterY + duRaius;

    SMidShape* shape = CMidDataOpt::NewMidShape();
    shape->next = shape;
    shape->prev = shape;
    shape->nProperty = MID_SHAPE_PROPERTY_ELIPSE;

    SMidLine* line = CMidDataOpt::NewMidLine();
    line->prev = line;
    line->next = line;

    line->x1 = left;
    line->y1 = top;
    line->x2 = right;
    line->y2 = bottom;

    shape->line = line;

    *ppGonShape = shape;
}

///Dir -- TRUE:顺时针, FALSE:逆时针
void CRWDxf::DivideOneCirIntoLine(double duCenterX, double duCenterY, double duRaius,
    double duSAngle, double duEAngle,
    SMidShape** ppGonShape, BOOL Dir)
{
    double startAngle = duSAngle;
    double endAngle = duEAngle;

    if (startAngle == endAngle)
    {
        return;
    }

    double a = duRaius, b = duRaius;

    //把角度化为在0~2PI之间
    while (startAngle > 2 * PI)
    {
        startAngle -= 2 * PI;
    }
    if (startAngle < 0)
    {
        startAngle += 2 * PI;
    }
    while (endAngle > 2 * PI)
    {
        endAngle -= 2 * PI;
    }
    if (endAngle < 0)
    {
        endAngle += 2 * PI;
    }

    double left, top, right, bottom;  //与轴平行时 的外接矩形
    double duRotateAngle; //当前椭圆弧由 与轴平时椭圆弧 绕圆心旋转duRotateAngle度所得
    double sweepAngle; //起始角度，椭圆弧扫过的角度

    left = duCenterX - a;
    top = duCenterY - b;
    right = duCenterX + a;
    bottom = duCenterY + b;

    duRotateAngle = 0;

    if (Dir) //顺时针
    {
        if (endAngle > startAngle)
        {
            sweepAngle = endAngle - startAngle;
        }
        else
        {
            sweepAngle = 2 * PI + endAngle - startAngle;
        }
    }
    else //逆时针
    {
        if (startAngle > endAngle)
        {
            sweepAngle = -(startAngle - endAngle);
        }
        else
        {
            sweepAngle = -(2 * PI + startAngle - endAngle);
        }
    }

    SMidShape* shape = CMidDataOpt::NewMidShape();
    shape->next = shape;
    shape->prev = shape;
    shape->nProperty = MID_SHAPE_PROPERTY_ARC; // //表示的是圆弧

    //////////////////////////////////
    shape->smallz = duRotateAngle * 180 / PI; //表示旋转的角度
    /////////////////////////////////////////////////

    SMidLine* line = CMidDataOpt::NewMidLine();
    line->prev = line;
    line->next = line;

    shape->line = line;
    ////////////////////外接矩形，和圆弧的起始角度，扫过的角度
    line->x1 = left;
    line->y1 = top;
    line->x2 = right;
    line->y2 = bottom;
    line->z1 = startAngle * 180 / PI;
    line->z2 = sweepAngle * 180 / PI;
    line->startAngle = (2 * PI - duSAngle) * 180 / PI;
    line->endAngle = (2 * PI - duEAngle) * 180 / PI;
    *ppGonShape = shape;
}

///Dir -- TRUE:顺时针, FALSE:逆时针
//void CRWDxf::DivideOneCirIntoLine(double duCenterX, double duCenterY, double duRaius,
//	double duSAngle, double duEAngle,
//	SMidShape** ppGonShape, double duMaxLen, BOOL Dir)
//{
//	double minx, miny, maxx, maxy;
//
//	//把角度化为在0~2PI之间
//	while (duSAngle > 2 * PI)
//	{
//		duSAngle -= 2 * PI;
//	}
//	if (duSAngle < 0)
//	{
//		duSAngle += 2 * PI;
//	}
//
//	while (duEAngle > 2 * PI)
//	{
//		duEAngle -= 2 * PI;
//	}
//	if (duEAngle < 0)
//	{
//		duEAngle += 2 * PI;
//	}
//
//	double duAddAngle = duEAngle - duSAngle; //变化的角度
//	while (duAddAngle < 0)
//	{
//		duAddAngle += 2 * PI;
//	}
//
//	double x, y;
//	SMidLine* pl;
//
//	int nAddDir = 1; //序号增加还是减少
//	double duCurAngle;
//	int nAngleIndex;
//
//	if (Dir) //顺时针, 序号减少
//	{
//		nAddDir = -1;
//	}
//
//	SMidLine* pLineHead = CMidDataOpt::NewMidLine();
//	pLineHead->x1 = duRaius * cos(duSAngle) + duCenterX;
//	pLineHead->y1 = duRaius * sin(duSAngle) + duCenterY;
//
//	minx = pLineHead->x1;
//	miny = pLineHead->y1;
//	maxx = minx;
//	maxy = miny;
//
//	pLineHead->x2 = duRaius * cos(duEAngle) + duCenterX;
//	pLineHead->y2 = duRaius * sin(duEAngle) + duCenterY;
//
//	x = pLineHead->x2;
//	y = pLineHead->y2;
//	if (x < minx) minx = x;
//	if (x > maxx) maxx = x;
//	if (y < miny) miny = y;
//	if (y > maxy) maxy = y;
//
//	duCurAngle = duSAngle + nAddDir * duAddAngle / 2;
//	if (duCurAngle > 2 * PI)
//	{
//		duCurAngle -= 2 * PI;
//	}
//	else if (duCurAngle < 0)
//	{
//		duCurAngle += 2 * PI;
//	}
//
//	nAngleIndex = (duCurAngle / (2 * PI)) * COUNT_PER_CIRCLE;
//	x = duRaius * cos(duSAngle + nAddDir * duAddAngle / 2) + duCenterX;
//	y = duRaius * sin(duSAngle + nAddDir * duAddAngle / 2) + duCenterY;
//	pl = CMidDataOpt::NewMidLine();
//	pl->x1 = x;
//	pl->y1 = y;
//	pl->x2 = pLineHead->x2;
//	pl->y2 = pLineHead->y2;
//	pLineHead->x2 = x;
//	pLineHead->y2 = y;
//	pLineHead->next = pl;
//	pLineHead->prev = pl;
//	pl->next = pLineHead;
//	pl->prev = pLineHead;
//
//	if (x < minx) minx = x;
//	if (x > maxx) maxx = x;
//	if (y < miny) miny = y;
//	if (y > maxy) maxy = y;
//
//
//	int i, n = 4;
//
//	double duMinAngle = 2 * PI / COUNT_PER_CIRCLE; //
//
//	duMaxLen = duMaxLen * duMaxLen;
//	double LineLen = (pl->x1 - pl->x2) * (pl->x1 - pl->x2) + (pl->y1 - pl->y2) * (pl->y1 - pl->y2);
//	while (LineLen > duMaxLen)
//	{
//
//		if (duAddAngle / n <= duMinAngle)
//		{
//			break;
//		}
//
//		SMidLine* p = pLineHead;
//		for (i = 1; i < n; i += 2)
//		{
//
//			duCurAngle = duSAngle + nAddDir * (i * duAddAngle / n);
//			if (duCurAngle > 2 * PI)
//			{
//				duCurAngle -= 2 * PI;
//			}
//			else if (duCurAngle < 0)
//			{
//				duCurAngle += 2 * PI;
//			}
//
//			nAngleIndex = (duCurAngle / (2 * PI)) * COUNT_PER_CIRCLE;
//
//			x = duRaius * CosValue(nAngleIndex) + duCenterX;
//			y = duRaius * SinValue(nAngleIndex) + duCenterY;
//
//			pl = CMidDataOpt::NewMidLine();
//			pl->x1 = x;
//			pl->y1 = y;
//			pl->x2 = p->x2;
//			pl->y2 = p->y2;
//			pl->z1 = 0;
//			pl->z2 = 0;
//
//			p->x2 = x;
//			p->y2 = y;
//
//			p->next->prev = pl;
//			pl->next = p->next;
//			pl->prev = p;
//			p->next = pl;
//
//			p = pl->next;
//
//			if (x < minx) minx = x;
//			if (x > maxx) maxx = x;
//			if (y < miny) miny = y;
//			if (y > maxy) maxy = y;
//
//		}
//
//		LineLen = (pl->x1 - pl->x2) * (pl->x1 - pl->x2) + (pl->y1 - pl->y2) * (pl->y1 - pl->y2);
//
//		n *= 2;
//	}
//
//	SMidShape* pNewShape = CMidDataOpt::NewMidShape();
//	pNewShape->nProperty = MID_SHAPE_PROPERTY_LINE;
//	pNewShape->prev = pNewShape;
//	pNewShape->next = pNewShape;
//	pNewShape->smallx = minx;
//	pNewShape->smally = miny;
//	pNewShape->bigx = maxx;
//	pNewShape->bigy = maxy;
//	pNewShape->line = pLineHead;
//	*ppGonShape = pNewShape;
//
//}

void CRWDxf::CircleLine(double stAngle, double edAngle, double precision, //角度
    double Radius, double CentX,
    double CentY, dxf_PLine* Line, BOOL Dir)//返回坐标点数
{
    double CurrentAngle;
    double temp_angle;

    if (fabs(stAngle) < 0.000000001) {
        stAngle = 0.0;
    }
    if (fabs(edAngle) < 0.000000001) {
        edAngle = 0.0;
    }

    while (edAngle > (stAngle + (2 * PI + 0.0001))) {
        edAngle -= 2 * PI;
    }

    while (edAngle < (stAngle - (2 * PI) - 0.0001)) {
        edAngle += 2 * PI;
    }

    Radius = fabs(Radius);

    if (Dir) {
        if (edAngle < 0) {
            edAngle = 2.0 * PI + edAngle;
        }
        if (stAngle < 0) { //变成顺时针
            stAngle = 2.0 * PI + stAngle;
        }

        temp_angle = 2.0 * PI - stAngle;
        stAngle = 2.0 * PI - edAngle;
        edAngle = temp_angle;

        if (edAngle <= stAngle) {
            edAngle += 2.0 * PI;
        }
    }
    else {
        if (edAngle < 0) {
            edAngle += 2 * PI;
        }
        if (stAngle < 0) {
            stAngle += 2 * PI;
        }

        if (edAngle <= stAngle) {
            edAngle += 2.0 * PI;
        }
    }

    dxf_Point* dxfpoint = new dxf_Point;

    double AngleStep = precision / Radius; //(precision/LineSize)*PI*2;     //每步弧度数
    if (AngleStep > (edAngle - stAngle) / 3) {
        AngleStep = (edAngle - stAngle) / 3;
    }

    BOOL bRealAngle = FALSE;
    if (AngleStep < (2 * PI) / COUNT_PER_CIRCLE) {
        bRealAngle = TRUE;
    }

    /*	 //下面以半径10为基本圆，大于小于都将进行一些补偿
    if(LineNowSize<60)AngleStep =AngleStep*(-0.02*LineNowSize + 2.2);
    if(LineNowSize>60)AngleStep =AngleStep*(-0.000255*LineNowSize + 1.0153);
    if(AngleStep<0.009)    AngleStep = 0.009;
    if(precision<=0.001)precision=0.001;            //mm
    */
    if (Dir) {
        CurrentAngle = edAngle;
        AngleStep = -1.0 * AngleStep;
    }
    else {
        CurrentAngle = stAngle;
    }

    dxfpoint->px = (Radius * sin(CurrentAngle + PI / 2.0) + CentX);
    dxfpoint->py = (Radius * cos(CurrentAngle + PI / 2.0) + CentY);
    dxfpoint->ph = 0;

    Line->AddPoint(dxfpoint);
    CurrentAngle += AngleStep;
    double	TmpAngle;
    int		nAngleIndex;

    while (1) {
        if (Dir && CurrentAngle <= stAngle) {
            CurrentAngle = stAngle;
            dxfpoint->px = (Radius * sin(CurrentAngle + PI / 2.0) + CentX);
            dxfpoint->py = (Radius * cos(CurrentAngle + PI / 2.0) + CentY);
            dxfpoint->ph = 0;

            Line->AddPoint(dxfpoint);
            break;
        }
        else if (!Dir && CurrentAngle >= edAngle) {
            CurrentAngle = edAngle;

            dxfpoint->px = (Radius * sin(CurrentAngle + PI / 2.0) + CentX);
            dxfpoint->py = (Radius * cos(CurrentAngle + PI / 2.0) + CentY);
            dxfpoint->ph = 0;

            Line->AddPoint(dxfpoint);
            break;
        }

        if (!bRealAngle) {
            TmpAngle = CurrentAngle + PI / 2.0;
            while (TmpAngle > 2 * PI) {
                TmpAngle -= 2 * PI;
            }
            while (TmpAngle < 0) {
                TmpAngle += 2 * PI;
            }

            nAngleIndex = (TmpAngle / (2 * PI)) * COUNT_PER_CIRCLE;

            dxfpoint->px = (Radius * SinValue(nAngleIndex) + CentX);
            dxfpoint->py = (Radius * CosValue(nAngleIndex) + CentY);
        }
        else {
            dxfpoint->px = (Radius * sin(CurrentAngle + PI / 2.0) + CentX);
            dxfpoint->py = (Radius * cos(CurrentAngle + PI / 2.0) + CentY);
        }

        dxfpoint->ph = 0;

        Line->AddPoint(dxfpoint);
        CurrentAngle += AngleStep;
    }

    dxf_Point* dp1 = &Line->dp[0];
    dxf_Point* dp2 = &Line->dp[Line->count - 1];

    double interval = sqrt((dp1->px - dp2->px) * (dp1->px - dp2->px) + (dp1->py - dp2->py) * (dp1->py - dp2->py));
    if (interval <= 0.01) {
        Line->close = 1;
    }
    delete dxfpoint;
}
void CRWDxf::EllipseLine(double stAngle, double edAngle, double precision,
    double Ratio, double Lcoorx, double Lcoory,  //长轴坐标相对中心点
    double CentX, double CentY, dxf_PLine* Line, BOOL Dir) //返回坐标点数
{
    double a = sqrt((Lcoorx) * (Lcoorx)+(Lcoory) * (Lcoory));
    double b = a * Ratio;
    double ElliAngle = 0;
    double CurrentAngle;
    double temp_angle;

    if (fabs(stAngle) < 0.000000001)
    {
        stAngle = 0.0;
    }
    if (fabs(edAngle) < 0.000000001)
    {
        edAngle = 0.0;
    }

    while (edAngle > (stAngle + (2 * PI) + 0.0001))
    {
        edAngle -= 2 * PI;
    }

    while (edAngle < (stAngle - (2 * PI) - 0.0001))
    {
        edAngle += 2 * PI;
    }

    if (Dir)//
    {
        if (edAngle < 0)
        {
            edAngle = 2.0 * PI + edAngle;
        }
        if (stAngle < 0) //变成顺时针
        {
            stAngle = 2.0 * PI + stAngle;
        }

        temp_angle = 2.0 * PI - stAngle;
        stAngle = 2.0 * PI - edAngle;
        edAngle = temp_angle;

        if (edAngle <= stAngle)
        {
            edAngle += 2.0 * PI;
        }
    }
    else
    {
        if (edAngle < 0)
        {
            edAngle += 2 * PI;
        }
        if (stAngle < 0)
        {
            stAngle += 2 * PI;
        }

        if (edAngle <= stAngle)
        {
            edAngle += 2.0 * PI;
        }
    }
    ElliAngle = atan2(Lcoory, Lcoorx);
    while (ElliAngle > 2 * PI)
    {
        ElliAngle -= 2 * PI;
    }
    while (ElliAngle < 0)
    {
        ElliAngle += 2 * PI;
    }

    dxf_Point* dxfpoint = new dxf_Point;

    double AngleStep = precision * 2 / (a + b); //(precision/LineSize)*PI*2;     //每步弧度数
    if (AngleStep > (edAngle - stAngle) / 3)
    {
        AngleStep = (edAngle - stAngle) / 3;
    }

    BOOL bRealAngle = FALSE;
    if (AngleStep < (2 * PI) / COUNT_PER_CIRCLE)
    {
        bRealAngle = TRUE;
    }
    /*
         //下面以半径10为基本圆，大于小于都将进行一些补偿
         if(LineNowSize<60)AngleStep =AngleStep*(-0.02*LineNowSize + 2.2);
         if(LineNowSize>60)AngleStep =AngleStep*(-0.000255*LineNowSize + 1.0153);
         if(AngleStep<0.01) AngleStep = 0.01;
         if(precision<=0.001)precision=0.001;            //mm
    */
    double stx, sty, usx, usy, tmpx, tmpy;
    CurrentAngle = stAngle;
    usx = a * cos(CurrentAngle);
    usy = b * sin(CurrentAngle);

    stx = usx * cos(ElliAngle) - usy * sin(ElliAngle) + CentX;
    sty = usx * sin(ElliAngle) + usy * cos(ElliAngle) + CentY;

    if (Dir)
    {
        CurrentAngle = edAngle;
        AngleStep = -1.0 * AngleStep;
    }
    else
        CurrentAngle = stAngle;

    tmpx = a * cos(CurrentAngle);
    tmpy = b * sin(CurrentAngle);

    usx = tmpx * cos(ElliAngle) - tmpy * sin(ElliAngle) + CentX;
    usy = tmpx * sin(ElliAngle) + tmpy * cos(ElliAngle) + CentY;

    dxfpoint->px = usx;
    dxfpoint->py = usy;
    dxfpoint->ph = 0;

    Line->AddPoint(dxfpoint);
    CurrentAngle += AngleStep;

    double TmpAngle;
    int nAngleIndex;

    while (1)
    {
        if (Dir && CurrentAngle <= stAngle)
        {
            CurrentAngle = stAngle;
            tmpx = a * cos(CurrentAngle);
            tmpy = b * sin(CurrentAngle);

            usx = tmpx * cos(ElliAngle) - tmpy * sin(ElliAngle) + CentX;
            usy = tmpx * sin(ElliAngle) + tmpy * cos(ElliAngle) + CentY;

            dxfpoint->px = usx;
            dxfpoint->py = usy;
            dxfpoint->ph = 0;

            Line->AddPoint(dxfpoint);
            break;
        }
        else if (!Dir && CurrentAngle >= edAngle)
        {
            CurrentAngle = edAngle;
            tmpx = a * cos(CurrentAngle);
            tmpy = b * sin(CurrentAngle);

            usx = tmpx * cos(ElliAngle) - tmpy * sin(ElliAngle) + CentX;
            usy = tmpx * sin(ElliAngle) + tmpy * cos(ElliAngle) + CentY;

            dxfpoint->px = usx;
            dxfpoint->py = usy;
            dxfpoint->ph = 0;

            Line->AddPoint(dxfpoint);
            break;
        }

        if (!bRealAngle)
        {
            TmpAngle = CurrentAngle;
            while (TmpAngle > 2 * PI)
            {
                TmpAngle -= 2 * PI;
            }
            while (TmpAngle < 0)
            {
                TmpAngle += 2 * PI;
            }

            nAngleIndex = (TmpAngle / (2 * PI)) * COUNT_PER_CIRCLE;
            tmpx = a * CosValue(nAngleIndex);
            tmpy = b * SinValue(nAngleIndex);

            nAngleIndex = (ElliAngle / (2 * PI)) * COUNT_PER_CIRCLE;
            usx = tmpx * CosValue(nAngleIndex) - tmpy * SinValue(nAngleIndex) + CentX;
            usy = tmpx * SinValue(nAngleIndex) + tmpy * CosValue(nAngleIndex) + CentY;
        }
        else
        {
            tmpx = a * cos(CurrentAngle);
            tmpy = b * sin(CurrentAngle);

            usx = tmpx * cos(ElliAngle) - tmpy * sin(ElliAngle) + CentX;
            usy = tmpx * sin(ElliAngle) + tmpy * cos(ElliAngle) + CentY;
        }

        dxfpoint->px = usx;
        dxfpoint->py = usy;
        dxfpoint->ph = 0;

        Line->AddPoint(dxfpoint);
        CurrentAngle += AngleStep;
    }

    dxf_Point* dp1 = &Line->dp[0];
    dxf_Point* dp2 = &Line->dp[Line->count - 1];

    double interval = sqrt((dp1->px - dp2->px) * (dp1->px - dp2->px) +
        (dp1->py - dp2->py) * (dp1->py - dp2->py));
    if (interval <= 0.01)
    {
        Line->close = 1;
    }
    delete dxfpoint;
}

void CRWDxf::FindGroup(SMidGroup* const CurGroup, int PenNum, SMidGroup** FindedGroup)
{
    *FindedGroup = NULL;
    SMidGroup* pGroup = CurGroup;
    if (pGroup)
    {
        do {
            if (pGroup->info.nGroupNum == PenNum)
            {
                *FindedGroup = pGroup;
                return;
            }

            pGroup = pGroup->next;
        } while (pGroup != CurGroup);
    }
}

void CRWDxf::InsertGroup(SMidGroup** inGroup, SMidGroup** insertGroup)
{
    SMidGroup* lpGroup = *inGroup;
    BOOL bInsert = FALSE;

    if (*inGroup)
    {
        do {
            if ((*insertGroup)->info.nGroupNum <= lpGroup->info.nGroupNum)
            {
                (*insertGroup)->next = lpGroup;
                (*insertGroup)->prev = lpGroup->prev;

                lpGroup->prev->next = (*insertGroup);
                lpGroup->prev = (*insertGroup);

                if (lpGroup == *inGroup)
                    *inGroup = (*insertGroup);

                bInsert = TRUE;
                break;
            }
            lpGroup = lpGroup->next;
        } while (lpGroup != (*inGroup));

        if (!bInsert)
        {
            (*insertGroup)->prev = (*inGroup)->prev;
            (*insertGroup)->next = (*inGroup);

            (*inGroup)->prev->next = (*insertGroup);
            (*inGroup)->prev = (*insertGroup);
        }
    }
}

void CRWDxf::convert(double x1, double y1, double x2, double y2, double AngleL,
    double* Centx, double* Centy, double* stAngle, double* edAngle, double* r)
{
    double dis = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
    double heigth = AngleL * dis / 2.0;

    double ang1 = CalculateAzimuth(x1, y1, x2, y2);
    double ang2 = atan(heigth / dis * 2.0) + ang1;

    if (ang2 < 0) ang2 += 2.0 * PI;
    if (ang2 > 2.0 * PI) ang2 -= 2.0 * PI;

    dis = sqrt(dis * dis / 4.0 + heigth * heigth);
    double x3 = x2 + dis * sin(ang2);
    double y3 = y2 + dis * cos(ang2);

    ArcStruct mArc;
    mArc = CalcuArc(x2, y2, x3, y3, x1, y1);
    *Centx = mArc.CenterX;
    *Centy = mArc.CenterY;
    *stAngle = mArc.BeAngle;
    *edAngle = mArc.EnAngle;
    *r = mArc.Radius;
}

void CRWDxf::LWPConvert(dxf_LWPLine* dxf_lwp, dxf_PLine* Line, double Precision)
{
    dxf_Point* dxfpoint = new dxf_Point;
    dxf_Point fpoint;
    double CentX, CentY, stAngle, edAngle, R, tmpDouble;
    Line->nColor = dxf_lwp->nColor;
    Line->close = dxf_lwp->close;
    fpoint = *dxf_lwp->dp;
    double angle = 0, temp_angle = 0;
    BOOL Dir;

    int j = 0;

    tmpDouble = 0;
    double tempx, tempy;

    for (long i = 0; i < dxf_lwp->count; i++)
    {
        tmpDouble = *(dxf_lwp->Curvature + i);
        if (i == dxf_lwp->count - 1) tmpDouble = 0.0;   //新加

        if (((long)(tmpDouble * 10e10) == 0.0))//接近0
        {
            *dxfpoint = *(dxf_lwp->dp + i);
            Line->AddPoint(dxfpoint);
        }
        else
        {
            j = i + 1;
            angle = *(dxf_lwp->Curvature + i);
            fpoint = *(dxf_lwp->dp + j);

            //下函数求出的弧全以逆时针计
            tempx = fabs(fpoint.px - (dxf_lwp->dp + i)->px);
            tempy = fabs(fpoint.py - (dxf_lwp->dp + i)->py);
            if ((tempx < 0.0001) && (tempy < 0.0001))
            {
                continue;
            }

            convert(fpoint.px, fpoint.py, (dxf_lwp->dp + i)->px, (dxf_lwp->dp + i)->py,
                angle, &CentX, &CentY, &stAngle, &edAngle, &R);

            //将角度转换为前进方向计 左为顺  右为逆--不转
            if (angle < 0)
            {
                temp_angle = 2.0 * PI - edAngle;
                edAngle = 2.0 * PI - stAngle;
                stAngle = temp_angle;
                Dir = 0;
            }
            else Dir = 1;

            //该处绘制弧与CAD角度方向无关
            CircleLine(stAngle, edAngle, Precision, //
                R, CentX, CentY, Line, Dir);//

            if (i == dxf_lwp->count - 2) break;   //新加
            //}
        }
    }

    delete dxfpoint;
}

//======================================================================================
//给圆上三点，计算圆弧参数
ArcStruct CalcuArc(double x10, double y10, double x11, double y11, double x12, double y12)
{
    ArcStruct m_Arc1Sruct;
    double  x1, y1, x2, y2, x3, y3;  //圆上三点坐标
    double  x0, y0, R;            //圆心坐标、半径
    double  xs1, ys1, xs2, ys2;    //1-2、2-3的中点坐标
    double  A1, B1, C1, A2, B2, C2;  //
    double  AA, CC;
    double  beAng = 0, enAng = 0;
    double  midAng = 0;

    m_Arc1Sruct.CenterX = -1.0e50;
    m_Arc1Sruct.CenterY = -1.0e50;
    m_Arc1Sruct.BeAngle = 0.00;
    m_Arc1Sruct.EnAngle = 2.00 * PI;
    m_Arc1Sruct.Radius = -1.00;
    x1 = x10;
    y1 = y10;
    x2 = x11;
    y2 = y11;
    x3 = x12;
    y3 = y12;

    xs1 = (x1 + x2) / 2.00;     //计算连线中点
    ys1 = (y1 + y2) / 2.00;
    xs2 = (x2 + x3) / 2.00;
    ys2 = (y2 + y3) / 2.00;

    A1 = x2 - x1;          //计算1-2连线垂线的直线方程系数
    B1 = y2 - y1;
    C1 = ys1 * (y2 - y1) + xs1 * (x2 - x1);

    A2 = x3 - x2;          //计算2-3连线垂线的直线方程系数
    B2 = y3 - y2;
    C2 = ys2 * (y3 - y2) + xs2 * (x3 - x2);

    AA = A1 * B2 - A2 * B1;       //计算圆心坐标x0的求解系数
    CC = B2 * C1 - B1 * C2;

    if (fabs(AA) > 0.00)     //有交点条件，其中0.00可设定一个极小数
    {
        x0 = CC / AA;
        CC = A2 * C1 - A1 * C2;   //计算圆心坐标y0的求解系数
        y0 = -CC / AA;
    }
    else    return  m_Arc1Sruct;    //没有交点，返回标志

    R = sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));      //半径
    if (R > 1.00E50)   return m_Arc1Sruct;

    //计算起始角
    if (x1 - x0 > 0.00)
    {
        beAng = fabs(atan((y1 - y0) / (x1 - x0)));
        if (y1 - y0 > 0.00)  beAng = 0.00 * PI + beAng;
        if (y1 - y0 < 0.00)  beAng = 2.00 * PI - beAng;
    }
    if (x1 - x0 < 0.00)
    {
        beAng = fabs(atan((y1 - y0) / (x1 - x0)));
        if (y1 - y0 > 0.00)  beAng = 1.00 * PI - beAng;
        if (y1 - y0 < 0.00)  beAng = 1.00 * PI + beAng;
    }
    //计算中间角
    if (x2 - x0 > 0.00)
    {
        midAng = fabs(atan((y2 - y0) / (x2 - x0)));
        if (y2 - y0 > 0.00)  midAng = 0.00 * PI + midAng;
        if (y2 - y0 < 0.00)  midAng = 2.00 * PI - midAng;
    }
    if (x2 - x0 < 0.00)
    {
        midAng = fabs(atan((y2 - y0) / (x2 - x0)));
        if (y2 - y0 > 0.00)  midAng = 1.00 * PI - midAng;
        if (y2 - y0 < 0.00)  midAng = 1.00 * PI + midAng;
    }
    //计算终止角
    if (x3 - x0 > 0.00)
    {
        enAng = fabs(atan((y3 - y0) / (x3 - x0)));
        if (y3 - y0 > 0.00)  enAng = 0.00 * PI + enAng;
        if (y3 - y0 < 0.00)  enAng = 2.00 * PI - enAng;
    }
    if (x3 - x0 < 0.00)
    {
        enAng = fabs(atan((y3 - y0) / (x3 - x0)));
        if (y3 - y0 > 0.00)  enAng = 1.00 * PI - enAng;
        if (y3 - y0 < 0.00)  enAng = 1.00 * PI + enAng;
    }
    //计算特殊起始角：弧度(rad)
    if (x1 - x0 == 0.00)
    {
        if (y1 - y0 > 0.00)  beAng = 0.50 * PI;
        if (y1 - y0 < 0.00)  beAng = 1.50 * PI;
    }
    if (y1 - y0 == 0.00)
    {
        if (x1 - x0 > 0.00)  beAng = 0.00 * PI;
        if (x1 - x0 < 0.00)  beAng = 1.00 * PI;
    }
    //计算特殊中间角：弧度(rad)
    if (x2 - x0 == 0.00)
    {
        if (y2 - y0 > 0.00)  midAng = 0.50 * PI;
        if (y2 - y0 < 0.00)  midAng = 1.50 * PI;
    }
    if (y2 - y0 == 0.00)
    {
        if (x2 - x0 > 0.00)  midAng = 0.00 * PI;
        if (x2 - x0 < 0.00)  midAng = 1.00 * PI;
    }

    //计算特殊终止角：弧度(rad)
    if (x3 - x0 == 0.00)
    {
        if (y3 - y0 > 0.00)  enAng = 0.50 * PI;
        if (y3 - y0 < 0.00)  enAng = 1.50 * PI;
    }
    if (y3 - y0 == 0.00)
    {
        if (x3 - x0 > 0.00)  enAng = 0.00 * PI;
        if (x3 - x0 < 0.00)  enAng = 1.00 * PI;
    }

    double tempAng = 0;
    double temp1 = 0, temp2 = 0;
    temp1 = midAng - beAng;
    temp2 = enAng - beAng;
    if (temp1 < 0) temp1 += 2.00 * PI;
    if (temp2 < 0) temp2 += 2.00 * PI;

    if (temp2 > temp1)   //表明为逆时针   2.00*
    {
        if (beAng > enAng)
        {
            beAng = beAng - 2.00 * PI;
        }
    }
    else //if ( temp > 0.00)        //表明为顺时针
    {
        if (enAng > beAng)
        {
            enAng = enAng - 2.00 * PI;
            tempAng = enAng;
            enAng = beAng;
            beAng = tempAng;
        }
        else
        {
            tempAng = enAng;
            enAng = beAng;
            beAng = tempAng;
        }
    }

    m_Arc1Sruct.CenterX = x0;
    m_Arc1Sruct.CenterY = y0;
    m_Arc1Sruct.BeAngle = beAng;
    m_Arc1Sruct.EnAngle = enAng;
    m_Arc1Sruct.Radius = R;

    return  m_Arc1Sruct;
}

/*====================分解线函数使用说明==========================================================
主调函数有两个(前两个)
1.功能：判断是否需要分解线
//入口参数: szLineName--当前线型名
//          DefLineNumber--文件中线型数  mDxf_LineDefine--线型定义数组(这两部分要线取出)
//返回参数：mType = 0--无需分解 1--简单线分解
//          mMentNumber 组成线的单元数
//          mTLineLengh 特征线的总长
//返回值:特征(描述线符号的所有单元串)描述串
CString IsSingLine(CString szLineName,int &mType,int &mMentNumber,double &mTLineLengh,int DefLineNumber,Dxf_LineDefine *mDxf_LineDefine);

步骤
1.先使用DLL的导出函数GetDxfLineTypeDefine取得线型定义表
  原型为:
  //入口参数：无
  //出口参数：本图中使用的线型数量
  //返回值：线型定义结构指针
  //========================================================
  Dxf_LineDefine *GetDxfLineTypeDefine(int &mLineDefineNumber);

2.依据某线的线型判断某线是否需要分解，需要时执行下步

3.进行线的分解
  注意：该函数应进行修改，不需再返回组(dxfGroup *),在程序中注释“在此改为驱动绘制线或点”
        的位置依需要修改即可

本功能已测试
*/
//======================================================================================
/*====================分解文字使用说明==========================================================
在执行程序的同一目录下，建立一“FONT”目录，将第三方提供的字库考入（必须在此目录内）
程序会自动识别是否需要转换，在dllusingdemo.exe(见源码)中有取文字线的实例

本功能已测试

*/
//===============================================================================================
//
//入口参数: szLineName--当前线型名
//          DefLineNumber--文件中线型数  mDxf_LineDefine--线型定义数组(这两部分要线取出)
//返回参数：mType = 0--无需分解 1--简单线分解
//          mMentNumber 组成线的单元数
//          mTLineLengh 特征线的总长
//返回值:特征(描述线符号的所有单元串)描述串

std::string CRWDxf::IsSingLine(std::string szLineName, int& mType, int& mMentNumber, double& mTLineLengh, DXF_LINE_TYPE_LIST& list)
{
    int i = 0, j = -1;
    mMentNumber = 1;
    mType = 0;
    std::string LineMent = "", tempLineMent;
    int LineCode = 0;
    std::string tempstr;
    //int DataBeging=0;

    for (i = 0; i < list.size(); i++)
    {
        //050718改动
        //list[i].szLineName.MakeUpper();
        transform(list[i].szLineName.begin(), list[i].szLineName.end(), list[i].szLineName.begin(), ::toupper);
        //szLineName.MakeUpper();
        transform(szLineName.begin(), szLineName.end(), szLineName.begin(), ::toupper);
        if (szLineName == list[i].szLineName)
        {
            mMentNumber = list[i].szLineMentNumber;
            tempLineMent = LineMent = list[i].szLineDefine;
            mTLineLengh = list[i].dLineBuildLengh;
            if (mMentNumber <= 1)
            {
                mType = 0;
                return tempLineMent;
            }
            else if (mMentNumber > 1)
            {
                do
                {
                    j = LineMent.find(',');

                    if (j != SIZE_MAX)
                    {
                        tempstr = LineMent.substr(0, j);
                        LineCode = atoi(tempstr.c_str());
                        LineMent.erase(0, j + 1);
                    }
                    if (LineCode == 74)
                    {
                        j = LineMent.find(',');

                        if (j != SIZE_MAX)
                        {
                            tempstr = LineMent.substr(0, j);
                            if (atoi(tempstr.c_str()) > 0)
                            {
                                mType = 2;
                                return tempLineMent;
                            }
                            else
                            {
                                j = LineMent.find(',');
                                if (j != SIZE_MAX)
                                    LineMent.erase(0, j + 1);
                            }
                        }
                        else if (LineMent.size() > 0)
                        {
                            tempstr = LineMent;
                            if (atoi(tempstr.c_str()) > 0)
                            {
                                mType = 2;
                                return tempLineMent;
                            }
                            else
                            {
                                LineMent = "";
                            }
                        }
                    }
                    else
                    {
                        j = LineMent.find(',');
                        if (j != SIZE_MAX)
                            LineMent.erase(0, j + 1);
                        else if (LineMent.size() > 0)
                        {
                            LineMent = "";
                        }
                    }
                } while (j != -1);

                //========================================================
            }
        }
    }
    mType = 1;
    return tempLineMent;
}
//===============================================================================================
//功能：计算新的实体组
//输入参数：PointNumber--分解前节点数  mPoint--分解前节点坐标串
//          mMentNumber 组成线的单元数
//          mTLineLengh 特征线的总长
//          mLineDefine  特征(描述线符号的所有单元串)描述串

void CRWDxf::AnalyzeLine(int PointNumber, dxf_Point* mPoint, int mMentNumber, std::string mLineDefine,
    double mTLineLengh, int LineColor, SMidGroup** ppParamGroup, double duLineRaito)
{
    double	Line_Ratio = duLineRaito;
    if (Line_Ratio <= 0) {
        Line_Ratio = 1;
    }

    mTLineLengh *= Line_Ratio;

    double* LineMec = new double[mMentNumber];  //组成线的各部分描述
    std::string	tempstr;
    int		j = -1, k = 0;
    int		LineCode = -1;
    std::string	LineMent = mLineDefine;

    do {
        j = LineMent.find(',');
        if (j != SIZE_MAX) {
            tempstr = LineMent.substr(0, j);
            LineCode = atoi(tempstr.c_str());
            LineMent.erase(0, j + 1);
        }
        if (LineCode == 49) {
            j = LineMent.find(',');
            if (j != SIZE_MAX) {
                tempstr = LineMent.substr(0, j);
                LineMec[k] = atof(tempstr.c_str()) * Line_Ratio;
                LineMent.erase(0, j + 1);
                k++;
            }
            else if (LineMent.size() > 0) {
                tempstr = LineMent;
                LineMec[k] = atof(tempstr.c_str()) * Line_Ratio;
                k++;
                LineMent = "";
            }
        }
        else {
            j = LineMent.find(',');
            if (j != SIZE_MAX)
                LineMent.erase(0, j + 1);
        }
    } while (j != -1);

    //k应等于mMentNumber
    if (k != mMentNumber) {
        //  return NULL;
    }
    //=====================================******************=================================
    //开始分解线
    double	PointLength;    //计算的当前线长度
    double	TPointLength;   //实际线长
    double	RowStampLength; //一个特征的长
    double	Radian;
    double	RowDifference;  //剩余的长度
    double	FirstLength;    //第一段实线的长度
    double	spare, temp;
    int		multip;            //完整特征数
    int		i;

    dxf_Point	tmpb, tmpe;
    bool		end;
    double		mGrapScale = 1.0;   //如果为用于雕刻，一般为1:1, 与设计图纸时比例无关

    //	dxfGroup *mdxfGroup=new dxfGroup;
    //	mdxfGroup->mGroupName="BREAKLINE";  //分解线
        // mdxfGroup->mEntity=new SDxfEntity;

         //计算实际坐标长
    TPointLength = AllPointLength(PointNumber, mPoint);

    //计算特征值的总长
    RowStampLength = RowLength(mTLineLengh, mGrapScale);
    //计算分解的部分数
    Multiple(TPointLength, RowStampLength, multip, RowDifference);

    SMidShape* tempShape = NULL;

    if (multip <= 0)   //不足一个特征长
    {
        for (i = 0; i < PointNumber - 1; i++)
        {
            SMidShape* returedShape = NULL;
            if (tempShape)
            {
                if (((tempShape->line->x1 == tempShape->line->prev->x2) &&
                    (tempShape->line->y1 == tempShape->line->prev->y2))
                    ||
                    (mPoint[i].px != tempShape->line->prev->x2)
                    ||
                    (mPoint[i].py != tempShape->line->prev->y2)
                    )
                {
                    tempShape = NULL;
                }
            }

            SaveDxfXLineToGroup(&mPoint[i], &mPoint[i + 1], LineColor,
                ppParamGroup, tempShape, &returedShape);

            tempShape = returedShape;

            //在此改为驱动绘制线
            //	  mdxfGroup->mEntity->AddLine(&nLine);*/
        }
    }
    else
    {
        FirstLength = FirstStampLength(LineMec[0], RowDifference);
        tmpb = mPoint[0]; spare = k = 0;
        for (i = 0; i < PointNumber - 1; i++)
        {
            LengthRadian(mPoint[i], mPoint[i + 1], PointLength, Radian);
            for (j = k;; j++)
            {
                end = false;
                if (spare)
                {
                    temp = spare; spare = 0.0;
                }
                else
                {
                    if (j && j % mMentNumber == 0)
                        multip--;
                    if (j == 0 || multip == 0)
                        temp = FirstLength;
                    else
                        temp = StampLength(LineMec[j % mMentNumber]);
                }

                if (temp >= 0)
                {
                    if (PointLength > temp)
                    {
                        PointLength -= temp;
                    }
                    else
                    {
                        spare = temp - PointLength;
                        temp = PointLength;
                        k = j;
                        end = true;
                    }
                    EndPoint(tmpb, temp, Radian, tmpe);
                }

                if (LineMec[j % mMentNumber] > 0)
                {
                    SMidShape* returedShape = NULL;
                    if (tempShape)
                    {
                        if (((tempShape->IsClosed()))
                            ||
                            (tmpb.px != tempShape->line->prev->x2)
                            ||
                            (tmpb.py != tempShape->line->prev->y2)
                            )
                        {
                            tempShape = NULL;
                        }
                    }

                    SaveDxfXLineToGroup(&tmpb, &tmpe, LineColor,
                        ppParamGroup, tempShape, &returedShape);

                    tempShape = returedShape;
                    /*
                    dxf_Line nLine;
                    nLine.blp.px=tmpb.px;
                    nLine.blp.py=tmpb.py;
                    nLine.blp.ph=tmpb.ph;
                    nLine.elp.px=tmpe.px;
                    nLine.elp.py=tmpe.py;
                    nLine.elp.ph=tmpe.ph;

                      //在此改为驱动绘制线
                    mdxfGroup->mEntity->AddLine(&nLine);*/
                }
                else if (LineMec[j % mMentNumber] == 0)
                {
                    dxf_Point nPoint;
                    nPoint.px = tmpe.px;
                    nPoint.py = tmpe.py;
                    nPoint.ph = tmpe.ph;

                    nPoint.nColor = LineColor;

                    //在此改为驱动绘制点
                    //  mdxfGroup->mEntity->AddPoint(&nPoint);
                    SaveDxfPointToGroup(&nPoint, ppParamGroup);
                }

                tmpb = tmpe;
                if (multip == 0) break;
                //if(temp == PointLength) break ;
                if (end) break;
            }
        }
    }

    delete[]LineMec;
    //	 return mdxfGroup;
}
//=======================================================================================
//计算线的总长

//duLineRatio - 线型比例
void CRWDxf::SaveAnalyzedLineToGroup(dxf_PLine* pLine, SMidGroup** ppParamGroup, double duLineRatio)
{
    int		mType, mMentNumber;
    double	mTLineLengh;

    std::string mLineDefine = IsSingLine(pLine->szLineTypeName,
        mType,
        mMentNumber,
        mTLineLengh,
        m_dxfLineDefList);

    if (mType != 1) {
        SaveDxfPLineToGroup(pLine->dp, pLine->count, pLine->nColor, ppParamGroup, pLine->close);
    }
    else {
        AnalyzeLine(pLine->count, pLine->dp, mMentNumber, mLineDefine, mTLineLengh, pLine->nColor, ppParamGroup, duLineRatio);
    }
}
double CRWDxf::AllPointLength(int PointNumber, dxf_Point* mPoint)
{
    int i = 0;
    double PointLength, Radian, temp = 0.0;
    for (i = 0; i < PointNumber - 1; i++)
    {
        LengthRadian(mPoint[i], mPoint[i + 1], PointLength, Radian);
        temp += PointLength;
    }
    return temp;
}
//===============================================================================================
//<<功能及用途>>：内部调用 计算线段的长度和方位角
//<<返回值>>    ：
//<<参数说明>>  ；beginpoint 开始点坐标,endpoint 结束点坐标
void CRWDxf::LengthRadian(dxf_Point beginpoint, dxf_Point endpoint, double& length, double& radian)
{
    length = radian = 0.0;
    length = sqrt((endpoint.px - beginpoint.px) * (endpoint.px - beginpoint.px) + (endpoint.py - beginpoint.py) * (endpoint.py - beginpoint.py));
    radian = CalculateAzimuth0(beginpoint.px, beginpoint.py, endpoint.px, endpoint.py);
}
//============================================================================
//<<功能及用途>>：内部调用 计算特征的长度
//<<返回值>>    ：double value 长度
//<<参数说明>>  ；lvalue 线段数组 i 求和个数
double CRWDxf::RowLength(double lvalue, double mGrapScale)
{
    if (Equal_Float(mGrapScale, 0.0)) mGrapScale = 1.0;
    return fabs(lvalue * mGrapScale);
}
//============================================================================
void CRWDxf::Multiple(double PointLength, double RowLength, int& multiple, double& difference)
{
    difference = 0.0;
    multiple = (int)(PointLength / RowLength);
    difference = PointLength - RowLength * multiple;
}
//============================================================================
//<<功能及用途>>：内部调用 计算线段结束点的坐标
//<<返回值>>    ：
//<<参数说明>>  ；beginpoint 开始点坐标,Length 线段长度,Radian角度,endpoint 结束点坐标
void CRWDxf::EndPoint(dxf_Point BeginPoint, double Length, double Radian, dxf_Point& EndPoint)
{
    EndPoint.px = BeginPoint.px + Length * sin(Radian);
    EndPoint.py = BeginPoint.py + Length * cos(Radian);
}
//============================================================================
double CRWDxf::FirstStampLength(double value, double difference)
{
    return (StampLength(value) + difference) / 2;
}
//============================================================================
double CRWDxf::StampLength(double value)
{
    return fabs(value * 1.0);
}
double CRWDxf::CalculateAzimuth0(double x1, double y1, double x2, double y2)
{
    double dx, dy, db;
    long   dxL, dyL;       //临时变量

    dx = x2 - x1;
    dy = y2 - y1;
    dxL = (long)(dx * 1000.00);     //系数1000.00表明在长度单位是m时，精确到实际坐标1mm
    dyL = (long)(dy * 1000.00);

    //零矢量方位角的处理
    if ((dxL == 0) && (dyL == 0))      //坐标差小于1mm，则返回方位角为0度
    {
        db = 0.00;  return db;
    }
    //坐标轴上特别角的处理
    else if ((dxL == 0) && (dyL > 0))      //矢量方向与y轴（大地坐标系的X轴）正方向相同，正北方向
    {
        db = 0.00;      return db;
    }
    else if ((dxL == 0) && (dyL < 0))      //矢量方向与y轴（大地坐标系的X轴）负方向相同，正南方向
    {
        db = 1.00 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL > 0))      //矢量方向与x轴（大地坐标系的Y轴）正方向相同，正东方向
    {
        db = 0.50 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL < 0))      //矢量方向与x轴（大地坐标系的Y轴）负方向相同，正西方向
    {
        db = 1.50 * PI;   return db;
    }
    else  db = fabs(atan(dy / dx));   //求出数学坐标系下角度的绝对值
    //特别角已经处理，没有分母为0.00的情况出现
//一般方位角的处理
    if ((dxL > 0) && (dyL > 0))            //第一象限：东北方向区
    {
        db = 0.50 * PI - db;  return db;
    }
    if ((dxL > 0) && (dyL < 0))            //第四象限：东南方向区
    {
        db = 0.50 * PI + db;  return db;
    }
    if ((dxL < 0) && (dyL < 0))            //第三象限：西南方向区
    {
        db = 1.50 * PI - db;  return db;
    }
    if ((dxL < 0) && (dyL > 0))            //第二象限：西北方向区
    {
        db = 1.50 * PI + db;  return db;
    }
    return db;
}
double CRWDxf::CalculateAzimuth(double x2, double y2, double x1, double y1)
{
    double dx, dy, db;
    long   dxL, dyL;       //临时变量

    dx = x2 - x1;
    dy = y2 - y1;
    dxL = (long)(dx * 1000.00);     //系数1000.00表明在长度单位是m时，精确到实际坐标1mm
    dyL = (long)(dy * 1000.00);

    //零矢量方位角的处理
    if ((dxL == 0) && (dyL == 0))      //坐标差小于1mm，则返回方位角为0度
    {
        db = 0.00;  return db;
    }
    //坐标轴上特别角的处理
    else if ((dxL == 0) && (dyL > 0))      //矢量方向与y轴（大地坐标系的X轴）正方向相同，正北方向
    {
        db = 0.00;      return db;
    }
    else if ((dxL == 0) && (dyL < 0))      //矢量方向与y轴（大地坐标系的X轴）负方向相同，正南方向
    {
        db = 1.00 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL > 0))      //矢量方向与x轴（大地坐标系的Y轴）正方向相同，正东方向
    {
        db = 0.50 * PI;   return db;
    }
    else if ((dyL == 0) && (dxL < 0))      //矢量方向与x轴（大地坐标系的Y轴）负方向相同，正西方向
    {
        db = 1.50 * PI;   return db;
    }
    else  db = fabs(atan(dy / dx));   //求出数学坐标系下角度的绝对值
    //特别角已经处理，没有分母为0.00的情况出现
//一般方位角的处理
    if ((dxL > 0) && (dyL > 0))            //第一象限：东北方向区
    {
        db = 0.50 * PI - db;  return db;
    }
    if ((dxL > 0) && (dyL < 0))            //第四象限：东南方向区
    {
        db = 0.50 * PI + db;  return db;
    }
    if ((dxL < 0) && (dyL < 0))            //第三象限：西南方向区
    {
        db = 1.50 * PI - db;  return db;
    }
    if ((dxL < 0) && (dyL > 0))            //第二象限：西北方向区
    {
        db = 1.50 * PI + db;  return db;
    }
    return db;
}

BOOL IsTextUTF8(char* str, ULONGLONG length) {
    int		i;
    DWORD	nBytes = 0;//UFT8可用1-6个字节编码,ASCII用一个字节
    UCHAR	chr;
    BOOL	bAllAscii = TRUE; //如果全部都是ASCII, 说明不是UTF-8
    for (i = 0; i < length; i++) {
        chr = *(str + i);
        if ((chr & 0x80) != 0) // 判断是否ASCII编码,如果不是,说明有可能是UTF-8,ASCII用7位编码,但用一个字节存,最高位标记为0,o0xxxxxxx
            bAllAscii = FALSE;
        if (nBytes == 0) //如果不是ASCII码,应该是多字节符,计算字节数
        {
            if (chr >= 0x80) {
                if (chr >= 0xFC && chr <= 0xFD)
                    nBytes = 6;
                else if (chr >= 0xF8)
                    nBytes = 5;
                else if (chr >= 0xF0)
                    nBytes = 4;
                else if (chr >= 0xE0)
                    nBytes = 3;
                else if (chr >= 0xC0)
                    nBytes = 2;
                else {
                    return FALSE;
                }
                nBytes--;
            }
        }
        else //多字节符的非首字节,应为 10xxxxxx
        {
            if ((chr & 0xC0) != 0x80) {
                return FALSE;
            }
            nBytes--;
        }
    }
    if (nBytes > 0) //违返规则
    {
        return FALSE;
    }
    if (bAllAscii) //如果全部都是ASCII, 说明不是UTF-8
    {
        return FALSE;
    }
    return TRUE;
}
