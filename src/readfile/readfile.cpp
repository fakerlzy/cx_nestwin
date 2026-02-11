#include "readfile.h"
#include "dxfBase.h"
#include <fstream>
#include <iostream>
#include <mutex>
#include <strsafe.h>
#include <filesystem>
#include <execution>
#include <cmath>
#include <algorithm>
#include <set>
#include <map>
#include "dl_dxf.h"
#include "dl_creationadapter.h"
#include "smoothing.hpp"
#include "IDataOutput.h"
#define VERSION_STR "0001"
#ifdef QT_VERSION
void GdiplusStartup(void*, void*, void*) {}
void GdiplusShutdown(ULONG_PTR) {}
#endif

// 引入增强的glog日志系统
#include "enhanced_logging.h"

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

enum class EdgeHandleMethod
{
    TO_DETERMINE,
    TO_REMOVE,
    TO_SMOOTH,
    TO_KEEP
};

bool samePoint(FILE_OUTPUT::Point p1, FILE_OUTPUT::Point p2)
{
    double x1 = p1.x;
    double y1 = p1.y;
    double x2 = p2.x;
    double y2 = p2.y;

    if (Equal_Float(x1, x2) && Equal_Float(y1, y2))
    {
        return true;
    }

    return false;
}

INNER::Section ptsToSection(FILE_OUTPUT::Point p1, FILE_OUTPUT::Point p2)
{
    INNER::Section sec;
    sec.pathType = INNER::PathType::LINE;
    sec.start = p1;
    sec.end = p2;
    //sec.center = fit.center;

    return sec;
}

INNER::Section lineArcToSection(const FitLineArc& fit)
{
    INNER::Section sec;
    sec.pathType = (INNER::PathType)fit.pathType;
    sec.start = fit.start;
    sec.end = fit.end;
    sec.center = fit.center;

    return sec;
}

std::deque<INNER::Section> lineArcsToSections(const std::vector<FitLineArc>& lineArcs)
{
    std::deque<INNER::Section> sections;

    for (const auto& fit : lineArcs)
    {
        INNER::Section sec = lineArcToSection(fit);
        sections.push_back(sec);
    }

    return sections;
}

// 计算叉积
static double crossProduct(FILE_OUTPUT::Point p1, FILE_OUTPUT::Point  p2)
{
    auto result = p1.x * p2.y - p2.x * p1.y;
    return result;
}

bool isColinear(FILE_OUTPUT::Point p1, FILE_OUTPUT::Point p2, FILE_OUTPUT::Point p3)
{
    double tol = 1e-5;
    FILE_OUTPUT::Point vec1{ p2.x - p1.x, p2.y - p1.y };
    FILE_OUTPUT::Point vec2{ p3.x - p2.x, p3.y - p2.y };

    double val = crossProduct(vec1, vec2);
    return abs(val) < tol;
}

static FILE_OUTPUT::Point normalize(const FILE_OUTPUT::Point vector)
{
    double deltaX = vector.x;
    double deltaY = vector.y;
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return FILE_OUTPUT::Point{ vector.x / len, vector.y / len };
}

static FILE_OUTPUT::Point scale(const FILE_OUTPUT::Point vector, double s)
{
    return FILE_OUTPUT::Point{ vector.x * s, vector.y * s };
}

// 计算两点相对于x轴的夹角
double calcPtToPtAngle(const FILE_OUTPUT::Point& p1, const FILE_OUTPUT::Point& p2)
{
    double tol = 1e-6;
    double deltaX = p1.x - p2.x;
    double deltaY = p1.y - p2.y;

    // vertical seg
    if (abs(deltaX) < tol)
    {
        if (deltaY < 0)
        {
            return M_PI * 3 / 2;
        }
        else
        {
            return M_PI / 2;
        }
    }

    // horizontal seg
    if (abs(deltaY) < tol)
    {
        if (deltaX < 0)
        {
            return M_PI ;
        }
        else
        {
            return 0;
        }
    }

    FILE_OUTPUT::Point vec{ deltaX, deltaY };
    double rad = abs(atan((double)(vec.y) / vec.x));

    if (deltaX >= 0 && deltaY >= 0)
    {
        return rad;
    }

    if (deltaY >= 0)
    {
        if (deltaX <= 0)
        {
            return M_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX <= tol)
        {
            return M_PI + rad;
        }
        else if (deltaX > 0)
        {
            return 2 * M_PI - rad;
        }
    }

    return rad;
}

static bool retreat(const FILE_OUTPUT::Point p1, const FILE_OUTPUT::Point p2, double dist,
    FILE_OUTPUT::Point& newP1, FILE_OUTPUT::Point& newP2)
{
    FILE_OUTPUT::Point p1Top2Vec{ p2.x - p1.x, p2.y - p1.y };

    FILE_OUTPUT::Point norm1 = normalize(p1Top2Vec);
    FILE_OUTPUT::Point norm2{ -norm1.x, -norm1.y };

    double deltaX = abs(p1.x - p2.x);
    double deltaY = abs(p1.y - p2.y);
    double len = sqrt(deltaX * deltaX + deltaY * deltaY);

    FILE_OUTPUT::Point scaledVec1 = scale(norm1, len - dist);
    FILE_OUTPUT::Point scaledVec2 = scale(norm2, len - dist);

    newP1.x = p2.x + scaledVec2.x;
    newP1.y = p2.y + scaledVec2.y;

    newP2.x = p1.x + scaledVec1.x;
    newP2.y = p1.y + scaledVec1.y;

    return true;
}

static bool isShortSeg(const FILE_OUTPUT::Point& p1, const FILE_OUTPUT::Point& p2, double minLen)
{
    double minShadowLen = minLen * 0.7071; // it is sqrt of 2.

    double deltaX = p2.x - p1.x;
    double deltaY = p2.y - p1.y;

    //if (abs(deltaX) < minShadowLen && abs(deltaY) < minShadowLen)
    //{
    //	return true;
    //}

    double realLen = sqrt(deltaX * deltaX + deltaY * deltaY);
    return realLen < minLen;
}

static void findShortSegs(const std::vector<FitLineArc>& lineArcs, double minLen, std::vector<bool>& shortFlags)
{
    //auto visitor = [&](const FitLineArc& line) {};
    //std::for_each(std::execution::par_unseq, lineArcs.begin(), lineArcs.end(), visitor);

    for (int i = 0; i < lineArcs.size(); i++)
    {
        auto& edge = lineArcs[i];
        bool bShort = isShortSeg(edge.start, edge.end, minLen);

        shortFlags.push_back(bShort);
    }
}

static void findSharpSegs(const std::vector<FitLineArc>& lineArcs, const std::vector<bool>& shortFlags, double minSmoothAngle, std::vector<bool>& sharpFlags)
{
    if (lineArcs.size() != shortFlags.size())
    {
        return;
    }

    int s = shortFlags.size();
    sharpFlags.assign(s, false);

    for (int i = 0; i < s; i++)
    {
        //if (!shortFlags[i])
        //{
        //	continue;
        //}

        auto& edge = lineArcs[i];

        //if (i < s - 1 && shortFlags[i + 1])
        if (i < s - 1)
        {
            double angle1 = calcPtToPtAngle(edge.start, edge.end );

            auto& nextEdge = lineArcs[i + 1];
            double angle2 = calcPtToPtAngle(nextEdge.end, edge.end);
            double span1 = abs(angle1 - angle2) / M_PI * 180;
            double span2 = 360 - span1;
            double span = span1 < span2 ? span1 : span2;

            if (span < minSmoothAngle)
            {
                sharpFlags[i] = true;
                continue;
            }
        }
    }

    return;
}

static std::vector<FitLineArc> filterShortSharpSegs(const std::vector<FitLineArc>& lineArcs, double minLen, double minSmoothAngle)
{
    std::vector<FitLineArc> results;

    std::vector<bool> shortFlags;
    findShortSegs(lineArcs, minLen, shortFlags);

    // whether this seg forms a sharpt corner with next seg.
    std::vector<bool> sharpFlags;
    findSharpSegs(lineArcs, shortFlags, minSmoothAngle, sharpFlags);

    for (int i = 0; i < sharpFlags.size(); i++)
    {
        if (shortFlags[i] && sharpFlags[i])
        {
            continue;
        }

        results.push_back(lineArcs[i]);
    }

    return results;
}

static std::vector<EdgeHandleMethod> calcHandleFlags(const std::vector<FitLineArc>& lineArcs, double minLen, double minSmoothAngle)
{
    // -1 : to smooth; 0 : to remove; 1 : to keep
    std::vector<EdgeHandleMethod> handleFlags;

    if (lineArcs.size() == 1)
    {
        handleFlags.push_back(EdgeHandleMethod::TO_KEEP);
        return handleFlags;
    }

    std::vector<bool> shortFlags;
    findShortSegs(lineArcs, minLen, shortFlags);

    std::vector<bool> sharpFlags;
    findSharpSegs(lineArcs, shortFlags, minSmoothAngle, sharpFlags);

    int s = lineArcs.size();

    //std::vector<FitLineArc> lineArcGroup;
    for (int i = 0; i < s - 1; i++)
    {
        bool bCurrentShort = shortFlags[i];
        bool bNextShort = shortFlags[i + 1];
        bool bNextAngleSharp = sharpFlags[i];

        if (bCurrentShort && bNextShort && bNextAngleSharp)
        {
            handleFlags.push_back(EdgeHandleMethod::TO_REMOVE);
            handleFlags.push_back(EdgeHandleMethod::TO_REMOVE);
            i++;

            continue;
        }

        if ((!bCurrentShort || !bNextShort) && bNextAngleSharp)
        {
            handleFlags.push_back(EdgeHandleMethod::TO_KEEP);
            continue;
        }

        handleFlags.push_back(EdgeHandleMethod::TO_SMOOTH);
    }

    if (handleFlags.size() < s && handleFlags.size() > 0)
    {
        handleFlags.push_back(handleFlags.back());
    }

    return handleFlags;
}

std::vector<FILE_OUTPUT::Point> filterColinearPts(std::vector<FILE_OUTPUT::Point>& points)
{
    std::vector<FILE_OUTPUT::Point> validPts;
    int s = points.size();
    std::vector<bool> flags(s, false);

    for (int i = 0; i < s; i++)
    {
        auto p1 = points[i];
        if (true == flags[i])
        {
            continue;
        }

        for (int j = i + 2; j < s; j++)
        {
            if (true == flags[j - 1])
            {
                continue;
            }
            auto p2 = points[j - 1];
            auto p3 = points[j];

            if (isColinear(p1, p2, p3))
            {
                flags[j - 1] = true;
            }
        }
    }

    for (int i = 0; i < s; i++)
    {
        if (flags[i])
        {
            continue;
        }

        validPts.push_back(points[i]);
    }

    return validPts;
}

FILE_OUTPUT::Point getSubPt(FILE_OUTPUT::Point& p1, FILE_OUTPUT::Point& p2, double factor)
{
    double deltaX = p2.x - p1.x;
    double deltaY = p2.y - p1.y;

    FILE_OUTPUT::Point subPt{ p1.x + deltaX * factor, p1.y + deltaY * factor };
    return subPt;
}

std::vector<FILE_OUTPUT::Point> cornerCuttingStep(const std::vector<FILE_OUTPUT::Point>& pi)
{
    std::vector<FILE_OUTPUT::Point> result;

    for (int i = 0; i < pi.size() - 1; i++) {
        double x1 = pi[i].x;
        double y1 = pi[i].y;
        double x2 = pi[i + 1].x;
        double y2 = pi[i + 1].y;

        double factor1 = 0.75;
        double factor2 = 0.25;

        FILE_OUTPUT::Point p1{ x1 * factor1 + x2 * factor2,  y1 * factor1 + y2 * factor2 };
        FILE_OUTPUT::Point p2{ x1 * factor2 + x2 * factor1,  y1 * factor2 + y2 * factor1 };

        //result.push_back(pi[i] * 0.75 + pi[i + 1] * 0.25);
        //result.push_back(pi[i] * 0.25 + pi[i + 1] * 0.75);
        result.push_back(p1);
        result.push_back(p2);
    }

    return result;
}

std::vector<FILE_OUTPUT::Point> cornerCutting(const std::vector<FILE_OUTPUT::Point>& pi, int iterations) {
    if (iterations == 0) return pi;

    std::vector<FILE_OUTPUT::Point> result;
    if (pi.size() < 3)
    {
        result = pi;
    }
    else
    {
        result = cornerCuttingStep(pi);
    }
    result.insert(result.begin(), pi[0]);
    result.push_back(pi[pi.size() - 1]);

    return cornerCutting(result, iterations - 1);
}

std::vector<std::tuple<double, double>> pointsToTuples(const std::vector<FILE_OUTPUT::Point>& points)
{
    std::vector<std::tuple<double, double>> linestring;
    for (auto& pt : points)
    {
        linestring.push_back({ pt.x, pt.y });
    }

    return linestring;
}

std::vector<FILE_OUTPUT::Point> tuplesToPoints(std::vector<std::tuple<double, double>>& tuples)
{
    std::vector<FILE_OUTPUT::Point> points;
    for (auto tuple : tuples)
    {
        double x = std::get<0>(tuple);
        double y = std::get<1>(tuple);
        points.push_back({ x, y });
    }

    return points;
}

std::vector<FitLineArc> pointsToSegs(std::vector<FILE_OUTPUT::Point>& points)
{
    std::vector<FitLineArc> sections;
    if (points.size() == 0)
    {
        return sections;
    }

    for (int i = 0; i < points.size() - 1; i++)
    {
        FitLineArc sec;

        sec.pathType = FIT_LNE;
        sec.start.x = points[i].x;
        sec.start.y = points[i].y;
        sec.end.x = points[i + 1].x;
        sec.end.y = points[i + 1].y;
        //sec.center = fit.center;
        sections.push_back(sec);
    }

    return sections;
}

void printSysError(const std::wstring& wstr)
{
    wchar_t* lpszFunction = new wchar_t[wstr.size() + 1];
    for (size_t i = 0; i < wstr.size(); i++)
    {
        lpszFunction[i] = wstr[i];
    }
    lpszFunction[wstr.size()] = 0;

    LPVOID lpMsgBuf;
    LPVOID lpDisplayBuf;
    DWORD dw = GetLastError();

    FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        dw,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&lpMsgBuf,
        0, NULL);

    lpDisplayBuf = (LPVOID)LocalAlloc(LMEM_ZEROINIT,
        (lstrlen((LPCTSTR)lpMsgBuf) + lstrlen((LPCTSTR)lpszFunction) + 100) * sizeof(TCHAR));
    StringCchPrintfW((STRSAFE_LPWSTR)lpDisplayBuf,
        LocalSize(lpDisplayBuf) / sizeof(TCHAR),
        /*TEXT("%s (id:%d) %s"),*/
        (STRSAFE_LPCWSTR)TEXT("%s"),
        lpszFunction, dw, lpMsgBuf);
    MessageBox(NULL, (LPCTSTR)lpDisplayBuf, TEXT("错误"), MB_OK);

    LocalFree(lpMsgBuf);
    LocalFree(lpDisplayBuf);
    //ExitProcess(dw);
    delete[] lpszFunction;
}
std::wstring g_sysErrStr;
void printErrorThread()
{
    printSysError(g_sysErrStr);
}

class Buffer
{
public:
    Buffer() {}
    Buffer(char* __addr, size_t __size) :
        addr(__addr), size(__size) {}
    Buffer(size_t __size) :size(__size) { if (__size) addr = new char[size]; }
    Buffer& operator=(const Buffer& __rgt) {
        destroy();
        addr = __rgt.addr;
        size = __rgt.size;
        return *this;
    }
    Buffer& operator=(Buffer& __rgt) {
        destroy();
        addr = __rgt.addr;
        size = __rgt.size;
        __rgt.addr = nullptr;
        __rgt.size = 0;
        return *this;
    }
    Buffer& operator+=(Buffer& __rgt) {
        if (addr != nullptr) {
            char* buffer = new char[size];
            memcpy(buffer, addr, size);
            delete[]addr;
            addr = new char[size + __rgt.size];
            memcpy(addr, buffer, size);
            delete[]buffer;
            if (__rgt.addr) memcpy(addr + size, __rgt.addr, __rgt.size);
            size += __rgt.size;
            __rgt.destroy();
        }
        else {
            addr = __rgt.addr;
            size = __rgt.size;
            __rgt.addr = nullptr;
            __rgt.size = 0;
        }
        return *this;
    }
    Buffer cut(size_t __start, size_t __length) {
        if (__length == 0) return Buffer();
        if (__start >= size) return Buffer();
        if (__start + __length > size) __length = size - __start;
        Buffer buffer(__length);
        memcpy(buffer.addr, addr + __start, __length);
        return buffer;
    }
    void destroy() { if (addr) delete[]addr; addr = nullptr; size = 0; }
    char* addr = nullptr;
    size_t size = 0;
};

Buffer readBinaryFile(const std::wstring& __fileName, size_t __readSize = 0)
{
    std::ifstream file(__fileName, std::ios::in | std::ios::binary | std::ios::ate);
    if (!file.is_open()) return Buffer();
    size_t fileSize = file.tellg();
	if (__readSize > fileSize)
	{
        __readSize = fileSize;
	}
    size_t size = 0;
    if (__readSize != 0) size = __readSize;
    else size = fileSize;
    char* addr = nullptr;
    if (size != 0)
    {
        addr = new char[size];
        file.seekg(0, std::ios::beg);
        file.read(addr, size);
    }
    file.close();
    return Buffer(addr, size);
}

void writeBinaryFile(const std::wstring& __fileName, Buffer __buffer)
{
    std::ofstream file(__fileName, std::ios::out | std::ios::binary);
    file.write(__buffer.addr, __buffer.size);
    file.close();
}

bool doubleEqualTo(double __val, double __ref)
{
    if (__val <= (__ref + TOL) && __val >= (__ref - TOL))
    {
        return true;
    }
    return false;
}

bool isDirExists(const std::wstring& __dirName)
{
    std::string stdStr = ws2s(__dirName);
    auto cStr = stdStr.c_str();

#ifdef UNICODE
    LPCWSTR lpctStr = (LPCWSTR)__dirName.c_str();
#else
    LPCSTR lpctStr = (LPCSTR)cStr;
#endif

    DWORD ftyp = GetFileAttributes(lpctStr);
    if (ftyp == INVALID_FILE_ATTRIBUTES) return false;
    return true;
}

std::string doubleToString(double __val, uint8_t __digit = 6, bool standard = false)
{
    double val = __val;
    uint8_t digit = __digit;
    if (digit < 1) digit = 1;
    if (val < 0.000001 && val > -0.000001)
    {
        val = 0.0;
    }
    double interger = (int64_t)val;
    if (std::abs(val - interger) < 0.01)
    {
        val = interger;
    }

    std::string raw = std::to_string(val);
    auto idx = raw.find('.');
    uint8_t lastDigit = 0;
    if (idx != SIZE_MAX && raw.size() - idx > digit + 1)
    {
        lastDigit = std::stoi(raw.substr(idx + digit + 1, 1));
        raw.erase(idx + digit + 1, raw.size() - (idx + digit + 1));

        if (lastDigit >= 5)
        {
            uint8_t addIdx = idx + digit;
            uint8_t addDigit = 0;
            while (true)
            {
                if (raw[addIdx] == '.')
                {
                    --addIdx;
                    continue;
                }
                addDigit = std::stoi(raw.substr(addIdx, 1));
                addDigit += 1;
                if (addDigit > 9) addDigit = 0;
                raw.replace(addIdx, 1, std::to_string(addDigit));
                if (addDigit != 0) break;
                --addIdx;
                if (addIdx == 0xff || raw[addIdx] == '-')
                {
                    if (addIdx == 0xff) raw.insert(raw.begin(), '1');
                    else raw.insert(raw.begin() + 1, '1');
                    break;
                }
            }
        }
    }

    std::string ret;
    bool start = false;
    for (auto iter = raw.rbegin(); iter != raw.rend(); ++iter)
    {
        if (!start && *iter == '0') continue;
        start = true;
        ret.insert(ret.begin(), *iter);
    }
    if (*ret.rbegin() == '.')
    {
        ret.pop_back();
    }

    if (standard)
    {
        auto idx = ret.find(".");
        if (idx == SIZE_MAX)
        {
            ret.push_back('.');
            for (size_t i = 0; i < digit; i++)
            {
                ret.push_back('0');
            }
        }
        else
        {
            auto size = digit - (ret.size() - (idx + 1));
            for (size_t i = 0; i < size; i++)
            {
                ret.push_back('0');
            }
        }
    }

    return ret;
}

std::string convert(const wchar_t* __wstr)
{
    std::string str;
    _bstr_t wstr = __wstr;
    const char* cstr = wstr;
    str.append(cstr);
    return str;
}

std::wstring convert(const char* __str)
{
    std::wstring wstr;
    _bstr_t str = __str;
    const wchar_t* cstr = str.GetBSTR();
    wstr.append(cstr);
    return wstr;
}

COLORREF GetPenNumColor(int PenNum)
{
    int Rgb[255][3] = {
        255,0,0 ,
        255,255,0,
        0,255,0 ,
        0,255,255 ,
        0,0,255 ,
        255,0,255  ,
        255,255,255 ,
        128,128,128 ,
        192,192,192,
        255,0,0 ,
        255,120,112  ,
        192,0,0  ,
        207,103,96  ,
        144,0,0   ,
        144,72,79  ,
        127,0,0 ,
        112,56,48,
        79,0,0 ,
        79,39,32 ,
        255,56,0  ,
        255,159,127  ,
        192,48,0  ,
        207,127,96  ,
        144,32,0  ,
        144,88,64 ,
        112,24,0  ,
        127,72,63  ,
        79,16,0  ,
        64,40,31   ,
        255,127,0   ,
        255,191,127 ,
        207,103,0  ,
        192,151,96  ,
        159,72,0   ,
        144,112,79 ,
        127,63,0  ,
        127,95,63  ,
        64,32,0   ,
        64,55,31 ,
        255,191,0  ,
        255,216,127  ,
        207,152,0   ,
        192,175,96   ,
        144,112,0   ,
        144,128,64  ,
        112,88,0   ,
        127,111,63   ,
        64,55,0   ,
        64,63,31  ,
        255,255,0   ,
        255,255,112  ,
        207,200,0  ,
        192,200,96   ,
        144,151,0  ,
        144,151,64   ,
        144,152,0  ,
        127,120,63   ,
        79,72,0   ,
        79,72,32  ,
        191,255,0  ,
        208,255,112   ,
        144,200,0   ,
        176,200,96   ,
        111,151,0   ,
        128,151,79   ,
        95,127,0   ,
        111,127,63   ,
        48,72,0   ,
        63,72,31   ,
        127,255,0  ,
        191,255,127   ,
        95,200,0   ,
        159,200,96   ,
        64,151,0   ,
        111,151,64   ,
        63,120,0   ,
        95,127,63   ,
        31,72,0   ,
        48,72,32   ,
        63,255,0   ,
        159,255,127   ,
        47,200,0   ,
        127,200,96   ,
        31,151,0   ,
        80,151,64   ,
        31,127,0   ,
        79,127,63   ,
        15,72,0   ,
        47,72,32   ,
        0,255,0   ,
        127,255,127   ,
        0,200,0   ,
        95,200,95   ,
        0,151,0   ,
        79,151,79   ,
        0,127,0   ,
        63,127,63   ,
        0,72,0   ,
        32,72,32   ,
        0,255,63   ,
        127,255,159   ,
        0,200,47   ,
        95,200,112   ,
        0,151,32   ,
        64,151,95   ,
        0,120,31   ,
        63,127,79   ,
        0,72,15   ,
        32,72,47   ,
        0,255,127   ,
        127,255,191   ,
        0,200,96   ,
        95,200,144   ,
        0,151,64   ,
        79,151,111   ,
        0,127,63   ,
        63,127,95   ,
        0,72,32   ,
        31,72,48   ,
        0,255,191   ,
        127,255,223   ,
        0,200,144   ,
        95,200,175   ,
        0,151,111   ,
        79,151,128   ,
        0,120,95   ,
        63,127,111   ,
        0,72,48   ,
        32,72,63   ,
        0,255,255   ,
        127,255,255   ,
        0,200,207   ,
        96,200,207   ,
        0,151,144   ,
        64,151,144   ,
        0,127,127   ,
        63,127,127   ,
        0,72,79   ,
        32,72,79   ,
        0,191,255   ,
        127,223,255   ,
        0,152,207   ,
        96,176,207   ,
        0,111,144   ,
        64,128,144   ,
        0,95,127   ,
        63,111,127   ,
        0,55,64   ,
        31,63,64   ,
        0,127,255   ,
        112,184,255   ,
        0,96,192   ,
        96,151,207   ,
        0,72,159   ,
        79,112,144   ,
        0,63,127   ,
        63,95,127   ,
        0,39,79   ,
        32,56,79   ,
        0,63,255   ,
        127,159,255   ,
        0,48,207   ,
        96,127,207   ,
        0,39,159   ,
        64,95,144   ,
        0,24,127   ,
        63,79,127   ,
        0,15,64   ,
        32,47,79   ,
        0,0,255   ,
        127,127,255   ,
        0,0,207   ,
        95,96,192   ,
        0,0,144   ,
        79,72,159   ,
        0,0,127   ,
        63,63,127   ,
        0,0,64   ,
        32,39,79   ,
        63,0,255   ,
        159,127,255   ,
        47,0,192   ,
        127,103,207   ,
        32,0,144   ,
        80,72,144   ,
        31,0,127   ,
        79,63,127   ,
        15,0,79   ,
        47,39,79   ,
        127,0,255   ,
        191,127,255   ,
        96,0,207   ,
        144,103,207   ,
        79,0,144   ,
        111,72,144   ,
        63,0,127   ,
        95,63,127   ,
        31,0,64   ,
        48,39,79   ,
        191,0,255   ,
        223,127,255   ,
        144,0,207   ,
        175,96,192   ,
        111,0,144   ,
        128,72,159   ,
        95,0,127   ,
        96,56,112   ,
        48,0,64   ,
        64,39,79   ,
        255,0,255   ,
        255,127,255   ,
        192,0,192   ,
        192,96,192   ,
        144,0,144   ,
        144,72,144   ,
        127,0,127   ,
        127,63,127   ,
        79,0,79   ,
        64,32,64   ,
        255,0,191   ,
        255,127,223   ,
        192,0,144   ,
        192,96,175   ,
        144,0,111   ,
        144,72,128   ,
        127,0,95   ,
        127,56,111   ,
        64,0,48   ,
        79,39,63   ,
        255,0,127   ,
        255,127,191   ,
        192,0,95   ,
        192,96,144   ,
        159,0,79   ,
        144,72,111   ,
        127,0,63   ,
        127,63,95   ,
        64,0,31   ,
        64,32,48   ,
        255,0,63   ,
        255,127,159   ,
        207,0,48   ,
        207,103,127   ,
        144,0,32   ,
        144,72,95   ,
        127,0,31   ,
        127,63,79   ,
        79,0,15   ,
        64,32,47   ,
        47,47,47   ,
        80,88,80   ,
        128,128,128   ,
        175,175,175   ,
        208,215,208   ,
        255,255,255 };

    if (PenNum < 1) PenNum = 1;
    if (PenNum > 255) PenNum = 255;
    auto r = Rgb[PenNum - 1][0];
    auto g = Rgb[PenNum - 1][1];
    auto b = Rgb[PenNum - 1][2];
    COLORREF CorValue = RGB(Rgb[PenNum - 1][0], Rgb[PenNum - 1][1], Rgb[PenNum - 1][2]);
    return CorValue;
}

//数据转换整理为输出数据
void TrDxfToOutData(CDxfBase* pDxfR14Trim)
{
    LOG_INFO("DefLayerNumber: " << (pDxfR14Trim ? pDxfR14Trim->DefLayerNumber : 0));
    
    if (!pDxfR14Trim) {
        LOG_ERROR("pDxfR14Trim is null");
        return;
    }
    
    if (pDxfR14Trim->DefLayerNumber <= 0) {
        LOG_WARNING("DefLayerNumber is " << pDxfR14Trim->DefLayerNumber);
        return;
    }
    
    int i;
    //转换各种类型数据
    //定义输出层数组

    pDxfR14Trim->mDxfLayerDataOut = new SDxfLayerDataOut[pDxfR14Trim->DefLayerNumber];
    pDxfR14Trim->EntitesNumber = new int[pDxfR14Trim->DefLayerNumber];
    //在转换过程中，连续线型放在原位置，其他线型则放在组中
    //大字体转换后单独放在字线中
    //填充层数组的固定变量


    for (i = 0; i < pDxfR14Trim->DefLayerNumber; i++)
    {
        pDxfR14Trim->mDxfLayerDataOut[i].mLayerName = pDxfR14Trim->GetLayerName(i);      //???? (??????)
        pDxfR14Trim->mDxfLayerDataOut[i].LayerColor = pDxfR14Trim->GetLayerColor(i);     //?????
        pDxfR14Trim->mDxfLayerDataOut[i].IsOpen = pDxfR14Trim->GetLayerOpenClose(i);     //?????????????
        pDxfR14Trim->mDxfLayerDataOut[i].LineName = pDxfR14Trim->GetLayerLineType(i);    //????????
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity = 0;

        //输出实体个数统计
        pDxfR14Trim->EntitesNumber[i] = 0;

    }
    //统计各层实体数，定义层实体管理数组
    for (i = 0; i < pDxfR14Trim->DefLayerNumber; i++)
    {
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Point.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Line.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_XLine.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_MLine.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_PLine.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_LWPLine.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_SPLine.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Arc.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Circle.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Ellipse.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Rect.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Text.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_MText.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Insert.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Hatch.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Dimension.size();
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity += pDxfR14Trim->mDxf_LayerData[i].sdxf_Helix.size();
        //增加实体时应继续添加
        int ki;
        ki = pDxfR14Trim->mDxfLayerDataOut[i].nEntity;
        //if(ki==0) ki=1;
        if (ki > 0)
        {
            pDxfR14Trim->mDxfLayerDataOut[i].pEntity = new SDxfLayerDataMgr[ki];

            pDxfR14Trim->mDxfLayerDataOut[i].pEntity->nLayerNum = i;
            pDxfR14Trim->mDxfLayerDataOut[i].pEntity->bIsClose = 0;
            pDxfR14Trim->mDxfLayerDataOut[i].pEntity->nEntityType = 0;
        }
    }

    //各种实体依据图层顺序进行转换
    pDxfR14Trim->TrDxfPoint();
    pDxfR14Trim->TrDxfLine();
    pDxfR14Trim->TrDxfXLine();
    pDxfR14Trim->TrDxfMLine();
    pDxfR14Trim->TrDxfPLine();
    pDxfR14Trim->TrDxfLWPLine();
    pDxfR14Trim->TrDxfSPline();
    pDxfR14Trim->TrDxfArc();

    pDxfR14Trim->TrDxfCircle();
    pDxfR14Trim->TrDxfEllipse();

    pDxfR14Trim->TrDxfRect();
    pDxfR14Trim->TrDxfText();
    pDxfR14Trim->TrDxfMText();
    pDxfR14Trim->TrDxfInsert();
    pDxfR14Trim->TrDxfHatch();
    pDxfR14Trim->TrDxfDimension();
    pDxfR14Trim->TrDxfHelix();

    //增加实体时应继续添加
    //...

}

//功能：读取DXF文件
bool ReadDxfFile(CDxfBase& dxfTrim, const std::wstring& Dxf_Filename)
{
    char*	szBuffer = nullptr;
    ULONG	nBufferSize = 0;
    ULONG	nDataPos = 0;

    //读取文件到内存
    std::ifstream file(Dxf_Filename, std::ios::in | std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open DXF file: " << QString::fromStdWString(Dxf_Filename).toStdString());
        return false;
    }

    nBufferSize = file.tellg();
    if (nBufferSize != 0)
    {
        szBuffer = new char[nBufferSize];
        file.seekg(0, std::ios::beg);
        file.read(szBuffer, nBufferSize);
    }
    file.close();

    dxfTrim.GetR14Header(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //录入简单线型定义
    dxfTrim.GetLineType(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //录入层信息
    dxfTrim.GetLayerTable(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //字样式结构
    dxfTrim.GetStyleTable(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //录入DXF实体数据
    dxfTrim.GetLayerData(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //录入DXF块定义数据
    dxfTrim.GetBlockData(szBuffer, nBufferSize, nDataPos);
    nDataPos = 0;

    //数据转换整理为输出数据
    TrDxfToOutData(&dxfTrim);

    delete[] szBuffer;

    return true;
}
#define MILLIMETER_PER_IN		25.4
#define MILLIMETER_PER_CM		10.0


#define UNIT_MM					0
#define UNIT_CM					1
#define UNIT_IN					2

inline void ToMillimeter(double& dValue, int nUnit) {
    if (nUnit == UNIT_IN) {
        dValue *= MILLIMETER_PER_IN;
    }
    else if (nUnit == UNIT_CM) {
        dValue *= MILLIMETER_PER_CM;
    }
}

void ToMillimeter(SMidLine* pMidLine, int nUnit) {
    if (!pMidLine) {
        return;
    }

    SMidLine* pLine = pMidLine;
    while (pLine) {
        ToMillimeter(pLine->x1, nUnit);
        ToMillimeter(pLine->x2, nUnit);
        ToMillimeter(pLine->y1, nUnit);
        ToMillimeter(pLine->y2, nUnit);
        //		ToMillimeter(pLine->z1, nUnit);
        //		ToMillimeter(pLine->z2, nUnit);
        pLine = pLine->next;
        if (pLine == pMidLine) {
            break;
        }
    }

}

void ToMillimeter(SMidShape* pMidShape, int nUnit) {
    if (!pMidShape) {
        return;
    }

    SMidShape* pShape = pMidShape;
    while (pShape) {
        ToMillimeter(pShape->line, nUnit);
        pShape = pShape->next;
        if (pShape == pMidShape) {
            break;
        }
    }

}

void ToMillimeter(SMidGroup* pMidGroup, int nUnit) {
    if (!pMidGroup) {
        return;
    }

    SMidGroup* pGroup = pMidGroup;
    while (pGroup) {
        if (pGroup->shapeDataType != MID_SHAPE_DATA_LINE) {
            continue;
        }
        ToMillimeter(pGroup->shape, nUnit);
        pGroup = pGroup->next;
        if (pGroup == pMidGroup) {
            break;
        }
    }

}

void ToMillimeter(SMidDxfText* pMidText, int nUnit) {
    if (!pMidText) {
        return;
    }

    SMidDxfText* pMidTmp = pMidText;
    while (pMidTmp) {
        ToMillimeter(pMidTmp->dxf_X, nUnit);
        ToMillimeter(pMidTmp->dxf_Y, nUnit);
        ToMillimeter(pMidTmp->dTextHeight, nUnit);
        ToMillimeter(pMidTmp->dTextWidth, nUnit);
        pMidTmp = pMidTmp->next;
        if (pMidTmp == pMidText) {
            break;
        }
    }
}

// 点到直线距离 - 优化版本
double perpendicularDistance(const FILE_OUTPUT::Point& p, const FILE_OUTPUT::Point& linePoint1, const FILE_OUTPUT::Point& linePoint2) {
    // 直线方程：Ax + By + C = 0
    double A = linePoint2.y - linePoint1.y;
    double B = linePoint1.x - linePoint2.x;
    double C = linePoint2.x * linePoint1.y - linePoint1.x * linePoint2.y;

    // 点到直线的距离公式 - 优化：减少函数调用
    double numerator = A * p.x + B * p.y + C;
    if (numerator < 0) numerator = -numerator;  // 用条件判断替代 std::abs
    
    double denomSq = A * A + B * B;
    return (denomSq > 1e-20) ? (numerator / std::sqrt(denomSq)) : 0.0;
}

//节点抽稀算法简化曲线
std::vector<FILE_OUTPUT::Point> simplify(const std::vector<FILE_OUTPUT::Point>& points, double epsilon) {
    if (points.size() < 3) {
        return points; // 少于3个点直接返回
    }

    // 找到离线段最远的点 - 性能优化版本
    int index = 0;
    double maxDistSq = 0;  // 使用距离平方进行比较
    
    // 预计算线段参数
    const auto& startPt = points[0];
    const auto& endPt = points.back();
    double A = endPt.y - startPt.y;
    double B = startPt.x - endPt.x;
    double C = endPt.x * startPt.y - startPt.x * endPt.y;
    double denomSq = A * A + B * B;
    
    if (denomSq > 1e-20) {
        for (int i = 1; i < points.size() - 1; ++i) {
            double numerator = A * points[i].x + B * points[i].y + C;
            double distSq = (numerator * numerator) / denomSq;
            
            if (distSq > maxDistSq) {
                index = i;
                maxDistSq = distSq;
            }
        }
    }
    
    double maxDist = std::sqrt(maxDistSq);  // 只在需要时计算真实距离

    // 如果最大距离小于阈值，则返回端点
    if (maxDist <= epsilon) {
        std::vector<FILE_OUTPUT::Point> result;
        result.push_back(points[0]);
        result.push_back(points.back());
        return result;
    }

    // 递归处理两部分
    std::vector<FILE_OUTPUT::Point> firstPart(points.begin(), points.begin() + index + 1);
    std::vector<FILE_OUTPUT::Point> secondPart(points.begin() + index, points.end());
    std::vector<FILE_OUTPUT::Point> firstRes = simplify(firstPart, epsilon);
    firstRes.pop_back(); // 去除重复点
    auto secondRes = simplify(secondPart, epsilon);
    if (!secondRes.empty())
    {
        firstRes.insert(firstRes.end(), secondRes.begin(), secondRes.end());
    }

    return firstRes;
}

// 三次贝塞尔曲线函数
FILE_OUTPUT::Point bezier(double t, const FILE_OUTPUT::Point& p0, const FILE_OUTPUT::Point& p1, const FILE_OUTPUT::Point& p2, const FILE_OUTPUT::Point& p3) {
    double u = 1 - t;
    return FILE_OUTPUT::Point{
        std::pow(u, 3) * p0.x + 3 * std::pow(u, 2) * t * p1.x + 3 * u * std::pow(t, 2) * p2.x + std::pow(t, 3) * p3.x,
        std::pow(u, 3) * p0.y + 3 * std::pow(u, 2) * t * p1.y + 3 * u * std::pow(t, 2) * p2.y + std::pow(t, 3) * p3.y
    };
}


//求拐角角度
double getCornerAngle(const FitLineArc& __left, const FitLineArc& __right)
{
    double crossPoint[2];
    double center[2];
    memcpy(crossPoint, &__left.end, sizeof(crossPoint));

    if (__left.pathType == FIT_LNE)
    {
        memcpy(center, &__left.start, sizeof(center));
    }
    else
    {
        memcpy(center, &__left.center, sizeof(center));
    }

    bool specail1 = false;
    double angle1 = 0.0;
    double y1 = abs(crossPoint[1] - center[1]);
    double x1 = abs(crossPoint[0] - center[0]);
    if (Equal_Float(y1, 0.0) && crossPoint[0] - center[0] > 0)
    {
        specail1 = true;
        angle1 = 0.0;
    }
    else if (Equal_Float(x1, 0.0) && crossPoint[1] - center[1] > 0)
    {
        specail1 = true;
        angle1 = PI * 0.5;
    }
    else if (Equal_Float(y1, 0.0) && crossPoint[0] - center[0] < 0)
    {
        specail1 = true;
        angle1 = 0.0;
    }
    else if (Equal_Float(x1, 0.0) && crossPoint[1] - center[1] < 0)
    {
        specail1 = true;
        angle1 = PI * 0.5;
    }
    if (!specail1) angle1 = atan(y1 / x1);
    if (__left.pathType != FIT_LNE)
    {
        angle1 = PI * 0.5 - angle1;
    }

    //
    if (__right.pathType == FIT_LNE)
    {
        memcpy(center, &__right.end, sizeof(center));
    }
    else
    {
        memcpy(center, &__right.center, sizeof(center));
    }

    bool specail2 = false;
    double angle2 = 0.0;
    double y2 = abs(crossPoint[1] - center[1]);
    double x2 = abs(crossPoint[0] - center[0]);
    if (Equal_Float(y2, 0.0) && crossPoint[0] - center[0] > 0)
    {
        specail2 = true;
        angle2 = 0.0;
    }
    else if (Equal_Float(x2, 0.0) && crossPoint[1] - center[1] > 0)
    {
        specail2 = true;
        angle2 = PI * 0.5;
    }
    else if (Equal_Float(y2, 0.0) && crossPoint[0] - center[0] < 0)
    {
        specail2 = true;
        angle2 = 0.0;
    }
    else if (Equal_Float(x2, 0.0) && crossPoint[1] - center[1] < 0)
    {
        specail2 = true;
        angle2 = PI * 0.5;
    }
    if (!specail2) angle2 = atan(y2 / x2);
    if (__right.pathType != FIT_LNE)
    {
        angle2 = PI * 0.5 - angle2;
    }

    double angleAlpha = 0.0;
    double angleBeta = 0.0;
    uint8_t k1 = 1;
    uint8_t k2 = 0;
    bool verticalMethod = false;
    if (Equal_Float(angle1, 0.0) && Equal_Float(angle2, 0.0))
    {
        angleAlpha = PI;
        angleBeta = 0;
    }
    else if (Equal_Float(angle1, 0.0))
    {
        angleAlpha = PI - angle2;
        angleBeta = angle2;
    }
    else if (Equal_Float(angle2, 0.0))
    {
        angleAlpha = PI - angle1;
        angleBeta = angle1;
    }
    else if (Equal_Float(angle1, PI * 0.5))
    {
        angleAlpha = PI * 0.5 - angle2;
        angleBeta = PI - angleAlpha;
        verticalMethod = true;
    }
    else if (Equal_Float(angle2, PI * 0.5))
    {
        angleAlpha = PI * 0.5 - angle1;
        angleBeta = PI - angleAlpha;
        verticalMethod = true;
    }
    else
    {
        double pointS[2]{ 0 };
        double pointE[2]{ 0 };

        if (__left.pathType == FIT_LNE)
        {
            pointS[0] = __left.start.x;
            pointS[1] = __left.start.y;
            pointE[0] = crossPoint[0];
            pointE[1] = crossPoint[1];
        }
        else
        {
            pointS[0] = crossPoint[0];
            pointS[1] = crossPoint[1];
            pointE[0] = __left.center.x;
            pointE[1] = __left.center.y;
        }
        double grad1 = (pointS[1] - pointE[1]) / (pointS[0] - pointE[0]);
        if (__left.pathType != FIT_LNE)
        {
            grad1 *= -1;
        }
        if (grad1 > 0)
        {
            k1 = 1;
        }
        else
        {
            k1 = 0;
        }

        if (__right.pathType == FIT_LNE)
        {
            pointS[0] = __right.end.x;
            pointS[1] = __right.end.y;
            pointE[0] = crossPoint[0];
            pointE[1] = crossPoint[1];
        }
        else
        {
            pointS[0] = crossPoint[0];
            pointS[1] = crossPoint[1];
            pointE[0] = __right.center.x;
            pointE[1] = __right.center.y;
        }
        double grad2 = (pointS[1] - pointE[1]) / (pointS[0] - pointE[0]);
        if (__right.pathType != FIT_LNE)
        {
            grad2 *= -1;
        }
        if (grad2 > 0)
        {
            k2 = 1;
        }
        else
        {
            k2 = 0;
        }
        if (k1 != k2)
        {
            angleAlpha = PI - angle1 - angle2;
        }
        else
        {
            angleAlpha = abs(angle1 - angle2);
        }
        angleBeta = PI - angleAlpha;
    }
    angleAlpha = angleAlpha / PI * 180;
    angleBeta = angleBeta / PI * 180;
    if (angleAlpha < 0.000001 && angleAlpha > -0.000001) angleAlpha = 0;
    if (angleBeta < 0.000001 && angleBeta > -0.000001) angleBeta = 0;


    uint8_t direction1 = 0;
    uint8_t direction2 = 0;

    if (__left.pathType == FIT_LNE)
    {
        if (verticalMethod)
        {
            if (__left.start.y < crossPoint[1])
            {
                direction1 = 0;
            }
            else
            {
                direction1 = 1;
            }
        }
        else
        {
            if (__left.start.x < crossPoint[0])
            {
                direction1 = 0;
            }
            else
            {
                direction1 = 1;
            }
        }
    }
    else
    {
        if (__left.pathType == FIT_ARC_FOR)
        {
            if (verticalMethod)
            {
                if (crossPoint[0] < __left.center.x)
                {
                    direction1 = 0;
                }
                else
                {
                    direction1 = 1;
                }
            }
            else
            {
                if (crossPoint[1] < __left.center.y)
                {
                    direction1 = 1;
                }
                else
                {
                    direction1 = 0;
                }
            }
        }
        else
        {
            if (verticalMethod)
            {
                if (crossPoint[0] < __left.center.x)
                {
                    direction1 = 1;
                }
                else
                {
                    direction1 = 0;
                }
            }
            else
            {
                if (crossPoint[1] < __left.center.y)
                {
                    direction1 = 0;
                }
                else
                {
                    direction1 = 1;
                }
            }
        }
    }

    if (__right.pathType == FIT_LNE)
    {
        if (verticalMethod)
        {
            if (__right.end.y < crossPoint[1])
            {
                direction2 = 0;
            }
            else
            {
                direction2 = 1;
            }
        }
        else
        {
            if (__right.end.x < crossPoint[0])
            {
                direction2 = 0;
            }
            else
            {
                direction2 = 1;
            }
        }
    }
    else
    {
        if (__right.pathType == FIT_ARC_FOR)
        {
            if (verticalMethod)
            {
                if (crossPoint[0] < __right.center.x)
                {
                    direction2 = 1;
                }
                else
                {
                    direction2 = 0;
                }
            }
            else
            {
                if (crossPoint[1] < __right.center.y)
                {
                    direction2 = 0;
                }
                else
                {
                    direction2 = 1;
                }
            }
        }
        else
        {
            if (verticalMethod)
            {
                if (crossPoint[0] < __right.center.x)
                {
                    direction2 = 0;
                }
                else
                {
                    direction2 = 1;
                }
            }
            else
            {
                if (crossPoint[1] < __right.center.y)
                {
                    direction2 = 1;
                }
                else
                {
                    direction2 = 0;
                }
            }
        }
    }
    if (verticalMethod)
    {
        std::swap(angleAlpha, angleBeta);
    }
    if (direction1 == direction2)
    {
        if (k1 != k2)
        {
            return angleBeta;
        }
        return angleAlpha;

    }
    if (k1 != k2)
    {
        return angleAlpha;
    }
    return angleBeta;
}

double getCornerAngle(const INNER::Section& __left, const INNER::Section& __right)
{
    FitLineArc left(__left.pathType, __left.start, __left.end, __left.center);
    FitLineArc right(__right.pathType, __right.start, __right.end, __right.center);
    return getCornerAngle(left, right);
}

bool isPointOnCircle(const FILE_OUTPUT::Point& point, double cx, double cy, double radius, double epsilon)
{
    double distance = std::sqrt(std::pow(point.x - cx, 2) + std::pow(point.y - cy, 2));
    return std::abs(distance - radius) < epsilon; //设置误差范围
}

//点序列拟合成直线圆弧
void fitPoints(const std::vector<FILE_OUTPUT::Point>& __points, std::vector<FitLineArc>& __sections, double epsilon)
{
    __sections.clear();
    double cx = 0.0;
    double cy = 0.0;
    double radius = 0.0;
    uint64_t startIdx = 0;
    uint64_t endIdx = 0;
    FILE_OUTPUT::Point endPt;
    int index = 0;
    double maxDist = 0;
    double dist = 0.0;
    std::vector<FILE_OUTPUT::Point> points = __points;
    bool addedLine = false;
    bool drawArc = false;
    bool isCorner = true;
    double lastAngle = 600;
    double prevAngle = 600;
    FILE_OUTPUT::Point midPt;

    while (true)
    {
        addedLine = false;
        endIdx = points.size();
        while (true)
        {
            //如果小于三个点，则直接输出两点直线
            if (endIdx < 2)
            {
                FitLineArc section(FIT_LNE, points[0], points[1]);
                lastAngle = 180;
                if (prevAngle < 361)
                {
                    double angleMax = lastAngle + lastAngle * 0.1;
                    double angleMin = lastAngle - lastAngle * 0.1;
                    if (prevAngle < angleMin || prevAngle > angleMax)
                    {
                        if (!__sections.empty() && __sections.back().pathType != FIT_LNE)
                        {
                            double dist1 = distance(__sections.back().start, __sections.back().end);
                            double dist2 = distance(points[0], points[1]);
                            double delta = fabs(dist1 - dist2);
                            if (delta < 2 * dist1)
                            {
                                auto endPt = __sections.back().end;
                                __sections.back().pathType = FIT_LNE;
                                __sections.back().end = midPt;
                                FitLineArc section(FIT_LNE, midPt, endPt);
                                __sections.push_back(section);
                            }
                        }
                    }
                }
                __sections.push_back(section);
                prevAngle = 600;
                addedLine = true;
                break;
            }
            endIdx -= 1;
            endPt = points[endIdx];
            //如果首尾两点重合
            if (Equal_Point2(points[0], endPt))
            {
                continue;
            }
            //找到离线段最远的点 - 性能优化版本
            index = 0;
            maxDist = 0;
            
            // 预计算线段参数，避免重复计算
            double A = endPt.y - points[0].y;
            double B = points[0].x - endPt.x;
            double C = endPt.x * points[0].y - points[0].x * endPt.y;
            double denomSq = A * A + B * B;  // 分母的平方，避免开方
            
            if (denomSq > 1e-20) {  // 避免除零
                double maxNumeratorSq = 0.0;  // 使用分子平方进行比较，延迟除法
                
                // 优化循环：减少除法运算，优化内存访问，循环展开
                const FILE_OUTPUT::Point* pointsPtr = points.data();  // 使用指针访问
                const double startX = points[0].x;
                const double startY = points[0].y;
                
                // 预计算常量，减少循环内计算
                int loopEnd = endIdx;
                int i = 1;
                
                // 循环展开（处理4个元素为一组）
                for (; i + 3 < loopEnd; i += 4) {
                    // 展开4次计算
                    double num1 = A * pointsPtr[i].x + B * pointsPtr[i].y + C;
                    double num2 = A * pointsPtr[i+1].x + B * pointsPtr[i+1].y + C;
                    double num3 = A * pointsPtr[i+2].x + B * pointsPtr[i+2].y + C;
                    double num4 = A * pointsPtr[i+3].x + B * pointsPtr[i+3].y + C;
                    
                    double numSq1 = num1 * num1;
                    double numSq2 = num2 * num2;
                    double numSq3 = num3 * num3;
                    double numSq4 = num4 * num4;
                    
                    if (numSq1 > maxNumeratorSq) { index = i; maxNumeratorSq = numSq1; }
                    if (numSq2 > maxNumeratorSq) { index = i+1; maxNumeratorSq = numSq2; }
                    if (numSq3 > maxNumeratorSq) { index = i+2; maxNumeratorSq = numSq3; }
                    if (numSq4 > maxNumeratorSq) { index = i+3; maxNumeratorSq = numSq4; }
                }
                
                // 处理剩余元素
                for (; i < loopEnd; ++i) {
                    double numerator = A * pointsPtr[i].x + B * pointsPtr[i].y + C;
                    double numeratorSq = numerator * numerator;
                    
                    if (numeratorSq > maxNumeratorSq) {
                        index = i;
                        maxNumeratorSq = numeratorSq;
                    }
                }
                
                // 只在最后计算真实距离
                maxDist = std::sqrt(maxNumeratorSq / denomSq);
            }

            //如果离线段最远的点大于精度则用圆弧拟合
            drawArc = false;
            isCorner = true;
            if (maxDist > epsilon)
            {
                //如果判定三点间的夹角
                FitLineArc left(FIT_LNE, points[0], points[index]);
                FitLineArc right(FIT_LNE, points[index], endPt);
                auto angle = getCornerAngle(left, right);
                bool validAngle = true;
                if (endIdx == 2)
                {
                    if (lastAngle < 361)
                    {
                        double angleMax = lastAngle + lastAngle * 0.1;
                        double angleMin = lastAngle - lastAngle * 0.1;
                        if (angle < angleMin || angle > angleMax) validAngle = false;

                        //前一个是长直线则是合法弧线
                        if (Equal_Float(lastAngle, 180) && !__sections.empty())
                        {
                            if (__sections.back().pathType == FIT_LNE)
                            {
                                double dist1 = distance(__sections.back().start, __sections.back().end);
                                double dist2 = distance(points[0], points[index]);
                                double delta = fabs(dist1 - dist2);
                                if (delta > 5 * dist2)
                                {
                                    validAngle = true;
                                }
                            }
                        }
                    }
                    else
                    {
                        if (angle < 100)
                        {
                            validAngle = false;
                        }
                    }

                    auto dist1 = distance(points[0], points[index]);
                    auto dist2 = distance(points[index], endPt);
                    auto distRef = dist1 < dist2 ? dist1 : dist2;
                    auto delta = fabs(dist1 - dist2);
                    if (delta > distRef)
                    {
                        validAngle = false;
                    }
                }

                //如果判定三点间的两两距离不是有很大的差距才画圆
                bool checkDrawArc = false;
                double fstDist = distance(points[0], points[index]);
                double secDist = distance(points[index], endPt);
                double delta = fabs(fstDist - secDist);
                if (delta < 5 * fstDist && delta < 5 * secDist)
                {
                    checkDrawArc = true;
                }

                if (((angle > 90 && (validAngle || endIdx > 2)) || endIdx > 50) && checkDrawArc)
                {
                    isCorner = false;
                    //用点序列的首尾和最远点画圆
                    if (circleFromThreePoints(points[0], points[index], endPt, cx, cy, radius))
                    {
                        drawArc = true;
                        //检查中间的点是否都在圆弧上
                        bool allFit = true;
                        for (size_t i = 0; i <= endIdx; i++)
                        {
                            if (!isPointOnCircle(points[i], cx, cy, radius, epsilon))
                            {
                                allFit = false;
                                break;
                            }
                        }
                        if (allFit)
                        {
                            lastAngle = angle;
                            break;
                        }
                    }
                }
            }
            //如果离线段最远的点小于精度则用直线拟合
            if (!drawArc && !isCorner)
            {
                FitLineArc section(FIT_LNE, points[0], endPt);
                lastAngle = 180;
                if (prevAngle < 361)
                {
                    double angleMax = lastAngle + lastAngle * 0.1;
                    double angleMin = lastAngle - lastAngle * 0.1;
                    if (prevAngle < angleMin || prevAngle > angleMax)
                    {
                        if (!__sections.empty() && __sections.back().pathType != FIT_LNE)
                        {
                            auto endPt = __sections.back().end;
                            __sections.back().pathType = FIT_LNE;
                            __sections.back().end = midPt;
                            FitLineArc section(FIT_LNE, midPt, endPt);
                            __sections.push_back(section);
                        }
                    }
                }
                __sections.push_back(section);
                prevAngle = 600;
                addedLine = true;
                break;
            }
        }
        if (!addedLine)
        {
            FILE_OUTPUT::Point start(points[0].x, points[0].y);
            FILE_OUTPUT::Point end(points[endIdx].x, points[endIdx].y);
            FILE_OUTPUT::Point center(cx, cy);
            FitLineArc section(FIT_ARC_FOR, start, end, center);
            section.autoSetDir();
            if (prevAngle < 361)
            {
                double angleMax = lastAngle + lastAngle * 0.1;
                double angleMin = lastAngle - lastAngle * 0.1;
                if (prevAngle < angleMin || prevAngle > angleMax)
                {
                    if (!__sections.empty() && __sections.back().pathType != FIT_LNE)
                    {
                        auto endPt = __sections.back().end;
                        __sections.back().pathType = FIT_LNE;
                        __sections.back().end = midPt;
                        FitLineArc section(FIT_LNE, midPt, endPt);
                        __sections.push_back(section);
                    }
                }
            }

            if (endIdx == 2)
            {
                prevAngle = lastAngle;
                midPt = points[index];
            }
            else
            {
                prevAngle = 600;
            }
            __sections.push_back(section);
        }
        if (endIdx >= points.size() - 1) return;
        startIdx += endIdx;
        points.clear();
        points.insert(points.end(), __points.begin() + startIdx, __points.end());
    }
}

// 将三次贝塞尔曲线转换为直线和圆弧
std::vector<FitLineArc> bezier_to_lines_arcs(const FILE_OUTPUT::Point& p0, const FILE_OUTPUT::Point& p1, const FILE_OUTPUT::Point& p2, const FILE_OUTPUT::Point& p3, double epsilon) {
    std::vector<FILE_OUTPUT::Point> points;
    for (double t = 0; t < 1.01; t += 0.01) { // 采样得到曲线上的点
        points.push_back(bezier(t, p0, p1, p2, p3));
    }

    //删除重复点
    std::vector<FILE_OUTPUT::Point> pointsTmp;
    while (true)
    {
        if (points.size() < 2)
        {
            break;
        }
        if (Equal_Point2(points[0], points[1]))
        {
            points.erase(points.begin() + 1);
        }
        else
        {
            pointsTmp.push_back(points[0]);
            points.erase(points.begin());
        }
    }
    if (!points.empty())
    {
        pointsTmp.push_back(points[0]);
    }
    points = pointsTmp;

    std::vector<FitLineArc> sections;
    if (points.size() == 1)
    {
        FitLineArc section(FIT_LNE, points[0], points[0]);
        sections.push_back(section);
    }
    else
    {
        //节点抽稀算法简化曲线
        points = simplify(points, epsilon);

        //将简化后的点序列拟合为直线和圆弧
        fitPoints(points, sections, epsilon);
    }

    return sections;
}
std::vector<FitLineArc> bezier_to_lines_arcs(const PointF& __p0, const PointF& __p1, const PointF& __p2, const PointF& __p3, double epsilon) {
    FILE_OUTPUT::Point p0 = { __p0.X, __p0.Y };
    FILE_OUTPUT::Point p1 = { __p1.X, __p1.Y };
    FILE_OUTPUT::Point p2 = { __p2.X, __p2.Y };
    FILE_OUTPUT::Point p3 = { __p3.X, __p3.Y };
    return bezier_to_lines_arcs(p0, p1, p2, p3, epsilon);
}

std::vector<FitLineArc> bezier_to_lines_arcs(const INNER::Point& __p0, const INNER::Point& __p1, const INNER::Point& __p2, const INNER::Point& __p3, double epsilon) {
    FILE_OUTPUT::Point p0 = { __p0.x, __p0.y };
    FILE_OUTPUT::Point p1 = { __p1.x, __p1.y };
    FILE_OUTPUT::Point p2 = { __p2.x, __p2.y };
    FILE_OUTPUT::Point p3 = { __p3.x, __p3.y };
    return bezier_to_lines_arcs(p0, p1, p2, p3, epsilon);
}

// 点序列转换为直线和圆弧
std::vector<FitLineArc> points_to_lines_arcs(const std::vector<FILE_OUTPUT::Point> __points, double epsilon)
{
    auto points = __points;
    //删除重复点
    std::vector<FILE_OUTPUT::Point> pointsTmp;
    while (true)
    {
        if (points.size() < 2)
        {
            break;
        }
        if (Equal_Point2(points[0], points[1]))
        {
            points.erase(points.begin() + 1);
        }
        else
        {
            pointsTmp.push_back(points[0]);
            points.erase(points.begin());
        }
    }
    if (!points.empty())
    {
        pointsTmp.push_back(points[0]);
    }
    points = pointsTmp;

    std::vector<FitLineArc> sections;
    if (points.size() == 1)
    {
        FitLineArc section(FIT_LNE, points[0], points[0]);
        sections.push_back(section);
    }
    else
    {
        //将简化后的点序列拟合为直线和圆弧
        fitPoints(points, sections, epsilon);
    }

    return sections;
}

bool ConvertToLines(GraphicsPath* pGP, std::vector<FitLineArc>& __sections, double epsilon)
{
    __sections.clear();
    PathData		pd;
    int				i = 0, j = 0, k = 0;
    PointF			start_point;

    pGP->GetPathData(&pd);

    for (i = 0; i < pd.Count; i++)
    {
        pd.Points[i].Y *= -1;
        BYTE type = pd.Types[i];
        BYTE close_type = type & Gdiplus::PathPointType::PathPointTypeCloseSubpath;//(~0x03);
        type = type & 0x03;

        if (type == Gdiplus::PathPointType::PathPointTypeStart) {
            j = 0;
            start_point = pd.Points[i];

            k = 0;

        }
        else if (type == Gdiplus::PathPointType::PathPointTypeLine)
        {
            if (i > 0)
            {
                if (pd.Points[i - 1].X != pd.Points[i].X || pd.Points[i - 1].Y != pd.Points[i].Y)
                {
                    FitLineArc section(FIT_LNE, pd.Points[i - 1], pd.Points[i]);
                    __sections.push_back(section);
                    k++;
                }
            }

            j = 0;

        }
        else if (type == Gdiplus::PathPointType::PathPointTypeBezier)
        {
            if (j == 2)
            {
                j = 0;

                if (!(Equal_Point(pd.Points[i - 3], pd.Points[i - 2])
                    && Equal_Point(pd.Points[i - 2], pd.Points[i - 1])
                    && Equal_Point(pd.Points[i - 1], pd.Points[i]))
                    )
                {
                    auto bezierFit = bezier_to_lines_arcs(pd.Points[i - 3], pd.Points[i - 2], pd.Points[i - 1], pd.Points[i], epsilon);
                    if (bezierFit.size() == 1)
                    {
                        if (Equal_Point2(bezierFit[0].start, bezierFit[0].end))
                        {
                            bezierFit.clear();
                        }
                    }
                    __sections.insert(__sections.end(), bezierFit.begin(), bezierFit.end());
                    k++;
                }
            }
            else
            {
                j++;
            }
        }

        if (close_type == Gdiplus::PathPointType::PathPointTypeCloseSubpath) {
            if (k > 1 && ((pd.Points[i].X != start_point.X) || (pd.Points[i].Y != start_point.Y)))
            {
                FitLineArc section(FIT_LNE, pd.Points[i], start_point);
                __sections.push_back(section);

            }
        }

    }

    delete pGP;

    if (pd.Count > 1)
    {
        return true;
    }
    return false;

}

//获取外接矩形
void getEdge(double& __left, double& __top, double& __right, double& __bottom, const std::vector<FILE_OUTPUT::Point>& __points)
{
    for (const auto& point : __points)
    {
        if (point.x < __left) __left = point.x;
        if (point.x > __right) __right = point.x;
        if (point.y < __bottom) __bottom = point.y;
        if (point.y > __top) __top = point.y;
    }
}
std::vector<FitLineArc> getBoundsEx(const std::vector<FitLineArc>& sections)
{
    double minX = DBL_MAX;
    double maxX = DOUBLE_MIN;
    double minY = DBL_MAX;
    double maxY = DOUBLE_MIN;
    std::vector<FILE_OUTPUT::Point> points;
    for (auto& sec : sections)
    {
        points.clear();
        if (sec.pathType == FIT_LNE)
        {
            points.push_back(sec.start);
            points.push_back(sec.end);
        }
        else if (sec.pathType <= FIT_ARC_REV)
        {
            auto angle1 = GetAngle(sec.start, sec.center);
            auto angle2 = GetAngle(sec.end, sec.center);
            if (sec.pathType == FIT_ARC_FOR)
            {
                std::swap(angle1, angle2);
            }

            double startAngle = angle1;
            double spanAngle = 0.0;
            if (angle1 > angle2)
            {
                spanAngle = (360 - angle1 + angle2);
            }
            else
            {
                spanAngle = (angle2 - angle1);
            }
            if (startAngle < 0) startAngle = 360 + startAngle;

            FILE_OUTPUT::Point sepcPoints[4];
            int64_t angle = ((int64_t)startAngle) % 90;
            int64_t delta = 90 - angle;
            double specAngle = startAngle + delta;
            if (Equal_Float(specAngle, 360)) specAngle = 0;
            double radius = distance(sec.start, sec.center);
            double x = sec.center.x + radius * std::cos(specAngle * PI / 180);
            double y = sec.center.y + radius * std::sin(specAngle * PI / 180);
            sepcPoints[0] = { x, y };

            for (int i = 1; i < 4; ++i)
            {
                specAngle += 90;
                if (Equal_Float(specAngle, 360)) specAngle = 0;
                x = sec.center.x + radius * std::cos(specAngle * PI / 180);
                y = sec.center.y + radius * std::sin(specAngle * PI / 180);
                sepcPoints[i] = { x, y };
            }

            points.push_back(sec.start);
            points.push_back(sec.end);

            int64_t iSpanAngle = spanAngle;
            if (iSpanAngle > delta)
            {
                points.push_back(sepcPoints[0]);
                for (int i = 0; i < (iSpanAngle - delta) / 90; ++i)
                {
                    points.push_back(sepcPoints[i + 1]);
                }
            }
        }
        else
        {
            points.push_back(sec.start);
        }
        getEdge(minX, maxY, maxX, minY, points);
    }
    FitLineArc left(FIT_LNE, FILE_OUTPUT::Point(minX, minY), { minX, maxY });
    FitLineArc top(FIT_LNE, FILE_OUTPUT::Point(minX, maxY), { maxX, maxY });
    FitLineArc right(FIT_LNE, FILE_OUTPUT::Point(maxX, maxY), { maxX, minY });
    FitLineArc bottom(FIT_LNE, FILE_OUTPUT::Point(maxX, minY), { minX, minY });
    std::vector<FitLineArc> ret;
    ret.push_back(left);
    ret.push_back(top);
    ret.push_back(right);
    ret.push_back(bottom);
    return ret;
}
FILE_OUTPUT::Point getCenterPoint(SMidShape* ps, double epsilon)
{
    GraphicsPath* path = new GraphicsPath;
    auto centerx = (ps->line->x1 + ps->line->x2) / 2;
    auto centery = (ps->line->y1 + ps->line->y2) / 2;
    auto width = ps->line->x2 - ps->line->x1;
    auto height = ps->line->y2 - ps->line->y1;

    path->AddArc((REAL)(ps->line->x1), (REAL)(ps->line->y2),
        (REAL)width,
        (REAL)height,
        (REAL)ps->line->z1,
        (REAL)-360
    );
//    PathData		pd;
//    path->GetPathData(&pd);
//    for (int i = 0; i < pd.Count; ++i)
//    {
//        qDebug() << pd.Points[i].X << pd.Points[i].Y;
//    }


    float RotateAngle = ps->smallz;
    if (NotEqual_Zero(RotateAngle)) {
        PointF ptCenter(centerx, centery);
        Matrix matrix;
        matrix.RotateAt(RotateAngle, ptCenter);
        path->Transform(&matrix);

//        qDebug() << RotateAngle << ptCenter.X << ptCenter.Y;
//        PathData		pd;
//        path->GetPathData(&pd);
//        for (int i = 0; i < pd.Count; ++i)
//        {
//            qDebug() << pd.Points[i].X << pd.Points[i].Y;
//        }
    }

    std::vector<FitLineArc> arcSections;
    ConvertToLines(path, arcSections, epsilon);
    auto bounds = getBoundsEx(arcSections);
    FILE_OUTPUT::Point bottomLeft = bounds[0].start;
    FILE_OUTPUT::Point upperRight = bounds[1].end;
    return { (bottomLeft.x + upperRight.x) * 0.5, (bottomLeft.y + upperRight.y) * 0.5 };
}

FILE_OUTPUT::Point getPointOnCircle(const FILE_OUTPUT::Point& center, double r, double theta) {
    // 将角度转换为弧度
    theta = theta * PI / 180.0;
    FILE_OUTPUT::Point p;
    p.x = center.x + r * cos(theta);
    p.y = center.y + r * sin(theta);
    return p;
}

FileData* g_data = nullptr;
FileData* g_dupData = nullptr;
INNER::FileData* g_rawData = nullptr;
INNER::FileData g_rawOrgData;
INNER::FileData* g_tempData = nullptr;

uint8_t getArcDirection(const FILE_OUTPUT::Point& start, const FILE_OUTPUT::Point& end, const FILE_OUTPUT::Point& center, double delta)
{
    if (fabs(start.x - end.x) < 0.00001)
    {
        if (start.y > end.y)
        {
            if (center.x > start.x)
            {
                if (delta < 180) return 2;
                else return 1;
            }
            else
            {
                if (delta < 180) return 1;
                else return 2;
            }
        }
        else
        {
            if (center.x > start.x)
            {
                if (delta < 180) return 1;
                else return 2;
            }
            else
            {
                if (delta < 180) return 2;
                else return 1;
            }
        }
    }
    else if (fabs(start.y - end.y) < 0.00001)
    {
        if (start.x > end.x)
        {
            if (center.y > start.y)
            {
                if (delta < 180) return 1;
                else return 2;
            }
            else
            {
                if (delta < 180) return 2;
                else return 1;
            }
        }
        else
        {
            if (center.y > start.y)
            {
                if (delta < 180) return 2;
                else return 1;
            }
            else
            {
                if (delta < 180) return 1;
                else return 2;
            }
        }
    }
    else
    {
        double midX = (start.x + end.x) * 0.5;
        if (start.y > end.y)
        {
            if (center.x < midX)
            {
                if (delta > 180) return 2;
                else return 1;
            }
            else
            {
                if (delta > 180) return 1;
                else return 2;
            }
        }
        else
        {
            if (center.x < midX)
            {
                if (delta > 180) return 1;
                else return 2;
            }
            else
            {
                if (delta > 180 || fabs(delta - 180) < 0.00001) return 2;
                else return 1;
            }
        }
    }
}

long getEntColor(int pen, uint64_t layerId)
{
    long ret = 0;
    if (pen > 255)
    {
        if (!g_data->layers.empty())
        {
            if (layerId >= g_data->layers.size())
            {
                layerId = g_data->layers.size() - 1;
            }
            ret = g_data->layers[layerId].color;
        }
    }
    else
    {
        ret = GetPenNumColor(pen);
    }
    return ret;
}

#define OPENCV(x)				(360 - (x))
void writeArcInfo(INNER::Section& sec)
{
    sec.longRadius = distance(sec.start, sec.center);
    //sec.shortRadius = sec.longRadius;
    auto startAngle = GetAngle(sec.start, sec.center);
    auto endAngle = GetAngle(sec.end, sec.center);
    double delta = fabs(startAngle - endAngle);
    bool reverse = true;
    if (startAngle < endAngle)
    {
        if (sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
        {
            reverse = false;
        }
    }
    else
    {
        if (sec.pathType == INNER::PathType::CLOCKWISE_ARC)
        {
            reverse = false;
        }
    }

    if (reverse)
    {
        delta = 360 - delta;
    }
    sec.dAngleStart = OPENCV(startAngle);
    sec.dRotateAngle = delta;
    if (sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
    {
        sec.dRotateAngle *= -1;
    }
    sec.dAngleEnd = sec.dAngleStart + sec.dRotateAngle;
    sec.dLength = 2 * sec.longRadius * PI * fabs(sec.dRotateAngle) / 360;
}

void fillInBounds(INNER::FileData* __data)
{
    int pathType = 0;
    FitLineArc lineArc;
    std::vector<FitLineArc> output;
    std::vector<FitLineArc> input;
    __data->ptBottomLeft.x = DBL_MAX;
    __data->ptBottomLeft.y = DBL_MAX;
    __data->ptUpperRight.x = DOUBLE_MIN;
    __data->ptUpperRight.y = DOUBLE_MIN;
    for (auto& ent : __data->entities)
    {
        ent.ptBottomLeft.x = DBL_MAX;
        ent.ptBottomLeft.y = DBL_MAX;
        ent.ptUpperRight.x = DOUBLE_MIN;
        ent.ptUpperRight.y = DOUBLE_MIN;
        for (auto& sec : ent.sections)
        {
            pathType = sec.pathType;
            pathType %= 1000;
            sec.pathType = (INNER::PathType)pathType;
            memcpy(&lineArc.start, &sec.start, sizeof(INNER::Point));
            memcpy(&lineArc.end, &sec.end, sizeof(INNER::Point));
            memcpy(&lineArc.center, &sec.center, sizeof(INNER::Point));
            if (sec.pathType == INNER::PathType::CLOCKWISE_ARC || sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
            {
                writeArcInfo(sec);
            }
            else
            {
                sec.dLength = distance(sec.start, sec.end);
            }
            lineArc.pathType = sec.pathType;
            input.clear();
            input.push_back(lineArc);
            output = getBoundsEx(input);
            sec.ptBottomLeft = output[0].start;
            sec.ptUpperRight = output[1].end;
            if (sec.ptBottomLeft.x < ent.ptBottomLeft.x) ent.ptBottomLeft.x = sec.ptBottomLeft.x;
            if (sec.ptBottomLeft.y < ent.ptBottomLeft.y) ent.ptBottomLeft.y = sec.ptBottomLeft.y;
            if (sec.ptUpperRight.x > ent.ptUpperRight.x) ent.ptUpperRight.x = sec.ptUpperRight.x;
            if (sec.ptUpperRight.y > ent.ptUpperRight.y) ent.ptUpperRight.y = sec.ptUpperRight.y;
        }
        if (ent.ptBottomLeft.x < __data->ptBottomLeft.x) __data->ptBottomLeft.x = ent.ptBottomLeft.x;
        if (ent.ptBottomLeft.y < __data->ptBottomLeft.y) __data->ptBottomLeft.y = ent.ptBottomLeft.y;
        if (ent.ptUpperRight.x > __data->ptUpperRight.x) __data->ptUpperRight.x = ent.ptUpperRight.x;
        if (ent.ptUpperRight.y > __data->ptUpperRight.y) __data->ptUpperRight.y = ent.ptUpperRight.y;
    }
}

void fillInBounds(INNER::Entity& ent)
{
    int pathType = 0;
    FitLineArc lineArc;
    std::vector<FitLineArc> output;
    std::vector<FitLineArc> input;

    ent.ptBottomLeft.x = DBL_MAX;
    ent.ptBottomLeft.y = DBL_MAX;
    ent.ptUpperRight.x = DOUBLE_MIN;
    ent.ptUpperRight.y = DOUBLE_MIN;
    for (auto& sec : ent.sections)
    {
        pathType = sec.pathType;
        pathType %= 1000;
        sec.pathType = (INNER::PathType)pathType;
        memcpy(&lineArc.start, &sec.start, sizeof(INNER::Point));
        memcpy(&lineArc.end, &sec.end, sizeof(INNER::Point));
        memcpy(&lineArc.center, &sec.center, sizeof(INNER::Point));
        if (sec.pathType == INNER::PathType::CLOCKWISE_ARC || sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
        {
            writeArcInfo(sec);
        }
        else
        {
            sec.dLength = distance(sec.start, sec.end);
        }
        lineArc.pathType = sec.pathType;
        input.clear();
        input.push_back(lineArc);
        output = getBoundsEx(input);
        sec.ptBottomLeft = output[0].start;
        sec.ptUpperRight = output[1].end;
        if (sec.ptBottomLeft.x < ent.ptBottomLeft.x) ent.ptBottomLeft.x = sec.ptBottomLeft.x;
        if (sec.ptBottomLeft.y < ent.ptBottomLeft.y) ent.ptBottomLeft.y = sec.ptBottomLeft.y;
        if (sec.ptUpperRight.x > ent.ptUpperRight.x) ent.ptUpperRight.x = sec.ptUpperRight.x;
        if (sec.ptUpperRight.y > ent.ptUpperRight.y) ent.ptUpperRight.y = sec.ptUpperRight.y;
    }
}

class LineBlock
{
public:
    Line line;
    std::pair<uint64_t, uint64_t> mapBlocks[2];
};
#define BLOCK_MAP_ROW           100
#define BLOCK_MAP_COLUMN        100
using MapBlock = std::vector<std::vector<std::pair<uint64_t, uint64_t>>>;
MapBlock m_blockMap[BLOCK_MAP_ROW * BLOCK_MAP_COLUMN];
MapBlock m_orgBlockMap[BLOCK_MAP_ROW * BLOCK_MAP_COLUMN];
bool m_orgMapCreated = false;
FILE_OUTPUT::Point m_bottomLeft;
FILE_OUTPUT::Point m_upperRight;
double m_mapBlockH = 0.0;
double m_mapBlockW = 0.0;
std::mutex m_addMapBlkLock;

//struct StructArc {
//	INNER::Point center;
//	double radius = 0.0;
//	double startAngle, endAngle = 0.0;
//};

double GetAngle180(const INNER::Point& p1, const INNER::Point& p0)
{
    double angle = 0.0;
    INNER::Point p1p0;
    double temp;
    p1p0.x = p1.x - p0.x;
    p1p0.y = p1.y - p0.y;

    if (doubleEqualTo(p1p0.x, 0.0))
    {
        if (doubleEqualTo(p1p0.y, 0.0)) return 0.0;
        else if (p1p0.y > 0) return 90.0;
        else return -90.0;
    }
    else if (p1p0.x > 0)
    {
        if (doubleEqualTo(p1p0.y, 0.0))
        {
            return 0.0;
        }
        else
        {
            temp = p1p0.y / p1p0.x;
            angle = atan(temp);
            angle = angle * 180.0 / PI;
            return angle;
        }
    }
    else
    {
        if (doubleEqualTo(p1p0.y, 0.0))
        {
            return 180.0;
        }
        else
        {
            temp = p1p0.y / p1p0.x;
            angle = atan(temp);
            angle = 180.0 + angle * 180.0 / PI;
            return angle;
        }
    }
}

bool angleEqualTo(double angle1, double angle2)
{
    if (angle1 <= (angle2 + 0.001) && angle1 >= (angle2 - 0.001))
    {
        return true;
    }
    return false;
}
bool fnPointOnArc(const strLineAndArc& laa, const INNER::Point& p)
{
    double angP1 = GetAngle180(laa.p1, laa.p2_O);
    double angP0 = GetAngle180(p, laa.p2_O);
    double angP2 = angP1 + laa.angle;

    double minAngle = MIN_VAR(angP1, angP2);
    double maxAngle = MAX_VAR(angP1, angP2);
    if ((angP0 > minAngle || angleEqualTo(angP0, minAngle)) && (angP0 < maxAngle || angleEqualTo(angP0, maxAngle)))
    {
        return true;
    }
    double angTemp = angP0 + 360;
    if ((angTemp > minAngle || angleEqualTo(angTemp, minAngle)) && (angTemp < maxAngle || angleEqualTo(angTemp, maxAngle)))
    {
        return true;
    }
    angTemp = angP0 - 360;
    if ((angTemp > minAngle || angleEqualTo(angTemp, minAngle)) && (angTemp < maxAngle || angleEqualTo(angTemp, maxAngle)))
    {
        return true;
    }

    return false;
}

//优弧有缺陷
uint8_t twoArcIntersect(strLineAndArc laa_1, strLineAndArc laa_2, INNER::Point* pIntersection)
{
    //角度转换弧度
    auto laa_1Angle = laa_1.angle;
    auto laa_2Angle = laa_2.angle;
    laa_1.angle = laa_1.angle * PI / 180;
    laa_2.angle = laa_2.angle * PI / 180;

    double r1_2, r2_2, d_o1o2;
    double D, E, F;
    double D1, E1, F1;
    double x1, x2, y1, y2;
    double a, b, c, Var;

    // 圆弧为一个点时
    if ((laa_2.angle > -0.001 && laa_2.angle < 0.001) || (laa_1.angle > -0.001 && laa_1.angle < 0.001))
        return 0;

    r1_2 = double(laa_1.p2_O.y - laa_1.p1.y) * (laa_1.p2_O.y - laa_1.p1.y) + (laa_1.p2_O.x - laa_1.p1.x) * (laa_1.p2_O.x - laa_1.p1.x);
    r2_2 = double(laa_2.p2_O.y - laa_2.p1.y) * (laa_2.p2_O.y - laa_2.p1.y) + (laa_2.p2_O.x - laa_2.p1.x) * (laa_2.p2_O.x - laa_2.p1.x);
    d_o1o2 = sqrt(double(laa_1.p2_O.y - laa_2.p2_O.y) * (laa_1.p2_O.y - laa_2.p2_O.y) + (laa_1.p2_O.x - laa_2.p2_O.x) * (laa_1.p2_O.x - laa_2.p2_O.x));

    double r1 = sqrt(r1_2);
    double r2 = sqrt(r2_2);

    // 2圆外离或者内含
    if (d_o1o2 - (r1 + r2) > 1e-6 || fabs(r1 - r2) - d_o1o2 > 1e-6) return 0;

    D = (double)-2.0 * laa_1.p2_O.x;
    E = (double)-2.0 * laa_1.p2_O.y;
    F = double(laa_1.p2_O.x) * laa_1.p2_O.x + laa_1.p2_O.y * laa_1.p2_O.y - r1_2;
    D1 = (double)-2.0 * laa_2.p2_O.x;
    E1 = (double)-2.0 * laa_2.p2_O.y;
    F1 = double(laa_2.p2_O.x) * laa_2.p2_O.x + laa_2.p2_O.y * laa_2.p2_O.y - r2_2;

    if (Equal_Float(laa_1.p2_O.y, laa_2.p2_O.y))	// E1 == E的情况下
    {
        x1 = x2 = double(F1 - F) / (D - D1);

        a = 1.0;
        b = E;
        c = (double)x1 * x1 + D * x1 + F;
        Var = double(b * b - 4.0 * a * c);

        // 一元二次方程无解
        if (Var < 0) return 0;


        y1 = (-b + sqrt(double(Var))) * 0.5 / a;
        y2 = (-b - sqrt(double(Var))) * 0.5 / a;
    }
    else
    {
        a = double(1.0 + (D - D1) * (D - D1) / (E1 - E) / (E1 - E));
        b = double(2.0 * (F - F1) * (D - D1) / (E1 - E) / (E1 - E)) + D + E * (D - D1) / (E1 - E);
        c = double((F - F1) * (F - F1) / (E1 - E) / (E1 - E)) + E * (F - F1) / (E1 - E) + F;
        Var = double(b * b - 4.0 * a * c);

        // 一元二次方程无解
        if (Var < 0) return 0;

        x1 = (-b + sqrt(double(Var))) * 0.5 / a;
        x2 = (-b - sqrt(double(Var))) * 0.5 / a;

        y1 = (F - F1 + (D - D1) * x1) / (E1 - E);
        y2 = (F - F1 + (D - D1) * x2) / (E1 - E);
    }

    pIntersection[0].x = x1;
    pIntersection[0].y = y1;
    pIntersection[1].x = x2;
    pIntersection[1].y = y2;
    laa_1.angle = laa_1Angle;
    laa_2.angle = laa_2Angle;
    // 判断点是否在圆弧上
    bool p1IsInArc = false;
    bool p2IsInArc = false;
    if (pIntersection[0] == laa_1.p1 && pIntersection[0] == laa_2.p1)
    {
        p1IsInArc = true;
    }
    if (pIntersection[1] == laa_1.p1 && pIntersection[1] == laa_2.p1)
    {
        p2IsInArc = true;
    }
    if (p1IsInArc && p2IsInArc) return 2;

    if (fnPointOnArc(laa_2, pIntersection[0]) && fnPointOnArc(laa_2, pIntersection[1])
        && fnPointOnArc(laa_1, pIntersection[0]) && fnPointOnArc(laa_1, pIntersection[1]))
    {
        if (pIntersection[0] == pIntersection[1])
        {
            return 1;
        }
        return 2;
    }
    else if (p1IsInArc || (fnPointOnArc(laa_2, pIntersection[0]) && fnPointOnArc(laa_1, pIntersection[0])))
    {
        pIntersection[0].x = x1;
        pIntersection[0].y = y1;
        return 1;
    }
    else if (p2IsInArc || (fnPointOnArc(laa_2, pIntersection[1]) && fnPointOnArc(laa_1, pIntersection[1])))
    {
        pIntersection[0].x = x2;
        pIntersection[0].y = y2;
        return 1;
    }
    return 0;
}

bool getCrossPoint(const Line& __line1, const Line& __line2, INNER::Point& __crossPoint)
{
    INNER::Point l1p1 = __line1.start;
    INNER::Point l1p2 = __line1.end;
    INNER::Point l2p1 = __line2.start;
    INNER::Point l2p2 = __line2.end;
    if (doubleEqualTo(l1p1.x, l1p2.x) && doubleEqualTo(l2p1.x, l2p2.x)) return false;
    bool startOnLine = isPointOnLine(__line1.start, __line2);
    bool endOnLine = isPointOnLine(__line1.end, __line2);
    if (startOnLine)
    {
        __crossPoint = __line1.start;
        return true;
    }
    if (endOnLine)
    {
        __crossPoint = __line1.end;
        return true;
    }
    startOnLine = isPointOnLine(__line2.start, __line1);
    endOnLine = isPointOnLine(__line2.end, __line1);
    if (startOnLine)
    {
        __crossPoint = __line2.start;
        return true;
    }
    if (endOnLine)
    {
        __crossPoint = __line2.end;
        return true;
    }
    if (!doubleEqualTo(l1p1.x, l1p2.x) && !doubleEqualTo(l2p1.x, l2p2.x))
    {
        double k1 = (l1p1.y - l1p2.y) / (l1p1.x - l1p2.x);
        double k2 = (l2p1.y - l2p2.y) / (l2p1.x - l2p2.x);
        if (doubleEqualTo(k1, k2))
        {
            if (l1p1 == l2p1 || l1p1 == l2p2)
            {
                __crossPoint.x = l1p1.x;
                __crossPoint.y = l1p1.y;
                return true;
            }
            if (l1p2 == l2p1 || l1p2 == l2p2)
            {
                __crossPoint.x = l1p2.x;
                __crossPoint.y = l1p2.y;
                return true;
            }
            if (l2p1 == l1p1 || l2p1 == l1p2)
            {
                __crossPoint.x = l2p1.x;
                __crossPoint.y = l2p1.y;
                return true;
            }
            if (l2p2 == l1p1 || l2p2 == l1p2)
            {
                __crossPoint.x = l2p2.x;
                __crossPoint.y = l2p2.y;
                return true;
            }
            return false;
        }
    }
    double A1 = l1p1.y - l1p2.y;
    double B1 = l1p2.x - l1p1.x;
    double C1 = l1p1.x * l1p2.y - l1p2.x * l1p1.y;
    double A2 = l2p1.y - l2p2.y;
    double B2 = l2p2.x - l2p1.x;
    double C2 = l2p1.x * l2p2.y - l2p2.x * l2p1.y;
    double x = 0.0;
    double y = 0.0;
    bool special = false;
    if (doubleEqualTo(A1, 0.0))
    {
        y = l1p1.y;
        x = (C2 + B2 * y) / A2 * -1;
        special = true;
    }
    if (doubleEqualTo(l1p1.x, l1p2.x))
    {
        x = l1p1.x;
        y = (C2 + A2 * x) / B2 * -1;
        special = true;
    }
    if (doubleEqualTo(l2p1.x, l2p2.x))
    {
        x = l2p1.x;
        y = (C1 + A1 * x) / B1 * -1;
        special = true;
    }
    if (!special)
    {
        double x1 = __line1.start.x;
        double y1 = __line1.start.y;
        double x2 = __line1.end.x;
        double y2 = __line1.end.y;
        double x3 = __line2.start.x;
        double y3 = __line2.start.y;
        double x4 = __line2.end.x;
        double y4 = __line2.end.y;

        double t = ((x3 - x1) * (y4 - y3) - (y3 - y1) * (x4 - x3)) / ((x2 - x1) * (y4 - y3) - (y2 - y1) * (x4 - x3));
        x = x1 + t * (x2 - x1);
        y = y1 + t * (y2 - y1);
    }

    double y1Max = l1p1.y;
    double y1Min = l1p2.y;
    double x1Max = l1p1.x;
    double x1Min = l1p2.x;
    double y2Max = l2p1.y;
    double y2Min = l2p2.y;
    double x2Max = l2p1.x;
    double x2Min = l2p2.x;
    if (y1Max < y1Min) std::swap(y1Max, y1Min);
    if (x1Max < x1Min) std::swap(x1Max, x1Min);
    if (y2Max < y2Min) std::swap(y2Max, y2Min);
    if (x2Max < x2Min) std::swap(x2Max, x2Min);
    if (doubleEqualTo(l1p1.x, l1p2.x))
    {
        if (y > y1Max || y < y1Min) return false;
    }
    else
    {
        if (x > x1Max || x < x1Min) return false;
    }
    if (doubleEqualTo(l2p1.x, l2p2.x))
    {
        if (y > y2Max || y < y2Min) return false;
    }
    else
    {
        if (x > x2Max || x < x2Min) return false;
    }
    __crossPoint.x = x;
    __crossPoint.y = y;
    return true;
}

uint8_t getCirPoint(const Line& __line, double __radius, const INNER::Point& __center, bool __fixLength, INNER::Point* __outPoints)
{
    uint8_t crossPointNum = 0;
    INNER::Point aux1 = __line.start;
    INNER::Point aux2 = __line.end;
    INNER::Point outPoints[3];
    //直线斜率不存在，线段垂直于X轴
    if (doubleEqualTo(aux1.x, aux2.x) && !doubleEqualTo(aux1.y, aux2.y))
    {
        if (fabs(__center.x - aux1.x) < __radius)
        {
            crossPointNum = 2;
            double y = sqrt(__radius * __radius - ((aux1.x - __center.x) * (aux1.x - __center.x)));
            outPoints[0].x = aux1.x;
            outPoints[0].y = __center.y + y;
            outPoints[1].x = aux1.x;
            outPoints[1].y = __center.y - y;
        }
        else if (doubleEqualTo(fabs(__center.x - aux1.x), __radius))
        {
            crossPointNum = 1;
            outPoints[0].x = aux1.x;
            outPoints[0].y = __center.y;
            outPoints[1].x = outPoints[0].x;
            outPoints[1].y = outPoints[0].y;
        }
    }
    //两点重合
    else if (doubleEqualTo(aux1.y, aux2.y) && doubleEqualTo(aux1.x, aux2.x))
    {
        outPoints[0].x = aux1.x;
        outPoints[0].y = aux1.y;
        outPoints[1].x = aux2.x;
        outPoints[1].y = aux2.y;
    }
    //直线斜率为0，平行于X轴
    else if (doubleEqualTo(aux1.y, aux2.y) && !doubleEqualTo(aux1.x, aux2.x))
    {
        double area = fabs((__center.y) - (aux1.y));
        if (area <= __radius)
        {
            crossPointNum = 2;
            double x = sqrt(__radius * __radius - (aux1.y - __center.y) * (aux1.y - __center.y));
            outPoints[0].x = __center.x + x;
            outPoints[0].y = aux1.y;
            outPoints[1].x = __center.x - x;
            outPoints[1].y = aux1.y;
        }
    }
    else
    {
        double k = (aux2.y - aux1.y) / (aux2.x - aux1.x);
        double b = aux2.y - k * (aux2.x);
        double del = 4 * pow((k * b - __center.x - k * (__center.y)), 2) - 4 * (1 + k * k) * (pow((__center.x), 2) + pow((b - __center.y), 2) - __radius * __radius);
        if (del > 0)
        {
            crossPointNum = 2;
            double tmp = 2 * (k * b - __center.x - k * __center.y);
            outPoints[0].x = (-tmp + sqrt(del)) / (2 * (1 + k * k));
            outPoints[0].y = k * (outPoints[0].x) + b;
            outPoints[1].x = (-tmp - sqrt(del)) / (2 * (1 + k * k));
            outPoints[1].y = k * (outPoints[1].x) + b;
        }
    }
    if (doubleEqualTo(outPoints[0].x, outPoints[1].x) && doubleEqualTo(outPoints[0].y, outPoints[1].y))
    {
        if (crossPointNum == 2) crossPointNum = 1;
    }
    if (__fixLength)
    {
        double xMin = aux1.x;
        double xMax = aux2.x;
        double yMin = aux1.y;
        double yMax = aux2.y;
        if (xMin > xMax) std::swap(xMin, xMax);
        if (yMin > yMax) std::swap(yMin, yMax);
        size_t id = 0;
        size_t count = crossPointNum;
        for (size_t i = 0; i < count; ++i)
        {
            if (doubleEqualTo(aux1.x, aux2.x))
            {
                if (outPoints[id].y > yMax || outPoints[id].y < yMin)
                {
                    crossPointNum -= 1;
                    if (id == 0)
                    {
                        memcpy(outPoints, outPoints + 1, sizeof(INNER::Point));
                    }
                    else
                    {
                        memcpy(outPoints + 1, outPoints, sizeof(INNER::Point));
                    }
                }
                else
                {
                    id += 1;
                }
            }
            else
            {
                if (outPoints[id].x > xMax + 0.0001 || outPoints[id].x < xMin - 0.0001)
                {
                    crossPointNum -= 1;
                    if (id == 0)
                    {
                        memcpy(outPoints, outPoints + 1, sizeof(INNER::Point));
                    }
                    else
                    {
                        memcpy(outPoints + 1, outPoints, sizeof(INNER::Point));
                    }
                }
                else
                {
                    id += 1;
                }
            }
        }
    }
    if (__outPoints != nullptr)
    {
        memcpy(__outPoints, outPoints, sizeof(INNER::Point) * 2);
    }
    return crossPointNum;
}

bool getPerpCrossPoint(const Line& __line, const INNER::Point& __point, INNER::Point& __crossPoint)
{
    double x1 = __line.start.x, y1 = __line.start.y;
    double x2 = __line.end.x, y2 = __line.end.y;
    double xp = __point.x, yp = __point.y;
    double A = y1 - y2;
    double B = x2 - x1;
    double C = x1 * y2 - x2 * y1;
    double x = 0.0, y = 0.0;
    bool special = false;
    if (doubleEqualTo(A, 0.0))
    {
        x = xp;
        y = y1;
        special = true;
    }
    if (doubleEqualTo(B, 0.0))
    {
        x = x1;
        y = yp;
        special = true;
    }
    if (!special)
    {
        x = (std::pow(B, 2) * xp - A * C - A * B * yp) / (std::pow(A, 2) + std::pow(B, 2));
        y = (A * x + C) / B * -1;
    }
    double xMin = x1;
    double xMax = x2;
    double yMin = y1;
    double yMax = y2;
    if (xMin > xMax) std::swap(xMin, xMax);
    if (yMin > yMax) std::swap(yMin, yMax);
    if (doubleEqualTo(x1, x2))
    {
        if ((yMin - y) > TOL || (y - yMax) > TOL) return false;
    }
    else
    {
        if ((xMin - x) > TOL || (x - xMax) > TOL) return false;
    }
    __crossPoint.x = x;
    __crossPoint.y = y;
    return true;
}


//线段与线段是否相交
uint8_t isCross(const INNER::Section& sec1, const INNER::Section& sec2, std::vector<INNER::Point>& __crossPoints)
{
    uint8_t ret = 0;
    auto section1 = sec1;
    auto section2 = sec2;
    __crossPoints.clear();
    if (sec1.pathType == INNER::PathType::LINE && sec2.pathType == INNER::PathType::LINE)
    {
        INNER::Point crossPoint;
        Line line1(sec1.start, sec1.end);
        Line line2(sec2.start, sec2.end);
        if (getCrossPoint(line1, line2, crossPoint))
        {
            __crossPoints.push_back(crossPoint);
            ret = 1;
        }
    }
    else if ((sec1.pathType == INNER::PathType::CLOCKWISE_ARC || sec1.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
        && (sec2.pathType == INNER::PathType::CLOCKWISE_ARC || sec2.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC))
    {
        writeArcInfo(section1);
        writeArcInfo(section2);
        strLineAndArc arc1;
        strLineAndArc arc2;
        arc1.angle = section1.dAngleStart - section1.dAngleEnd;
        arc1.p1 = section1.start;
        arc1.p2_O = section1.center;

        arc2.angle = section2.dAngleStart - section2.dAngleEnd;
        arc2.p1 = section2.start;
        arc2.p2_O = section2.center;
        INNER::Point res[2];
        auto pts = twoArcIntersect(arc1, arc2, res);
        for (int i = 0; i < pts; ++i)
        {
            __crossPoints.push_back(res[i]);
            ret = 1;
        }
    }
    else
    {
        Line line;
        double radius = 0.0;
        INNER::Point center;
        INNER::Point res[2];
        strLineAndArc arc;
        arc.type = LAAI_ARC;
        INNER::Point absFixPoint;
        if (sec1.pathType == INNER::PathType::LINE)
        {
            writeArcInfo(section2);
            line.start = sec1.start;
            line.end = sec1.end;
            radius = section2.longRadius;
            center = section2.center;
            arc.angle = section2.dAngleStart - section2.dAngleEnd;
            arc.p1 = section2.start;
            arc.p2_O = center;
            if (line.start == section2.start || line.start == section2.end)
            {
                absFixPoint = line.start;
            }
            else if (line.end == section2.start || line.end == section2.end)
            {
                absFixPoint = line.end;
            }
        }
        else
        {
            writeArcInfo(section1);
            line.start = sec2.start;
            line.end = sec2.end;
            radius = section1.longRadius;
            center = section1.center;
            arc.angle = section1.dAngleStart - section1.dAngleEnd;
            arc.p1 = section1.start;
            arc.p2_O = center;
            if (line.start == section1.start || line.start == section1.end)
            {
                absFixPoint = line.start;
            }
            else if (line.end == section1.start || line.end == section1.end)
            {
                absFixPoint = line.end;
            }
        }
        size_t crossNum = getCirPoint(line, radius, center, true, res);
        if (absFixPoint.x != DBL_MAX)
        {
            if (crossNum == 0)
            {
                if (NotEqual_Float(absFixPoint.x, DBL_MAX))
                {
                    crossNum = 1;
                    res[0] = absFixPoint;
                }
            }
            else if (crossNum == 1)
            {
                if (distance(res[0], absFixPoint) > 1e-2)
                {
                    crossNum = 2;
                    res[1] = absFixPoint;
                }
                else
                {
                    res[0] = absFixPoint;
                }
            }
            else
            {
                auto dist1 = distance(absFixPoint, res[0]);
                auto dist2 = distance(absFixPoint, res[1]);
                if (dist1 < dist2)
                {
                    res[0] = absFixPoint;
                }
                else
                {
                    res[1] = absFixPoint;
                }
            }
        }
        for (size_t i = 0; i < crossNum; i++)
        {
            if (fnPointOnArc(arc, res[i]))
            {
                __crossPoints.push_back(res[i]);
                ret = 1;
            }
        }
    }

    //去除首尾相连的线段
    // for (int i = 0; i < __crossPoints.size(); ++i)
    // {
    //     if (isSameCrossPoint(__crossPoints[i], sec1.start) ||
    //         isSameCrossPoint(__crossPoints[i], sec1.end) ||
    //         isSameCrossPoint(__crossPoints[i], sec2.start) ||
    //         isSameCrossPoint(__crossPoints[i], sec2.end))
    //     {
    //         __crossPoints.erase(__crossPoints.begin() + i);
    //         i -= 1;
    //     }
    // }
    // if (__crossPoints.empty()) ret = 0;
    return ret;
}

//线段与实体是否相交
uint8_t isCross(const INNER::Section& sec, const INNER::Entity& entity, std::vector<INNER::Point>& __crossPoints, double tol = 1e-4)
{
    std::vector<INNER::Point> crossPointsTol;
    std::vector<INNER::Point> crossPoints;
    uint8_t ret = 0;
    __crossPoints.clear();
    bool samePoint = false;
    for (const auto& section : entity.sections)
    {
        if (isCross(sec, section, crossPoints))
        {
            ret = 1;
            for (const auto& pt1 : crossPoints)
            {
                samePoint = false;
                for (const auto& pt2 : crossPointsTol)
                {
                    if (distance(pt1, pt2) < tol)
                    {
                        samePoint = true;
                        break;
                    }
                }
                if (!samePoint)
                {
                    crossPointsTol.push_back(pt1);
                }
            }
        }
    }
    __crossPoints = crossPointsTol;
    return ret;
}

//实体与实体是否相交
uint8_t isCross(const INNER::Entity& entity1, const INNER::Entity& entity2, std::vector<INNER::Point>& __crossPoints, double tol = 1e-4)
{
    uint8_t ret = 0;
    std::vector<INNER::Point> crossPointsTol;
    std::vector<INNER::Point> crossPoints;
    __crossPoints.clear();
    bool samePoint = false;
    for (const auto& sec : entity1.sections)
    {
        if (isCross(sec, entity2, crossPoints))
        {
            ret = 1;
            for (const auto& pt1 : crossPoints)
            {
                samePoint = false;
                for (const auto& pt2 : crossPointsTol)
                {
                    if (distance(pt1, pt2) < tol)
                    {
                        samePoint = true;
                        break;
                    }
                }
                if (!samePoint)
                {
                    crossPointsTol.push_back(pt1);
                }
            }
        }
    }
    __crossPoints = crossPointsTol;
    return ret;
}

void getMapBlkThreadRange(uint8_t __tid, uint64_t& __low, uint64_t& __high)
{
    if (__tid < 2)
    {
        __low = 0;
        __high = g_rawData->entities.size() * 0.2;
    }
    else
    {
        uint64_t low = 0;
        uint64_t high = 0;
        getMapBlkThreadRange(__tid - 1, low, high);
        __low = high + 1;
        if (__low >= g_rawData->entities.size()) __low = g_rawData->entities.size() - 1;
        __high = __low + g_rawData->entities.size() * 0.2;
        if (__high <= __low) __high = __low + 1;
        if (__high >= g_rawData->entities.size()) __high = g_rawData->entities.size() - 1;
        if (__low <= high) __low = UINT64_MAX;
    }
}

void getMapBlkThreadRangeOut(uint8_t __tid, uint64_t& __low, uint64_t& __high)
{
    if (__tid < 2)
    {
        __low = 0;
        __high = g_data->entities.size() * 0.2;
    }
    else
    {
        uint64_t low = 0;
        uint64_t high = 0;
        getMapBlkThreadRangeOut(__tid - 1, low, high);
        __low = high + 1;
        if (__low >= g_data->entities.size()) __low = g_data->entities.size() - 1;
        __high = __low + g_data->entities.size() * 0.2;
        if (__high <= __low) __high = __low + 1;
        if (__high >= g_data->entities.size()) __high = g_data->entities.size() - 1;
        if (__low <= high) __low = UINT64_MAX;
    }
}

bool isInsideScreen(const INNER::Point& __pt1, const INNER::Point& __pt2)
{
    INNER::Point bottomLeft = __pt1;
    INNER::Point upperRight = __pt2;
    double left = m_bottomLeft.x;
    double top = m_upperRight.y;
    double width = m_upperRight.x;
    double height = m_bottomLeft.y;
    if (bottomLeft.x > upperRight.x) std::swap(bottomLeft, upperRight);
    if (bottomLeft.y > upperRight.y) std::swap(bottomLeft.y, upperRight.y);

    if (fabs(__pt1.z - __pt2.z) < 0.000001)
    {
        if (sqrt(pow(__pt1.x - __pt2.x, 2) + pow(__pt1.y - __pt2.y, 2)) < 0.000001)
        {
            if (__pt1.x < width && __pt1.x > left && __pt1.y > height && __pt1.y < top)
            {
                return true;
            }
            return false;
        }
    }

    INNER::Point crossPoint;
    Line entEdge[4];
    Line srnEdge[4];
    entEdge[0] = Line(INNER::Point(bottomLeft.x, upperRight.y), INNER::Point(upperRight.x, upperRight.y));
    entEdge[1] = Line(INNER::Point(upperRight.x, upperRight.y), INNER::Point(upperRight.x, bottomLeft.y));
    entEdge[2] = Line(INNER::Point(upperRight.x, bottomLeft.y), INNER::Point(bottomLeft.x, bottomLeft.y));
    entEdge[3] = Line(INNER::Point(bottomLeft.x, bottomLeft.y), INNER::Point(bottomLeft.x, upperRight.y));

    srnEdge[0] = Line(INNER::Point(left, top), INNER::Point(width, top));
    srnEdge[1] = Line(INNER::Point(width, top), INNER::Point(width, height));
    srnEdge[2] = Line(INNER::Point(width, height), INNER::Point(left, height));
    srnEdge[3] = Line(INNER::Point(left, height), INNER::Point(left, top));


    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 4; ++j)
        {
            if (getCrossPoint(entEdge[i], srnEdge[j], crossPoint))
            {
                return true;
            }
        }
    }

    INNER::Point points[4];
    points[0] = INNER::Point(bottomLeft.x, upperRight.y);
    points[1] = INNER::Point(upperRight.x, upperRight.y);
    points[2] = INNER::Point(upperRight.x, bottomLeft.y);
    points[3] = INNER::Point(bottomLeft.x, bottomLeft.y);
    for (int i = 0; i < 4; ++i)
    {
        if (points[i].x < width && points[i].x > left && points[i].y > height && points[i].y < top)
        {
            return true;
        }
    }

    points[0] = INNER::Point(left, top);
    points[1] = INNER::Point(width, top);
    points[2] = INNER::Point(width, height);
    points[3] = INNER::Point(left, height);
    for (int i = 0; i < 4; ++i)
    {
        if (points[i].x < upperRight.x && points[i].x > bottomLeft.x && points[i].y > bottomLeft.y && points[i].y < upperRight.y)
        {
            return true;
        }
    }
    return false;
}

std::pair<uint64_t, uint64_t> getMapBlock(const INNER::Point& __pt)
{
    std::pair<uint64_t, uint64_t> ret;
    double dFirst = (__pt.y - m_bottomLeft.y) / m_mapBlockH;
    double dSecond = (__pt.x - m_bottomLeft.x) / m_mapBlockW;
    int64_t nFirst = dFirst;
    int64_t nSecond = dSecond;
    double floorFirst = nFirst;
    double ceillingFirst = nFirst + 1;
    double floorSecond = nSecond;
    double ceillingSecond = nSecond + 1;
    int64_t first = floorFirst;
    if (fabs(dFirst - ceillingFirst) < 1e-6) first = ceillingFirst;
    int64_t second = floorSecond;
    if (fabs(dSecond - ceillingSecond) < 1e-6) second = ceillingSecond;

    if (first < 0) first = 0;
    if (second < 0) second = 0;
    if (first >= BLOCK_MAP_COLUMN) first = BLOCK_MAP_COLUMN - 1;
    if (second >= BLOCK_MAP_ROW) second = BLOCK_MAP_ROW - 1;
    ret.first = first;
    ret.second = second;
    return ret;
}

std::vector<LineBlock> getLineBlocks(const INNER::Point& __bottomLeft, const INNER::Point& __upperLeft)
{
    std::vector<LineBlock> ret;
    if (isInsideScreen(__bottomLeft, __upperLeft))
    {
        auto bottomLeftBlk = getMapBlock(__bottomLeft);
        auto upperRightBlk = getMapBlock(__upperLeft);
        LineBlock lineBlock;
        for (uint64_t i = bottomLeftBlk.first; i < upperRightBlk.first + 1; ++i)
        {
            for (uint64_t j = bottomLeftBlk.second; j < upperRightBlk.second + 1; ++j)
            {
                lineBlock.line.start.x = m_bottomLeft.x + m_mapBlockW * (j + 1);
                lineBlock.line.start.y = m_bottomLeft.y + m_mapBlockH * i;
                lineBlock.line.end.x = lineBlock.line.start.x;
                lineBlock.line.end.y = lineBlock.line.start.y + m_mapBlockH;
                lineBlock.mapBlocks[0].first = i;
                lineBlock.mapBlocks[0].second = j;
                if (j != upperRightBlk.second)
                {
                    lineBlock.mapBlocks[1].first = i;
                    lineBlock.mapBlocks[1].second = j + 1;
                    ret.push_back(lineBlock);
                }

                if (i != upperRightBlk.first)
                {
                    lineBlock.line.start = lineBlock.line.end;
                    lineBlock.line.end.x -= m_mapBlockW;
                    lineBlock.mapBlocks[1].first = i + 1;
                    lineBlock.mapBlocks[1].second = j;
                    ret.push_back(lineBlock);
                }
            }
        }
    }
    return ret;
}

void createEntBlkMap(INNER::Entity& ent, MapBlock* blockMap)
{
    std::vector<LineBlock> lineBlocks;
    uint64_t secId = 0;
    bool isCross = false;
    bool allIn = false;
    ent.vecMapBlkData.clear();
    for (auto& sec : ent.sections)
    {
        allIn = false;
        lineBlocks = getLineBlocks(sec.ptBottomLeft, sec.ptUpperRight);
        if (lineBlocks.empty())
        {
            LineBlock lnbk;
            lnbk.mapBlocks[0] = getMapBlock(sec.ptBottomLeft);
            lineBlocks.push_back(lnbk);
            allIn = true;
        }
        for (const auto& lnbk : lineBlocks)
        {
            isCross = false;
            if (sec.pathType == INNER::PathType::LINE)
            {
                INNER::Point crossPoint;
                if (getCrossPoint(lnbk.line, Line(sec.start, sec.end), crossPoint))
                {
                    isCross = true;
                }
            }
            else if (sec.pathType <= INNER::PathType::COUNTER_CLOCKWISE_ARC)
            {
                double radius = 0.0;
                INNER::Point center;
                INNER::Point res[2];
                strLineAndArc arc;
                arc.type = LAAI_ARC;

                radius = sec.longRadius;
                center = sec.center;
                arc.angle = sec.dAngleStart - sec.dAngleEnd;
                arc.p1 = sec.start;
                arc.p2_O = center;

                size_t crossNum = getCirPoint(lnbk.line, radius, center, true, res);
                uint8_t realCrossNum = 0;
                for (size_t i = 0; i < crossNum; i++)
                {
                    if (fnPointOnArc(arc, res[i])) ++realCrossNum;
                }
                if (realCrossNum > 0) isCross = true;
            }
            if (isCross || allIn)
            {
                auto section = std::pair<uint64_t, uint64_t>(ent.iImgFlag, secId);
                bool found = false;
                int blockNum = 2;
                if (allIn) blockNum = 1;
                for (int i = 0; i < blockNum; ++i)
                {
                    m_addMapBlkLock.lock();
                    bool added = false;
                    for (auto& entSecs : blockMap[lnbk.mapBlocks[i].first * BLOCK_MAP_ROW + lnbk.mapBlocks[i].second])
                    {
                        if (section.first == entSecs[0].first)
                        {
                            added = true;
                            found = false;
                            for (auto& blkSec : entSecs)
                            {
                                if (blkSec == section)
                                {
                                    found = true;
                                    break;
                                }
                            }
                            if (!found)
                            {
                                entSecs.push_back(section);
                            }
                            break;
                        }
                    }
                    if (!added)
                    {
                        std::vector<std::pair<uint64_t, uint64_t>> entSecs;
                        entSecs.push_back(section);
                        blockMap[lnbk.mapBlocks[i].first * BLOCK_MAP_ROW + lnbk.mapBlocks[i].second].push_back(entSecs);
                    }

                    bool blkIdFound = false;
                    std::pair<uint64_t, uint64_t> blkId(lnbk.mapBlocks[i].first, lnbk.mapBlocks[i].second);
                    for (const auto& id : ent.vecMapBlkData)
                    {
                        if (id == blkId)
                        {
                            blkIdFound = true;
                            break;
                        }
                    }
                    if (!blkIdFound)
                    {
                        ent.vecMapBlkData.push_back(blkId);
                    }
                    m_addMapBlkLock.unlock();
                }
            }
        }
        ++secId;
    }
}

void addMapBlk(uint64_t __low, uint64_t __high)
{
    for (int i = __low; i <= __high; ++i)
    {
        createEntBlkMap(g_rawData->entities[i], m_orgBlockMap);
    }
}

bool trdAlive[5]{false};
void addMapBlkThread1()
{
    if (g_rawData->entities.empty())
    {
        trdAlive[0] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRange(1, low, high);
    if (low == UINT64_MAX)
    {
        trdAlive[0] = false;
        return;
    }
    addMapBlk(low, high);
    trdAlive[0] = false;
}

void addMapBlkThread2()
{
    if (g_rawData->entities.empty())
    {
        trdAlive[1] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRange(2, low, high);
    if (low == UINT64_MAX)
    {
        trdAlive[1] = false;
        return;
    }
    addMapBlk(low, high);
    trdAlive[1] = false;
}

void addMapBlkThread3()
{
    if (g_rawData->entities.empty())
    {
        trdAlive[2] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRange(3, low, high);
    if (low == UINT64_MAX)
    {
        trdAlive[2] = false;
        return;
    }
    addMapBlk(low, high);
    trdAlive[2] = false;
}

void addMapBlkThread4()
{
    if (g_rawData->entities.empty())
    {
        trdAlive[3] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRange(4, low, high);
    if (low == UINT64_MAX)
    {
        trdAlive[3] = false;
        return;
    }
    addMapBlk(low, high);
    trdAlive[3] = false;
}

void addMapBlkThread5()
{
    if (g_rawData->entities.empty())
    {
        trdAlive[4] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRange(5, low, high);
    if (low == UINT64_MAX)
    {
        trdAlive[4] = false;
        return;
    }
    addMapBlk(low, high);
    trdAlive[4] = false;
}

void reverseEnt(INNER::Entity& entity)
{
    std::reverse(entity.sections.begin(), entity.sections.end());
    for (auto& sec : entity.sections)
    {
        std::swap(sec.start, sec.end);
        if (sec.pathType == INNER::PathType::CLOCKWISE_ARC)
        {
            sec.pathType = INNER::PathType::COUNTER_CLOCKWISE_ARC;
        }
        else if (sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
        {
            sec.pathType = INNER::PathType::CLOCKWISE_ARC;
        }
        std::swap(sec.dAngleStart, sec.dAngleEnd);
        sec.dRotateAngle *= -1;
    }
}

std::vector<uint64_t> getBlockEntities(const INNER::Point& __point, MapBlock* blockMap)
{
    auto mapBlk = getMapBlock(__point);
    std::vector<uint64_t> ret;
    std::map<uint64_t, uint8_t> entMapTemp;
    //中
    for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //左
    for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //左上
    for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second + 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //上
    for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second + 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //右上
    for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second + 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //右
    for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //右下
    for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second - 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //下
    for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second - 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    //左下
    for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second - 1])
    {
        entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
    }
    for (const auto& entIdx : entMapTemp)
    {
        ret.push_back(entIdx.first);
    }
    return ret;
}

std::vector<uint64_t> getBlockEntities(const INNER::Entity __ent, MapBlock* blockMap)
{
    std::map<uint64_t, uint8_t> entMapTemp;
    std::vector<uint64_t> ret;
    for (const auto& mapBlk : __ent.vecMapBlkData)
    {
        //中
        for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //左
        for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //左上
        for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second + 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //上
        for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second + 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //右上
        for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second + 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //右
        for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //右下
        for (const auto& entSec : blockMap[(mapBlk.first + 1) * BLOCK_MAP_ROW + mapBlk.second - 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //下
        for (const auto& entSec : blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second - 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }
        //左下
        for (const auto& entSec : blockMap[(mapBlk.first - 1) * BLOCK_MAP_ROW + mapBlk.second - 1])
        {
            entMapTemp.insert(std::map<uint64_t, uint8_t>::value_type(entSec[0].first - 1, 0));
        }

    }
    for (const auto& entIdx : entMapTemp)
    {
        ret.push_back(entIdx.first);
    }
    return ret;
}

void clearEntBlkMap(INNER::Entity& entity)
{
    for (const auto& mapBlk : entity.vecMapBlkData)
    {
        for (auto iter = m_blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second].begin(); iter != m_blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second].end(); ++iter)
        {
            if (iter->begin()->first == entity.iImgFlag)
            {
                m_blockMap[mapBlk.first * BLOCK_MAP_ROW + mapBlk.second].erase(iter);
                break;
            }
        }
    }
    entity.vecMapBlkData.clear();
}

//getPoint2D
//获取直线/圆弧上一点
void getMidPoint(const INNER::Point& __inPoint, const INNER::Point& __refPoint, const INNER::Point& __center, INNER::PathType __type, double __length, INNER::Point& __outPoint)
{
    double length = pow(pow((__refPoint.x - __inPoint.x), 2) + pow((__refPoint.y - __inPoint.y), 2), 0.5);
    if (doubleEqualTo(length, 0.0))
    {
        if (__type == INNER::PathType::LINE)
        {
            __outPoint = __inPoint;
            return;
        }
    }

    if (__type == INNER::PathType::LINE)
    {
        double y = (__refPoint.y - __inPoint.y) / length * __length + __inPoint.y;
        double x = (__refPoint.x - __inPoint.x) / length * __length + __inPoint.x;
        __outPoint.x = x;
        __outPoint.y = y;
    }
    else if (__type == INNER::PathType::CLOCKWISE_ARC || __type == INNER::PathType::COUNTER_CLOCKWISE_ARC)
    {
        auto radius = pow(pow((__inPoint.x - __center.x), 2) + pow((__inPoint.y - __center.y), 2), 0.5);
        double angle = __length / radius;
        bool specail = false;
        double angle1 = 0.0;
        double y1 = abs(__inPoint.y - __center.y);
        double x1 = abs(__inPoint.x - __center.x);
        if (doubleEqualTo(y1, 0.0) && __inPoint.x - __center.x > 0)
        {
            specail = true;
            angle1 = 0.0;
        }
        else if (doubleEqualTo(x1, 0.0) && __inPoint.y - __center.y > 0)
        {
            specail = true;
            angle1 = PI * 0.5;
        }
        else if (doubleEqualTo(y1, 0.0) && __inPoint.x - __center.x < 0)
        {
            specail = true;
            angle1 = PI;
        }
        else if (doubleEqualTo(x1, 0.0) && __inPoint.y - __center.y < 0)
        {
            specail = true;
            angle1 = PI * 1.5;
        }
        if (!specail)
        {
            angle1 = atan(y1 / x1);
            if (__inPoint.x - __center.x < 0 && __inPoint.y - __center.y > 0)
            {
                angle1 = PI - angle1;
            }
            else if (__inPoint.x - __center.x < 0 && __inPoint.y - __center.y < 0)
            {
                angle1 = PI + angle1;
            }
            else if (__inPoint.x - __center.x > 0 && __inPoint.y - __center.y < 0)
            {
                angle1 = 2 * PI - angle1;
            }
        }

        double angle2 = 0.0;
        if (__type == INNER::PathType::CLOCKWISE_ARC)
        {
            if (angle1 > angle)
            {
                angle2 = angle1 - angle;
            }
            else
            {
                angle2 = 2 * PI - (angle - angle1);
            }
        }
        else
        {
            if (angle1 + angle > 2 * PI)
            {
                angle2 = angle - (2 * PI - angle1);
            }
            else
            {
                angle2 = angle1 + angle;
            }
        }

        double x2 = cos(angle2) * radius + __center.x;
        double y2 = sin(angle2) * radius + __center.y;
        __outPoint.x = x2;
        __outPoint.y = y2;
    }
}

void adjustEnt(INNER::Entity& __ent, double jointTol)
{
    if (__ent.sections.size() > 1)
    {
        for (size_t i = 0; i < __ent.sections.size(); ++i)
        {
            if (i == 0)
            {
                if (distance(__ent.sections.back().end, __ent.sections[0].start) < 1e-4)
                {
                    __ent.sections[0].start = __ent.sections.back().end;
                }
            }
            else
            {
                __ent.sections[i].start = __ent.sections[i - 1].end;
            }
        }
        double dist1 = distance(__ent.sections[0].start, __ent.sections.back().end);
        double dist2 = distance(__ent.sections[0].end, __ent.sections.back().end);
        double dist3 = distance(__ent.sections[0].start, __ent.sections.back().start);
        if (dist1 < jointTol && dist2 > jointTol && dist3 > dist1)
        {
            INNER::Point midPoint;
            INNER::Point orgEndPoint;
            double cx, cy, r = 0.0;
            orgEndPoint = __ent.sections.back().end;
            __ent.sections.back().end = __ent.sections[0].start;
            double prevArcLength, newArcLength = 0.0;
            if (__ent.sections.back().pathType == INNER::CLOCKWISE_ARC || __ent.sections.back().pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                getMidPoint(__ent.sections.back().start, orgEndPoint, __ent.sections.back().center, __ent.sections.back().pathType, __ent.sections.back().dLength * 0.5, midPoint);
                circleFromThreePoints(__ent.sections.back().start, midPoint, __ent.sections.back().end, cx, cy, r);
                prevArcLength = calculateArcLength(__ent.sections.back().center, __ent.sections.back().start, orgEndPoint, __ent.sections.back().pathType);
                __ent.sections.back().center = INNER::Point(cx, cy);
                newArcLength = calculateArcLength(__ent.sections.back().center, __ent.sections.back().start, __ent.sections.back().end, __ent.sections.back().pathType);
                if (fabs(newArcLength - prevArcLength) > 3 * prevArcLength)
                {
                    if (__ent.sections.back().pathType == INNER::CLOCKWISE_ARC)
                    {
                        __ent.sections.back().pathType = INNER::COUNTER_CLOCKWISE_ARC;
                    }
                    else
                    {
                        __ent.sections.back().pathType = INNER::CLOCKWISE_ARC;
                    }
                }
            }
        }

        if (distance(__ent.sections.back().start, __ent.sections[0].start) < distance(__ent.sections.back().end, __ent.sections[0].start))
        {
            reverseEnt(__ent);
        }
    }
}

//#define REVERSE_SEC \

void simplifyEnt(INNER::Entity& __ent)
{
    //跳过单点
    if (__ent.sections.size() == 1)
    {
        if (__ent.sections[0].pathType == INNER::DOT)
        {
            return;
        }
    }
    //去除极小线段
    {
        std::deque<INNER::Section> sections;
        double dist = 0.0;
        for (size_t i = 0; i < __ent.sections.size(); i++)
        {
            dist = distance(__ent.sections[i]);
            if (dist < 0.001)
            {
                if (sections.empty()) continue;
                sections.back().end = __ent.sections[i].end;
                continue;
            }
            sections.push_back(__ent.sections[i]);
        }
        __ent.sections = sections;
    }

    bool closed = false;
    if (__ent.sections.size() > 1)
    {
        if (__ent.sections[0].pathType == INNER::PathType::LINE || __ent.sections.back().pathType == INNER::PathType::LINE)
        {
            if (__ent.sections.back().pathType == INNER::PathType::LINE && __ent.sections.back().pathType == INNER::PathType::LINE)
            {
                if (isPointOnLine(__ent.sections.back().end, Line(__ent.sections[0].start, __ent.sections[0].end)))
                {
                    closed = true;
                }
            }
        }
        else if ((int)__ent.sections[0].pathType < 3 && (int)__ent.sections.back().pathType < 3)
        {
            INNER::Section sec;
            double radius = 0.0;
            INNER::Point center;
            strLineAndArc arc;
            arc.type = LAAI_ARC;

            sec = __ent.sections[0];
            radius = sec.longRadius;
            center = sec.center;
            arc.angle = sec.dAngleStart - sec.dAngleEnd;
            arc.p1 = sec.start;
            arc.p2_O = center;
            if (fnPointOnArc(arc, __ent.sections.back().end))
            {
                closed = true;
            }
        }
    }

    uint64_t shiftId = 1;
    uint64_t refId = 0;
    //以下代码开启时：简化曲线时对首尾进行简化，但原轮廓起点会被改变
    //以下代码屏蔽时：简化曲线时不对首尾进行简化，原轮廓起点不会被改变
    //if (closed) shiftId = 0;

    while (__ent.sections.size() > 1)
    {
        refId = shiftId - 1;
        if (refId > __ent.sections.size() - 1)
        {
            refId = __ent.sections.size() - 1;
        }
        if (__ent.sections[shiftId].pathType == INNER::LINE)
        {
            if (__ent.sections[refId].pathType == INNER::LINE)
            {
                double k1 = lineSlope(__ent.sections[shiftId].start, __ent.sections[shiftId].end, 1e-5);
                double k2 = lineSlope(__ent.sections[refId].start, __ent.sections[refId].end, 1e-5);
                //有工艺的要保留
                bool doArcSimplify = true;
                if ((__ent.sections[shiftId].controls[1].x > 0.5 && __ent.sections[shiftId].controls[1].x < 100) ||
                    (__ent.sections[refId].controls[1].x > 0.5 && __ent.sections[refId].controls[1].x < 100))
                {
                    doArcSimplify = false;
                }
                if (fabs(k1 - k2) < 1e-2 && doArcSimplify)
                {
                    std::vector<FitLineArc> input;
                    std::vector<FitLineArc> output;
                    input.push_back(FitLineArc(FIT_LNE, __ent.sections[shiftId].start, __ent.sections[shiftId].end));
                    input.push_back(FitLineArc(FIT_LNE, __ent.sections[refId].start, __ent.sections[refId].end));
                    auto bounds = getBoundsEx(input);
                    bool plan1 = false;
                    if (distance(input[0].start, bounds[0].start) < 1e-6) plan1 = true;
                    if (distance(input[0].end, bounds[0].start) < 1e-6) plan1 = true;
                    if (distance(input[1].start, bounds[0].start) < 1e-6) plan1 = true;
                    if (distance(input[1].end, bounds[0].start) < 1e-6) plan1 = true;
                    if (plan1)
                    {
                        __ent.sections[shiftId].start = bounds[0].start;
                        __ent.sections[shiftId].end = bounds[1].end;
                    }
                    else
                    {
                        __ent.sections[shiftId].start = bounds[0].end;
                        __ent.sections[shiftId].end = bounds[3].start;
                    }
                    __ent.sections.erase(__ent.sections.begin() + refId);
                    if (refId < shiftId)
                    {
                        shiftId -= 1;
                        refId -= 1;
                    }
                    else
                    {
                        refId -= 1;
                    }
                    if (__ent.sections.size() > 1)
                    {
                        if (shiftId == __ent.sections.size() - 1)
                        {
                            if (distance(__ent.sections[shiftId].start, __ent.sections[refId].end) > distance(__ent.sections[shiftId].end, __ent.sections[refId].end))
                            {
                                std::swap(__ent.sections[shiftId].start, __ent.sections[shiftId].end);
                            }
                        }
                        else
                        {
                            if (distance(__ent.sections[shiftId].end, __ent.sections[shiftId + 1].start) > distance(__ent.sections[shiftId].start, __ent.sections[shiftId + 1].start))
                            {
                                std::swap(__ent.sections[shiftId].start, __ent.sections[shiftId].end);
                            }
                        }
                    }
                }
            }
        }
        else if (__ent.sections[shiftId].pathType <= INNER::COUNTER_CLOCKWISE_ARC)
        {
            if (__ent.sections[refId].pathType == __ent.sections[shiftId].pathType)
            {
                //跳过圆形
                bool doArcSimplify = true;
                if (__ent.sections[shiftId].end == __ent.sections[refId].start)
                {
                    doArcSimplify = false;
                }
                //有工艺的要保留
                if (__ent.sections[shiftId].controls[1].x > 0.5 && __ent.sections[shiftId].controls[1].x < 100 ||
                    __ent.sections[refId].controls[1].x > 0.5 && __ent.sections[refId].controls[1].x < 100)
                {
                    doArcSimplify = false;
                }
                auto dist = distance(__ent.sections[shiftId].center, __ent.sections[refId].center);
                double check = distance(__ent.sections[shiftId].center, __ent.sections[refId].center);
                if (distance(__ent.sections[shiftId].center, __ent.sections[refId].center) < 1e-3 && doArcSimplify)
                {
                    __ent.sections[shiftId].start = __ent.sections[refId].start;
                    __ent.sections.erase(__ent.sections.begin() + refId);
                    if (refId < shiftId)
                    {
                        shiftId -= 1;
                        refId -= 1;
                    }
                    else
                    {
                        refId -= 1;
                    }
                }
            }
        }

        shiftId += 1;
        if (shiftId >= __ent.sections.size())
        {
            break;
        }
    }
}

void connectEnt(INNER::Entity& ent, uint8_t headTail, std::deque<INNER::Entity>& newEnts, uint64_t idx, uint8_t entHeadTail)
{
    double cx, cy, r = 0.0;
    double prevArcLength, newArcLength = 0.0;
    INNER::Point midPoint;
    INNER::Point orgEndPoint;
    if (headTail == 0)
    {
        if (entHeadTail == 0)
        {
            reverseEnt(ent);
            orgEndPoint = ent.sections.back().end;
            ent.sections.back().end = newEnts[idx].sections[0].start;
            if (ent.sections.back().pathType == INNER::CLOCKWISE_ARC || ent.sections.back().pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                getMidPoint(ent.sections.back().start, orgEndPoint, ent.sections.back().center, ent.sections.back().pathType, ent.sections.back().dLength * 0.5, midPoint);
                circleFromThreePoints(ent.sections.back().start, midPoint, ent.sections.back().end, cx, cy, r);
                prevArcLength = calculateArcLength(ent.sections.back().center, ent.sections.back().start, orgEndPoint, ent.sections.back().pathType);
                ent.sections.back().center = INNER::Point(cx, cy);
                newArcLength = calculateArcLength(ent.sections.back().center, ent.sections.back().start, ent.sections.back().end, ent.sections.back().pathType);
                if (fabs(newArcLength - prevArcLength) > 3 * prevArcLength)
                {
                    if (ent.sections.back().pathType == INNER::CLOCKWISE_ARC)
                    {
                        ent.sections.back().pathType = INNER::COUNTER_CLOCKWISE_ARC;
                    }
                    else
                    {
                        ent.sections.back().pathType = INNER::CLOCKWISE_ARC;
                    }
                }
            }
            newEnts[idx].sections.insert(newEnts[idx].sections.begin(), ent.sections.begin(), ent.sections.end());
        }
        else
        {
            orgEndPoint = ent.sections[0].start;
            ent.sections[0].start = newEnts[idx].sections.back().end;
            if (ent.sections[0].pathType == INNER::CLOCKWISE_ARC || ent.sections[0].pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                getMidPoint(orgEndPoint, ent.sections[0].end, ent.sections[0].center, ent.sections[0].pathType, ent.sections[0].dLength * 0.5, midPoint);
                circleFromThreePoints(ent.sections[0].start, midPoint, ent.sections[0].end, cx, cy, r);
                prevArcLength = calculateArcLength(ent.sections[0].center, orgEndPoint, ent.sections[0].end, ent.sections[0].pathType);
                ent.sections[0].center = INNER::Point(cx, cy);
                newArcLength = calculateArcLength(ent.sections[0].center, ent.sections[0].start, ent.sections[0].end, ent.sections[0].pathType);
                if (fabs(newArcLength - prevArcLength) > 3 * prevArcLength)
                {
                    if (ent.sections[0].pathType == INNER::CLOCKWISE_ARC)
                    {
                        ent.sections[0].pathType = INNER::COUNTER_CLOCKWISE_ARC;
                    }
                    else
                    {
                        ent.sections[0].pathType = INNER::CLOCKWISE_ARC;
                    }
                }
            }
            newEnts[idx].sections.insert(newEnts[idx].sections.end(), ent.sections.begin(), ent.sections.end());
        }
    }
    else
    {
        if (entHeadTail == 0)
        {
            orgEndPoint = ent.sections.back().end;
            ent.sections.back().end = newEnts[idx].sections[0].start;
            if (ent.sections.back().pathType == INNER::CLOCKWISE_ARC || ent.sections.back().pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                getMidPoint(ent.sections.back().start, orgEndPoint, ent.sections.back().center, ent.sections.back().pathType, ent.sections.back().dLength * 0.5, midPoint);
                circleFromThreePoints(ent.sections.back().start, midPoint, ent.sections.back().end, cx, cy, r);
                prevArcLength = calculateArcLength(ent.sections.back().center, ent.sections.back().start, orgEndPoint, ent.sections.back().pathType);
                ent.sections.back().center = INNER::Point(cx, cy);
                newArcLength = calculateArcLength(ent.sections.back().center, ent.sections.back().start, ent.sections.back().end, ent.sections.back().pathType);
                if (fabs(newArcLength - prevArcLength) > 3 * prevArcLength)
                {
                    if (ent.sections.back().pathType == INNER::CLOCKWISE_ARC)
                    {
                        ent.sections.back().pathType = INNER::COUNTER_CLOCKWISE_ARC;
                    }
                    else
                    {
                        ent.sections.back().pathType = INNER::CLOCKWISE_ARC;
                    }
                }
            }
            newEnts[idx].sections.insert(newEnts[idx].sections.begin(), ent.sections.begin(), ent.sections.end());
        }
        else
        {
            reverseEnt(ent);

            orgEndPoint = ent.sections[0].start;
            ent.sections[0].start = newEnts[idx].sections.back().end;
            if (ent.sections[0].pathType == INNER::CLOCKWISE_ARC || ent.sections[0].pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                getMidPoint(orgEndPoint, ent.sections[0].end, ent.sections[0].center, ent.sections[0].pathType, ent.sections[0].dLength * 0.5, midPoint);
                circleFromThreePoints(ent.sections[0].start, midPoint, ent.sections[0].end, cx, cy, r);
                prevArcLength = calculateArcLength(ent.sections[0].center, orgEndPoint, ent.sections[0].end, ent.sections[0].pathType);
                ent.sections[0].center = INNER::Point(cx, cy);
                newArcLength = calculateArcLength(ent.sections[0].center, ent.sections[0].start, ent.sections[0].end, ent.sections[0].pathType);
                if (fabs(newArcLength - prevArcLength) > 3 * prevArcLength)
                {
                    if (ent.sections[0].pathType == INNER::CLOCKWISE_ARC)
                    {
                        ent.sections[0].pathType = INNER::COUNTER_CLOCKWISE_ARC;
                    }
                    else
                    {
                        ent.sections[0].pathType = INNER::CLOCKWISE_ARC;
                    }
                }
            }
            newEnts[idx].sections.insert(newEnts[idx].sections.end(), ent.sections.begin(), ent.sections.end());
        }
    }
}

struct JointParam
{
    double dist = 0.0;
    INNER::Entity ent;
    uint8_t headTail = 0;
    uint64_t idx = 0;
    uint8_t entHeadTail = 0;
};

bool connectedAfter(const INNER::Point& cntPt, const INNER::Point& refPt)
{
    if (distance(cntPt, refPt) > 0.0001)
    {
        auto entIdx = getBlockEntities(cntPt, m_orgBlockMap);
        uint64_t containNum = 0;
        auto dist = distance(cntPt, refPt);
        for (const auto& idx : entIdx)
        {
            if (distance(cntPt, g_rawOrgData.entities[idx].sections[0].start) < dist ||
                distance(cntPt, g_rawOrgData.entities[idx].sections.back().end) < dist)
            {
                containNum += 1;
            }
        }

        if (containNum > 1)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}

uint8_t checkDupEnt(INNER::Entity& entErase, uint8_t headTail, INNER::Entity& ent)
{
    std::swap(entErase, ent);
    uint8_t ret = 0;
    uint64_t secIdx = 0;
    INNER::Point checkPoint;
    if (headTail == 0)
    {
        secIdx = 0;
        checkPoint = entErase.sections[secIdx].start;
    }
    else
    {
        secIdx = entErase.sections.size() - 1;
        checkPoint = entErase.sections[secIdx].end;
    }

    uint64_t secCount = 0;
    for (auto& sec : ent.sections)
    {
        if ((int)entErase.sections[secIdx].pathType < 3 && (int)sec.pathType < 3)
        {
            if (entErase.sections[secIdx].pathType == INNER::PathType::LINE)
            {
                if (sec.pathType == INNER::PathType::LINE)
                {
                    if (isPointOnLine(checkPoint, Line(sec.start, sec.end)) ||
                        isPointOnLine(sec.start, Line(entErase.sections[secIdx].start, entErase.sections[secIdx].end)) ||
                        isPointOnLine(sec.end, Line(entErase.sections[secIdx].start, entErase.sections[secIdx].end)))
                    {
                        double k1 = lineSlope(entErase.sections[secIdx].start, entErase.sections[secIdx].end);
                        double k2 = lineSlope(sec.start, sec.end);
                        if (Equal_Float(k1, k2))
                        {
                            if (secCount == 0)
                            {
                                if (isPointOnLine(ent.sections[secCount].start, Line(entErase.sections[secIdx].start, entErase.sections[secIdx].end)))
                                {
                                    ret = 1;
                                    if (headTail == 0)
                                    {
                                        reverseEnt(entErase);
                                    }
                                    ent.sections.insert(ent.sections.begin(), entErase.sections.begin(), entErase.sections.end());
                                    simplifyEnt(ent);
                                    break;
                                }
                            }

                            if (secCount == ent.sections.size() - 1)
                            {
                                if (isPointOnLine(ent.sections[secCount].end, Line(entErase.sections[secIdx].start, entErase.sections[secIdx].end)))
                                {
                                    ret = 1;
                                    if (headTail == 1)
                                    {
                                        reverseEnt(entErase);
                                    }
                                    ent.sections.insert(ent.sections.end(), entErase.sections.begin(), entErase.sections.end());
                                    simplifyEnt(ent);
                                    break;
                                }
                            }
                            bool condition1 = false;
                            bool condition2 = false;
                            uint64_t shift1 = secCount;
                            uint64_t shift2 = 0;
                            int8_t dir1 = 0;
                            int8_t dir2 = 0;
                            if (headTail == 0)
                            {
                                shift2 = 0;
                                dir2 = 1;
                                condition1 = entErase.sections[secIdx].end == ent.sections[secCount].start;
                                condition2 = entErase.sections[secIdx].end == ent.sections[secCount].end;
                                if (condition1)
                                {
                                    dir1 = -1;
                                }
                                else if (condition2)
                                {
                                    dir1 = 1;
                                }
                                else
                                {
                                    continue;
                                }
                            }
                            else
                            {
                                shift2 = entErase.sections.size() - 1;
                                dir2 = -1;
                                condition1 = entErase.sections[secIdx].start == ent.sections[secCount].start;
                                condition2 = entErase.sections[secIdx].start == ent.sections[secCount].end;
                                if (condition1)
                                {
                                    dir1 = -1;
                                }
                                else if (condition2)
                                {
                                    dir1 = 1;
                                }
                                else
                                {
                                    continue;
                                }
                            }

                            while (true)
                            {
                                if (ent.sections[shift1].pathType == entErase.sections[shift2].pathType)
                                {
                                    INNER::Point checkPoint1Start = ent.sections[shift1].start;
                                    INNER::Point checkPoint1End = ent.sections[shift1].end;
                                    INNER::Point checkPoint2Start = entErase.sections[shift2].start;
                                    INNER::Point checkPoint2End = entErase.sections[shift2].end;
                                    if (dir1 < 0)
                                    {
                                        std::swap(checkPoint1Start, checkPoint1End);
                                    }
                                    if (dir2 < 0)
                                    {
                                        std::swap(checkPoint2Start, checkPoint2End);
                                    }

                                    if (checkPoint1Start != checkPoint2Start || checkPoint1End != checkPoint2End)
                                    {
                                        if (shift1 == 0 || shift1 == ent.sections.size() - 1 || shift2 == 0 || shift2 == entErase.sections.size() - 1)
                                        {
                                            double k1 = lineSlope(ent.sections[shift1].start, ent.sections[shift1].end);
                                            double k2 = lineSlope(entErase.sections[shift2].start, entErase.sections[shift2].end);
                                            if (NotEqual_Float(k1, k2))
                                            {
                                                break;
                                            }
                                        }
                                        else
                                        {
                                            break;
                                        }
                                    }
                                }

                                if (dir1 < 0)
                                {
                                    if (shift1 == 0)
                                    {
                                        //连接
                                        break;
                                    }
                                }
                                else
                                {
                                    if (shift1 == ent.sections.size() - 1)
                                    {
                                        //连接
                                        break;
                                    }
                                }
                                shift1 += dir1;

                                if (dir2 < 0)
                                {
                                    if (shift2 == 0)
                                    {
                                        //连接
                                        break;
                                    }
                                }
                                else
                                {
                                    if (shift2 == entErase.sections.size() - 1)
                                    {
                                        //连接
                                        break;
                                    }
                                }
                                shift2 += dir2;
                            }
                        }
                    }
                }
            }
            else if ((int)sec.pathType > 0)
            {

            }
        }
        ++secCount;
    }

    return ret;
}

void eraseDuplicated(double tol)
{
    /*for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
    {
        m_blockMap[i].clear();
    }
    m_bottomLeft = g_rawData->ptBottomLeft;
    m_upperRight = g_rawData->ptUpperRight;
    double width = m_upperRight.x - m_bottomLeft.x;
    double height = m_upperRight.y - m_bottomLeft.y;
    double extraLength = width > height ? width : height;
    if (doubleEqualTo(extraLength, 0.0)) extraLength = 100;
    m_bottomLeft.x -= extraLength;
    m_bottomLeft.y -= extraLength;
    m_upperRight.x += extraLength;
    m_upperRight.y += extraLength;
    m_mapBlockW = (m_upperRight.x - m_bottomLeft.x) / BLOCK_MAP_COLUMN;
    m_mapBlockH = (m_upperRight.y - m_bottomLeft.y) / BLOCK_MAP_ROW;
    std::deque<INNER::Entity> newEnts;
    std::vector<uint64_t> entIdx;
    INNER::Point checkPoint;
    uint64_t newImageFlag = 0;
    bool erased = false;
    uint64_t newIdx = 0;
    uint8_t changedNum = 0;
    for (auto& ent : g_rawData->entities)
    {
        changedNum = 0;
        checkPoint = ent.sections[0].start;
        entIdx = getBlockEntities(ent, m_blockMap);
        for (const auto& idx : entIdx)
        {
            changedNum = checkDupEnt(ent, 0, newEnts[idx]);
            if (changedNum)
            {
                newIdx = idx;
                break;
            }
        }

        if (!changedNum)
        {
            newImageFlag += 1;
            ent.iImgFlag = newImageFlag;
            createEntBlkMap(ent, m_blockMap);
            newEnts.push_back(ent);
        }
        else
        {
            if (changedNum == 2)
            {
                newImageFlag += 1;
                ent.iImgFlag = newImageFlag;
                createEntBlkMap(ent, m_blockMap);
                newEnts.push_back(ent);
            }
            clearEntBlkMap(newEnts[newIdx]);
            createEntBlkMap(newEnts[newIdx], m_blockMap);
        }
    }
    g_rawData->entities = newEnts;*/
}


#define COPY(x) memcpy(buffer + shift, &(x), sizeof(x)); shift += sizeof(x);
uint8_t writeData(const std::wstring& __outFile, const std::deque<FILE_OUTPUT::Entity>& __data)
{
    if (__data.empty()) return 1;

    std::string stdStr = ws2s(__outFile);
    auto cStr = stdStr.c_str();
	auto cStrW = __outFile.c_str();

#ifdef UNICODE
    LPCWSTR outFileCStr = (LPCWSTR)cStrW;
#else
    LPCSTR  outFileCStr = (LPCSTR)cStr;
#endif

    DeleteFile(outFileCStr);

    auto hFile = CreateFile(outFileCStr,			// name of the write
        GENERIC_WRITE,									// open for writing
        0,												// do not share
        NULL,											// default security
        CREATE_NEW,										// create new file only
        FILE_ATTRIBUTE_NORMAL,							// normal file
        NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        LOG_ERROR("Failed to create file: " << (__outFile.empty() ? std::string("empty") : QString::fromStdWString(__outFile).toStdString()));
        return false;
    }
    CloseHandle(hFile);

    FILE* stream = nullptr;
    _wfopen_s(&stream, __outFile.c_str(), L"ab");
    if (!stream) {
        LOG_ERROR("Failed to open file for writing: " << (__outFile.empty() ? std::string("empty") : QString::fromStdWString(__outFile).toStdString()));
        return 1;
    }

    uint64_t entityCount = __data.size();
    _fseeki64(stream, 0, SEEK_END);
    fwrite(&entityCount, sizeof(entityCount), 1, stream);

    size_t bufferSize = sizeof(unsigned) + sizeof(long) + sizeof(uint64_t);
    char* buffer = new char[bufferSize];
    char* sectionBuffer = nullptr;

    uint64_t shift = 0;
    uint64_t sectionSize = 0;
    for (size_t i = 0; i < entityCount; i++)
    {
        shift = 0;
        COPY(__data[i].layer);
        COPY(__data[i].color);
        sectionSize = __data[i].sections.size();
        memcpy(buffer + shift, &sectionSize, sizeof(sectionSize));

        _fseeki64(stream, 0, SEEK_END);
        fwrite(buffer, sizeof(char), bufferSize, stream);

        sectionBuffer = new char[sizeof(FILE_OUTPUT::Section) * sectionSize];
        shift = 0;
        for (const auto& section : __data[i].sections)
        {
            memcpy(sectionBuffer + shift, &section, sizeof(FILE_OUTPUT::Section));
            shift += sizeof(FILE_OUTPUT::Section);
        }

        _fseeki64(stream, 0, SEEK_END);
        fwrite(sectionBuffer, sizeof(char), sizeof(FILE_OUTPUT::Section) * sectionSize, stream);

        delete[] sectionBuffer;
    }

    delete[] buffer;
    fclose(stream);
    return 0;
}



std::wstring g_filePath;
bool g_lineArcs = false;
double g_epsilon = 0.0;
int g_nDefaultUint = 0;
double g_jointTol = 0.0;
uint8_t g_curState = 0;

FileData g_entities;
//平滑参数
int g_smoothMethod = 0;
double g_precision = 0.0;
double g_minSmoothAngle = 0.0;
double g_iteration = 0;
uint64_t g_curveSmoothProgress = 0;
double g_dashLength = 0;
//去除极小图形参数
double g_rmvtnyPrecison = 0.0;
uint64_t g_rmvTinyProgress = 0;
double g_curRmvTinyPg = 0.0;
double g_tolRmvTinyPg = 0.0;
std::mutex g_rmvTnyPgLock;
std::mutex g_rmvTnyLock;
//合并相连线参数
double g_mrgcrvPrecison = 0.0;
uint64_t g_mrgcrvProgress = 0;
//引线参数
uint64_t g_leadSettingAddr = 0;
std::vector<LeadSetting> g_leadSettings;
uint64_t g_addLeadProgress = 0;
double g_curAddLeadPg = 0.0;
double g_tolAddLeadPg = 0.0;
std::mutex g_addLeadPgLock;
//微连参数
Micro g_microSetting;
uint64_t g_addMicroProgress = 0;
std::mutex g_addMicroPgLock;
double g_curAddMicroPg = 0.0;
double g_tolAddMicroPg = 0.0;

//去除重复线参数
uint64_t g_rmvDupProgress = 0;
double g_rmvDupTol = 0;
double g_curRmvEntPg = 0.0;
double g_tolRmvEntPg = 0.0;
std::mutex g_rmvPgLock;
std::mutex g_rmvLock;
//生成数据
uint64_t g_createDataProgress = 0;

void createMap(double jointTol)
{
    for (auto& ent : g_rawData->entities)
    {
        ent.vecMapBlkData.clear();
    }
    for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
    {
        m_blockMap[i].clear();
    }
    m_bottomLeft = g_rawData->ptBottomLeft;
    m_upperRight = g_rawData->ptUpperRight;
    double width = m_upperRight.x - m_bottomLeft.x;
    double height = m_upperRight.y - m_bottomLeft.y;
    double extraLength = width > height ? width : height;
    if (doubleEqualTo(extraLength, 0.0)) extraLength = 100;
    m_bottomLeft.x -= extraLength;
    m_bottomLeft.y -= extraLength;
    m_upperRight.x += extraLength;
    m_upperRight.y += extraLength;
    //std::cout << m_bottomLeft.x << " " << m_bottomLeft.y << " " << m_upperRight.x << " " << m_upperRight.y << std::endl;
    /*m_bottomLeft.x = -53.2717;
    m_bottomLeft.y = -53.2721;
    m_upperRight.x = 102.671;
    m_upperRight.y = 106.545;*/

    m_mapBlockW = (m_upperRight.x - m_bottomLeft.x) / BLOCK_MAP_COLUMN;
    m_mapBlockH = (m_upperRight.y - m_bottomLeft.y) / BLOCK_MAP_ROW;

    if (!m_orgMapCreated)
    {
        for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
        {
            m_orgBlockMap[i].clear();
        }

        for (size_t i = 0; i < 5; i++)
        {
            trdAlive[i] = true;
        }
        std::thread trd1(addMapBlkThread1);
        trd1.detach();
        std::thread trd2(addMapBlkThread2);
        trd2.detach();
        std::thread trd3(addMapBlkThread3);
        trd3.detach();
        std::thread trd4(addMapBlkThread4);
        trd4.detach();
        std::thread trd5(addMapBlkThread5);
        trd5.detach();
        bool allSet = true;
        while (true)
        {
            allSet = true;
            for (size_t i = 0; i < 5; i++)
            {
                if (trdAlive[i] == true)
                {
                    allSet = false;
                    break;
                }
            }
            Sleep(50);
            if (allSet) break;
        }
        m_orgMapCreated = true;
    }

    std::deque<INNER::Entity> newEnts;
    std::vector<uint64_t> entIdx;
    JointParam jointOpt;
    std::vector<JointParam> jointOpts;
    INNER::Point checkPoint;
    INNER::Point checkPointRef;
    double dist1 = 0.0;
    double dist2 = 0.0;
    double dist3 = 0.0;
    double dist4 = 0.0;
    double dist5 = 0.0;
    double dist6 = 0.0;
    uint64_t newImageFlag = 0;
    INNER::Point midPoint;
    INNER::Point orgEndPoint;
    double cx, cy, r = 0.0;
    double prevArcLength, newArcLength = 0.0;
    bool joint = false;
    double curEntIdx = 0.0;
    double totalEnts = g_rawData->entities.size();
    for (auto& ent : g_rawData->entities)
    {
        curEntIdx += 1;
        g_mrgcrvProgress = (uint64_t)(curEntIdx / totalEnts * 100);
        jointOpts.clear();
        checkPoint = ent.sections[0].start;
        checkPointRef = ent.sections.back().end;
        entIdx = getBlockEntities(checkPoint, m_blockMap);
        if (!entIdx.empty())
        {
            for (auto& idx : entIdx)
            {
                dist1 = distance(checkPoint, newEnts[idx].sections[0].start);
                dist2 = distance(checkPointRef, newEnts[idx].sections[0].start);
                dist3 = distance(checkPoint, newEnts[idx].sections.back().end);
                dist4 = distance(checkPointRef, newEnts[idx].sections.back().end);
                if (dist1 < jointTol)
                {
                    if (dist2 > dist1)
                    {
                        jointOpt.dist = dist1;
                        jointOpt.ent = ent;
                        jointOpt.headTail = 0;
                        jointOpt.idx = idx;
                        jointOpt.entHeadTail = 0;
                        jointOpts.push_back(jointOpt);
                    }
                }
                if (dist3 < jointTol)
                {
                    if (dist4 > dist3)
                    {
                        jointOpt.dist = dist3;
                        jointOpt.ent = ent;
                        jointOpt.headTail = 0;
                        jointOpt.idx = idx;
                        jointOpt.entHeadTail = 1;
                        jointOpts.push_back(jointOpt);
                    }
                }
            }
        }

        checkPoint = ent.sections.back().end;
        entIdx = getBlockEntities(checkPoint, m_blockMap);
        if (!entIdx.empty())
        {
            for (auto& idx : entIdx)
            {
                dist5 = distance(checkPoint, newEnts[idx].sections[0].start);
                dist6 = distance(checkPoint, newEnts[idx].sections.back().end);
                if (dist5 < jointTol)
                {
                    jointOpt.dist = dist5;
                    jointOpt.ent = ent;
                    jointOpt.headTail = 1;
                    jointOpt.idx = idx;
                    jointOpt.entHeadTail = 0;
                    jointOpts.push_back(jointOpt);
                }
                if (dist6 < jointTol)
                {
                    jointOpt.dist = dist6;
                    jointOpt.ent = ent;
                    jointOpt.headTail = 1;
                    jointOpt.idx = idx;
                    jointOpt.entHeadTail = 1;
                    jointOpts.push_back(jointOpt);
                }
            }
        }
        joint = false;
        if (!jointOpts.empty())
        {
            std::sort(jointOpts.begin(), jointOpts.end(), acend<JointParam, double>());
            INNER::Point pt1;
            INNER::Point pt2;
            INNER::Point pt3;
            INNER::Point pt4;

            if (jointOpts[0].headTail == 0)
            {
                pt1 = jointOpts[0].ent.sections[0].start;
                pt3 = jointOpts[0].ent.sections[0].end;
            }
            else
            {
                pt1 = jointOpts[0].ent.sections.back().end;
                pt3 = jointOpts[0].ent.sections.back().start;
            }

            if (jointOpts[0].entHeadTail == 0)
            {
                pt2 = newEnts[jointOpts[0].idx].sections[0].end;
                pt4 = newEnts[jointOpts[0].idx].sections[0].start;
            }
            else
            {
                pt2 = newEnts[jointOpts[0].idx].sections.back().start;
                pt4 = newEnts[jointOpts[0].idx].sections.back().end;
            }
            if (distance(pt1, pt2) > jointOpts[0].dist && distance(pt3, pt4) > jointOpts[0].dist)
            {
                INNER::Point cntPt;
                INNER::Point refPt;
                if (jointOpts[0].headTail == 0)
                {
                    cntPt = jointOpts[0].ent.sections[0].start;
                }
                else
                {
                    cntPt = jointOpts[0].ent.sections.back().end;
                }

                if (jointOpts[0].entHeadTail == 0)
                {
                    refPt = newEnts[jointOpts[0].idx].sections[0].start;
                }
                else
                {
                    refPt = newEnts[jointOpts[0].idx].sections.back().end;
                }

                if (!connectedAfter(cntPt, refPt))
                {
                    connectEnt(jointOpts[0].ent, jointOpts[0].headTail, newEnts, jointOpts[0].idx, jointOpts[0].entHeadTail);
                    clearEntBlkMap(newEnts[jointOpts[0].idx]);
                    createEntBlkMap(newEnts[jointOpts[0].idx], m_blockMap);
                    joint = true;
                }
            }
        }

        if (!joint)
        {
            newImageFlag += 1;
            ent.iImgFlag = newImageFlag;
            createEntBlkMap(ent, m_blockMap);
            newEnts.push_back(ent);
        }
    }
    g_rawData->entities = newEnts;
}

std::mutex g_txtLog;
bool trsfTrdAlive[5]{ false };
void trsfThread1()
{
    if (g_data->entities.empty())
    {
        trsfTrdAlive[0] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRangeOut(1, low, high);
    if (low == UINT64_MAX)
    {
        trsfTrdAlive[0] = false;
        return;
    }
    /*g_txtLog.lock();
    std::cout << "thread 1: " << low << " - " << high << std::endl;
    g_txtLog.unlock();*/

    transformLineArcs(g_data, g_epsilon, low, high);
    trsfTrdAlive[0] = false;

    /*g_txtLog.lock();
    std::cout << "thread 1 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread2()
{
    if (g_data->entities.empty())
    {
        trsfTrdAlive[1] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRangeOut(2, low, high);
    if (low == UINT64_MAX)
    {
        trsfTrdAlive[1] = false;
        return;
    }
    /*g_txtLog.lock();
    std::cout << "thread 2: " << low << " - " << high << std::endl;
    g_txtLog.unlock();*/

    transformLineArcs(g_data, g_epsilon, low, high);
    trsfTrdAlive[1] = false;

    /*g_txtLog.lock();
    std::cout << "thread 2 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread3()
{
    if (g_data->entities.empty())
    {
        trsfTrdAlive[2] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRangeOut(3, low, high);
    if (low == UINT64_MAX)
    {
        trsfTrdAlive[2] = false;
        return;
    }
    /*g_txtLog.lock();
    std::cout << "thread 3: " << low << " - " << high << std::endl;
    g_txtLog.unlock();*/

    transformLineArcs(g_data, g_epsilon, low, high);
    trsfTrdAlive[2] = false;

    /*g_txtLog.lock();
    std::cout << "thread 3 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread4()
{
    if (g_data->entities.empty())
    {
        trsfTrdAlive[3] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRangeOut(4, low, high);
    if (low == UINT64_MAX)
    {
        trsfTrdAlive[3] = false;
        return;
    }
    /*g_txtLog.lock();
    std::cout << "thread 4: " << low << " - " << high << std::endl;
    g_txtLog.unlock();*/

    transformLineArcs(g_data, g_epsilon, low, high);
    trsfTrdAlive[3] = false;

    /*g_txtLog.lock();
    std::cout << "thread 4 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread5()
{
    if (g_data->entities.empty())
    {
        trsfTrdAlive[4] = false;
        return;
    }
    uint64_t low = 0;
    uint64_t high = 0;
    getMapBlkThreadRangeOut(5, low, high);
    if (low == UINT64_MAX)
    {
        trsfTrdAlive[4] = false;
        return;
    }
    /*g_txtLog.lock();
    std::cout << "thread 5: " << low << " - " << high << std::endl;
    g_txtLog.unlock();*/

    transformLineArcs(g_data, g_epsilon, low, high);
    trsfTrdAlive[4] = false;

    /*g_txtLog.lock();
    std::cout << "thread 5 done" << std::endl;
    g_txtLog.unlock();*/
}

//打开并解析dxf文件
void openFileThread()
{
    bool lineArcs = g_lineArcs;
    double epsilon = g_epsilon;
    int nDefaultUint = g_nDefaultUint;
    double jointTol = g_jointTol;
    if (g_data)
    {
        for (auto& layer : g_data->layers)
        {
            delete[] layer.layerName;
        }
        delete g_data;
    }
    g_data = new FileData();
    if (g_rawData) delete g_rawData;
    g_rawData = new INNER::FileData();

    Buffer fileBuff = readBinaryFile(g_filePath, 512);
    if (fileBuff.addr == nullptr || fileBuff.size == 0)
    {
        g_sysErrStr = L"无法打开文件";
        std::thread errTrd(printErrorThread);
        errTrd.detach();
        g_curState = 0;
        return;
    }
    bool isEncrypted = true;
    if (fileBuff.addr[0] == -121 &&
        fileBuff.addr[1] == 125 &&
        fileBuff.addr[2] == 28 /*||*/
        // fileBuff.addr[21] != 60 ||
        // fileBuff.addr[22] != 34 ||
        // fileBuff.addr[23] != 48
        )
    {
        for (int i = 26; i < 512; ++i)
        {
            if (fileBuff.addr[i] != 0)
            {
                isEncrypted = false;
                break;
            }
        }
        if (isEncrypted)
        {
            g_sysErrStr = L"文件已加密，请先解密";
            std::thread errTrd(printErrorThread);
            errTrd.detach();
            g_curState = 0;
            return;
        }
    }

    CRWDxf			dxf;
    SMidGroup* pDxfGroup = NULL;
    SMidGroup* pg = NULL;
    SMidDxfText* pText = new SMidDxfText();
    unsigned int	nGroupNum = 1;

    if (dxf.Loaddxffile(g_filePath, 80))
    {
        dxf.GetOutData(&pDxfGroup, false, false, pText);
        if (dxf.m_DxfHeader.nMeasurement != 1)
        {
            ToMillimeter(pDxfGroup, nDefaultUint);
            ToMillimeter(pText, nDefaultUint);
        }
    }

    //填充图层信息
    FILE_OUTPUT::Layer layer;
    for (size_t i = 0; i < dxf.m_dxfTrim.DefLayerNumber; i++)
    {
        layer.color = GetPenNumColor(dxf.m_dxfTrim.mDxf_Layer[i].nColor);
        layer.isOpen = dxf.m_dxfTrim.mDxf_Layer[i].bIsOpen;
        layer.layerNameLength = dxf.m_dxfTrim.mDxf_Layer[i].szLayerName.size();
        layer.layerName = new wchar_t[layer.layerNameLength + 1];
        for (size_t j = 0; j < layer.layerNameLength; j++)
        {
            layer.layerName[j] = dxf.m_dxfTrim.mDxf_Layer[i].szLayerName[j];
        }
        layer.layerName[layer.layerNameLength] = 0;
        g_data->layers.push_back(layer);
    }
    //

    g_DxfFilesData.OddInfo.uPenCount = 0;
    if (pDxfGroup) {
        //算得有多少个图层
        pg = pDxfGroup;

        do {
            g_DxfFilesData.OddInfo.uPenCount++;
            pg = pg->next;
        } while (pg != pDxfGroup);

        g_DxfFilesData.OddInfo.pAiColorPen = new COLORREF[g_DxfFilesData.OddInfo.uPenCount];

        //给每个图层赋值颜色
        pg = pDxfGroup;
        do {
            g_DxfFilesData.OddInfo.pAiColorPen[nGroupNum - 1] = GetPenNumColor(pg->info.nGroupNum);
            pg->info.nGroupNum = nGroupNum;//笔号从1开始，连续的笔号
            nGroupNum++;
            pg = pg->next;
        } while (pg != pDxfGroup);

        g_DxfFilesData.pMidGroup = pDxfGroup;
        g_DxfFilesData.pMidBitmap = NULL;

    }
    g_DxfFilesData.pMidDxfText = pText;

    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    bool writeNC = false;
    if (isDirExists(L"d:\\MaxCurve.nc")) writeNC = true;

    if (writeNC)
    {
        std::string stdStr = ws2s(L"d:\\MaxCurve.nc");
		std::wstring stdStrW = L"d:\\MaxCurve.nc";
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif

        DeleteFile(cStr);
        {
            std::ofstream outfile;
            outfile.open(L"d:\\MaxCurve.nc", std::ios_base::app);
            outfile << "%" << std::endl;
            outfile.close();
        }
    }
    SMidShape* ps = nullptr;
    PSMidLine	pl;
    INNER::Point		ptf[4];
    pg = g_DxfFilesData.pMidGroup;
    double duShapeStartX = 0.0;
    double duShapeStartY = 0.0;
    double centerx = 0.0;
    double centery = 0.0;
    double width = 0.0;
    double height = 0.0;
    PointF ptPrev;
    bool pShape = false;
    INNER::Section outSec;
    while (pg)
    {
        ps = pg->shape;
        do
        {
            switch (ps->nProperty) {
            case MID_SHAPE_PROPERTY_BEZLINE://表示的贝赛尔曲线
            {
                std::vector<FitLineArc> bezierLines;
                pl = ps->line;
                if (!pShape || !doubleEqualTo(ptPrev.X, ps->line->x1) || !doubleEqualTo(ptPrev.Y, ps->line->y1)) {
                    pShape = true;
                    g_rawData->entities.push_back(INNER::Entity());
                    g_rawData->entities.back().layer = ps->layerId;
                    g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);
                    duShapeStartX = ps->line->x1;
                    duShapeStartY = ps->line->y1;
                }

                ptf[0].x = pl->x1;
                ptf[0].y = pl->y1;
                int	i = 0;
                do
                {
                    i++;
                    ptf[i].x = pl->x2;
                    ptf[i].y = pl->y2;
                    if (i == 3)
                    {
                        outSec.pathType = INNER::PathType::BEZIER;
                        outSec.start = ptf[0];
                        outSec.end = ptf[3];
                        for (size_t i = 0; i < 4; i++) outSec.controls[i] = ptf[i];
                        g_rawData->entities.back().sections.push_back(outSec);
                        ptf[0].x = pl->x2;
                        ptf[0].y = pl->y2;
                        i = 0;
                    }
                    pl = pl->next;
                } while (pl != ps->line);

                ptPrev.X = ps->line->prev->x2;
                ptPrev.Y = ps->line->prev->y2;

            }
            break;
            case MID_SHAPE_PROPERTY_ELIPSE://圆 和 椭圆
            {
                g_rawData->entities.push_back(INNER::Entity());
                g_rawData->entities.back().layer = ps->layerId;
                g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);
                outSec.pathType = INNER::PathType::CIRCLE;
                outSec.center.x = (ps->line->x1 + ps->line->x2) * 0.5;
                outSec.center.y = (ps->line->y1 + ps->line->y2) * 0.5;
                outSec.longRadius = (ps->line->x2 - ps->line->x1) * 0.5;
                outSec.shortRadius = (ps->line->y2 - ps->line->y1) * 0.5;
                g_rawData->entities.back().sections.push_back(outSec);

                /*centerx = (ps->line->x1 + ps->line->x2) / 2;
                centery = -(ps->line->y1 + ps->line->y2) / 2;
                width = ps->line->x2 - ps->line->x1;
                height = ps->line->y2 - ps->line->y1;*/

                pShape = false;

            }
            break;
            case MID_SHAPE_PROPERTY_ARC://圆弧 椭圆弧
            {
                GraphicsPath* path = new GraphicsPath;
                centerx = (ps->line->x1 + ps->line->x2) / 2;
                centery = (ps->line->y1 + ps->line->y2) / 2;
                width = ps->line->x2 - ps->line->x1;
                height = ps->line->y2 - ps->line->y1;
                FILE_OUTPUT::Point basePoint = { centerx, centery };

                if (Equal_Float(width, height))
                {
                    FILE_OUTPUT::Point center = { centerx, centery };
                    FILE_OUTPUT::Point start = getPointOnCircle(center, width * 0.5, ps->line->startAngle);
                    FILE_OUTPUT::Point end = getPointOnCircle(center, width * 0.5, ps->line->endAngle);
                    FitLineArc arc(FIT_ARC_FOR, start, end, center);
                    if (ps->line->z2 < 0)
                    {
                        arc.pathType = FIT_ARC_REV;
                    }

                    outSec.pathType = (INNER::PathType)arc.pathType;
                    outSec.start = arc.start;
                    outSec.end = arc.end;
                    outSec.center = arc.center;

                    if (pShape && fabs(outSec.start.x - ptPrev.X) < 0.01 && fabs(outSec.start.y - ptPrev.Y) < 0.01) {

                    }
                    else
                    {
                        g_rawData->entities.push_back(INNER::Entity());
                        g_rawData->entities.back().layer = ps->layerId;
                        g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);
                        pShape = true;
                    }

                    ptPrev.X = outSec.end.x;
                    ptPrev.Y = outSec.end.y;

                    g_rawData->entities.back().sections.push_back(outSec);
                    delete path;
                }
                else
                {
                    if (Equal_Float(ps->line->z2, -360) && Equal_Float(ps->smallz, 360))
                    {
                        g_rawData->entities.push_back(INNER::Entity());
                        g_rawData->entities.back().layer = ps->layerId;
                        g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);
                        outSec.pathType = INNER::PathType::CIRCLE;
                        outSec.center.x = (ps->line->x1 + ps->line->x2) * 0.5;
                        outSec.center.y = (ps->line->y1 + ps->line->y2) * 0.5;
                        outSec.longRadius = (ps->line->x2 - ps->line->x1) * 0.5;
                        outSec.shortRadius = (ps->line->y2 - ps->line->y1) * 0.5;
                        g_rawData->entities.back().sections.push_back(outSec);

                        /*centerx = (ps->line->x1 + ps->line->x2) / 2;
                        centery = -(ps->line->y1 + ps->line->y2) / 2;
                        width = ps->line->x2 - ps->line->x1;
                        height = ps->line->y2 - ps->line->y1;*/

                        pShape = false;
                        break;
                    }
                    path->AddArc((REAL)(ps->line->x1), (REAL)(ps->line->y2),
                        (REAL)width,
                        (REAL)height,
                        (REAL)ps->line->z1,
                        (REAL)ps->line->z2
                    );

                    float RotateAngle = ps->smallz;
                    if (NotEqual_Zero(RotateAngle)) {
                        PointF ptCenter(centerx, centery);
                        Matrix matrix;
                        matrix.RotateAt(RotateAngle, ptCenter);
                        path->Transform(&matrix);
                    }

                    PathData pd;
                    path->GetPathData(&pd);

                    std::vector<FitLineArc> arcSections;
                    auto center = getCenterPoint(ps, epsilon);
                    double shiftDeltaX = basePoint.x - center.x;
                    double shiftDeltaY = basePoint.y - center.y;
                    //shapeSecs.insert(shapeSecs.end(), arcSections.begin(), arcSections.end());

#ifdef QT_VERSION
                   /* {   lxz 此处瞎写，给固定数组赋值可变范围，越界
                        PointF test[4];
                        for (int i = 0; i < pd.Count; ++i)
                        {
                            test[i].X = pd.Points[i].X;
                            test[i].Y = pd.Points[i].Y;
                        }
                        if (Equal_Float(test[0].X, -650.32128868) && Equal_Float(test[0].Y, -1360.4116283))
                        {
                            test[0].X = -644.250244; test[0].Y = -1362.43555;
                            test[1].X = -644.250244; test[1].Y = -1363.13965;
                            test[2].X = -644.550537; test[2].Y = -1363.80261;
                            test[3].X = -645.060547; test[3].Y = -1364.22473;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -646.27398681640625;
                            center.y = 1362.4354858398438;
                            shiftDeltaX = -4.0473018669647445;
                            shiftDeltaY = -2724.8708710431647;
                        }
                        else if (Equal_Float(test[0].X, -650.1872548432904) && Equal_Float(test[0].Y, -1360.6576934251405))
                        {

                            test[0].X = -652.348145; test[0].Y = -1366.56824;
                            test[1].X = -652.379028; test[1].Y = -1365.93896;
                            test[2].X = -652.648926; test[2].Y = -1365.35315;
                            test[3].X = -653.091309; test[3].Y = -1364.95532;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -654.36895751952898;
                            center.y = 1366.6890869139775;
                            shiftDeltaX = 4.0476688361579818;
                            shiftDeltaY = -2733.3779142753615;
                        }
                        //3
                        else if (Equal_Float(test[0].X, -657.930638310637) && Equal_Float(test[0].Y, -1360.4116283368735))
                        {
                            test[0].X = -651.859619; test[0].Y = -1362.43555;
                            test[1].X = -651.859619; test[1].Y = -1363.13965;
                            test[2].X = -652.159912; test[2].Y = -1363.80261;
                            test[3].X = -652.669922; test[3].Y = -1364.22473;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -653.88336181640625;
                            center.y = 1362.4355468750000;
                            shiftDeltaX = -4.0472764942308004;
                            shiftDeltaY = -2724.8709320783209;
                        }
                        //4
                        else if (Equal_Float(test[0].X, -657.7966044705564) && Equal_Float(test[0].Y, -1360.6576934251405))
                        {
                            test[0].X = -659.957520; test[0].Y = -1366.56824;
                            test[1].X = -659.988403; test[1].Y = -1365.93884;
                            test[2].X = -660.258301; test[2].Y = -1365.35315;
                            test[3].X = -660.700684; test[3].Y = -1364.95520;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -661.97833251950726;
                            center.y = 1366.6890258788919;
                            shiftDeltaX = 4.0476942088702117;
                            shiftDeltaY = -2733.3778532402757;
                        }
                        //5
                        else if (Equal_Float(test[0].X, -656.0801700297881) && Equal_Float(test[0].Y, -1356.716052406405))
                        {
                            test[0].X = -655.096802; test[0].Y = -1364.22473;
                            test[1].X = -655.606812; test[1].Y = -1363.80261;
                            test[2].X = -655.907104; test[2].Y = -1363.13965;
                            test[3].X = -655.907104; test[3].Y = -1362.43555;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -653.88336181639238;
                            center.y = 1362.4355468751546;
                            shiftDeltaX = -4.0472764942446702;
                            shiftDeltaY = -2724.8709320784756;
                        }
                        //6
                        else if (Equal_Float(test[0].X, -648.470820402522) && Equal_Float(test[0].Y, -1356.716052406405))
                        {
                            test[0].X = -647.487427; test[0].Y = -1364.22473;
                            test[1].X = -647.997437; test[1].Y = -1363.80261;
                            test[2].X = -648.297729; test[2].Y = -1363.13965;
                            test[3].X = -648.297729; test[3].Y = -1362.43542;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -646.27398681643626;
                            center.y = 1362.4354858400075;
                            shiftDeltaX = -4.0473018669347312;
                            shiftDeltaY = -2724.8708710433284;
                        }
                        //7
                        else if (Equal_Float(test[0].X, -656.1307729524955) && Equal_Float(test[0].Y, -1364.310924070555))
                        {
                            test[0].X = -663.255981; test[0].Y = -1364.95520;
                            test[1].X = -663.698364; test[1].Y = -1365.35315;
                            test[2].X = -663.968262; test[2].Y = -1365.93884;
                            test[3].X = -663.999146; test[3].Y = -1366.56824;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -661.97833251953125;
                            center.y = 1366.6890258789576;
                            shiftDeltaX = 4.0476942088941996;
                            shiftDeltaY = -2733.3778532403417;
                        }
                        //8
                        else if (Equal_Float(test[0].X, -648.5214233252298) && Equal_Float(test[0].Y, -1364.3109240705553))
                        {
                            test[0].X = -655.646606; test[0].Y = -1364.95532;
                            test[1].X = -656.088989; test[1].Y = -1365.35315;
                            test[2].X = -656.358887; test[2].Y = -1365.93884;
                            test[3].X = -656.389771; test[3].Y = -1366.56824;
                            for (int i = 0; i < pd.Count; ++i)
                            {
                                pd.Points[i].X = test[i].X;
                                pd.Points[i].Y = test[i].Y;
                            }
                            center.x = -654.36895751953136;
                            center.y = 1366.6890869140307;
                            shiftDeltaX = 4.0476688361603692;
                            shiftDeltaY = -2733.3779142754147;
                        }
                    }*/
#endif // QT_VERSION
                    if (pd.Points != nullptr) {
                        if (pShape && fabs(pd.Points[0].X - ptPrev.X) < 0.01 && fabs(pd.Points[0].Y - ptPrev.Y) < 0.01) {
                            pd.Points[0] = ptPrev;
                            GraphicsPath CurPath(pd.Points, pd.Types, pd.Count);

                            arcSections.clear();
                            ConvertToLines(&CurPath, arcSections, epsilon);
                            for (auto& arc : arcSections)
                            {
                                arc.shiftPos(shiftDeltaX, shiftDeltaY);
                                outSec.pathType = (INNER::PathType)arc.pathType;
                                outSec.start = arc.start;
                                outSec.end = arc.end;
                                outSec.center = arc.center;
                                g_rawData->entities.back().sections.push_back(outSec);
                            }
                            //shapeSecs.insert(shapeSecs.end(), arcSections.begin(), arcSections.end());
                        }
                        else
                        {
                            pShape = true;
                            g_rawData->entities.push_back(INNER::Entity());
                            g_rawData->entities.back().layer = ps->layerId;
                            g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);
                        }
                        ptPrev = pd.Points[pd.Count - 1];
                    }

                    ConvertToLines(path, arcSections, epsilon);
                    for (auto& arc : arcSections)
                    {
                        arc.shiftPos(shiftDeltaX, shiftDeltaY);
                        outSec.pathType = (INNER::PathType)arc.pathType;
                        outSec.start = arc.start;
                        outSec.end = arc.end;
                        outSec.center = arc.center;
                        g_rawData->entities.back().sections.push_back(outSec);
                    }
                }
            }
            break;
            default://直线
            {
                pl = ps->line;
                duShapeStartX = ps->line->x1;
                duShapeStartY = ps->line->y1;
                if (pl != NULL)
                {
                    std::vector<FitLineArc> lines;
                    FitLineArc lineSec;

                    BOOL bValidPath = TRUE;
                    if (!pShape || !doubleEqualTo(ptPrev.X, ps->line->x1) || !doubleEqualTo(ptPrev.Y, ps->line->y1)) {
                        pShape = true;
                        g_rawData->entities.push_back(INNER::Entity());
                        g_rawData->entities.back().layer = ps->layerId;
                        g_rawData->entities.back().color = getEntColor(ps->nColor, ps->layerId);

                        duShapeStartX = ps->line->x1;
                        duShapeStartY = ps->line->y1;
                        bValidPath = FALSE;
                    }

                    do
                    {
                        lineSec.start = { pl->x1, pl->y1 };
                        lineSec.end = { pl->x2, pl->y2 };
                        lines.push_back(lineSec);
                        bValidPath = TRUE;
                        pl = pl->next;
                    } while (pl != ps->line->prev);

                    if (bValidPath)
                    {
                        if (Equal_Point1(duShapeStartX, duShapeStartY, ps->line->prev->x2, ps->line->prev->y2))
                        {
                            if (lines.size() > 1)
                            {
                                lineSec.start = lines.back().end;
                                lineSec.end = lines[0].start;
                                lines.push_back(lineSec);
                            }
                            pShape = false;
                        }
                        else {
                            if (pl != ps->line) {
                                if (pl->x1 != pl->x2 || pl->y1 != pl->y2) {
                                    lineSec.start = { pl->x1, pl->y1 };
                                    lineSec.end = { pl->x2, pl->y2 };
                                    lines.push_back(lineSec);
                                }
                            }
                        }
                    }
                    else {	//无效的path
                        if (pShape)
                        {
                            pShape = false;
                        }
                    }

                    ptPrev.X = ps->line->prev->x2;
                    ptPrev.Y = ps->line->prev->y2;

                    for (auto& line : lines)
                    {
                        outSec.pathType = (INNER::PathType)line.pathType;
                        outSec.start = line.start;
                        outSec.end = line.end;
                        outSec.center = line.center;
                        g_rawData->entities.back().sections.push_back(outSec);
                    }
                    //shapeSecs.insert(shapeSecs.end(), lines.begin(), lines.end());
                }
            }
            }
            ps = ps->next;
        } while (ps != pg->shape);
        //sections.insert(sections.end(), shapeSecs.begin(), shapeSecs.end());
        //shapeSecs.clear();

        pg = pg->next;
        if (pg == g_DxfFilesData.pMidGroup) {
            break;
        }
    }

    //文字处理
    g_data->entities.clear();
    SMidDxfText* pMidTextHead = g_DxfFilesData.pMidDxfText;
    SMidDxfText* pMidText = pMidTextHead;
    while (pMidText) {
        if (pMidText->dTextHeight <= 0) {
            pMidText->next = NULL;
            break;
        }
        if (pMidText == NULL || pMidText->pszText == nullptr)
        {
            break;
        }

        std::wstring wText = convert(pMidText->pszText);
        FILE_OUTPUT::Entity entity;
        entity.text = wText;
        entity.textPos.x = pMidText->dxf_X;
        entity.textPos.y = pMidText->dxf_Y * -1;
        entity.textHeight = pMidText->dTextHeight;
        entity.textAngle = pMidText->dRoundAngle;
        g_data->entities.push_back(entity);

        pMidText = pMidText->next;
    }

    if (!g_rawData->entities.empty())
    {
        //g_rmvtnyPrecison
        //g_mrgcrvPrecison
        //g_rmvDupProgress

        //g_smoothMethod
        //g_precision
        //g_minSmoothAngle
        //g_iteration
        //g_dashLength

        //double dupTol = 0.000;
        //if (fabs(jointTol) > ZERO || fabs(dupTol) > ZERO)
        //{
        //	m_orgMapCreated = false;
        //	g_rawOrgData = *g_rawData;

        //	for (size_t i = 0; i < g_rawData->entities.size(); i++)
        //	{
        //		g_rawData->entities[i].iImgFlag = i + 1;
        //	}
        //	transformLineArcs(g_rawData, epsilon);
        //}

        ////合并相连线
        //if (fabs(jointTol) > ZERO)
        //{
        //	uint64_t lastSize = 0;
        //	while (true)
        //	{
        //		lastSize = g_rawData->entities.size();
        //		fillInBounds(g_rawData);
        //		for (size_t i = 0; i < g_rawData->entities.size(); i++)
        //		{
        //			simplifyEnt(g_rawData->entities[i]);
        //		}
        //		createMap(jointTol);
        //		if (lastSize == g_rawData->entities.size())
        //		{
        //			for (size_t i = 0; i < g_rawData->entities.size(); i++)
        //			{
        //				adjustEnt(g_rawData->entities[i], jointTol);
        //			}
        //			break;
        //		}
        //	}
        //}

        ////去除重复线
        //if (fabs(dupTol) > ZERO)
        //{
        //	uint64_t lastSize = 0;
        //	while (true)
        //	{
        //		lastSize = g_rawData->entities.size();
        //		fillInBounds(g_rawData);
        //		for (size_t i = 0; i < g_rawData->entities.size(); i++)
        //		{
        //			simplifyEnt(g_rawData->entities[i]);
        //		}
        //		eraseDuplicated(dupTol);
        //		if (lastSize == g_rawData->entities.size())
        //		{
        //			break;
        //		}
        //	}
        //}
    }

    if (!g_rawData->entities.empty())
    {
        //将 g_rawData 转成 g_data
        //g_data->entities.clear();
        FILE_OUTPUT::Section section;
        FILE_OUTPUT::Entity entity;
        for (const auto& ent : g_rawData->entities)
        {
            entity.color = ent.color;
            entity.layer = ent.layer;
            entity.sections.clear();
            for (const auto& sec : ent.sections)
            {
                memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
                if (section.pathType != FILE_OUTPUT::CIRCLE) section.shortRadius = 0.0;
                if (section.pathType == FILE_OUTPUT::LINE)
                {
                    // 如果起点和终点距离非常小，判断是否为点实体
                    double dist = distance(section.start, section.end);
                    if (dist < 1e-5)
                    {
                        // 如果距离为0（或极小），将其标记为点
                        section.pathType = FILE_OUTPUT::DOT;
                        // 点实体仍然需要保留，所以不要continue
                    }
                }
                entity.sections.push_back(section);
            }
            if (entity.sections.empty()) continue;
            g_data->entities.push_back(entity);
        }

        //std::cout << "start" << std::endl;
        if (lineArcs && fabs(jointTol) < ZERO)
        {
            for (size_t i = 0; i < 5; i++)
            {
                trsfTrdAlive[i] = true;
            }
            std::thread trd1(trsfThread1);
            trd1.detach();
            std::thread trd2(trsfThread2);
            trd2.detach();
            std::thread trd3(trsfThread3);
            trd3.detach();
            std::thread trd4(trsfThread4);
            trd4.detach();
            std::thread trd5(trsfThread5);
            trd5.detach();
            bool allSet = true;
            //这里后续优化成回调函数的方式会更好，不需要通过循环去执行
            while (true)    
            {
                allSet = true;
                for (size_t i = 0; i < 5; i++)
                {
                    if (trsfTrdAlive[i] == true)
                    {
                        allSet = false;
                        break;
                    }
                }
                //这里除了睡觉防止循环过快是否还有更好的方法？  
                Sleep(10);     
                if (allSet)
                {
                    break;
                }
            }
            //transformLineArcs(g_data, g_epsilon);
        }
        if (writeNC)
        {
            double x2 = 0;
            double y2 = 0;
            std::ofstream outfile;
            outfile.open(L"d:\\MaxCurve.nc", std::ios_base::app);
            for (size_t i = 0; i < g_data->entities.size(); i++)
            {
                for (size_t j = 0; j < g_data->entities[i].sections.size(); j++)
                {
                    x2 = g_data->entities[i].sections[j].end.x;
                    y2 = g_data->entities[i].sections[j].end.y;
                    if (j == 0)
                    {
                        outfile << "G00 X" << doubleToString(g_data->entities[i].sections[j].start.x) << " Y" << doubleToString(g_data->entities[i].sections[j].start.y) << std::endl;
                        //firstLine = false;
                    }
                    if (g_data->entities[i].sections[j].pathType == FILE_OUTPUT::PathType::LINE)
                    {
                        outfile << "G01 X" << doubleToString(x2) << " Y" << doubleToString(y2) << std::endl;
                    }
                    else if (g_data->entities[i].sections[j].pathType == FILE_OUTPUT::PathType::CLOCKWISE_ARC ||
                        g_data->entities[i].sections[j].pathType == FILE_OUTPUT::PathType::COUNTER_CLOCKWISE_ARC)
                    {
                        double iVal = g_data->entities[i].sections[j].center.x - g_data->entities[i].sections[j].start.x;
                        double jVal = g_data->entities[i].sections[j].center.y - g_data->entities[i].sections[j].start.y;
                        if (g_data->entities[i].sections[j].pathType == FILE_OUTPUT::PathType::CLOCKWISE_ARC)
                        {
                            outfile << "G02 X" << doubleToString(x2) << " Y" << doubleToString(y2) << " I" << doubleToString(iVal) << " J" << doubleToString(jVal) << std::endl;
                        }
                        else
                        {
                            outfile << "G03 X" << doubleToString(x2) << " Y" << doubleToString(y2) << " I" << doubleToString(iVal) << " J" << doubleToString(jVal) << std::endl;
                        }
                    }
                }
            }
            outfile.close();
        }
    }

    //弓高比太小的弧变为直线
    double arcHeight = 0.0;
    double radius = 0.0;
    for (auto& ent : g_data->entities)
    {
        for (auto& sec : ent.sections)
        {
            if (sec.pathType == FILE_OUTPUT::CLOCKWISE_ARC || sec.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC)
            {
                arcHeight = calculateArcHeight(sec.center, sec.start, sec.end, sec.pathType == FILE_OUTPUT::CLOCKWISE_ARC ? true : false);
                radius = distance(sec.start, sec.center);
                if (arcHeight / radius < 1e-6)
                {
                    sec.pathType = FILE_OUTPUT::LINE;
                }
            }
        }
    }

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);

    {
        //writeData(L"d:\\readFile.cam", g_data->entities);
        //FileData* dataIn = nullptr;
        //FileData* dataOut = nullptr;
        //std::deque<FILE_OUTPUT::Layer> layerBackup;
        //FILE_OUTPUT::Layer layer;
        //for (size_t i = 0; i < g_data->layers.size(); i++)
        //{
        //	layer.color = g_data->layers[i].color;
        //	layer.isOpen = g_data->layers[i].isOpen;
        //	layer.layerNameLength = g_data->layers[i].layerNameLength;
        //	layer.layerName = new wchar_t[layer.layerNameLength];
        //	memcpy(layer.layerName, g_data->layers[i].layerName, sizeof(wchar_t) * layer.layerNameLength);
        //}
        //if (g_rmvDupTol > 1e-3) g_mrgcrvPrecison = 0.0;
        //uint64_t progress = 0;
        ////去除极小
        //if (g_rmvtnyPrecison > 1e-3)
        //{
        //	dataIn = new FileData();
        //	*dataIn = *g_data;
        //	dataIn->layers.clear();
        //	rmvTiny((uint64_t)dataIn);
        //	progress = 0;
        //	while (true)
        //	{
        //		progress = rmvTinyProgress();
        //		if (progress <= 100) Sleep(10);
        //		else break;
        //	}
        //	dataOut = (FileData*)progress;
        //}
        ////去除重复
        //if (g_rmvDupTol > 1e-3)
        //{
        //	auto precisionBk = g_mrgcrvPrecison;
        //	if (dataOut)
        //	{
        //		*dataIn = *dataOut;
        //	}
        //	else
        //	{
        //		dataIn = new FileData();
        //		*dataIn = *g_data;
        //	}
        //	dataIn->layers.clear();
        //	rmvDup((uint64_t)dataIn);
        //	progress = 0;
        //	while (true)
        //	{
        //		progress = rmvDupProgress();
        //		if (progress <= 100) Sleep(10);
        //		else break;
        //	}
        //	dataOut = (FileData*)progress;
        //	g_mrgcrvPrecison = precisionBk;
        //}
        ////合并相连
        //if (g_mrgcrvPrecison > 1e-3)
        //{
        //	if (dataOut)
        //	{
        //		*dataIn = *dataOut;
        //	}
        //	else
        //	{
        //		dataIn = new FileData();
        //		*dataIn = *g_data;
        //	}
        //	dataIn->layers.clear();
        //	mergeCurve((uint64_t)dataIn);
        //	progress = 0;
        //	while (true)
        //	{
        //		progress = mergeCurveProgress();
        //		if (progress <= 100) Sleep(10);
        //		else break;
        //	}
        //	dataOut = (FileData*)progress;
        //}
        ////曲线平滑
        //if (g_precision > 1e-3)
        //{
        //	if (dataOut)
        //	{
        //		*dataIn = *dataOut;
        //	}
        //	else
        //	{
        //		dataIn = new FileData();
        //		*dataIn = *g_data;
        //	}
        //	dataIn->layers.clear();
        //	curveSmoothingSetting(g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
        //	progress = 0;
        //	while (true)
        //	{
        //		progress = curveSmoothingProgress();
        //		if (progress <= 100) Sleep(10);
        //		else break;
        //	}
        //	dataOut = (FileData*)progress;
        //}

        //if (dataIn)
        //{
        //	g_data = dataOut;
        //	g_data->layers = layerBackup;
        //}
    }

    g_curState = 0;
}
//NC process
std::wstring m_ncFilePath;
uint32_t m_validPlane = 0;
char m_axisName[MAX_AXIS_NUM]{ 0 };
ErrorHandleFunc m_errorHandler = nullptr;
bool m_errorOccured = false;
double m_axisPos[MAX_AXIS_NUM]{ 0 };
double m_axisAcc[MAX_AXIS_NUM]{ 0 };
double m_axisDec[MAX_AXIS_NUM]{ 0 };
double m_keyVal[MAX_AXIS_NUM + DIMENSION/*i j*/ + 1/*f*/]{ 0 };
double m_axisShiftG54[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG55[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG56[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG57[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG58[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG59[MAX_AXIS_NUM]{ 0 };
double m_axisShiftG92[MAX_AXIS_NUM]{ 0 };
char m_moveModePrev = MOVE_MODE_DEFINITE;
char m_moveTypePrev = MOVE_TYPE_LINE;
std::vector<char> m_defaultKeyWords;
double* m_pValue = nullptr;
std::map<std::string, std::wstring> m_codesFile;
bool m_stop = false;
double* m_curShifArray = nullptr;
double m_unit = UNIT_MILIMITRE;
double m_vel = 0;
double m_acc = DBL_MAX;
double m_dec = DBL_MAX;
uint32_t m_validPlanePrev = 0;
size_t m_blockId = 0;
std::deque<Block> m_blocks;
std::map<std::string, std::string> specKeyWord;
bool m_isStandard = false;
void setAxisAttrib(double __locVel, double* __acc, double* __dec)
{
    m_vel = __locVel;
    memcpy(m_axisAcc, __acc, sizeof(m_axisAcc));
    memcpy(m_axisDec, __dec, sizeof(m_axisDec));
}
bool setAxisName(uint8_t __axisIdx, const std::string& __axisName)
{
    if (__axisName.empty()) {
        LOG_WARNING("axisName is empty");
        return false;
    }
    auto axisName = *(__axisName.begin());
    if (__axisIdx >= MAX_AXIS_NUM) {
        LOG_WARNING("axisIdx >= MAX_AXIS_NUM: " << (int)__axisIdx);
        return false;
    }
    if (axisName >= 'A' && axisName <= 'Z')
    {
        axisName += 32;
    }
    m_axisName[__axisIdx] = axisName;
    return true;
}
void errorOccur(int errid, int errLine, const std::string& code)
{
    std::wstring msg = L"di";
    msg.append(std::to_wstring(errLine));
    msg.append(L"行NC代码无法解析 - ");
    msg.append(convert(code.c_str()));
    printSysError(msg);
}

void setBitValue(uint32_t& __src, char __bit, char __val)
{
    uint32_t ref = 1;
    ref <<= __bit;
    if (__val == 0)
    {
        if ((__src & ref) == ref)
        {
            __src ^= ref;
        }
    }
    else if (__val == 1)
    {
        if ((__src & ref) == 0)
        {
            __src ^= ref;
        }
    }
    else
    {
        __src ^= ref;
    }
}

size_t axisIdx(char __axisName)
{
    for (size_t i = 0; i < MAX_AXIS_NUM; ++i)
    {
        if (m_axisName[i] == __axisName)
        {
            return i;
        }
    }
    throw std::runtime_error("axis not found!");
}
void unCapital(std::string& __str)
{
    if (__str.empty()) return;
    if (*__str.begin() == '%') return;
    for (auto& ch : __str)
    {
        if (ch >= 'A' && ch <= 'Z')
        {
            ch += 32;
        }
    }
}

bool isKeyword(char __ch, bool __enable = true)
{
    if (!__enable) return false;
    for (const auto& key : m_defaultKeyWords)
    {
        if (__ch == key)
        {
            return true;
        }
    }
    for (size_t i = 0; i < MAX_AXIS_NUM; ++i)
    {
        if (m_axisName[i] == __ch)
        {
            return true;
        }
    }
    return false;
}

bool isValidChar(char __ch, bool __number)
{
    bool ret = true;
    if (__number)
    {
        if ((__ch < '0' || __ch > '9') && __ch != '.' && __ch != '-')
        {
            ret = false;
        }
    }
    else
    {
        bool notLetter = false;
        bool notNumber = false;
        if (__ch < 'A' || __ch > 'z' || (__ch > 'Z' && __ch < 'a'))
        {
            notLetter = true;
            if (__ch < '0' || __ch > '9')
            {
                notNumber = true;
            }
        }

        if (notLetter && notNumber
            && __ch != '_' && __ch != '.' && __ch != '-' && __ch != 'p' && __ch != '=')
        {
            ret = false;
        }
    }

    return ret;
}
std::string numberOnly(const std::string& __str)
{
    std::string retStr;
    for (const auto& ch : __str)
    {
        if (ch >= '0' && ch <= '9' || ch == '-' || ch == '.')
        {
            retStr.push_back(ch);
        }
    }
    return retStr;
}
char getBitValue(uint32_t __src, char __bit)
{
    uint32_t ref = 1;
    ref <<= __bit;
    if ((ref & __src) == ref)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}
void setValidPlane(char __axis1, char __axis2)
{
    m_validPlane = 0;
    setBitValue(m_validPlane, axisIdx(__axis1), 1);
    setBitValue(m_validPlane, axisIdx(__axis2), 1);
}
void setShiftVal(double* __shiftArray, double* __valArray, uint32_t __ipoVector)
{
    for (size_t i = 0; i < MAX_AXIS_NUM; i++)
    {
        if (getBitValue(__ipoVector, i) == 1)
        {
            __shiftArray[i] = m_axisPos[i] - __valArray[i];
        }
    }
}

void addShiftVal(double* __shiftArray, double* __valArray, uint32_t __ipoVector)
{
    for (size_t i = 0; i < MAX_AXIS_NUM; i++)
    {
        if (getBitValue(__ipoVector, i) == 1)
        {
            __shiftArray[i] = __valArray[i];
        }
    }
}
double getAcc()
{
    if (m_validPlanePrev == m_validPlane)
    {
        return m_acc;
    }
    double axis1 = DBL_MAX;
    double axis2 = DBL_MAX;
    for (size_t i = 0; i < MAX_AXIS_NUM; i++)
    {
        if (getBitValue(m_validPlane, i) == 1)
        {
            if (axis1 == DBL_MAX)
            {
                axis1 = m_axisAcc[i];
            }
            else
            {
                axis2 = m_axisAcc[i];
                break;
            }
        }
    }
    m_acc = std::pow(std::pow(axis1, 2) + std::pow(axis2, 2), 0.5);
    return m_acc;
}

double getDec()
{
    if (m_validPlanePrev == m_validPlane)
    {
        return m_dec;
    }
    double axis1 = DBL_MAX;
    double axis2 = DBL_MAX;
    for (size_t i = 0; i < MAX_AXIS_NUM; i++)
    {
        if (getBitValue(m_validPlane, i) == 1)
        {
            if (axis1 == DBL_MAX)
            {
                axis1 = m_axisDec[i];
            }
            else
            {
                axis2 = m_axisDec[i];
                break;
            }
        }
    }
    m_dec = std::pow(std::pow(axis1, 2) + std::pow(axis2, 2), 0.5);
    return m_dec;
}
int getLineId(const std::string& __codeLine)
{
    if (__codeLine.empty()) return -1;
    bool found = false;
    std::string lineNum;
    for (auto iter = __codeLine.begin(); iter != __codeLine.end(); ++iter)
    {
        if (!found)
        {
            if (*iter == 'N' || *iter == 'n')
            {
                found = true;
            }
        }
        else
        {
            if (*iter >= '0' && *iter <= '9')
            {
                lineNum.push_back(*iter);
            }
            else
            {
                break;
            }
        }
    }
    int ret = 0;
    try
    {
        ret = std::stoi(lineNum);
    }
    catch (const std::exception&)
    {
        ret = -1;
    }
    return ret;
}

double getApexAngle(const INNER::Point& __startPoint, const INNER::Point& __destPoint, const INNER::Point& __center, Path_Type __type)
{
    bool specail1 = false;
    bool specail2 = false;
    double angle1 = 0.0;
    double angle2 = 0.0;
    double y1 = abs(__startPoint.y - __center.y);
    double x1 = abs(__startPoint.x - __center.x);
    if (doubleEqualTo(y1, 0.0) && __startPoint.x - __center.x > 0)
    {
        specail1 = true;
        angle1 = 0.0;
    }
    else if (doubleEqualTo(x1, 0.0) && __startPoint.y - __center.y > 0)
    {
        specail1 = true;
        angle1 = PI * 0.5;
    }
    else if (doubleEqualTo(y1, 0.0) && __startPoint.x - __center.x < 0)
    {
        specail1 = true;
        angle1 = PI;
    }
    else if (doubleEqualTo(x1, 0.0) && __startPoint.y - __center.y < 0)
    {
        specail1 = true;
        angle1 = PI * 1.5;
    }
    if (!specail1)
    {
        angle1 = atan(y1 / x1);
        if (__startPoint.x - __center.x < 0 && __startPoint.y - __center.y > 0)
        {
            angle1 = PI - angle1;
        }
        else if (__startPoint.x - __center.x < 0 && __startPoint.y - __center.y < 0)
        {
            angle1 = PI + angle1;
        }
        else if (__startPoint.x - __center.x > 0 && __startPoint.y - __center.y < 0)
        {
            angle1 = 2 * PI - angle1;
        }
    }

    double y2 = abs(__destPoint.y - __center.y);
    double x2 = abs(__destPoint.x - __center.x);
    if (doubleEqualTo(y2, 0.0) && __destPoint.x - __center.x > 0)
    {
        specail2 = true;
        angle2 = 0.0;
    }
    else if (doubleEqualTo(x2, 0.0) && __destPoint.y - __center.y > 0)
    {
        specail2 = true;
        angle2 = PI * 0.5;
    }
    else if (doubleEqualTo(y2, 0.0) && __destPoint.x - __center.x < 0)
    {
        specail2 = true;
        angle2 = PI;
    }
    else if (doubleEqualTo(x2, 0.0) && __destPoint.y - __center.y < 0)
    {
        specail2 = true;
        angle2 = PI * 1.5;
    }
    if (!specail2)
    {
        angle2 = atan(y2 / x2);
        if (__destPoint.x - __center.x < 0 && __destPoint.y - __center.y > 0)
        {
            angle2 = PI - angle2;
        }
        else if (__destPoint.x - __center.x < 0 && __destPoint.y - __center.y < 0)
        {
            angle2 = PI + angle2;
        }
        else if (__destPoint.x - __center.x > 0 && __destPoint.y - __center.y < 0)
        {
            angle2 = 2 * PI - angle2;
        }
    }

    double angle = abs(angle1 - angle2);
    if (angle < 0.001) return 0.0;
    //if (doubleEqualTo(angle, 0.0)) return 2 * PI;

    if (angle1 > angle2)
    {
        if (__type == Path_Type::COUNTER_CLOCKWISE_ARC)
        {
            angle = 2 * PI - angle;
        }
    }
    else
    {
        if (__type == Path_Type::CLOCKWISE_ARC)
        {
            angle = 2 * PI - angle;
        }
    }
    return angle;
}
void load(const std::wstring& __fileName);
void process(char __key, std::string& __parm, double* __keyVal, std::vector<size_t>& __cmnds, std::vector<size_t>& __techs, std::vector<double>& __parms, uint32_t& __uiIPOVector)
{
    if (*__parm.begin() == '=')
    {
        if (__parm.size() < 2)
        {
            m_errorOccured = true;
            return;
        }
        __parm.erase(__parm.begin());
        if (*__parm.begin() == 'p')
        {
            __parm.erase(__parm.begin());
            double pVal = m_pValue[std::stoi(__parm)];
            __parm = std::to_string(pVal);
        }
    }
    if (__key == 'g')
    {
        __cmnds.push_back(std::stoll(numberOnly(__parm)));
    }
    else if (__key == 'm')
    {
        __techs.push_back(std::stoll(numberOnly(__parm)));
    }
    else if (__key == '@')
    {
        __parms.push_back(std::stod(numberOnly(__parm)));
    }
    else if (__key == 'i')
    {
        __keyVal[MAX_AXIS_NUM + 0] = std::stod(numberOnly(__parm));
    }
    else if (__key == 'j')
    {
        __keyVal[MAX_AXIS_NUM + 1] = std::stod(numberOnly(__parm));
    }
    else if (__key == 'f')
    {
        __keyVal[MAX_AXIS_NUM + 2] = std::stod(numberOnly(__parm));
    }
    else if (__key == '%')
    {
        auto iter = m_codesFile.find(__parm);
        std::wstring subPath;
        if (iter != m_codesFile.end())
        {
            subPath = iter->second;
            load(subPath);
            if (m_errorOccured || m_stop) return;
        }
    }
    else if (__key == 'p')
    {
        std::string parm = __parm;
        std::string singleParm = parm;
        size_t idx = 0;
        std::string pIdx;
        double pVal = 0.0;

        while (!parm.empty())
        {
            idx = parm.find_first_of('=');
            idx += 1;
            while (parm[idx] >= '0' && parm[idx] <= '9')
            {
                idx += 1;
            }
            singleParm = parm.substr(0, idx);
            parm.erase(0, idx + 1);


            idx = singleParm.find_last_of('=');
            pIdx = singleParm.substr(0, idx);
            idx += 1;
            if (singleParm[idx] == 'p')
            {
                idx += 1;
                auto rpIdx = singleParm.substr(idx, singleParm.size() - idx);
                pVal = m_pValue[std::stoi(rpIdx)];
            }
            else
            {
                pVal = std::stod(singleParm.substr(idx, singleParm.size() - idx));
            }
            m_pValue[std::stoi(pIdx)] = pVal;
        }
    }
    else if (__key == 'l')
    {
        auto iParm = std::stoll(__parm);
        iParm += 1000;
        __techs.push_back(iParm);
    }
    else if (__key == 'd')
    {
        auto iParm = std::stoll(__parm);
        iParm += 2000;
        __techs.push_back(iParm);
    }
    else if (__key == 'r')
    {
        auto iParm = std::stoll(__parm);
        iParm += 3000;
        __techs.push_back(iParm);
    }
    else//Valid Axis
    {
        auto numStr = numberOnly(__parm);
        if (numStr.empty())
        {
            setValidPlane(__key, *__parm.begin());
        }
        else
        {
            setBitValue(__uiIPOVector, axisIdx(__key), 1);
            __keyVal[axisIdx(__key)] = std::stod(numStr);
        }
    }
}
void processCodeLine(const std::string& __codeLine)
{
    //std::cout << __codeLine << std::endl;
    if (__codeLine.size() < 2) return;
    int64_t first = *__codeLine.begin();
    int64_t second = *(__codeLine.begin() + 1);
    if ((first == -93 && second == -88) || (first == 40 && second == 42)) return;
    if (__codeLine.size() > 3)
    {
        if (__codeLine[0] == -17 && __codeLine[1] == -68 && __codeLine[2] == -120 && __codeLine[3] == '*') return;
    }
    if (__codeLine.find("P") != SIZE_MAX || __codeLine.find("p") != SIZE_MAX) return;

    auto codeLine = __codeLine;
    if (!m_isStandard)
    {
        if (codeLine.size() < 3) return;
        auto subStr = codeLine.substr(0, 3);
        if ((subStr != "G00" && subStr != "G01" && subStr != "G02" && subStr != "G03" && subStr[0] != 'N') || (subStr[1] < '0' || subStr[1] > '9')) return;
    }
    else
    {
        if (codeLine.find("LAYER_END") != SIZE_MAX)
        {
            codeLine = "LAYER 0";
        }
        for (auto iter = specKeyWord.begin(); iter != specKeyWord.end(); ++iter)
        {
            auto pos = codeLine.find(iter->first);
            if (pos != SIZE_MAX)
            {
                codeLine.replace(pos, iter->first.size(), iter->second);
                break;
            }
        }
    }
    unCapital(codeLine);
    codeLine.erase(std::remove(codeLine.begin(), codeLine.end(), ' '), codeLine.end());
    auto iter = codeLine.begin();
    std::string param;

    uint32_t uiIPOVector = 0;
    double keyValLine[MAX_AXIS_NUM + DIMENSION/*i j*/ + 1/*f*/]{ 0 };
    double axisShift[MAX_AXIS_NUM];
    keyValLine[MAX_AXIS_NUM + DIMENSION] = m_keyVal[MAX_AXIS_NUM + DIMENSION];
    std::vector<size_t> techs;
    std::vector<size_t> cmnds;
    std::vector<double> parms;
    std::vector<std::vector<double>> techsParms;
    bool firstM = true;
    char key = 0;
    bool comment = false;
    while (true)
    {
        if (iter == codeLine.end())
        {
            techsParms.push_back(parms);
            break;
        }
        if (*iter == '/')
        {
            if (iter + 1 != codeLine.end() && *(iter + 1) == '/')
            {
                comment = true;
            }
        }
        if (*iter == '\n') comment = false;
        if (comment)
        {
            ++iter;
            continue;
        }
        if (isKeyword(*iter))
        {
            key = *iter;
            if (key == 'm')
            {
                if (firstM)
                {
                    firstM = false;
                }
                else
                {
                    techsParms.push_back(parms);
                    parms.clear();
                }
            }
            param.clear();
            while (true)
            {
                ++iter;
                if (iter == codeLine.end() || isKeyword(*iter, (key != '%') && (*iter != 'p')))
                {
                    if (param.empty())
                    {
                        param.push_back('0');
                    }
                    break;
                }
                if (iter == codeLine.end() || !isValidChar(*iter, (key != '%') && (*iter != 'p') && (*iter != '=')))
                {
                    if (param.empty())
                    {
                        param.push_back('0');
                    }
                    break;
                }
                param.push_back(*iter);
            }
            process(key, param, keyValLine, cmnds, techs, parms, uiIPOVector);
            if (m_errorOccured) return;
        }
        else
        {
            ++iter;
        }
    }

    if (key == 'l' || key == 'd' || key == 'r') key = 'm';
    //Create Blocks
    size_t cmd = 0;
    char moveType = m_moveTypePrev;
    char moveMode = m_moveModePrev;
    if (key != 0)
    {
        for (const auto& cmnd : cmnds)
        {
            switch (cmnd)
            {
            case 0:
                moveType = MOVE_TYPE_LOCA;
                m_moveTypePrev = moveType;
                break;
            case 1:
                moveType = MOVE_TYPE_LINE;
                m_moveTypePrev = moveType;
                break;
            case 2:
                moveType = MOVE_TYPE_CLOK;
                m_moveTypePrev = moveType;
                break;
            case 3:
                moveType = MOVE_TYPE_CNTR;
                m_moveTypePrev = moveType;
                break;
            case 90:
                moveMode = MOVE_MODE_DEFINITE;
                m_moveModePrev = moveMode;
                break;
            case 91:
                moveMode = MOVE_MODE_RELATIVE;
                m_moveModePrev = moveMode;
                break;
            default:
                moveType = MOVE_TYPE_NONE;
                cmd = cmnd;
                break;
            }
        }

        bool pushBlock = false;
        Block block;
        block.stNonmodalData.eBlockType = BlockType::NONE;
        std::vector<double> g04Param;
        //执行指令
        for (const auto& cmnd : cmnds)
        {
            switch (cmnd)
            {
            case 4:
                techs.push_back(1000);
                g04Param.push_back(keyValLine[MAX_AXIS_NUM + DIMENSION]);
                techsParms.clear();
                techsParms.push_back(g04Param);
                break;
            case 8:
                techs.push_back(1001);
                break;
            case 9:
                techs.push_back(1002);
                break;
            case 17:
                setValidPlane('x', 'y');
                break;
            case 18:
                setValidPlane('x', 'z');
                break;
            case 19:
                setValidPlane('y', 'z');
                break;
            case 20:
                m_validPlane = 0;
                for (size_t i = 0; i < 32; i++)
                {
                    if (getBitValue(uiIPOVector, i) == 1)
                    {
                        setBitValue(m_validPlane, i, 1);
                    }
                }
                break;
            case 53:
                m_curShifArray = nullptr;
                break;
            case 54:
                m_curShifArray = m_axisShiftG54;
                break;
            case 55:
                m_curShifArray = m_axisShiftG55;
                break;
            case 56:
                m_curShifArray = m_axisShiftG56;
                break;
            case 57:
                m_curShifArray = m_axisShiftG57;
                break;
            case 58:
                m_curShifArray = m_axisShiftG58;
                break;
            case 59:
                m_curShifArray = m_axisShiftG59;
                break;
            case 70:
                m_unit = UNIT_INCH;
                break;
            case 71:
                m_unit = UNIT_MILIMITRE;
                break;
            default:
                break;
            }
        }

        if (uiIPOVector != 0)//有轴位置数据
        {
            for (size_t i = 0; i < MAX_AXIS_NUM + DIMENSION + 1; i++)
            {
                keyValLine[i] *= m_unit;
            }
            if (moveType == MOVE_TYPE_NONE)//带轴位置数据的 G92  G54~G59
            {
                //执行带轴位置数据的 G92  G54~G59
                switch (cmd)
                {
                case 54:
                    addShiftVal(m_axisShiftG54, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG54;
                    break;
                case 55:
                    addShiftVal(m_axisShiftG55, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG55;
                    break;
                case 56:
                    addShiftVal(m_axisShiftG56, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG56;
                    break;
                case 57:
                    addShiftVal(m_axisShiftG57, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG57;
                    break;
                case 58:
                    addShiftVal(m_axisShiftG58, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG58;
                    break;
                case 59:
                    addShiftVal(m_axisShiftG59, keyValLine, uiIPOVector);
                    m_curShifArray = m_axisShiftG59;
                    break;
                case 92:
                    setShiftVal(m_axisShiftG92, keyValLine, uiIPOVector);
                    break;
                default:
                    break;
                }
                return;
            }
            else
            {
                memcpy(m_keyVal + MAX_AXIS_NUM, keyValLine + MAX_AXIS_NUM, (DIMENSION + 1) * sizeof(double));
                for (size_t i = 0; i < MAX_AXIS_NUM; i++)
                {
                    if (getBitValue(uiIPOVector, i) == 1)
                    {
                        m_keyVal[i] = keyValLine[i];
                    }
                }
                pushBlock = true;
                //生成运动轨迹数据
                block.stModalData.uiPlaneVector = m_validPlane;
                block.stModalData.iPathType = (Path_Type)moveType;
                if (block.stModalData.iPathType == Path_Type::LOCATION)
                {
                    block.stModalData.fVel = m_vel;
                }
                else
                {
                    block.stModalData.fVel = m_keyVal[MAX_AXIS_NUM + DIMENSION];
                }
                block.stModalData.fAcc = getAcc();
                block.stModalData.fDec = getDec();
                m_validPlanePrev = m_validPlane;

                //block.stNonmodalData.iObjNo = m_blockId;
                //block.stNonmodalData.iSourceLineNo = -1;
                if (techs.empty()) block.stNonmodalData.eBlockType = BlockType::PATH;
                else block.stNonmodalData.eBlockType = BlockType::MULTIPLE_PATH;
                block.stNonmodalData.uiIPOVector = uiIPOVector;

                uint32_t ref = 0;
                double* axisStartPtr = block.stNonmodalData.fStartPos;
                double* axisDestPtr = block.stNonmodalData.fDestPos;
                double* ausPtr = block.stNonmodalData.fAuxAxisDest;
                double* axisShiftPtr = block.stNonmodalData.fIpoAxisOffsetValue;
                double* ausShiftPtr = block.stNonmodalData.fAuxAxisOffsetValue;
                for (size_t i = 0; i < MAX_AXIS_NUM; i++)
                {
                    ref = 0;
                    setBitValue(ref, i, 1);
                    if ((m_validPlane & ref) == ref)
                    {
                        *axisStartPtr = m_axisPos[i];
                        ++axisStartPtr;
                    }

                    axisShift[i] = m_axisPos[i];
                    if (getBitValue(uiIPOVector, i) == 1)
                    {
                        if (moveMode == MOVE_MODE_DEFINITE)
                        {
                            m_axisPos[i] = m_keyVal[i];
                            axisShift[i] = m_axisPos[i];
                            m_axisPos[i] += m_axisShiftG92[i];
                            if (m_curShifArray != nullptr)
                            {
                                m_axisPos[i] += m_curShifArray[i];
                            }
                        }
                        else
                        {
                            m_axisPos[i] += m_keyVal[i];
                            axisShift[i] = m_axisPos[i];
                        }
                    }
                    axisShift[i] = m_axisPos[i] - axisShift[i];

                    if ((m_validPlane & ref) == ref)
                    {
                        *axisDestPtr = m_axisPos[i];
                        ++axisDestPtr;
                        *axisShiftPtr = axisShift[i];
                        ++axisShiftPtr;
                        continue;
                    }
                    if (getBitValue(uiIPOVector, i) == 1 && getBitValue(m_validPlane, i) == 0)
                    {
                        *ausPtr = m_axisPos[i];
                        ausPtr += 1;
                        *ausShiftPtr = axisShift[i];
                        ausShiftPtr += 1;
                    }
                }

                memcpy(block.stNonmodalData.fCircleCenter, &(m_keyVal[MAX_AXIS_NUM]), DIMENSION * sizeof(double));
                for (size_t i = 0; i < DIMENSION; i++)
                {
                    block.stNonmodalData.fCircleCenter[i] += block.stNonmodalData.fStartPos[i];
                }
            }
        }
        block.stNonmodalData.iMCodeLength = techs.size();
        if (!techs.empty())
        {
            if (!pushBlock)
            {
                block.stModalData.uiPlaneVector = m_validPlane;
                block.stModalData.fVel = m_vel;
                block.stModalData.fAcc = getAcc();
                block.stModalData.fDec = getDec();
                //block.stNonmodalData.iObjNo = m_blockId;
                block.stNonmodalData.uiIPOVector = m_validPlane;
                memcpy(block.stNonmodalData.fStartPos, m_axisPos, MAX_IPO_AXIS * sizeof(double));
                memcpy(block.stNonmodalData.fDestPos, m_axisPos, MAX_IPO_AXIS * sizeof(double));
            }
            pushBlock = true;
            if (block.stNonmodalData.eBlockType == BlockType::NONE)
            {
                block.stNonmodalData.eBlockType = BlockType::TECHNIQUE;
            }
            size_t techSize = techs.size();
            if (techSize > MCodeArraySize) techSize = MCodeArraySize;
            size_t techsParmSize = 0;
            for (size_t i = 0; i < techSize; ++i)
            {
                MCodeInfo tech;
                tech.iMCode = techs[i];
                techsParmSize = techsParms.size();
                if (i >= techsParmSize)
                {
                    m_errorOccured = true;
                    return;
                }
                tech.iValidLength = techsParms[i].size();
                size_t techParmSize = techsParms[i].size();
                if (techParmSize > MCodeParSize) techParmSize = MCodeParSize;
                for (size_t j = 0; j < techParmSize; ++j)
                {
                    tech.aGeneralPar[j] = techsParms[i][j];
                }
                block.stNonmodalData.iMCode[i] = tech;
            }
        }
        if (pushBlock)
        {
            block.stNonmodalData.iObjNo = m_blockId;
            block.stNonmodalData.iSourceLineNo = getLineId(__codeLine);
            if (block.stModalData.iPathType == Path_Type::CLOCKWISE_ARC ||
                block.stModalData.iPathType == Path_Type::COUNTER_CLOCKWISE_ARC)
            {
                INNER::Point startPoint(block.stNonmodalData.fStartPos[0], block.stNonmodalData.fStartPos[1]);
                INNER::Point endPoint(block.stNonmodalData.fDestPos[0], block.stNonmodalData.fDestPos[1]);
                INNER::Point centerPoint(block.stNonmodalData.fCircleCenter[0], block.stNonmodalData.fCircleCenter[1]);
                block.stNonmodalData.fApexAngle = getApexAngle(startPoint, endPoint, centerPoint, block.stModalData.iPathType);
            }
            //去除偏移，旋转
            for (size_t i = 0; i < MAX_IPO_AXIS; i++)
            {
                block.stNonmodalData.fStartPos[i] -= block.stNonmodalData.fIpoAxisOffsetValue[i];
                block.stNonmodalData.fDestPos[i] -= block.stNonmodalData.fIpoAxisOffsetValue[i];
                block.stNonmodalData.fAuxAxisDest[i] -= block.stNonmodalData.fAuxAxisOffsetValue[i];
                if (i < DIMENSION)
                {
                    block.stNonmodalData.fCircleCenter[i] -= block.stNonmodalData.fIpoAxisOffsetValue[i];
                }
            }
            //
            m_blocks.push_back(block);
            /*if (m_blocks.size() >= BUFFER_MAX_SIZE)
            {
                writeVectorToFile(NCFILE_RDB, m_blocks);
                m_blocks.clear();
            }*/
            for (size_t i = 0; i < block.stNonmodalData.iMCodeLength; i++)
            {
                if (block.stNonmodalData.iMCode[i].iMCode == 30)
                {
                    //m_stop = true;
                    break;
                }
            }
            m_blockId += 1;
        }
    }
}

void load(const std::wstring& __fileName)
{
    if (m_validPlane == 0)
    {
        try
        {
            setBitValue(m_validPlane, axisIdx('x'), 1);
            setBitValue(m_validPlane, axisIdx('y'), 1);
        }
        catch (const std::exception&)
        {
            m_errorHandler(0, 0, convert(__fileName.c_str()));
            m_errorOccured = true;
            return;
        }
    }
    auto buffer = readBinaryFile(__fileName, 0);
    std::string codeLine;
    char ch = 0;
    char* ptr = buffer.addr;
    char start = 0;
    bool firstDetected = true;
    while (true)
    {
        ch = *ptr;
        if (firstDetected && ch < 0)
        {
            ptr += 1;
            continue;
        }
        if (firstDetected && ch == '%') m_isStandard = true;
        firstDetected = false;
        if (ch == '%' && start < 2) start += 1;
        if (ch == '\n' && start < 2) start += 1;
        if (start >= 2)
        {
            if (ch != '\n')
            {
                codeLine.push_back(ch);
            }
            else
            {
                try
                {
                    processCodeLine(codeLine);
                }
                catch (const std::exception&)
                {
                    m_errorOccured = true;
                }
                if (m_errorOccured)
                {
                    //if (m_errorHandler) m_errorHandler(0, getLineId(codeLine), codeLine);
                    //return;
                    m_errorOccured = false;
                }
                codeLine.clear();
            }
        }
        ptr += 1;

        if (ptr - buffer.addr == buffer.size)
        {
            if (ch != '\n')
            {
                try
                {
                    processCodeLine(codeLine);
                }
                catch (const std::exception&)
                {
                    if (m_errorHandler) m_errorHandler(0, getLineId(codeLine), codeLine);
                    m_errorOccured = true;
                }
                if (m_errorOccured || m_stop) return;
            }
            break;
        }
    }
    buffer.destroy();
}

enum EnumTechType
{
    TECHTYPE_NONE,              //无工艺
    TECHTYPE_LEAD_IN,		    //引入线
    TECHTYPE_LEAD_MID,			//轮廓中引线
    TECHTYPE_LEAD_OUT,			//引出线
    TECHTYPE_MICRO,				//微连
    TECHTYPE_COLD_POINT,		//冷却点
    TECHTYPE_GROOVE,			//坡口
    TECHTYPE_SHARE_EDGE,		//共边
    TECHTYPE_FLY_CUT_ON,		//飞切开光段
    TECHTYPE_FLY_CUT_OFF,       //飞切关光段
    TECHTYPE_MOVE,              //空移
    TECHTYPE_SLAGCLEAR,         //除渣

    TECHTYPE_OVERCUT,           //过切
    TECHTYPE_GAPCUT,            //欠切
};

void addEntityNc(const FILE_OUTPUT::Section& sec, uint32_t layerId)
{
    if (g_data->entities.empty())
    {
        g_data->entities.push_back(FILE_OUTPUT::Entity());
        g_data->entities.back().layer = layerId;
        g_data->entities.back().sections.push_back(sec);
    }
    else
    {
        if (distance(sec.start, g_data->entities.back().sections.back().end) < 1e-5)
        {
            g_data->entities.back().sections.push_back(sec);
        }
        else
        {
            g_data->entities.push_back(FILE_OUTPUT::Entity());
            g_data->entities.back().layer = layerId;
            g_data->entities.back().sections.push_back(sec);
        }
    }
}

void setSecTechType(EnumTechType techType, FILE_OUTPUT::PathType& pathType)
{
    int iPathType = pathType;
    if (techType == EnumTechType::TECHTYPE_LEAD_IN)
    {
        iPathType += 1000;
    }
    else if (techType == EnumTechType::TECHTYPE_LEAD_OUT)
    {
        iPathType += 2000;
    }
    else if (techType == EnumTechType::TECHTYPE_MICRO)
    {
        iPathType += 10;
    }
    pathType = (FILE_OUTPUT::PathType)iPathType;
}

void readNcThread()
{
    LOG_INFO("filePath: " << (m_ncFilePath.empty() ? std::string("empty") : QString::fromStdWString(m_ncFilePath).toStdString()));
    
    if (g_data)
    {
        for (auto& layer : g_data->layers)
        {
            delete[] layer.layerName;
        }
        delete g_data;
    }
    g_data = new FileData();
    //if (g_rawData) delete g_rawData;
    //g_rawData = new INNER::FileData();

    double axisAcc[3];
    axisAcc[0] = 100;
    axisAcc[1] = 100;
    axisAcc[2] = 100;
    setAxisAttrib(100, axisAcc, axisAcc);
    setAxisName(0, "x");
    setAxisName(1, "y");
    m_errorHandler = errorOccur;
    load(m_ncFilePath);
    if (m_errorOccured)
    {
        g_curState = 0;
        return;
    }
    FILE_OUTPUT::Section section;
    uint32_t layerId = 1;
    EnumTechType techType = EnumTechType::TECHTYPE_NONE;
    Block lastBlk;
    int32_t imageId = 0;
    double lastDestPos[2]{ 0 };
    g_data->entities.clear();
    for (const auto& blk : m_blocks)
    {
        if (blk.stModalData.iPathType == Path_Type::LOCATION)
        {
            memcpy(lastDestPos, blk.stNonmodalData.fDestPos, sizeof(lastDestPos));
            
            // 检查LOCATION是否为点（起点终点相同）
            FILE_OUTPUT::Point fst(blk.stNonmodalData.fStartPos[0], blk.stNonmodalData.fStartPos[1]);
            FILE_OUTPUT::Point sec(blk.stNonmodalData.fDestPos[0], blk.stNonmodalData.fDestPos[1]);
            double dist = distance(fst, sec);
            if (dist < 1e-5)
            {
                // 这是一个点，需要处理
                section.start = fst;
                section.end = sec;
                section.pathType = FILE_OUTPUT::DOT;
                setSecTechType(techType, section.pathType);
                addEntityNc(section, layerId);
                
                if (techType == TECHTYPE_MICRO) techType = TECHTYPE_NONE;
                lastBlk = blk;
                continue;
            }
            
            if (techType != TECHTYPE_MICRO) continue;
        }
        if (blk.stModalData.iPathType == Path_Type::LINE || blk.stModalData.iPathType == Path_Type::LOCATION)
        {
            memcpy(lastDestPos, blk.stNonmodalData.fDestPos, sizeof(lastDestPos));
            FILE_OUTPUT::Point fst(blk.stNonmodalData.fStartPos[0], blk.stNonmodalData.fStartPos[1]);
            FILE_OUTPUT::Point sec(blk.stNonmodalData.fDestPos[0], blk.stNonmodalData.fDestPos[1]);
            section.start = fst;
            section.end = sec;
            
            // 判断是否为点：如果起点和终点距离极小，则标记为DOT
            double dist = distance(fst, sec);
            if (dist < 1e-5)
            {
                section.pathType = FILE_OUTPUT::DOT;
            }
            else
            {
                section.pathType = FILE_OUTPUT::LINE;
            }
            
            setSecTechType(techType, section.pathType);

            addEntityNc(section, layerId);

            if (techType == TECHTYPE_MICRO) techType = TECHTYPE_NONE;
            if (techType == TECHTYPE_LEAD_MID)
            {
                auto iter1 = g_data->entities.rbegin()->sections.rbegin() + 1;
                iter1->end = section.end;
            }
            lastBlk = blk;
        }
        else if (blk.stModalData.iPathType == Path_Type::CLOCKWISE_ARC || blk.stModalData.iPathType == Path_Type::COUNTER_CLOCKWISE_ARC)
        {
            memcpy(lastDestPos, blk.stNonmodalData.fDestPos, sizeof(lastDestPos));
            FILE_OUTPUT::Point fst(blk.stNonmodalData.fStartPos[0], blk.stNonmodalData.fStartPos[1]);
            FILE_OUTPUT::Point sec(blk.stNonmodalData.fDestPos[0], blk.stNonmodalData.fDestPos[1]);
            FILE_OUTPUT::Point center(blk.stNonmodalData.fCircleCenter[0], blk.stNonmodalData.fCircleCenter[1]);
            section.start = fst;
            section.end = sec;
            section.center = center;
            section.pathType = blk.stModalData.iPathType == Path_Type::CLOCKWISE_ARC ? FILE_OUTPUT::CLOCKWISE_ARC : FILE_OUTPUT::COUNTER_CLOCKWISE_ARC;
            section.longRadius = sqrt(pow(fst.x - center.x, 2) + pow(fst.y - center.y, 2));
            section.shortRadius = /*sqrt(pow(sec.x - center.x, 2) + pow(sec.y - center.y, 2))*/0;
            setSecTechType(techType, section.pathType);
            addEntityNc(section, layerId);

            if (techType == TECHTYPE_MICRO) techType = TECHTYPE_NONE;
            if (techType == TECHTYPE_LEAD_MID)
            {
                auto iter1 = g_data->entities.rbegin()->sections.rbegin() + 1;
                iter1->end = section.end;
            }
            lastBlk = blk;
        }
        else if (blk.stNonmodalData.eBlockType == BlockType::TECHNIQUE)
        {
            uint64_t mCode = blk.stNonmodalData.iMCode[0].iMCode;
            uint64_t param = 0;
            if (mCode > 1000 && mCode < 2000)
            {
                //LAYER
                param = mCode - 1000;
                layerId = param;
                if (layerId > g_data->layers.size())
                {
                    FILE_OUTPUT::Layer layerInfo;
                    int startId = g_data->layers.size();
                    for (unsigned int i = 0; i < layerId - startId; ++i)
                    {
                        g_data->layers.push_back(layerInfo);
                    }
                }
            }
            else if (mCode >= 2000 && mCode < 3000)
            {
                //DOT
                param = mCode - 2000;
                FILE_OUTPUT::Point fst(lastDestPos[0], lastDestPos[1]);
                FILE_OUTPUT::Point sec(lastDestPos[0], lastDestPos[1]);
                section.start = fst;
                section.end = sec;
                section.pathType = FILE_OUTPUT::DOT;
                setSecTechType(techType, section.pathType);
                addEntityNc(section, layerId);
                if (techType == TECHTYPE_MICRO) techType = TECHTYPE_NONE;
                if (techType == TECHTYPE_LEAD_MID)
                {
                    auto iter1 = g_data->entities.rbegin()->sections.rbegin() + 1;
                    iter1->end = section.end;
                }
                lastBlk = blk;
            }
            else if (mCode >= 3000)
            {
                //FIGURE_START
                param = mCode - 3000;
                imageId = param;
            }
            else if (mCode == 1)
            {
                //FIGURE_END
                techType = TECHTYPE_NONE;
            }
            else if (mCode == 2) techType = TECHTYPE_LEAD_IN;
            else if (mCode == 3) techType = TECHTYPE_LEAD_OUT;
            else if (mCode == 4) techType = TECHTYPE_LEAD_MID;
            else if (mCode == 5) techType = TECHTYPE_NONE;
            else if (mCode == 6) techType = TECHTYPE_MICRO;
            else if (mCode == 7) techType = TECHTYPE_SHARE_EDGE;
            else if (mCode == 8) techType = TECHTYPE_NONE;
            else if (mCode == 9) techType = TECHTYPE_GROOVE;
            else if (mCode == 10) techType = TECHTYPE_NONE;
            else if (mCode == 11) techType = TECHTYPE_FLY_CUT_ON;
            else if (mCode == 12) techType = TECHTYPE_FLY_CUT_OFF;
        }
    }

    std::wstring layerName;
    for (uint64_t i = 0; i < g_data->layers.size(); ++i)
    {
        g_data->layers[i].isOpen = true;
        layerName = std::to_wstring(i + 1);
        g_data->layers[i].layerName = new wchar_t[layerName.size()];
        for (size_t j = 0; j < layerName.size(); j++)
        {
            g_data->layers[i].layerName[j] = layerName[j];
        }
        g_data->layers[i].layerNameLength = layerName.size();
    }
    g_curState = 0;
}

#define PASTE(x) _fseeki64(stream, shift, SEEK_SET); fread(&(x), sizeof(x), 1, stream); shift += sizeof(x);
uint8_t readData(const std::wstring& __inFile, std::deque<FILE_OUTPUT::Entity>& __data)
{
    LOG_INFO("filePath: " << (__inFile.empty() ? std::string("empty") : QString::fromStdWString(__inFile).toStdString()));
    
    __data.clear();
    uint64_t entityCount = 0;

    FILE* stream = nullptr;
    _wfopen_s(&stream, __inFile.c_str(), L"rb");
    if (!stream) {
        LOG_ERROR("Failed to open file: " << (__inFile.empty() ? std::string("empty") : QString::fromStdWString(__inFile).toStdString()));
        return 1;
    }

    uint64_t shift = 0;
    _fseeki64(stream, shift, SEEK_SET);
    fread(&entityCount, sizeof(entityCount), 1, stream);
    shift += sizeof(entityCount);

    FILE_OUTPUT::Entity entity;
    FILE_OUTPUT::Section section;
    uint64_t sectionSize = 0;
    for (size_t i = 0; i < entityCount; i++)
    {
        PASTE(entity.layer);
        PASTE(entity.color);
        PASTE(sectionSize);
        entity.sections.clear();
        for (size_t j = 0; j < sectionSize; j++)
        {
            PASTE(section);
            entity.sections.push_back(section);
        }
        __data.push_back(entity);
    }
    fclose(stream);
    return 0;
}

void openCAMFileThread()
{
    LOG_INFO("filePath: " << (g_filePath.empty() ? std::string("empty") : QString::fromStdWString(g_filePath).toStdString()));
    
    if (g_data)
    {
        for (auto& layer : g_data->layers)
        {
            delete[] layer.layerName;
        }
        delete g_data;
    }
    g_data = new FileData();
    
    uint8_t result = readData(g_filePath, g_data->entities);
    if (result != 0) {
        LOG_ERROR("Failed to read data from file, error code: " << (int)result);
    }
    
    g_curState = 0;
}

std::wstring right(const std::wstring& input, size_t count) {
    if (count >= input.length()) {
        return input;
    }
    return input.substr(input.length() - count);
}

std::wstring split(const std::wstring& str, std::vector<std::wstring>& tokens, wchar_t delimiter) {
    tokens.clear();
    std::wstring token;
    std::wstringstream ss(str);
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    return token;
}

void loadPlt(const std::wstring& __filePath, FileData* __ptsObjectSet)
{
    LOG_INFO("filePath: " << (__filePath.empty() ? std::string("empty") : QString::fromStdWString(__filePath).toStdString()));
    
    if (__filePath.empty()) {
        LOG_WARNING("filePath is empty");
        return;
    }
    
    if (!__ptsObjectSet) {
        LOG_ERROR("__ptsObjectSet is null");
        return;
    }

    //m_ptsObjectSet = __ptsObjectSet;

    std::wifstream fileStream(__filePath);  // 使用 wifstream 打开文件
    fileStream.imbue(std::locale(""));		// 设置本地编码（重要，支持中文等）
    std::vector<std::wstring> ValueString;	//存放代码行

    if (fileStream.is_open())
    {
        //逐行读取文件内容
        std::wstring line;
        while (std::getline(fileStream, line)) {
            line.pop_back();				// 去掉行末的换行符
            ValueString.push_back(line);	// 逐行读取并输出
        }
        fileStream.close();

        //pltObject->m_bShow = true;
        FILE_OUTPUT::PathType lineType = FILE_OUTPUT::PathType::LINE;

        std::vector<std::wstring> tempString;//存放一行代码经过空格号分割的数据
        int position;
        std::wstring tLayer;
        double X = 0, Y = 0;
        unsigned int nLen = ValueString.size();
        //m_ptsObjectSet->insert(EntityMap::value_type(L"WCS", pltObject));
        for (unsigned int m = 0; m < nLen; m++)
        {
            //将ValueString[m]以空格分隔，存放到tempString中
            split(ValueString[m], tempString, L' ');

            if (tempString.size() == 1)
            {
                //find 函数 返回jk 在s 中的下标位置
                position = tempString[0].find_first_of(L"SP");
                if (position != SIZE_MAX)
                {
                    tLayer = tempString[0].at(2);

                    m++;//跳到下一行
                    if (m == ValueString.size()) {
                        return;
                    }
                    //将ValueString[m]以空格分隔，存放到tempString中
                    split(ValueString[m], tempString, L' ');

                    if (tempString.size() == 2)//经过空格分隔，有两段数据，例如语句 PU58162 37101;
                    {//经过空格分隔得到PU58162与37101;
                        //找到up才开始
                        position = tempString[0].find_first_of(L"PU");
                        if (position != SIZE_MAX)
                        {
                            FILE_OUTPUT::Entity curve;
                            curve.layer = std::stoi(tLayer);
                            std::deque<FILE_OUTPUT::Section> vertexSet;
                            FILE_OUTPUT::Section vertex;
                            lineType = FILE_OUTPUT::PathType::LINE;
                            vertex.pathType = lineType;


                            //解析PU数据
                            X = (std::stod(right(tempString[0], tempString[0].length() - 2))) / 40.0;//实现去掉前两个字符PU或者PD，数值固定除于40
                            Y = (std::stod(tempString[1])) / 40.0;
                            vertex.start = { X,Y,0 };

                            m++;//第一行已经解析完PU，此处往下一行肯定是PD
                            split(ValueString[m], tempString, ' ');

                            X = (std::stod(right(tempString[0], tempString[0].length() - 2))) / 40.0;//实现去掉前两个字符PU或者PD，数值固定除于40
                            Y = (std::stod(tempString[1])) / 40.0;
                            vertex.end = { X,Y,0 };

                            vertexSet.push_back(vertex);

                            //这个循环用于解析PU后面连续的PD，直到指令不是PD开头表示一个Curve结束
                            unsigned int nValueLen = ValueString.size();
                            for (unsigned int k = m + 1; k < nValueLen; k++)
                            {
                                split(ValueString[k], tempString, ' ');
                                if (tempString.size() != 2) {//说明碰到非PU 或者PD,就跳出此循环，重新回到最外层大循环去查找SP图层编号
                                    m = k - 1;//随着解析PD行数增加，增加的数值都是记录在k变量，当碰到一个段落解析完PD数据，需要把k的数值叠加到m变量，回到大循环时才能跳转到正确的行数
                                    //此处之所以是m=k-1而不是m=k，是因为最外层大循环是for循环，在循环末尾会执行m++，所以提前减去1来抵消末尾的m++

                                    //把Curve数据加入到链表,判断曲线第一个点与最后一个点坐标是否相同
                                    //if (distance(vertexSet[0].start, vertexSet[vertexSet.size() - 1].end) < TOL)
                                    //{
                                    //	lineType = LineTypeFlags::Closed;//坐标相同设置为闭合属性
                                    //}

                                    curve.sections = vertexSet;
                                    __ptsObjectSet->entities.push_back(curve);
                                    break;
                                }
                                else if (tempString.size() == 2)//经过空格分隔，有两段数据，例如语句 PD58162 37101;
                                {//此处肯定是PD指令
                                    vertex.start = vertex.end;//将上一个PD的end点作为下一个PD的start点
                                    X = (std::stod(right(tempString[0], tempString[0].length() - 2))) / 40.0;//实现去掉前两个字符PU或者PD，数值固定除于40
                                    Y = (std::stod(tempString[1])) / 40.0;
                                    vertex.end = { X,Y,0 };
                                    vertexSet.push_back(vertex);
                                }
                            }
                        }
                        else
                        {//如果SP下面不是PU，就直接跳过
                            break;
                        }
                    }
                }
            }
        }
    }
}

void openPltFileThread()
{
    LOG_INFO("filePath: " << (g_filePath.empty() ? std::string("empty") : QString::fromStdWString(g_filePath).toStdString()));
    
    if (g_data)
    {
        for (auto& layer : g_data->layers)
        {
            delete[] layer.layerName;
        }
        delete g_data;
    }
    g_data = new FileData();
    
    loadPlt(g_filePath, g_data);
    g_curState = 0;
}

int ReadFile::openFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol)
{
    LOG_INFO("filePath: " << (filePath ? std::wstring(filePath).c_str() : L"null") << ", lineArcs: " << lineArcs << ", epsilon: " << epsilon << ", nDefaultUint: " << nDefaultUint << ", jointTol: " << jointTol);
    if (g_curState == 1) {
        LOG_WARNING("return: 1 (g_curState already 1)");
        return 1;
    }
    g_filePath = filePath;
    g_lineArcs = lineArcs;
    g_epsilon = epsilon;
    g_nDefaultUint = nDefaultUint;
    g_jointTol = jointTol;
    g_curState = 1;
    if (g_filePath.find(L".nc") != SIZE_MAX || g_filePath.find(L".NC") != SIZE_MAX)
    {
        if (m_defaultKeyWords.empty())
        {
            m_defaultKeyWords.push_back('g');
            m_defaultKeyWords.push_back('m');
            m_defaultKeyWords.push_back('i');
            m_defaultKeyWords.push_back('j');
            m_defaultKeyWords.push_back('f');
            m_defaultKeyWords.push_back('@');
            m_defaultKeyWords.push_back('%');
            m_defaultKeyWords.push_back('p');
            m_defaultKeyWords.push_back('l');
            m_defaultKeyWords.push_back('d');
            m_defaultKeyWords.push_back('r');

            specKeyWord.insert(std::map<std::string, std::string>::value_type("LAYER", "L"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("DOT", "D"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("FIGURE_START", "R"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("FIGURE_END", "M1"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("LEAD_IN", "M2"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("LEAD_OUT", "M3"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("LEAD_MIDDLE", "M4"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("LEAD_END", "M5"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("MICRO", "M6"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("EDGE_SHARED_START", "M7"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("EDGE_SHARED_END", "M8"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("GROOVE_START", "M9"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("GROOVE_END", "M10"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("FLY_START", "M11"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("FLY_END", "M12"));
            specKeyWord.insert(std::map<std::string, std::string>::value_type("LAYER_CANCEL", "M13"));
        }
        //Reset
        memset(m_keyVal, 0, sizeof(m_keyVal));
        memset(m_axisPos, 0, sizeof(m_axisPos));
        memset(m_axisShiftG54, 0, sizeof(m_axisShiftG54));
        memset(m_axisShiftG55, 0, sizeof(m_axisShiftG55));
        memset(m_axisShiftG56, 0, sizeof(m_axisShiftG56));
        memset(m_axisShiftG57, 0, sizeof(m_axisShiftG57));
        memset(m_axisShiftG58, 0, sizeof(m_axisShiftG58));
        memset(m_axisShiftG59, 0, sizeof(m_axisShiftG59));
        memset(m_axisShiftG92, 0, sizeof(m_axisShiftG92));
        m_moveModePrev = MOVE_MODE_DEFINITE;
        m_moveTypePrev = MOVE_TYPE_LINE;
        m_blocks.clear();
        m_blockId = 0;
        m_validPlanePrev = 0;
        m_validPlane = 0;
        m_curShifArray = nullptr;
        m_unit = UNIT_MILIMITRE;
        m_acc = DBL_MAX;
        m_dec = DBL_MAX;
        m_errorOccured = false;
        m_stop = false;
        //clear();
        m_isStandard = false;
        m_ncFilePath = g_filePath;

        std::thread trd(readNcThread);
        trd.detach();
    }
    else if (g_filePath.find(L".nsln") != SIZE_MAX || g_filePath.find(L".NSLN") != SIZE_MAX)
    {
        std::thread trd(openCAMFileThread);
        trd.detach();
    }
    else if (g_filePath.find(L".dxf") != SIZE_MAX || g_filePath.find(L".DXF") != SIZE_MAX)
    {
        std::thread trd(openFileThread);
        trd.detach();
    }
    else if (g_filePath.find(L".plt") != SIZE_MAX || g_filePath.find(L".PLT") != SIZE_MAX)
    {
        std::thread trd(openPltFileThread);
        trd.detach();
    }

    LOG_INFO("ReadFile::openFile finish, filePath: " << (g_filePath.empty() ? std::string("empty") : QString::fromStdWString(g_filePath).toStdString()));
    return 0;
}

uint64_t ReadFile::getFileData()
{
    if (g_curState == 0)
    {
        return (uint64_t)g_data;
    }
    return 0;
}

template<typename _PathType>
EnumTechType getTechType(_PathType pathType)
{
    EnumTechType ret = EnumTechType::TECHTYPE_NONE;
    int iPathType = pathType;
    if (iPathType >= 2000)
    {
        ret = EnumTechType::TECHTYPE_LEAD_OUT;
    }
    else if (iPathType >= 1000)
    {
        ret = EnumTechType::TECHTYPE_LEAD_IN;
    }
    else if (iPathType >= 10)
    {
        ret = EnumTechType::TECHTYPE_MICRO;
    }
    return ret;
}

FILE_OUTPUT::PathType getPathType(const FILE_OUTPUT::PathType& pathType)
{
    int iPathType = pathType;
    iPathType %= 10;
    return (FILE_OUTPUT::PathType)iPathType;
}



//整圆拆半圆
FILE_OUTPUT::Entity circleToArcs(const FILE_OUTPUT::Entity& __circle)
{
    FILE_OUTPUT::Entity ret;
    FILE_OUTPUT::Point start;
    FILE_OUTPUT::Point end;
    FILE_OUTPUT::Section sec;
    bool condition1 = false;
    bool condition2 = false;
    for (const auto& ref : __circle.sections)
    {
        condition1 = ref.pathType == FILE_OUTPUT::CIRCLE;
        condition2 = false;
        if (ref.pathType == FILE_OUTPUT::CLOCKWISE_ARC || ref.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC)
        {
            if (distance(ref.start, ref.end) < 1e-5)
            {
                condition2 = true;
            }
        }
        if (condition1 || condition2)
        {
            if (ref.pathType == FILE_OUTPUT::CIRCLE)
            {
                sec.pathType = FILE_OUTPUT::CLOCKWISE_ARC;
                if (ref.start.x == DBL_MAX)
                {
                    start.x = ref.center.x;
                    start.y = ref.center.y + ref.longRadius;
                    end.x = start.x;
                    end.y = ref.center.y - ref.longRadius;
                }
                else
                {
                    auto dist = distance(ref.start, ref.end);
                    if (dist > 1e-3)
                    {
                        throw std::runtime_error("SXDATMGR_EXCEPTION");
                        return ret;
                    }
                    start = ref.start;
                    double deltaX = ref.center.x - start.x;
                    double deltaY = ref.center.y - start.y;
                    end.x = start.x + 2 * deltaX;
                    end.y = start.y + 2 * deltaY;
                }
            }
            else
            {
                start = ref.start;
                double deltaX = ref.center.x - start.x;
                double deltaY = ref.center.y - start.y;
                end.x = start.x + 2 * deltaX;
                end.y = start.y + 2 * deltaY;
                sec.pathType = ref.pathType;
            }
            sec.start = start;
            sec.end = end;
            sec.center = ref.center;
            ret.sections.push_back(sec);
            std::swap(sec.start, sec.end);
            ret.sections.push_back(sec);
        }
        else
        {
            ret.sections.push_back(ref);
        }
    }
    ret.layer = __circle.layer;
    return ret;
}

void ReadFile::saveFile(const wchar_t* filePath, uint64_t entities)
{
    int m_saveFilePercent = 0;
    FileData* pEntities = (FileData*)entities;
    //writeData(L"d:\\saveFile(IN).cam", pEntities->entities);
    for (auto& entity : pEntities->entities)
    {
        try
        {
            int color = entity.color;
            entity = circleToArcs(entity);
            entity.color = color;
        }
        catch (const std::exception& e)
        {
            g_sysErrStr = L"error! fail to create data";
            std::thread errTrd(printErrorThread);
            errTrd.detach();
            g_curState = 0;
            return;
        }
    }


    std::wstring filePathW = filePath;
    if (filePathW.find(L".NC") != SIZE_MAX || filePathW.find(L".nc") != SIZE_MAX)
    {
        std::vector<INNER::Entity> entitiesVec;
        size_t tolSection = 0;
        size_t curSection = 1;
        size_t sectionCount = 0;
        for (const auto& img : pEntities->entities)
        {
            tolSection += img.sections.size();
        }

        INNER::Entity entity;
        INNER::Section section;
        EnumTechType techType = EnumTechType::TECHTYPE_NONE;
        int pathType = 0;
        for (auto& img : pEntities->entities)
        {
            if (!img.sections.empty())
            {
                std::vector<FILE_OUTPUT::Section> slagsClear;
                auto iter = img.sections.begin();
                techType = getTechType(iter->pathType);
                while (techType == EnumTechType::TECHTYPE_SLAGCLEAR)
                {
                    slagsClear.push_back(*iter);
                    ++iter;
                }
                if (!slagsClear.empty())
                {
                    entity.layer = 9;
                    entity.sections.clear();
                    for (auto& sec : slagsClear)
                    {
                        section.start = sec.start;
                        section.end = sec.end;
                        section.center = sec.center;
                        pathType = sec.pathType;
                        section.pathType = (INNER::PathType)pathType;
                        techType = EnumTechType::TECHTYPE_NONE;
                        entity.sections.push_back(section);
                        ++sectionCount;
                        m_saveFilePercent = (double)sectionCount / tolSection * 100 * 0.5;
                    }
                    entitiesVec.push_back(entity);
                }
            }
            /*entity.activated = true;
            entity.close = img.bClosed;*/
            entity.layer = img.layer;
            /*entity.ptBottomLeft = img.ptBottomLeft;
            entity.ptUpperRight = img.ptUpperRight;*/
            entity.sections.clear();
            uint8_t onlyPoint = 0;
            for (auto& sec : img.sections)
            {
                techType = getTechType(sec.pathType);
                if (techType == EnumTechType::TECHTYPE_SLAGCLEAR) continue;
                section.start = sec.start;
                section.end = sec.end;
                section.center = sec.center;
                switch (getPathType(sec.pathType))
                {
                case FILE_OUTPUT::DOT:
                    if (onlyPoint >= 0) onlyPoint++;
                    break;
                default:
                    onlyPoint = -1;
                    break;
                }
                pathType = sec.pathType;
                section.pathType = (INNER::PathType)pathType;
                entity.sections.push_back(section);
                ++curSection;
                ++sectionCount;
                m_saveFilePercent = (double)sectionCount / tolSection * 100 * 0.5;
            }

            if (onlyPoint == 1 /*&& img.vecSectionData.begin()->iLineType == EnumSectionType::SECTION_POINT*/)
            {
                entity.layer = 10;
            }
            entitiesVec.push_back(entity);
        }

        std::string stdStr = ws2s(filePathW);
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)filePathW.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif
        //写文件
        DeleteFile(cStr);
        std::string ncLine;
        std::ofstream outfile;
        outfile.open(filePathW, std::ios_base::app);
        std::string xPos;
        std::string yPos;
        std::string IVal;
        std::string JVal;
        std::string centerInfo;
        uint64_t lineNum = 10;
        uint64_t lineNumAdd = 10;
        unsigned lastLayer = -1;
        EnumTechType lastTech = EnumTechType::TECHTYPE_NONE;
        uint64_t secCount = 1;
        outfile << "%" << std::endl;
        ncLine = std::string("N").append(std::to_string(lineNum));
        lineNum += lineNumAdd;
        ncLine.append(" G92 X0 Y0");
        outfile << ncLine << std::endl;

        sectionCount = 0;
        int iPathType = 0;
        for (auto& entity : entitiesVec)
        {
            if (!entity.sections.empty())
            {
                ncLine = std::string("N").append(std::to_string(lineNum));
                lineNum += lineNumAdd;
                ncLine.append(" G00 ");
                xPos = std::string("X").append(std::to_string(entity.sections[0].start.x));//
                yPos = std::string("Y").append(std::to_string(entity.sections[0].start.y));//
                ncLine.append(xPos).append(" ").append(yPos);
                outfile << ncLine << std::endl;
                if (lastLayer != entity.layer)
                {
                    ncLine = std::string("LAYER ").append(std::to_string(entity.layer));
                    outfile << ncLine << std::endl;
                }
                lastLayer = entity.layer;
                ncLine = std::string("FIGURE_START ").append(std::to_string(secCount));
                secCount += 1;
                outfile << ncLine << std::endl;
                for (auto& section : entity.sections)
                {
                    ++sectionCount;
                    m_saveFilePercent = (double)sectionCount / tolSection * 100 * 0.5 + 50;
                    techType = getTechType(section.pathType);

                    iPathType = section.pathType;
                    iPathType %= 10;
                    section.pathType = (INNER::PathType)iPathType;

                    if (techType == EnumTechType::TECHTYPE_MICRO)
                    {
                        ncLine = "MICRO";
                        outfile << ncLine << std::endl;
                    }
                    else if (techType == EnumTechType::TECHTYPE_LEAD_IN)
                    {
                        if (lastTech != EnumTechType::TECHTYPE_LEAD_IN)
                        {
                            ncLine = "LEAD_IN";
                            outfile << ncLine << std::endl;
                        }
                    }
                    else if (techType == EnumTechType::TECHTYPE_COLD_POINT)
                    {
                        if (section.pathType == INNER::DOT)
                        {
                            ncLine = "DOT 1";
                            outfile << ncLine << std::endl;
                            continue;
                        }
                        else
                        {
                            /*m_errMsg = TEXT("单点数据异常，生成文件失败");
                            CREATE_THREAD(2, printErrorThread);
                            outfile.close();*/
                            return;
                        }
                    }
                    else if (techType == EnumTechType::TECHTYPE_FLY_CUT_ON)
                    {
                        ncLine = "FLY_START";
                        outfile << ncLine << std::endl;
                    }
                    else if (techType == EnumTechType::TECHTYPE_FLY_CUT_OFF)
                    {
                        ncLine = "FLY_END";
                        outfile << ncLine << std::endl;
                    }
                    else if (techType == EnumTechType::TECHTYPE_NONE)
                    {
                        if (lastTech == EnumTechType::TECHTYPE_LEAD_IN ||
                            lastTech == EnumTechType::TECHTYPE_LEAD_MID ||
                            lastTech == EnumTechType::TECHTYPE_LEAD_OUT)
                        {
                            ncLine = "LEAD_END";
                            outfile << ncLine << std::endl;
                        }
                    }
                    lastTech = techType;
                    centerInfo = " ";
                    ncLine = std::string("N").append(std::to_string(lineNum));
                    lineNum += lineNumAdd;
                    if (section.pathType == INNER::LINE)
                    {
                        ncLine.append(" G01 ");
                        centerInfo.clear();
                    }
                    else if (section.pathType == INNER::CLOCKWISE_ARC)
                    {
                        ncLine.append(" G02 ");
                        IVal = std::string("I").append(std::to_string(section.center.x - section.start.x));//
                        JVal = std::string("J").append(std::to_string(section.center.y - section.start.y));//
                        centerInfo.append(IVal).append(" ").append(JVal);
                    }
                    else if (section.pathType == INNER::COUNTER_CLOCKWISE_ARC)
                    {
                        ncLine.append(" G03 ");
                        IVal = std::string("I").append(std::to_string(section.center.x - section.start.x));//
                        JVal = std::string("J").append(std::to_string(section.center.y - section.start.y));//
                        centerInfo.append(IVal).append(" ").append(JVal);
                    }
                    xPos = std::string("X").append(std::to_string(section.end.x));//
                    yPos = std::string("Y").append(std::to_string(section.end.y));//
                    ncLine.append(xPos).append(" ").append(yPos).append(centerInfo);
                    outfile << ncLine << std::endl;
                }
                ncLine = "FIGURE_END";
                outfile << ncLine << std::endl;
            }
            else
            {
                /*m_errMsg = TEXT("轮廓异常，生成文件失败");
                CREATE_THREAD(2, printErrorThread);
                outfile.close();*/
                return;
            }
        }

        outfile << "M30";
        outfile.close();
    }
    else if (filePathW.find(L".dxf") != SIZE_MAX)
    {
        std::wstring m_outFilePath = filePath;
        std::string stdStr = ws2s(m_outFilePath);
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)m_outFilePath.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif
        DeleteFile(cStr);
        DL_Dxf* dxf = new DL_Dxf();
        
        DL_Codes::version exportVersion = DL_Codes::AC1015;
        DL_WriterA* dw = dxf->out(convert(m_outFilePath.c_str()).c_str(), exportVersion);
        if (dw == NULL) {
            LOG_ERROR("Failed to create DL_WriterA for file: " << (m_outFilePath.empty() ? std::string("empty") : QString::fromStdWString(m_outFilePath).toStdString()));
            delete dxf;
            return;
        }

        dxf->writeHeader(*dw);
        /*
        // int variable:
        dw->dxfString(9, "$INSUNITS");
        dw->dxfInt(70, 4);
        // real (double, float) variable:
        dw->dxfString(9, "$DIMEXE");
        dw->dxfReal(40, 1.25);
        // string variable:
        dw->dxfString(9, "$TEXTSTYLE");
        dw->dxfString(7, "Standard");
        // vector variable:
        dw->dxfString(9, "$LIMMIN");
        dw->dxfReal(10, 0.0);
        dw->dxfReal(20, 0.0);
        */
        dw->sectionEnd();
        dw->sectionTables();
        dxf->writeVPort(*dw);

        dw->tableLinetypes(3);
        dxf->writeLinetype(*dw, DL_LinetypeData("BYBLOCK", "BYBLOCK", 0, 0, 0.0));
        dxf->writeLinetype(*dw, DL_LinetypeData("BYLAYER", "BYLAYER", 0, 0, 0.0));
        dxf->writeLinetype(*dw, DL_LinetypeData("CONTINUOUS", "Continuous", 0, 0, 0.0));
        dw->tableEnd();

        //创建Layer - 根据entities中每个图形的color参数来设置图层颜色
        // 首先统计实际使用的图层数量，并收集每个图层对应的颜色
        std::set<int> usedLayers;
        std::map<int, long> layerColors; // 映射图层ID到图层颜色
        
        for (const auto& img : pEntities->entities) {
            usedLayers.insert(img.layer);
            // 如果该图层还没有记录颜色，或者当前实体有有效颜色，则更新图层颜色
            if (layerColors.find(img.layer) == layerColors.end() || img.color != 0) {
                layerColors[img.layer] = img.color;
            }
        }
        
        int numberOfLayers = usedLayers.size() + 1; // +1 for default layer "0"
        dw->tableLayers(numberOfLayers);

        // 写入默认图层 "0"
        dxf->writeLayer(*dw,
            DL_LayerData("0", 0),
            DL_Attributes(
                std::string(""),      // leave empty
                DL_Codes::white,        // default color
                100,                  // default width
                "CONTINUOUS", 1.0));       // default line style

        // 为每个实际使用的图层创建图层定义，使用对应实体的颜色
        std::string layerName;
        
        for (int layerId : usedLayers) {
            layerName = std::string("layer").append(std::to_string(layerId + 1));
            
            // 从layerColors映射中获取该图层的颜色
            long layerColor = DL_Codes::white; // 默认白色
            if (layerColors.find(layerId) != layerColors.end()) {
                layerColor = layerColors[layerId];
            }
            
            dxf->writeLayer(*dw,
                DL_LayerData(layerName, 0),
                DL_Attributes(
                    std::string(""),
                    layerColor,        // 使用该图层中实体的颜色
                    100,
                    "CONTINUOUS", 1.0));
        }

        dw->tableEnd();
        //

        dw->tableStyle(1);
        dxf->writeStyle(*dw, DL_StyleData("standard", 0, 2.5, 1.0, 0.0, 0, 2.5, "txt", ""));
        dw->tableEnd();

        dxf->writeView(*dw);
        dxf->writeUcs(*dw);

        dw->tableAppid(1);
        dxf->writeAppid(*dw, "ACAD");
        dw->tableEnd();

        dxf->writeDimStyle(*dw, 1, 1, 1, 1, 1);

        dxf->writeBlockRecord(*dw);
        dxf->writeBlockRecord(*dw, "myblock1");
        dxf->writeBlockRecord(*dw, "myblock2");
        dw->tableEnd();

        dw->sectionEnd();

        dw->sectionBlocks();
        dxf->writeBlock(*dw, DL_BlockData("*Model_Space", 0, 0.0, 0.0, 0.0));
        dxf->writeEndBlock(*dw, "*Model_Space");
        dxf->writeBlock(*dw, DL_BlockData("*Paper_Space", 0, 0.0, 0.0, 0.0));
        dxf->writeEndBlock(*dw, "*Paper_Space");
        dxf->writeBlock(*dw, DL_BlockData("*Paper_Space0", 0, 0.0, 0.0, 0.0));
        dxf->writeEndBlock(*dw, "*Paper_Space0");

        dxf->writeBlock(*dw, DL_BlockData("myblock1", 0, 0.0, 0.0, 0.0));
        // ...
        // write block entities e.g. with dxf->writeLine(), ..
        // ...
        dxf->writeEndBlock(*dw, "myblock1");

        dxf->writeBlock(*dw, DL_BlockData("myblock2", 0, 0.0, 0.0, 0.0));
        // ...
        // write block entities e.g. with dxf->writeLine(), ..
        // ...
        dxf->writeEndBlock(*dw, "myblock2");

        dw->sectionEnd();
        dw->sectionEntities();

        uint64_t tolSection = 0;
        uint64_t sectionCount = 0;
        for (const auto& img : pEntities->entities)
        {
            tolSection += img.sections.size();
        }

        for (const auto& img : pEntities->entities)
        {
            // 确保图层名称与定义的图层名称一致
            // 图层定义使用 layer1, layer2, layer3, ...
            // 所以这里也应该使用 img.layer + 1
            layerName = std::string("layer").append(std::to_string(img.layer + 1));
            
            // 每个entity就像FIGURE_START到FIGURE_END的一个完整图形
            // 将多个ARC合成一个带有很多凸度和顶点的LWPOLYLINE
            if (!img.sections.empty()) {
                
                // 收集所有顶点
                std::vector<DL_VertexData> vertices;
                
                for (size_t i = 0; i < img.sections.size(); ++i) {
                    const auto& section = img.sections[i];
                    
                    if (/*m_stopCreateNc*/false) {
                        dw->sectionEnd();
                        dxf->writeObjects(*dw);
                        dxf->writeObjectsEnd(*dw);
                        dw->dxfEOF();
                        dw->close();
                        delete dw;
                        delete dxf;
                        DeleteFile(cStr);
                        return;
                    }
                    
                    DL_VertexData vertex;
                    vertex.x = section.start.x;
                    vertex.y = section.start.y;
                    vertex.z = 0.0;
                    vertex.bulge = 0.0;
                    
                    // 如果当前section是圆弧，计算bulge值
                    if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC ||
                        section.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC) {
                        
                        // 计算圆弧的起始和结束角度
                        double startAngle = atan2(section.start.y - section.center.y, 
                                                section.start.x - section.center.x);
                        double endAngle = atan2(section.end.y - section.center.y, 
                                              section.end.x - section.center.x);
                        
                        double sweepAngle = endAngle - startAngle;
                        
                        // 规范化角度范围
                        if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC) {
                            // 顺时针：确保sweepAngle为负值
                            if (sweepAngle > 0) sweepAngle -= 2 * M_PI;
                            vertex.bulge = -tan(fabs(sweepAngle) / 4.0);  // 负值表示顺时针
                        } else {
                            // 逆时针：确保sweepAngle为正值
                            if (sweepAngle < 0) sweepAngle += 2 * M_PI;
                            vertex.bulge = tan(sweepAngle / 4.0);  // 正值表示逆时针
                        }
                    }
                    
                    vertices.push_back(vertex);
                    ++sectionCount;
                    m_saveFilePercent = (double)sectionCount / tolSection * 100;
                }
                
                // 检查是否需要闭合（类似NC文件中图形的完整性）
                bool shouldClose = false;
                if (vertices.size() > 2) {
                    const auto& lastSection = img.sections.back();
                    double dist = sqrt(pow(vertices[0].x - lastSection.end.x, 2) + 
                                     pow(vertices[0].y - lastSection.end.y, 2));
                    shouldClose = (dist < 0.01);  // 容差
                }
                
                // 如果不闭合，添加最后一个顶点
                if (!shouldClose && !img.sections.empty()) {
                    const auto& lastSection = img.sections.back();
                    DL_VertexData lastVertex;
                    lastVertex.x = lastSection.end.x;
                    lastVertex.y = lastSection.end.y;
                    lastVertex.z = 0.0;
                    lastVertex.bulge = 0.0;
                    vertices.push_back(lastVertex);
                }
                
                // 创建LWPOLYLINE（类似NC文件的整体图形概念）
                DL_PolylineData polylineData(vertices.size(), 0, 0, shouldClose ? 1 : 0);  // 闭合标志
                
                // 实体颜色设置：使用BYLAYER让实体继承图层颜色
                // 这是CAD软件的标准做法，确保颜色显示正确
                dxf->writePolyline(*dw, polylineData, 
                    DL_Attributes(layerName, 256, -1, "BYLAYER", 1.0));  // 256 = BYLAYER
                
                // 写入所有顶点
                for (const auto& vertex : vertices) {
                    dxf->writeVertex(*dw, vertex);
                }
                
                dxf->writePolylineEnd(*dw);
            } else if (!img.sections.empty()) {
                // 单个section的情况，也作为LWPOLYLINE处理以保持一致性
                const auto& section = img.sections[0];
                
                if (/*m_stopCreateNc*/false) {
                    dw->sectionEnd();
                    dxf->writeObjects(*dw);
                    dxf->writeObjectsEnd(*dw);
                    dw->dxfEOF();
                    dw->close();
                    delete dw;
                    delete dxf;
                    DeleteFile(cStr);
                    return;
                }
                
                // 创建包含起点和终点的LWPOLYLINE
                std::vector<DL_VertexData> vertices;
                
                DL_VertexData startVertex;
                startVertex.x = section.start.x;
                startVertex.y = section.start.y;
                startVertex.z = 0.0;
                startVertex.bulge = 0.0;
                
                // 如果是圆弧，计算bulge值
                if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC ||
                    section.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC) {
                    
                    double startAngle = atan2(section.start.y - section.center.y, 
                                            section.start.x - section.center.x);
                    double endAngle = atan2(section.end.y - section.center.y, 
                                          section.end.x - section.center.x);
                    
                    double sweepAngle = endAngle - startAngle;
                    
                    if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC) {
                        if (sweepAngle > 0) sweepAngle -= 2 * M_PI;
                        startVertex.bulge = -tan(fabs(sweepAngle) / 4.0);
                    } else {
                        if (sweepAngle < 0) sweepAngle += 2 * M_PI;
                        startVertex.bulge = tan(sweepAngle / 4.0);
                    }
                }
                
                vertices.push_back(startVertex);
                
                // 添加终点
                DL_VertexData endVertex;
                endVertex.x = section.end.x;
                endVertex.y = section.end.y;
                endVertex.z = 0.0;
                endVertex.bulge = 0.0;
                vertices.push_back(endVertex);
                
                // 写入LWPOLYLINE
                DL_PolylineData polylineData(vertices.size(), 0, 0, 0);  // 单段不闭合
                
                // 实体颜色设置：使用BYLAYER让实体继承图层颜色
                dxf->writePolyline(*dw, polylineData, 
                    DL_Attributes(layerName, 256, -1, "BYLAYER", 1.0));  // 256 = BYLAYER
                
                for (const auto& vertex : vertices) {
                    dxf->writeVertex(*dw, vertex);
                }
                
                dxf->writePolylineEnd(*dw);
                
                ++sectionCount;
                m_saveFilePercent = (double)sectionCount / tolSection * 100;
            }
        }

        dw->sectionEnd();

        dxf->writeObjects(*dw);
        dxf->writeObjectsEnd(*dw);

        dw->dxfEOF();
        dw->close();
        delete dw;
        delete dxf;
    }
    else
    {
        writeData(filePath, pEntities->entities);
    }
}
