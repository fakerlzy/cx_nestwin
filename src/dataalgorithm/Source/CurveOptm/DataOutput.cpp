#define QT_VERSION
//#include "pch.h"
#include <unordered_set>

#ifdef QT_VERSION
#include "../Include/CurveOptm/dxfBase.h"
#else
#include "dxfBase.h" 
#endif

#include <fstream>
#include <mutex>
#include <strsafe.h>


#ifdef QT_VERSION
#include "../Include/CurveOptm/dl_dxf.h"
#else
#include "dl_dxf.h"
#include "dl_creationadapter.h"
#endif
//using namespace FILE_OUTPUT;

#ifdef QT_VERSION
#include "../Include/CurveOptm/smoothing.hpp"
#include "../Include/CurveOptm/IDataOutput.h"
#else
#include "smoothing.hpp"
#include "IDataOutput.h"
#define VERSION_STR "0001"
#endif
#include "enhanced_logging.h"

#ifdef QT_VERSION
void GdiplusStartup(void*, void*, void*) {}
void GdiplusShutdown(ULONG_PTR) {}
#endif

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
            double angle1 = calcPtToPtAngle(edge.start, edge.end);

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
        addr(__addr), size(__size) {
    }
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
        file.close();
        return Buffer(nullptr, SIZE_MAX);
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
        pDxfR14Trim->mDxfLayerDataOut[i].mLayerName = pDxfR14Trim->GetLayerName(i);      //层名 (层数据)
        pDxfR14Trim->mDxfLayerDataOut[i].LayerColor = pDxfR14Trim->GetLayerColor(i);     //层颜色
        pDxfR14Trim->mDxfLayerDataOut[i].IsOpen = pDxfR14Trim->GetLayerOpenClose(i);     //该图层是否处于打开状态
        pDxfR14Trim->mDxfLayerDataOut[i].LineName = pDxfR14Trim->GetLayerLineType(i);    //缺省线型名
        pDxfR14Trim->mDxfLayerDataOut[i].nEntity = 0;

        //输出实体个数统计
        pDxfR14Trim->EntitesNumber[i] = 0;
    }
    //统计各层实体数，定义层实体管理数组
    int ki = 0;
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
        //增加实体时应继续添加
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

    //增加实体时应继续添加
    //...
}

//功能：读取DXF文件
bool ReadDxfFile(CDxfBase& dxfTrim, const std::wstring& Dxf_Filename)
{
    char* szBuffer = nullptr;
    ULONG	nBufferSize = 0;
    ULONG	nDataPos = 0;

    //读取文件到内存
    std::ifstream file(Dxf_Filename, std::ios::in | std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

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

//判断是否是封闭轮廓
bool isEntityClosed(const INNER::Entity& ent, double tol = 1e-4)
{
	bool isClosedEnt = false;
	if (ent.sections.size() > 1)
	{
		if (distance(ent.sections[0].start, ent.sections.back().end) <= tol)
		{
			isClosedEnt = true;
		}
	}
	return isClosedEnt;
}

// 点到直线距离
double perpendicularDistance(const FILE_OUTPUT::Point& p, const FILE_OUTPUT::Point& linePoint1, const FILE_OUTPUT::Point& linePoint2) {
    // 直线方程：Ax + By + C = 0
    double A = linePoint2.y - linePoint1.y;
    double B = linePoint1.x - linePoint2.x;
    double C = linePoint2.x * linePoint1.y - linePoint1.x * linePoint2.y;

    // 点到直线的距离公式
    return std::abs(A * p.x + B * p.y + C) / std::sqrt(A * A + B * B);
}

//节点抽稀算法简化曲线
std::vector<FILE_OUTPUT::Point> simplify(const std::vector<FILE_OUTPUT::Point>& points, double epsilon) {
    if (points.size() < 3) {
        return points; // 少于3个点直接返回
    }

    // 找到离线段最远的点
    int index = 0;
    double maxDist = 0;
    for (int i = 1; i < points.size() - 1; ++i) {
        double dist = perpendicularDistance(points[i], points[0], points.back());
        if (dist > maxDist) {
            index = i;
            maxDist = dist;
        }
    }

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

//计算两条线段间的夹角
double getCornerAngle(const FitLineArc& __left, const FitLineArc& __right)
{
    double crossPoint[2];
    double center[2];
    memcpy(crossPoint, &__left.end, sizeof(crossPoint));

	if (__left.getPathType() == FIT_LNE)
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
	if (__left.getPathType() != FIT_LNE)
	{
		angle1 = PI * 0.5 - angle1;
	}

	//
	if (__right.getPathType() == FIT_LNE)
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
	if (__right.getPathType() != FIT_LNE)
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

		if (__left.getPathType() == FIT_LNE)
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
		if (__left.getPathType() != FIT_LNE)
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

		if (__right.getPathType() == FIT_LNE)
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
		if (__right.getPathType() != FIT_LNE)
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

	if (__left.getPathType() == FIT_LNE)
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
		if (__left.getPathType() == FIT_ARC_FOR)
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

	if (__right.getPathType() == FIT_LNE)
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
		if (__right.getPathType() == FIT_ARC_FOR)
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

//重设实体起点
void resetStartPoint(INNER::Entity& ent, const INNER::Point& __newStartPoint)
{
	if (ent.sections.size() == 0) return;
	INNER::Point oldStartPoint = ent.sections[0].start;
	auto newStartPoint = __newStartPoint;
	if (distance(oldStartPoint, newStartPoint) < 1e-6) return;
	//如果是非闭合图形，则退出
	if (ent.sections.size() > 1)
	{
		if (distance(ent.sections.front().start, ent.sections.back().end) > 1e-3)
		{
			return;
		}
	}

	//找到包含newStartPoint的线段
	size_t secIdx = SIZE_MAX;
	double minDist = DBL_MAX;
	double dist = DBL_MAX;
	double fixX = 0.0;
	double fixY = 0.0;
	double x = 0.0;
	double y = 0.0;
	for (size_t i = 0; i < ent.sections.size(); ++i)
	{
		const INNER::Section& sec = ent.sections[i];
		dist = getNearestPoint(newStartPoint, sec, fixX, fixY);
		if (dist < minDist)
		{
			minDist = dist;
			secIdx = i;
			x = fixX;
			y = fixY;
		}
	}
	newStartPoint.x = x;
	newStartPoint.y = y;
	//没有找到则返回
	if (secIdx == SIZE_MAX) return;
	//重建实体的线段顺序
	std::deque<INNER::Section> newSections;
	//从secIdx开始添加线段
	size_t n = ent.sections.size();
	INNER::Section lastSec;
	for (size_t i = 0; i < n; ++i)
	{
		size_t idx = (secIdx + i) % n;
		INNER::Section sec = ent.sections[idx];
		//调整第一条线段的起点为newStartPoint
		if (i == 0)
		{
			lastSec = sec;
			lastSec.end = newStartPoint;
			sec.start = newStartPoint;
		}
		if (distance(sec) > 1e-5) newSections.push_back(sec);
	}
	if (distance(lastSec) > 1e-5)
	{
		newSections.push_back(lastSec);
	}
	ent.sections = std::move(newSections);
}

bool isPointOnCircle(const FILE_OUTPUT::Point& point, double cx, double cy, double radius, double epsilon)
{
    double distance = std::sqrt(std::pow(point.x - cx, 2) + std::pow(point.y - cy, 2));
    return std::abs(distance - radius) < epsilon; //设置误差范围
}

void smpfyProcess(uint64_t low, uint64_t high);
void smpfyNodeThread1();
void smpfyNodeThread2();
void smpfyNodeThread3();
void smpfyNodeThread4();
void smpfyNodeThread5();
void simplifyRawData()
{
	std::thread t1(smpfyNodeThread1);
	std::thread t2(smpfyNodeThread2);
	std::thread t3(smpfyNodeThread3);
	std::thread t4(smpfyNodeThread4);
	std::thread t5(smpfyNodeThread5);
	t1.join();
	t2.join();
	t3.join();
	t4.join();
	t5.join();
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
						if (!__sections.empty() && __sections.back().getPathType() != FIT_LNE)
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
			//找到离线段最远的点
			index = 0;
			maxDist = 0;
			for (int i = 1; i < endIdx; ++i) {
				dist = perpendicularDistance(points[i], points[0], endPt);
				if (dist > maxDist) {
					index = i;
					maxDist = dist;
				}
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
							if (__sections.back().getPathType() == FIT_LNE)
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
						if (!__sections.empty() && __sections.back().getPathType() != FIT_LNE)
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
					if (!__sections.empty() && __sections.back().getPathType() != FIT_LNE)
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
		if (sec.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
		{
			reverse = false;
		}
	}
	else
	{
		if (sec.getPathType() == INNER::PathType::CLOCKWISE_ARC)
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
	if (sec.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
	{
		sec.dRotateAngle *= -1;
	}
	sec.dAngleEnd = sec.dAngleStart + sec.dRotateAngle;
	sec.dLength = 2 * sec.longRadius * PI * fabs(sec.dRotateAngle) / 360;
}

void fillInBounds(INNER::FileData* __data)
{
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
			memcpy(&lineArc.start, &sec.start, sizeof(INNER::Point));
			memcpy(&lineArc.end, &sec.end, sizeof(INNER::Point));
			memcpy(&lineArc.center, &sec.center, sizeof(INNER::Point));
			if (sec.getPathType() == INNER::PathType::CLOCKWISE_ARC || sec.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
			{
				writeArcInfo(sec);
			}
			else
			{
				sec.dLength = distance(sec.start, sec.end);
			}
			lineArc.pathType = sec.getPathType();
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
	FitLineArc lineArc;
	std::vector<FitLineArc> output;
	std::vector<FitLineArc> input;

	ent.ptBottomLeft.x = DBL_MAX;
	ent.ptBottomLeft.y = DBL_MAX;
	ent.ptUpperRight.x = DOUBLE_MIN;
	ent.ptUpperRight.y = DOUBLE_MIN;
	for (auto& sec : ent.sections)
	{
		memcpy(&lineArc.start, &sec.start, sizeof(INNER::Point));
		memcpy(&lineArc.end, &sec.end, sizeof(INNER::Point));
		memcpy(&lineArc.center, &sec.center, sizeof(INNER::Point));
		if (sec.getPathType() == INNER::PathType::CLOCKWISE_ARC || sec.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
		{
			writeArcInfo(sec);
		}
		else
		{
			sec.dLength = distance(sec.start, sec.end);
		}
		lineArc.pathType = sec.getPathType();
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
	/*double xMin = x1;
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
	}*/
	if (!isPointOnLine(INNER::Point(x, y), __line))
	{
		return false;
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
	/*auto section1 = sec1;
	auto section2 = sec2;
	int pathType = section1.pathType;
	section1.pathType = (INNER::PathType)(pathType % 10);
	pathType = section2.pathType;
	section2.pathType = (INNER::PathType)(pathType % 10);*/
	__crossPoints.clear();
	if (sec1.getPathType() == INNER::PathType::LINE && sec2.getPathType() == INNER::PathType::LINE)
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
	else if ((sec1.getPathType() == INNER::PathType::CLOCKWISE_ARC || sec1.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC)
		&& (sec2.getPathType() == INNER::PathType::CLOCKWISE_ARC || sec2.getPathType() == INNER::PathType::COUNTER_CLOCKWISE_ARC))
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
		if (sec1.getPathType() == INNER::PathType::LINE)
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
uint8_t isCross(const INNER::Section& sec, const INNER::Entity& entity, std::vector<INNER::Point>& __crossPoints, double tol)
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
uint8_t isCross(const INNER::Entity& entity1, const INNER::Entity& entity2, std::vector<INNER::Point>& __crossPoints, double tol)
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

void getMultiThreadRange(uint8_t __tid, uint64_t& __low, uint64_t& __high, uint64_t max)
{
	if (__tid < 2)
	{
		__low = 0;
		__high = max * 0.2;
	}
	else
	{
		uint64_t low = 0;
		uint64_t high = 0;
		getMultiThreadRange(__tid - 1, low, high, max);
		__low = high + 1;
		if (__low >= max) __low = max - 1;
		__high = __low + max * 0.2;
		if (__high <= __low) __high = __low + 1;
		if (__high >= max) __high = max - 1;
		if (__low <= high) __low = UINT64_MAX;
	}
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
			if (sec.getPathType() == INNER::PathType::LINE)
			{
				INNER::Point crossPoint;
				if (getCrossPoint(lnbk.line, Line(sec.start, sec.end), crossPoint))
				{
					isCross = true;
				}
			}
			else if (sec.getPathType() <= INNER::PathType::COUNTER_CLOCKWISE_ARC)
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

void addMapBlkThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMapBlk(low, high);
}

void addMapBlkThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMapBlk(low, high);
}

void addMapBlkThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMapBlk(low, high);
}

void addMapBlkThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMapBlk(low, high);
}

void addMapBlkThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMapBlk(low, high);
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
	int iType = __type;
	iType %= 10;
	__type = (INNER::PathType)iType;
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
		if (__ent.sections[0].getPathType() == INNER::DOT)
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
		if (__ent.sections[0].getPathType() == INNER::PathType::LINE || __ent.sections.back().getPathType() == INNER::PathType::LINE)
		{
			if (__ent.sections.back().getPathType() == INNER::PathType::LINE && __ent.sections.back().getPathType() == INNER::PathType::LINE)
			{
				if (isPointOnLine(__ent.sections.back().end, Line(__ent.sections[0].start, __ent.sections[0].end)))
				{
					closed = true;
				}
			}
		}
		else if ((int)__ent.sections[0].getPathType() < 3 && (int)__ent.sections.back().getPathType() < 3)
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
		if (__ent.sections[shiftId].getPathType() == INNER::LINE)
		{
			if (__ent.sections[refId].getPathType() == INNER::LINE)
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
				if ((__ent.sections[shiftId].pathType >= 10 && __ent.sections[shiftId].pathType < 100) ||
					(__ent.sections[refId].pathType >= 10 && __ent.sections[refId].pathType < 100))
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
		else if (__ent.sections[shiftId].getPathType() <= INNER::COUNTER_CLOCKWISE_ARC)
		{
			if (__ent.sections[refId].getPathType() == __ent.sections[shiftId].getPathType())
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
				if ((__ent.sections[shiftId].pathType >= 10 && __ent.sections[shiftId].pathType < 100) ||
					(__ent.sections[refId].pathType >= 10 && __ent.sections[refId].pathType < 100))
				{
					doArcSimplify = false;
				}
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

    if (hFile == INVALID_HANDLE_VALUE) return false;
    CloseHandle(hFile);

    FILE* stream = nullptr;
    _wfopen_s(&stream, __outFile.c_str(), L"ab");
    if (!stream) return 1;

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
uint8_t* g_isEntHaveLeadIn = nullptr;
uint8_t* g_isEntHaveLeadOut = nullptr;
//简化图形
uint64_t g_simplyfyProgress = 0;
//选择相似
uint64_t g_similarEntId;
uint64_t g_similarProgress = 0;
std::vector<double> g_similarEntXaxisAngle;
std::vector<double> g_similarEntAngle;
double g_selSmlrPrecision = 20;
std::vector<uint64_t> g_similarEntsOutput;

//去除重复线参数
uint64_t g_rmvDupProgress = 0;
double g_rmvDupTol = 0;

//U排序分组容差
double g_uSortGroupTolerance = 5.0;  // 默认5mm分组容差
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
    for (int i = 0; i < BLOCK_MAP_ROW* BLOCK_MAP_COLUMN; ++i)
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

		
		std::thread trd1(addMapBlkThread1);
		std::thread trd2(addMapBlkThread2);
		std::thread trd3(addMapBlkThread3);
		std::thread trd4(addMapBlkThread4);
		std::thread trd5(addMapBlkThread5);
		trd1.join();
		trd2.join();
		trd3.join();
		trd4.join();
		trd5.join();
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
void trsfThread1()
{
	if (g_data->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRangeOut(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	/*g_txtLog.lock();
	std::cout << "thread 1: " << low << " - " << high << std::endl;
	g_txtLog.unlock();*/

	transformLineArcs(g_data, g_epsilon, low, high);

    /*g_txtLog.lock();
    std::cout << "thread 1 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread2()
{
	if (g_data->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRangeOut(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	/*g_txtLog.lock();
	std::cout << "thread 2: " << low << " - " << high << std::endl;
	g_txtLog.unlock();*/

	transformLineArcs(g_data, g_epsilon, low, high);

	/*g_txtLog.lock();
	std::cout << "thread 2 done" << std::endl;
	g_txtLog.unlock();*/
}
void trsfThread3()
{
	if (g_data->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRangeOut(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	/*g_txtLog.lock();
	std::cout << "thread 3: " << low << " - " << high << std::endl;
	g_txtLog.unlock();*/

	transformLineArcs(g_data, g_epsilon, low, high);

    /*g_txtLog.lock();
    std::cout << "thread 3 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread4()
{
	if (g_data->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRangeOut(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	/*g_txtLog.lock();
	std::cout << "thread 4: " << low << " - " << high << std::endl;
	g_txtLog.unlock();*/

	transformLineArcs(g_data, g_epsilon, low, high);

    /*g_txtLog.lock();
    std::cout << "thread 4 done" << std::endl;
    g_txtLog.unlock();*/
}
void trsfThread5()
{
	if (g_data->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRangeOut(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	/*g_txtLog.lock();
	std::cout << "thread 5: " << low << " - " << high << std::endl;
	g_txtLog.unlock();*/

	transformLineArcs(g_data, g_epsilon, low, high);

    /*g_txtLog.lock();
    std::cout << "thread 5 done" << std::endl;
    g_txtLog.unlock();*/
}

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
                    {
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
                    }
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

        //        INT	style = Gdiplus::FontStyle::FontStyleRegular;
        //        FontFamily* family = new FontFamily;
        //        LPWSTR	lpszW = new WCHAR[256];
        //        memset(lpszW, 0, 256 * sizeof(WCHAR));
        std::wstring wText = convert(pMidText->pszText);
        FILE_OUTPUT::Entity entity;
        entity.text = wText;
        entity.textPos.x = pMidText->dxf_X;
        entity.textPos.y = pMidText->dxf_Y * -1;
        entity.textHeight = pMidText->dTextHeight;
        g_data->entities.push_back(entity);
        //        UINT nLen = wText.size() + 1;
        //        for (size_t i = 0; i < wText.size(); i++)
        //        {
        //            lpszW[i] = wText[i];
        //        }

        //        auto faceName = pMidText->GetTextStyle();
        //        LPWSTR	wszFaceName = new WCHAR[256];
        //        memset(wszFaceName, 0, 256 * sizeof(WCHAR));
        //        std::wstring wFace = convert(faceName.c_str());
        //        for (size_t i = 0; i < wFace.size(); i++)
        //        {
        //            wszFaceName[i] = wFace[i];
        //        }
        //        Gdiplus::Font font(wszFaceName, 12, style, Gdiplus::Unit::UnitPoint, NULL);
        //        font.GetFamily(family);

        //        StringFormat	strFormat(Gdiplus::StringFormatFlags::StringFormatFlagsNoWrap);
        //        GraphicsPath* pGraphPath = new GraphicsPath;
        //        pGraphPath->AddString(lpszW, nLen, family, font.GetStyle(), font.GetSize(), Gdiplus::PointF(0, 0), &strFormat);

        //        std::vector<FitLineArc> textSections;
        //        ConvertToLines(pGraphPath, textSections, epsilon);
        //        //sections.insert(sections.end(), textSections.begin(), textSections.end());
        //        FILE_OUTPUT::Point lastPoint;
        //        for (auto& sec : textSections)
        //        {
        //            outSec.pathType = (INNER::PathType)sec.pathType;
        //            outSec.start = sec.start;
        //            outSec.end = sec.end;
        //            outSec.center = sec.center;
        //            if (NotEqual_Point2(lastPoint, outSec.end))
        //            {
        //                g_rawData->entities.push_back(INNER::Entity());
        //            }
        //            g_rawData->entities.back().sections.push_back(outSec);
        //            lastPoint.x = outSec.end.x;
        //            lastPoint.y = outSec.end.y;
        //            lastPoint.z = outSec.end.z;
        //        }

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
                    if (distance(section.start, section.end) < 1e-5)
                    {
                        continue;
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
			std::thread trd1(trsfThread1);
			std::thread trd2(trsfThread2);
			std::thread trd3(trsfThread3);
			std::thread trd4(trsfThread4);
			std::thread trd5(trsfThread5);
			trd1.join();
			trd2.join();
			trd3.join();
			trd4.join();
			trd5.join();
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
	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

    {
        writeData(L"d:\\readFile.cam", g_data->entities);
        FileData* dataIn = nullptr;
        FileData* dataOut = nullptr;
        std::deque<FILE_OUTPUT::Layer> layerBackup;
        FILE_OUTPUT::Layer layer;
        for (size_t i = 0; i < g_data->layers.size(); i++)
        {
            layer.color = g_data->layers[i].color;
            layer.isOpen = g_data->layers[i].isOpen;
            layer.layerNameLength = g_data->layers[i].layerNameLength;
            layer.layerName = new wchar_t[layer.layerNameLength];
            memcpy(layer.layerName, g_data->layers[i].layerName, sizeof(wchar_t) * layer.layerNameLength);
        }
        if (g_rmvDupTol > 1e-3) g_mrgcrvPrecison = 0.0;
        uint64_t progress = 0;
        //去除极小
        if (g_rmvtnyPrecison > 1e-3)
        {
            dataIn = new FileData();
            *dataIn = *g_data;
            dataIn->layers.clear();
            rmvTiny((uint64_t)dataIn);
            progress = 0;
            while (true)
            {
                progress = rmvTinyProgress();
                if (progress <= 100) Sleep(10);
                else break;
            }
            dataOut = (FileData*)progress;
        }
        //去除重复
        if (g_rmvDupTol > 1e-3)
        {
            auto precisionBk = g_mrgcrvPrecison;
            if (dataOut)
            {
                *dataIn = *dataOut;
            }
            else
            {
                dataIn = new FileData();
                *dataIn = *g_data;
            }
            dataIn->layers.clear();
            rmvDup((uint64_t)dataIn);
            progress = 0;
            while (true)
            {
                progress = rmvDupProgress();
                if (progress <= 100) Sleep(10);
                else break;
            }
            dataOut = (FileData*)progress;
            g_mrgcrvPrecison = precisionBk;
        }
        //合并相连
        if (g_mrgcrvPrecison > 1e-3)
        {
            if (dataOut)
            {
                *dataIn = *dataOut;
            }
            else
            {
                dataIn = new FileData();
                *dataIn = *g_data;
            }
            dataIn->layers.clear();
            mergeCurve((uint64_t)dataIn);
            progress = 0;
            while (true)
            {
                progress = mergeCurveProgress();
                if (progress <= 100) Sleep(10);
                else break;
            }
            dataOut = (FileData*)progress;
        }
        //曲线平滑
        if (g_precision > 1e-3)
        {
            if (dataOut)
            {
                *dataIn = *dataOut;
            }
            else
            {
                dataIn = new FileData();
                *dataIn = *g_data;
            }
            dataIn->layers.clear();
            curveSmoothingSetting(g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
            progress = 0;
            while (true)
            {
                progress = curveSmoothingProgress();
                if (progress <= 100) Sleep(10);
                else break;
            }
            dataOut = (FileData*)progress;
        }

        if (dataIn)
        {
            g_data = dataOut;
            g_data->layers = layerBackup;
        }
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
    if (__axisName.empty()) return false;
    auto axisName = *(__axisName.begin());
    if (__axisIdx >= MAX_AXIS_NUM) return false;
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
    if (!isDirExists(m_ncFilePath))
    {
        g_curState = 0;
        return;
    }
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
            if (techType != TECHTYPE_MICRO) continue;
        }
        if (blk.stModalData.iPathType == Path_Type::LINE || blk.stModalData.iPathType == Path_Type::LOCATION)
        {
            memcpy(lastDestPos, blk.stNonmodalData.fDestPos, sizeof(lastDestPos));
            FILE_OUTPUT::Point fst(blk.stNonmodalData.fStartPos[0], blk.stNonmodalData.fStartPos[1]);
            FILE_OUTPUT::Point sec(blk.stNonmodalData.fDestPos[0], blk.stNonmodalData.fDestPos[1]);
            section.start = fst;
            section.end = sec;
            section.pathType = FILE_OUTPUT::LINE;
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
            section.shortRadius = sqrt(pow(sec.x - center.x, 2) + pow(sec.y - center.y, 2));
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
                    for (int i = 0; i < layerId - startId; ++i)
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
    __data.clear();
    uint64_t entityCount = 0;

    FILE* stream = nullptr;
    _wfopen_s(&stream, __inFile.c_str(), L"rb");
    if (!stream) return 1;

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
    if (g_data)
    {
        for (auto& layer : g_data->layers)
        {
            delete[] layer.layerName;
        }
        delete g_data;
    }
    g_data = new FileData();
    readData(g_filePath, g_data->entities);
    g_curState = 0;
}

void openFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol)
{
    if (g_curState == 1) return;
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
    else
    {
        std::thread trd(openFileThread);
        trd.detach();
    }
}

uint64_t getFileData()
{
    if (g_curState == 0)
    {
        return (uint64_t)g_data;
    }
    return 0;
}

double* boundPoints = nullptr;
uint64_t getBezierBounds(double* controls, double epsilon)
{
    if (boundPoints == nullptr) boundPoints = new double[4];
    std::vector<FitLineArc> lineArcs;
    FILE_OUTPUT::Point pts[4];
    for (size_t i = 0; i < 4; i++)
    {
        pts[i] = { controls[i * 2], controls[i * 2 + 1] };
    }
    auto bezierFit = bezier_to_lines_arcs(pts[0], pts[1], pts[2], pts[3], epsilon);
    if (bezierFit.size() == 1)
    {
        if (Equal_Point2(bezierFit[0].start, bezierFit[0].end))
        {
            bezierFit.clear();
        }
    }
    lineArcs.insert(lineArcs.end(), bezierFit.begin(), bezierFit.end());

    bool allLine = true;
    for (const auto& item : lineArcs)
    {
        if (item.pathType != FIT_LNE)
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
    auto bounds = getBoundsEx(lineArcs);
    boundPoints[0] = bounds[0].start.x;
    boundPoints[1] = bounds[0].start.y;
    boundPoints[2] = bounds[1].end.x;
    boundPoints[3] = bounds[1].end.y;
    return (uint64_t)boundPoints;
}

wchar_t getChs(int idx)
{
    wchar_t ret = 0;
    switch (idx)
    {
    case 0:
        ret = L'0';
        break;
    case 1:
        ret = L'1';
        break;
    case 2:
        ret = L'2';
        break;
    case 3:
        ret = L'3';
        break;
    case 4:
        ret = L'4';
        break;
    case 5:
        ret = L'5';
        break;
    case 6:
        ret = L'6';
        break;
    case 7:
        ret = L'7';
        break;
    case 8:
        ret = L'8';
        break;
    case 9:
        ret = L'9';
        break;
    case 10:
        ret = L'a';
        break;
    case 11:
        ret = L'b';
        break;
    case 12:
        ret = L'c';
        break;
    case 13:
        ret = L'd';
        break;
    case 14:
        ret = L'e';
        break;
    case 15:
        ret = L'f';
        break;
    default:
        break;
    }
    return ret;
}

std::wstring decToChs(size_t n)
{
    std::wstring retStr;
    wchar_t chs[100];
    int i = 0;
    while (n != 0) {
        int temp = 0;
        temp = n % 16;
        chs[i] = getChs(temp);
        i++;
        n = n / 16;
    }
    for (int j = i - 1; j >= 0; j--)
        retStr.push_back(chs[j]);
    if (retStr.empty()) retStr.push_back(L'0');
    return retStr;
}

wchar_t* g_colorStr = nullptr;
uint64_t getColor(long color)
{
    if (g_colorStr == nullptr) g_colorStr = new wchar_t[7];
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
    memcpy(&red, (char*)&color + 0 * sizeof(char), sizeof(char));
    memcpy(&green, (char*)&color + 1 * sizeof(char), sizeof(char));
    memcpy(&blue, (char*)&color + 2 * sizeof(char), sizeof(char));
    auto sRed = decToChs(red);
    if (sRed.size() == 1) sRed.insert(sRed.begin(), L'0');
    auto sGreen = decToChs(green);
    if (sGreen.size() == 1) sGreen.insert(sGreen.begin(), L'0');
    auto sBlue = decToChs(blue);
    if (sBlue.size() == 1) sBlue.insert(sBlue.begin(), L'0');
    std::wstring ret = L"#";
    g_colorStr[0] = L'#';
    g_colorStr[1] = sRed[0];
    g_colorStr[2] = sRed[1];
    g_colorStr[3] = sGreen[0];
    g_colorStr[4] = sGreen[1];
    g_colorStr[5] = sBlue[0];
    g_colorStr[6] = sBlue[1];
    return (uint64_t)g_colorStr;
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
    ret.color = __circle.color;
    return ret;
}

//合并相连线入口
void mergeCurveThread()
{
    double jointTol = g_mrgcrvPrecison;
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    //FileData* pEntities = (FileData*)entities;
    //writeData(L"d:\\mergeCurve(IN).cam", pEntities->entities);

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

	if (g_entities.entities.empty())
	{
		GdiplusShutdown(gdiplusToken);
		g_mrgcrvProgress = (uint64_t)g_data;
		return;
	}

	//将 g_data 转成 g_rawData
	INNER::Section section;
	INNER::Entity entity;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}

    writeData(L"d:\\mergeCurve(IN).cam", g_entities.entities);

	//简化节点
	simplifyRawData();

	m_orgMapCreated = false;
	g_rawOrgData = *g_rawData;
	for (size_t i = 0; i < g_rawData->entities.size(); i++)
	{
		g_rawData->entities[i].iImgFlag = i + 1;
	}
	transformLineArcs(g_rawData, 0.001);

    uint64_t lastSize = 0;
    //uint64_t testCount = 0;
    while (true)
    {
        lastSize = g_rawData->entities.size();
        fillInBounds(g_rawData);
        for (size_t i = 0; i < g_rawData->entities.size(); i++)
        {
            simplifyEnt(g_rawData->entities[i]);
            if (g_rawData->entities[i].sections.empty())
            {
                g_rawData->entities.erase(g_rawData->entities.begin() + i);
                i -= 1;
            }
        }
        createMap(jointTol);
        if (lastSize == g_rawData->entities.size())
        {
            for (size_t i = 0; i < g_rawData->entities.size(); i++)
            {
                adjustEnt(g_rawData->entities[i], jointTol);
            }
            break;
        }
    }

    {
        //将 g_rawData 转成 g_data
        g_data->entities.clear();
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
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }
    }

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);
    writeData(L"d:\\mergeCurve(OUT).cam", g_data->entities);
    g_mrgcrvProgress = (uint64_t)g_data;
}

void mergeCurve(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    g_mrgcrvProgress = 0;
    std::thread trd(mergeCurveThread);
    trd.detach();
}

uint64_t mergeCurveProgress()
{
    return g_mrgcrvProgress;
}

//将轮廓打散成均匀小线段
std::deque<INNER::Section> cutEntToLines(const std::deque<INNER::Section>& __ent, double __unit, bool __onlyArc, bool __spec)
{
	if (__ent.size() == 1)
	{
		if (__ent[0].getPathType() == INNER::DOT)
		{
			return __ent;
		}
	}
	std::deque<INNER::Section> ret;
	INNER::Section line;
	double tolLength = 0.0;
	double delta = __unit;
	line.start = __ent[0].start;
	line.end = __ent[0].end;
	INNER::Point checkStart = line.start;
	bool isLine = false;
	uint64_t skipIdx = 0;
	uint64_t idx = 0;
	double cutEdu = 2;
	for (const auto& sec : __ent)
	{
		if (!__spec)
		{
			if (skipIdx == 0 && (sec.getPathType() == INNER::CLOCKWISE_ARC || sec.getPathType() == INNER::COUNTER_CLOCKWISE_ARC))
			{
				double radius = distance(sec.start, sec.center);
				auto checkType = sec.getPathType();
				auto checkCenter = sec.center;
				auto checkStart = sec.start;
				auto shift = idx + 1;
				skipIdx = 1;
				while (true)
				{
					if (shift == __ent.size())
					{
						if (radius < cutEdu)
						{
							skipIdx = 0;
						}
						break;
					}

					if (__ent[shift].getPathType() == checkType &&
						distance(__ent[shift].center, checkCenter) < 0.05)
					{
						skipIdx += 1;
						if (distance(__ent[shift].end, checkStart) < 0.05)
						{
							/*if (radius < cutEdu)
							{
								skipIdx = 0;
							}*/
							break;
						}
					}
					else
					{
						if (radius < cutEdu)
						{
							skipIdx = 0;
						}
						break;
					}
					shift += 1;
				}
			}
		}
		line.controls[0].x = sec.controls[0].x;
		line.controls[1].x = sec.controls[1].x;

		checkStart = sec.start;
		if (!__spec)
		{
			line.start = checkStart;//
		}
		line.center = sec.center;
		line.pathType = sec.getPathType();
		tolLength = distance(sec);
		isLine = false;
		if (line.getPathType() == INNER::LINE)
		{
			isLine = true;
		}
		while (true)
		{
			if (tolLength <= delta || (isLine && __onlyArc) || skipIdx > 0)
			{
				if (skipIdx == 0) line.pathType = INNER::LINE;
				if (skipIdx > 0) skipIdx -= 1;
				idx += 1;
				if (!__spec)
				{
					line.end = sec.end;
					ret.push_back(line);
				}
				else
				{
					delta -= tolLength;
				}
				break;
			}
			getMidPoint(checkStart, sec.end, sec.center, sec.getPathType(), delta, line.end);
			tolLength -= delta;
			delta = __unit;
			line.pathType = INNER::LINE;
			ret.push_back(line);
			if (ret.size() > 1 && distance(ret.back()) < __unit * 0.1)
			{
				(ret.rbegin() + 1)->end = ret.rbegin()->end;
				ret.pop_back();
			}
			line.start = line.end;
			checkStart = line.start;
		}
	}
	if (__spec)
	{
		line.end = __ent.back().end;
		ret.push_back(line);
	}

    if (ret.size() > 1 && distance(ret.back()) < __unit * 0.1)
    {
        (ret.rbegin() + 1)->end = ret.rbegin()->end;
        ret.pop_back();
    }
    return ret;
}

//直线打散成小线段
std::vector<FitLineArc> cutLineToLines(const FitLineArc& __line)
{
    std::vector<FitLineArc> ret;
    FitLineArc line;
    INNER::Section section;
    section.start = __line.start;
    section.end = __line.end;
    section.pathType = INNER::LINE;
    line.start = __line.start;
    line.end = __line.end;
    double tolLength = distance(section);
    double unit = 0.05;
    while (true)
    {
        if (tolLength <= unit)
        {
            line.end = __line.end;
            ret.push_back(line);
            break;
        }
        line.end.x = (__line.end.x - line.start.x) * (unit / tolLength) + line.start.x;
        line.end.y = (__line.end.y - line.start.y) * (unit / tolLength) + line.start.y;
        ret.push_back(line);
        line.start = line.end;
        tolLength -= unit;
    }
    if (ret.size() > unit)
    {
        (ret.rbegin() + 1)->end = ret.rbegin()->end;
        ret.pop_back();
    }
    return ret;
}

//圆弧打散成小线段
std::vector<FitLineArc> cutArcToLines(const FitLineArc& arc)
{
    std::vector<FitLineArc> lineArcs;
    FitLineArc lineArc;
    if (arc.pathType != FIT_LNE)
    {
        INNER::Section section;
        section.pathType = (INNER::PathType)arc.pathType;
        section.start = arc.start;
        section.end = arc.end;
        section.center = arc.center;
        writeArcInfo(section);
        auto angle1 = GetAngle180(section.start, section.center);
        double rStartAngle = angle1;
        double rSpanAngle = fabs(section.dRotateAngle);
        uint64_t arcNum = rSpanAngle + 1;
        double x = 0.0;
        double y = 0.0;
        double endAngle = 0.0;
        bool endLoop = false;
        INNER::Point ptStart;
        INNER::Point ptEnd;
        for (uint64_t k = 0; k < arcNum; ++k)
        {
            int64_t addAngle = k;
            int64_t overAngle = 1;
            if (section.pathType == INNER::CLOCKWISE_ARC)
            {
                addAngle *= -1;
                overAngle *= -1;
            }
            if (k == 0)
            {
                ptStart = section.start;
            }
            else
            {
                x = section.center.x + section.longRadius * std::cos((rStartAngle + addAngle) * PI / 180);
                y = section.center.y + section.longRadius * std::sin((rStartAngle + addAngle) * PI / 180);
                ptStart.x = x;
                ptStart.y = y;
            }

            if ((rStartAngle + abs(addAngle) + abs(overAngle)) > rStartAngle + rSpanAngle || doubleEqualTo(rStartAngle + abs(addAngle) + abs(overAngle), rStartAngle + rSpanAngle))
            {
                ptEnd = section.end;
                endLoop = true;
            }
            else
            {
                endAngle = rStartAngle + addAngle + overAngle;
                x = section.center.x + section.longRadius * std::cos(endAngle * PI / 180);
                y = section.center.y + section.longRadius * std::sin(endAngle * PI / 180);
                ptEnd.x = x;
                ptEnd.y = y;
            }

            lineArc.pathType = FIT_LNE;
            lineArc.start.x = ptStart.x;
            lineArc.start.y = ptStart.y;
            lineArc.start.z = ptStart.z;
            lineArc.end.x = ptEnd.x;
            lineArc.end.y = ptEnd.y;
            lineArc.end.z = ptEnd.z;
            lineArcs.push_back(lineArc);
            if (endLoop) break;
        }
    }

    while (distance(lineArcs.rbegin()->start, lineArcs.rbegin()->end) < 0.05)
    {
        if (lineArcs.size() < 2) break;
        (lineArcs.rbegin() + 1)->end = lineArcs.rbegin()->end;
        lineArcs.pop_back();
    }
    return lineArcs;
}

bool calcMidArc(const Line& left, const Line& right, double precision, FitLineArc& retArc, bool specSec, bool isFinal, const FitLineArc& orgArc, bool isFirst)
{
    double dist1 = distance(left.start, left.end);
    double dist2 = distance(right.start, right.end);
    INNER::Point refPoint;
    INNER::Point crossPoint;
    INNER::Point findPoint;
    INNER::Point midPoint;
    INNER::Point centerPoint;
    INNER::Point trdPoint;
    INNER::Point limitPoint;
    double tryPoint = 0.5;
    double tryDelta = 0.5;
    uint64_t loopCount = -1;
    while (true)
    {
        ++loopCount;
        INNER::Point points1[2];
        INNER::Point points2[2];

        if (dist1 < dist2)
        {
            refPoint.x = (left.end.x - left.start.x) * tryPoint + left.start.x;
            refPoint.y = (left.end.y - left.start.y) * tryPoint + left.start.y;
        }
        else
        {
            refPoint.x = (right.end.x - right.start.x) * (1 - tryPoint) + right.start.x;
            refPoint.y = (right.end.y - right.start.y) * (1 - tryPoint) + right.start.y;
        }

        crossPoint = twoLineIntersection(left.start, left.end, right.start, right.end);
        if (specSec)
        {
            auto midLine = Line({ orgArc.center.x, orgArc.center.y }, refPoint);
            getOutPoint(midLine, refPoint, 10, points1);
            if (dist1 < dist2)
            {
                crossPoint = twoLineIntersection(points1[0], points1[1], right.start, right.end);
            }
            else
            {
                crossPoint = twoLineIntersection(left.start, left.end, points1[0], points1[1]);
            }
        }
        double dist3 = distance(refPoint, crossPoint);
        Line line1;
        Line line2;
        if (dist1 < dist2)
        {
            double distFind = distance(right.end, crossPoint);
            findPoint.x = (right.end.x - crossPoint.x) * (dist3 / distFind) + crossPoint.x;
            findPoint.y = (right.end.y - crossPoint.y) * (dist3 / distFind) + crossPoint.y;
            line1 = Line({ left.start.x, left.start.y }, crossPoint);
            line2 = Line(crossPoint, { right.end.x, right.end.y });
            if (specSec)
            {
                auto distCheck1 = distance(findPoint, right.start);
                auto distCheck2 = distance(right.end, right.start);
                if (distCheck1 > distCheck2 * 0.5)
                {
                    return true;
                }
            }
        }
        else
        {
            double distFind = distance(left.start, crossPoint);
            findPoint.x = (left.start.x - crossPoint.x) * (dist3 / distFind) + crossPoint.x;
            findPoint.y = (left.start.y - crossPoint.y) * (dist3 / distFind) + crossPoint.y;
            line1 = Line({ right.end.x, right.end.y }, crossPoint);
            line2 = Line(crossPoint, { left.start.x, left.start.y });
            if (specSec)
            {
                auto distCheck1 = distance(findPoint, left.end);
                auto distCheck2 = distance(left.start, left.end);
                if (distCheck1 > distCheck2 * 0.5)
                {
                    return true;
                }
            }
        }
        getOutPoint(line1, refPoint, 10, points1);
        getOutPoint(line2, findPoint, 10, points2);
        auto k1 = lineSlope(points1[0], points1[1]);
        auto k2 = lineSlope(points2[0], points2[1]);
        if (fabs(k1 - k2) < 1e-5)
        {
            if (specSec)
            {
                return false;
            }
            retArc.pathType = FIT_LNE;
            memcpy(&retArc.start, &refPoint, sizeof(FILE_OUTPUT::Point));
            memcpy(&retArc.end, &findPoint, sizeof(FILE_OUTPUT::Point));
            break;
        }
        centerPoint = twoLineIntersection(points1[0], points1[1], points2[0], points2[1]);

        retArc.pathType = FIT_ARC_FOR;
        memcpy(&retArc.start, &refPoint, sizeof(FILE_OUTPUT::Point));
        memcpy(&retArc.end, &findPoint, sizeof(FILE_OUTPUT::Point));
        memcpy(&retArc.center, &centerPoint, sizeof(FILE_OUTPUT::Point));
        double radius = distance(retArc.start, retArc.center);
        double arcLength = calculateArcLength(centerPoint, refPoint, findPoint, (INNER::PathType)retArc.pathType);
        if (arcLength > radius * PI) retArc.pathType = FIT_ARC_REV;

        double dist4 = distance(centerPoint, crossPoint);
        double delta = dist4 - radius;
        if (specSec && isFinal)
        {
            return true;
        }
        if (delta > precision)
        {
            if (specSec)
            {
                if (!isFirst)
                {
                    return true;
                }
            }
            tryDelta *= 0.5;
            tryPoint += tryDelta;
        }
        else
        {
            if (!specSec) break;
            if (specSec && isFirst)
            {
                if (loopCount > 0) return true;
                return false;
            }
            return false;
        }
    }
    return true;
}

FitLineArc getMidArc(std::vector<FitLineArc>& left, std::vector<FitLineArc>& right, double angle, double precision, const FitLineArc& orgArc)
{
    FitLineArc retArc;
    FitLineArc lastRetArc;
    Line leftLine;
    Line rightLine;
    uint64_t shift = 0;
    uint64_t shiftLeft = 0;
    uint64_t shiftRight = 0;
    FILE_OUTPUT::Point crossPoint;
    double radius = 0.0;
    bool specSec = false;
    bool finalSec = false;
    if (left.size() == 1 || right.size() == 1)
    {
        if (left.size() != 1 || right.size() != 1)
        {
            specSec = true;
            double lineDist = 0.0;
            double arcSecDist = 0.0;
            lineDist = distance(right[0]);
            arcSecDist = distance(left.back());
            if (left.size() == 1)
            {
                lineDist = distance(left.back());
                arcSecDist = distance(right[0]);
            }
            if (lineDist < arcSecDist)
            {
                specSec = false;
            }
        }
    }
    bool isFirst = true;
    while (true)
    {
        shiftLeft = left.size() - 1 - shift;
        shiftRight = shift;
        if (shiftLeft > UINT64_MAX * 0.5)
        {
            shiftLeft = 0;
        }
        if (shiftRight >= right.size())
        {
            shiftRight = right.size() - 1;
        }
        /*if (shiftLeft == 0 && shiftRight == right.size() - 1)
        {
            finalSec = true;
        }*/
        if (specSec)
        {
            if (left.size() > 1)
            {
                if (shiftLeft <= left.size() * 0.5)
                {
                    finalSec = true;
                }
            }
            else
            {
                if (shiftRight >= right.size() * 0.5)
                {
                    finalSec = true;
                }
            }
        }
        leftLine.start = left[shiftLeft].start;
        leftLine.end = left[shiftLeft].end;
        rightLine.start = right[shiftRight].start;
        rightLine.end = right[shiftRight].end;
        //求出与两直线相切弧
        if (calcMidArc(leftLine, rightLine, precision, retArc, specSec, finalSec, orgArc, isFirst))
        {
            if (specSec)
            {
                if (lastRetArc.pathType != FIT_LNE)
                {
                    retArc = lastRetArc;
                }
            }
            break;
        }
        else
        {
            if (specSec)
            {
                lastRetArc = retArc;
            }
            else
            {
                break;
            }
        }
        isFirst = false;
        shift += 1;
    }
    return retArc;
}

//FitLineArc adjustMidArc(const FitLineArc& midArc, const FitLineArc& orgArc1, const FitLineArc& orgArc2)
//{
//	FitLineArc ret;
//	INNER::Section line1;
//	line1.start = orgArc1.center;
//	line1.end = midArc.start;
//	line1.end.x =
//}

std::vector<FitLineArc> smoothEx(std::vector<FitLineArc>& inputSecs, double validAngle, double precision, double excludeLines)
{
    bool isClosed = false;
    std::vector<FitLineArc> retSecs;
    if (inputSecs.size() > 1)
    {
        if (distance(inputSecs[0].start, inputSecs.back().end) < 1e-6)
        {
            isClosed = true;
            inputSecs.push_back(inputSecs[0]);
        }
        double angle = 0.0;
        FitLineArc lastSec;
        for (size_t i = 0; i < inputSecs.size(); i++)
        {
            if (i > 0)
            {
                retSecs.push_back(inputSecs[i - 1]);
                if (retSecs.size() > 1)
                {
                    retSecs.back().start = (retSecs.rbegin() + 1)->end;
                }
                std::vector<FitLineArc> leftSecs;
                std::vector<FitLineArc> rightSecs;
                leftSecs.push_back(inputSecs[i - 1]);
                rightSecs.push_back(inputSecs[i]);
                if (inputSecs[i - 1].pathType != FIT_LNE)
                {
                    double radius = distance(inputSecs[i - 1].start, inputSecs[i - 1].center);
                    bool isClockWise = true;
                    if (inputSecs[i].pathType == FIT_ARC_REV)
                    {
                        isClockWise = false;
                    }
                    double arcHeight = calculateArcHeight(inputSecs[i - 1].center, inputSecs[i - 1].start, inputSecs[i - 1].end, isClockWise);
                    if (arcHeight / radius < 1e-3)
                    {
                        leftSecs[0].pathType = FIT_LNE;
                        inputSecs[i - 1].pathType = FIT_LNE;
                        retSecs.back().pathType = INNER::LINE;
                    }
                    else
                    {
                        //拆解前面
                        leftSecs = cutArcToLines(inputSecs[i - 1]);
                        if (leftSecs.size() == 1)
                        {
                            leftSecs[0].pathType = FIT_LNE;
                            inputSecs[i - 1].pathType = FIT_LNE;
                            retSecs.back().pathType = INNER::LINE;
                        }
                    }
                }
                if (inputSecs[i].pathType != FIT_LNE)
                {
                    double radius = distance(inputSecs[i].start, inputSecs[i].center);
                    bool isClockWise = true;
                    if (inputSecs[i].pathType == FIT_ARC_REV)
                    {
                        isClockWise = false;
                    }
                    double arcHeight = calculateArcHeight(inputSecs[i].center, inputSecs[i].start, inputSecs[i].end, isClockWise);
                    if (arcHeight / radius < 1e-3)
                    {
                        rightSecs[0].pathType = FIT_LNE;
                        inputSecs[i].pathType = FIT_LNE;
                    }
                    else
                    {
                        //拆解后面
                        rightSecs = cutArcToLines(inputSecs[i]);
                        if (rightSecs.size() == 1)
                        {
                            rightSecs[0].pathType = FIT_LNE;
                            inputSecs[i].pathType = FIT_LNE;
                        }
                    }
                }
                FitLineArc left(FIT_LNE, leftSecs.back().start, leftSecs.back().end);
                FitLineArc right(FIT_LNE, rightSecs[0].start, rightSecs[0].end);
                auto angle = getCornerAngle(left, right);
                bool doSmooth = false;
                if (inputSecs[i - 1].reserved[1] != 4 && inputSecs[i].reserved[1] != 4)
                {
                    doSmooth = true;
                    if (leftSecs.size() == 1 || rightSecs.size() == 1)
                    {
                        if (leftSecs.size() != 1 || rightSecs.size() != 1)
                        {
                            if (angle > 177)
                            {
                                double lineDist = 0.0;
                                double arcSecDist = 0.0;
                                lineDist = distance(right);
                                arcSecDist = distance(left);
                                if (leftSecs.size() == 1)
                                {
                                    lineDist = distance(left);
                                    arcSecDist = distance(right);
                                }
                                if (lineDist < arcSecDist)
                                {
                                    inputSecs[i].start = retSecs.back().start;
                                    if (rightSecs.size() == 1)
                                    {
                                        inputSecs[i].center = retSecs.back().center;
                                        inputSecs[i].pathType = retSecs.back().pathType;
                                    }

                                    std::deque<INNER::Section> threePointSecs;
                                    INNER::Section threePointSec;
                                    threePointSec.start = inputSecs[i].start;
                                    threePointSec.end = inputSecs[i].end;
                                    threePointSec.center = inputSecs[i].center;
                                    threePointSec.pathType = (INNER::PathType)inputSecs[i].pathType;
                                    threePointSecs.push_back(threePointSec);
                                    if (distance(threePointSec) > 0.3)
                                    {
                                        auto lines = cutEntToLines(threePointSecs, 0.1, false, true);
                                        INNER::Point pt1 = lines[0].start;
                                        INNER::Point pt2 = lines[lines.size() * 0.5].start;
                                        INNER::Point pt3 = lines.back().end;
                                        double cx, cy, r = 0.0;
                                        circleFromThreePoints(pt1, pt2, pt3, cx, cy, r);
                                        inputSecs[i].center.x = cx;
                                        inputSecs[i].center.y = cy;
                                    }

                                    retSecs.pop_back();
                                    doSmooth = false;
                                }
                            }
                        }
                    }
                }
                bool twoLine = false;
                if (leftSecs.size() == 1 && rightSecs.size() == 1 && excludeLines > ZERO)
                {
                    if (distance(leftSecs[0]) > excludeLines && distance(rightSecs[0]) > excludeLines)
                    {
                        twoLine = true;
                    }
                }
                if (doSmooth && angle > validAngle && angle < 178 && !twoLine)
                {
                    double dist1 = distance(inputSecs[i - 1]);
                    double dist2 = distance(inputSecs[i]);
                    if (/*dist1 > 0.1 && dist2 > 0.1*/true)
                    {
                        //求出过渡弧线
                        FitLineArc orgArc;
                        if (inputSecs[i - 1].pathType == FIT_LNE && inputSecs[i].pathType != FIT_LNE)
                        {
                            orgArc = inputSecs[i];
                        }
                        else if (inputSecs[i].pathType == FIT_LNE && inputSecs[i - 1].pathType != FIT_LNE)
                        {
                            orgArc = inputSecs[i - 1];
                        }
                        FitLineArc midArc = getMidArc(leftSecs, rightSecs, angle, precision, orgArc);
                        bool smallArc = false;
                        double arcLength = distance(midArc);
                        if (arcLength < 0.01)
                        {
                            bool isClockWise = true;
                            if (midArc.pathType == FIT_ARC_REV) isClockWise = false;
                            double arcHeight = calculateArcHeight(midArc.center, midArc.start, midArc.end, isClockWise);
                            double radius = distance(midArc.center, midArc.start);
                            double delta = arcHeight / radius;
                            if (delta < 5e-3)
                            {
                                smallArc = true;
                            }
                        }
                        /*if (leftSecs.size() > 1 && rightSecs.size() > 1)
                        {
                            midArc = adjustMidArc(midArc, retSecs.back(), inputSecs[i]);
                        }*/

                        bool midArcOnBack = false;
                        bool startOnArc = isPointOnSection(midArc.start, retSecs.back());
                        bool endOnArc = isPointOnSection(midArc.end, retSecs.back());
                        if (startOnArc && endOnArc)
                        {
                            midArcOnBack = true;
                        }
                        else
                        {
                            if (startOnArc || endOnArc)
                            {
                                if (!startOnArc)
                                {
                                    if (distance(midArc.start, retSecs.back().start) < 1e-4 || distance(midArc.start, retSecs.back().end) < 1e-4)
                                    {
                                        midArcOnBack = true;
                                    }
                                }
                                else
                                {
                                    if (distance(midArc.end, retSecs.back().start) < 1e-4 || distance(midArc.end, retSecs.back().end) < 1e-4)
                                    {
                                        midArcOnBack = true;
                                    }
                                }
                            }
                        }

                        if (leftSecs.size() > 1 && rightSecs.size() > 1)
                        {
                            auto distArc = distance(midArc);
                            auto distLeft = distance(left);
                            auto distRight = distance(right);
                            if (distArc < distLeft && distArc < distRight && angle > 175)
                            {
                                smallArc = true;
                            }
                        }
                        if (midArc.start.x != DBL_MAX && !smallArc && !midArcOnBack)
                        {
                            bool reverse = false;
                            if (retSecs.back().pathType == FIT_LNE)
                            {
                                INNER::Section sec1;
                                INNER::Section sec2;
                                sec1.pathType = INNER::LINE;
                                sec2.pathType = INNER::LINE;
                                sec2.start = midArc.start;
                                sec2.end = midArc.end;
                                sec1.start = retSecs.back().start;
                                sec1.end = sec2.start;
                                double angle1 = 0.0;
                                double angle2 = 0.0;
                                if (distance(sec1) < 1e-6 || distance(sec2) < 1e-6)
                                {
                                    angle1 = 180;
                                }
                                else
                                {
                                    angle1 = getCornerAngle(sec1, sec2);
                                }
                                sec2.start = midArc.end;
                                sec2.end = midArc.start;
                                sec1.end = sec2.start;
                                if (distance(sec1) < 1e-6 || distance(sec2) < 1e-6)
                                {
                                    angle2 = 180;
                                }
                                else
                                {
                                    angle2 = getCornerAngle(sec1, sec2);
                                }

                                if (angle1 < angle2)
                                {
                                    reverse = true;
                                }
                            }
                            else
                            {
                                double radius = distance(retSecs.back().end, retSecs.back().center);
                                double dist1 = distance(retSecs.back().center, midArc.start);
                                double dist2 = distance(retSecs.back().center, midArc.end);
                                double delta1 = fabs(dist1 - radius);
                                double delta2 = fabs(dist2 - radius);
                                if (delta1 < 1e-3 && delta2 < 1e-3)
                                {
                                    bool isStart = isPointOnArc(midArc.start, retSecs.back().start, retSecs.back().end, retSecs.back().center, retSecs.back().pathType);
                                    bool isEnd = isPointOnArc(midArc.end, retSecs.back().start, retSecs.back().end, retSecs.back().center, retSecs.back().pathType);
                                    if (!isStart && isEnd)
                                    {
                                        reverse = true;
                                    }
                                }
                                else
                                {
                                    if (delta1 > delta2)
                                    {
                                        reverse = true;
                                    }
                                }
                            }
                            if (reverse)
                            {
                                std::swap(midArc.start, midArc.end);
                                if (midArc.pathType == FIT_ARC_FOR)
                                {
                                    midArc.pathType = FIT_ARC_REV;
                                }
                                else if (midArc.pathType == FIT_ARC_REV)
                                {
                                    midArc.pathType = FIT_ARC_FOR;
                                }
                            }
                            retSecs.back().end = midArc.start;
                            retSecs.push_back(midArc);
                            retSecs.back().reserved[0] = (retSecs.rbegin() + 1)->reserved[0];
                            retSecs.back().reserved[1] = (retSecs.rbegin() + 1)->reserved[1];
                        }
                    }
                }
            }
        }

        retSecs.push_back(inputSecs.back());
        if (retSecs.size() > 1)
        {
            retSecs.back().start = (retSecs.rbegin() + 1)->end;
        }
        if (isClosed)
        {
            retSecs.pop_back();
            retSecs[0].start = retSecs.back().end;
        }
    }
    else
    {
        retSecs = inputSecs;
    }

    return retSecs;
}

std::vector<FitLineArc> fitPointsToLineArc(std::vector<FILE_OUTPUT::Point>& points)
{
    double precision = 0.001;
    std::vector<FitLineArc> sections;
    if (points.size() > 2)
    {
        std::vector<FILE_OUTPUT::Point> fitPts;
        double lastDist = 0.0;
        for (const auto& pt : points)
        {
            if (fitPts.size() < 2)
            {
                fitPts.push_back(pt);
            }
            else
            {
                double dist1 = distance(pt, fitPts.back());
                double dist2 = distance(*fitPts.rbegin(), *(fitPts.rbegin() + 1));
                double dist = dist1 < dist2 ? dist1 : dist2;
                if (fabs(dist1 - dist2) > dist * 5)
                {
                    std::vector<FitLineArc> tempSecs;
                    fitPoints(fitPts, tempSecs, precision);
                    sections.insert(sections.end(), tempSecs.begin(), tempSecs.end());
                    fitPts.erase(fitPts.begin(), fitPts.begin() + fitPts.size() - 1);
                }

                fitPts.push_back(pt);
            }
        }
        if (!fitPts.empty())
        {
            std::vector<FitLineArc> tempSecs;
            if (fitPts.size() > 10)
            {
                fitPoints(fitPts, tempSecs, precision);
            }
            else
            {
                tempSecs = pointsToSegs(fitPts);
            }
            sections.insert(sections.end(), tempSecs.begin(), tempSecs.end());
        }
    }
    for (auto& sec : sections)
    {
        if (sec.pathType != FIT_LNE)
        {
            if (calculateArcHeight(sec.center, sec.start, sec.end, 1 - sec.pathType + 1) < 0.0005)
            {
                sec.pathType = FIT_LNE;
            }
        }
    }

    return sections;
}

void buildLineArcsInner(const std::vector<FitLineArc>& lineArcs, std::deque<INNER::Section>& sections, double totalLength,
    int smoothMethod, double precision, double minSmoothAngle, int iteration)
{
    sections.clear();

    std::vector<FitLineArc> lineArcsTemp;
    std::vector<FILE_OUTPUT::Point> points;
    INNER::Section sec;
    double unitLength = 0.0;
    double curLength = 0.0;
    double curLineLength = 0.0;
    double lineLength = 0.0;
    double delta = 0.0;
    double ratio = 0.0;
    double x = 0.0;
    double y = 0.0;
    std::vector<FILE_OUTPUT::Point> newPoints;

    if (lineArcs.empty())
    {
        return;
    }

    if (lineArcs.size() == 1)
    {
        auto& fit = lineArcs[0];
        sec.pathType = (INNER::PathType)fit.pathType;
        sec.start = fit.start;
        sec.end = fit.end;
        sec.center = fit.center;

        sections.push_back(sec);

        return;
    }

    std::vector<FitLineArc> localLineArcs = filterShortSharpSegs(lineArcs, precision, minSmoothAngle);
    //std::vector<FitLineArc> localLineArcs = lineArcs;
    int s = localLineArcs.size();
    if (s == 0)
    {
        return;
    }

    //sections = lineArcsToSections(localLineArcs);

    {
        double longLen = precision * 3;
        double ordinaryLen = precision * 2;

        for (int i = 0; i < s; i++)
        {
            auto start = localLineArcs[i].start;
            auto end = localLineArcs[i].end;

            points.push_back(start);

            double deltaX = abs(start.x - end.x);
            double deltaY = abs(start.y - end.y);

            //if (i != 0 && i != s - 1)
            {
                if (deltaX > longLen || deltaY > longLen)
                {
                    FILE_OUTPUT::Point subPt1;
                    FILE_OUTPUT::Point subPt2;

                    retreat(start, end, precision, subPt1, subPt2);

                    points.push_back(subPt1);
                    points.push_back(subPt2);
                }
                else if (deltaX > ordinaryLen || deltaY > ordinaryLen)
                {
                    FILE_OUTPUT::Point subPt{ (start.x + end.x) / 2,(start.y + end.y) / 2 };
                    points.push_back(subPt);
                }
            }

            if (i == s - 1)
            {
                points.push_back(end);
            }
        }

        std::vector<std::tuple<double, double>> results;
        std::vector<std::tuple<double, double>> linestring = pointsToTuples(points);
        results = linestring;

        if (1)
        {
            bool keep_ends = true;
            results = Chaikin(results, iteration, keep_ends);

            //double epsilon = 1e-5;
            //tmpPoints = simplify(tmpPoints, epsilon);
            auto tmpPoints = tuplesToPoints(results);
            tmpPoints = filterColinearPts(tmpPoints);
            results = pointsToTuples(tmpPoints);
        }

        if (0)
        {
            std::tuple<double, double> firstPt;
            std::tuple<double, double> lastPt;
            if (results.size() > 1)
            {
                firstPt = results[0];
                lastPt = results[results.size() - 1];

                results.assign(results.begin() + 1, results.end() - 1);
            }

            double alpha = 0.5;
            int catMullIteration = 2;
            results = CatmullRom(results, alpha, catMullIteration);

            if (results.size() > 1)
            {
                std::vector<std::tuple<double, double>> tmp;
                tmp.push_back(firstPt);
                for (auto& tp : results)
                {
                    tmp.push_back(tp);
                }
                tmp.push_back(lastPt);
                results = tmp;
            }
        }

        newPoints = tuplesToPoints(results);

        newPoints = filterColinearPts(newPoints);
        //double epsilon = 1e-5;
        //newPoints = simplify(newPoints, epsilon);

        //将点序列拟合为直线和圆弧
        if (0 == smoothMethod)
        {
            lineArcsTemp = fitPointsToLineArc(newPoints);
        }
        else
        {
            lineArcsTemp = pointsToSegs(newPoints);
        }
    }

    sections = lineArcsToSections(lineArcsTemp);
}

void buildLineArcsInner2(const std::vector<FILE_OUTPUT::Point>& pointChain, std::deque<INNER::Section>& sections, double totalLength,
    int smoothMethod, double precision, double minSmoothAngle, int iteration)
{
    sections.clear();

    std::vector<FILE_OUTPUT::Point> points;

    int s = pointChain.size();
    if (s <= 1)
    {
        return;
    }

    if (s == 2)
    {
        auto p1 = pointChain[0];
        auto p2 = pointChain[1];

        INNER::Section sec;
        sec.pathType = INNER::PathType::LINE;
        sec.start.x = p1.x;
        sec.start.y = p1.y;
        sec.end.x = p2.x;
        sec.end.y = p2.y;
        //sec.center = fit.center;

        sections.push_back(sec);

        return;
    }

    double longLen = precision * 3;
    double ordinaryLen = precision * 2;

    // retreat
    for (int i = 0; i < s - 1; i++)
    {
        auto& start = pointChain[i];
        auto& end = pointChain[i + 1];

        points.push_back(start);

        double deltaX = abs(start.x - end.x);
        double deltaY = abs(start.y - end.y);

        if (deltaX > longLen || deltaY > longLen)
        {
            FILE_OUTPUT::Point subPt1;
            FILE_OUTPUT::Point subPt2;

            retreat(start, end, precision, subPt1, subPt2);

            points.push_back(subPt1);
            points.push_back(subPt2);
        }
        else if (deltaX > ordinaryLen || deltaY > ordinaryLen)
        {
            FILE_OUTPUT::Point subPt{ (start.x + end.x) / 2,(start.y + end.y) / 2 };
            points.push_back(subPt);
        }

        if (i == s - 2)
        {
            points.push_back(end);
        }
    }

    //
    std::vector<std::tuple<double, double>> results;
    std::vector<std::tuple<double, double>> linestring = pointsToTuples(points);
    results = linestring;

    // smooth
    bool keep_ends = true;
    results = Chaikin(results, iteration, keep_ends);

    //double epsilon = 1e-5;
    //tmpPoints = simplify(tmpPoints, epsilon);
    auto tmpPoints = tuplesToPoints(results);
    tmpPoints = filterColinearPts(tmpPoints);
    results = pointsToTuples(tmpPoints);

    //
    std::vector<FILE_OUTPUT::Point> newPoints;
    newPoints = tuplesToPoints(results);

    newPoints = filterColinearPts(newPoints);
    //double epsilon = 1e-5;
    //newPoints = simplify(newPoints, epsilon);

    //将点序列拟合为直线和圆弧
    std::vector<FitLineArc> lineArcsTemp;
    if (0 == smoothMethod)
    {
        lineArcsTemp = fitPointsToLineArc(newPoints);
    }
    else
    {
        lineArcsTemp = pointsToSegs(newPoints);
    }

    sections = lineArcsToSections(lineArcsTemp);

    return;
}

void addPoints(const std::vector<FitLineArc>& lineArcs, std::vector<int>& handleFlags,
    int startIdx, int endIdx, std::vector<FILE_OUTPUT::Point>& pointChain)
{
    int s = lineArcs.size();
    if (startIdx >= s || endIdx > s || startIdx > endIdx)
    {
        return;
    }

    if (endIdx > s)
    {
        endIdx = s;
    }

    for (int i = startIdx; i < endIdx; i++)
    {
        if (handleFlags[i] == 0)
        {
            continue;
        }

        if (i == 0 || (i > 0 && handleFlags[i - 1] == 0))
        {
            pointChain.push_back(lineArcs[i].start);
        }

        pointChain.push_back(lineArcs[i].end);
    }

    return;
}

FILE_OUTPUT::Point getLastPtOfChains(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains)
{
    if (pointChains.size() == 0 || pointChains.back().size() == 0)
    {
        return {};
    }

    return pointChains.back().back();
}

FILE_OUTPUT::Point getSecondLastPtOfChains(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains)
{
    if (pointChains.size() == 0 || pointChains.back().size() == 0)
    {
        return {};
    }

    auto& lastChain = pointChains.back();
    int s = lastChain.size();

    return lastChain[s - 2];
}

FILE_OUTPUT::Point getSecondPtOfChains(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains)
{
    if (pointChains.size() == 0 || pointChains[0].size() == 0)
    {
        return {};
    }

    auto& firstChain = pointChains[0];
    int s = firstChain.size();

    return firstChain[1];
}

bool removeLastPtOfChains(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains)
{
    if (pointChains.size() == 0 || pointChains.back().size() == 0)
    {
        return false;
    }

    pointChains.back().pop_back();

    return true;
}

bool removeFirstPtOfChain(std::vector<FILE_OUTPUT::Point>& pointChain)
{
    pointChain.erase(pointChain.begin());
    return true;
}

bool handleTwoKeeps(std::vector<FILE_OUTPUT::Point>& inChain1, std::vector<FILE_OUTPUT::Point>& inChain2, std::vector<FILE_OUTPUT::Point>& outChain)
{
    int s1 = inChain1.size();
    int s2 = inChain2.size();

    if (s1 < 2 || s2 < 2)
    {
        return false;
    }

    auto secondLastPt = inChain1[s1 - 2];
    auto lastPt = inChain1[s1 - 1];

    auto curChainFirstPt = inChain2[0];
    auto secondPt = inChain2[1];

    if (s1 > 2)
    {
        inChain1.pop_back();
    }
    else
    {
        inChain1.clear();
    }

    if (s2 > 2)
    {
        inChain2.erase(inChain2.begin());
    }
    else
    {
        inChain1.clear();
    }

    std::vector<FILE_OUTPUT::Point> tmpPointChain{ secondLastPt, lastPt, curChainFirstPt, secondPt };
    outChain.clear();
    outChain = std::move(tmpPointChain);

    return true;
}

bool handleSmoothAndKeep(std::vector<FILE_OUTPUT::Point>& inChain1, std::vector<FILE_OUTPUT::Point>& inChain2)
{
    int s1 = inChain1.size();
    int s2 = inChain2.size();

    if (s1 < 2 || s2 < 2)
    {
        return false;
    }

    auto firstPt = inChain2[0];
    inChain1.push_back(firstPt);
    removeFirstPtOfChain(inChain2);

    return true;
}

void savePointChain(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains, std::vector<EdgeHandleMethod>& chainFlags,
    std::vector<FILE_OUTPUT::Point>& pointChain, EdgeHandleMethod flag)
{
    if (pointChain.size() == 0)
    {
        return;
    }

    int s1 = pointChains.size();
    int s2 = chainFlags.size();

    if (s1 != s2)
    {
        return;
    }
    if (s1 == 0 || s2 == 0)
    {
        pointChains.push_back(std::move(pointChain));
        chainFlags.push_back(flag);

        return;
    }

    EdgeHandleMethod lastFlag = chainFlags.back();
    if (lastFlag == EdgeHandleMethod::TO_KEEP && flag == EdgeHandleMethod::TO_KEEP)
    {
        FILE_OUTPUT::Point lastChainLastPt = getLastPtOfChains(pointChains);
        FILE_OUTPUT::Point curChainFirstPt = pointChain[0];

        if (!samePoint(lastChainLastPt, curChainFirstPt))
        {
            auto secondLastPt = getSecondLastPtOfChains(pointChains);
            auto secondPt = pointChain[1];

            //
            if (pointChains.back().size() <= 2)
            {
                pointChains.pop_back();
                chainFlags.pop_back();
            }
            else
            {
                removeLastPtOfChains(pointChains);
            }
            removeFirstPtOfChain(pointChain);

            //
            std::vector<FILE_OUTPUT::Point> tmpPointChain{ secondLastPt, lastChainLastPt, curChainFirstPt, secondPt };
            pointChains.push_back(std::move(tmpPointChain));
            chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);

            pointChains.push_back(std::move(pointChain));
            chainFlags.push_back(EdgeHandleMethod::TO_KEEP);
        }
        else
        {
            pointChains.push_back(std::move(pointChain));
            chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);
        }
    }

    if (lastFlag == EdgeHandleMethod::TO_SMOOTH && flag == EdgeHandleMethod::TO_SMOOTH)
    {
        auto& lastChain = pointChains[pointChains.size() - 1];
        lastChain.insert(lastChain.end(), pointChain.begin(), pointChain.end());
    }

    if (lastFlag == EdgeHandleMethod::TO_KEEP && flag == EdgeHandleMethod::TO_SMOOTH)
    {
        pointChains.push_back(std::move(pointChain));
        chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);
    }

    if (lastFlag == EdgeHandleMethod::TO_SMOOTH && flag == EdgeHandleMethod::TO_KEEP)
    {
        pointChains.push_back(std::move(pointChain));
        chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);
    }

    return;
}

void combineKeeps(std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains, std::vector<EdgeHandleMethod>& chainFlags)
{
    int s = pointChains.size();

    for (int i = 0; i < s; i++)
    {
        auto flag1 = chainFlags[i];

        for (int j = i + 1; j < s; j++)
        {
            auto flag2 = chainFlags[j];

            if (flag1 == EdgeHandleMethod::TO_KEEP && flag2 == EdgeHandleMethod::TO_KEEP)
            {
                //savePointChain(, chainFlags, pointChain, edgeFlags[0]);
                std::vector<FILE_OUTPUT::Point> middleChain;
                handleTwoKeeps(pointChains[i], pointChains[j], middleChain);
            }
        }
    }
}

void splitEdgesToPointChains(const std::vector<FitLineArc>& lineArcs, const std::vector<EdgeHandleMethod>& handleFlags,
    std::vector<std::vector<FILE_OUTPUT::Point>>& pointChains, std::vector<EdgeHandleMethod>& chainFlags)
{
    if (lineArcs.size() == 0)
    {
        return;
    }

    auto isNegOne = [](int i) {return i == -1; };
    auto isZero = [](int i) {return i == 0; };
    auto isOne = [](int i) {return i == 1; };

    pointChains.clear();
    chainFlags.clear();

    std::vector<FILE_OUTPUT::Point> pointChain;
    std::vector<EdgeHandleMethod> edgeFlags;

    int s = handleFlags.size();
    for (int i = 0; i < s; i++)
    {
        auto& edge = lineArcs[i];
        EdgeHandleMethod flag = handleFlags[i];
        EdgeHandleMethod lastFlag = (i == 0) ? EdgeHandleMethod::TO_DETERMINE : handleFlags[i - 1];

        if (EdgeHandleMethod::TO_REMOVE == flag)
        {
            if (EdgeHandleMethod::TO_REMOVE == lastFlag)
            {
                pointChain.clear();
                edgeFlags.clear();
                continue;
            }

            if (i > 0 && pointChain.size() > 0)
            {
                if (edgeFlags[0] == EdgeHandleMethod::TO_KEEP && pointChains.size() > 0)
                {
                    std::vector<FILE_OUTPUT::Point> middleChain;
                    handleTwoKeeps(pointChains[pointChains.size() - 1], pointChain, middleChain);

                    pointChains.push_back(std::move(middleChain));
                    chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);

                    pointChains.push_back(std::move(pointChain));
                    chainFlags.push_back(lastFlag);
                }
                else
                {
                    pointChains.push_back(std::move(pointChain));
                    chainFlags.push_back(lastFlag);
                }
            }

            edgeFlags.clear();

            continue;
        }

        if (EdgeHandleMethod::TO_SMOOTH == flag)
        {
            if (EdgeHandleMethod::TO_REMOVE == lastFlag)
            {
                if (pointChains.size() > 0)
                {
                    auto& lastChain = pointChains.back();

                    if (lastChain.size() > 1)
                    {
                        auto secondLastPt = lastChain[lastChain.size() - 2];
                        FILE_OUTPUT::Point lastPt = getLastPtOfChains(pointChains);

                        pointChain.push_back(secondLastPt);
                        pointChain.push_back(lastPt);
                    }

                    removeLastPtOfChains(pointChains);
                }
            }

            if (edgeFlags.size() == 0 || EdgeHandleMethod::TO_SMOOTH == edgeFlags.back())
            {
                if (edgeFlags.size() == 0)
                {
                    pointChain.push_back(edge.start);
                }

                pointChain.push_back(edge.end);
                edgeFlags.push_back(flag);
                continue;
            }

            if (edgeFlags.size() > 0 && EdgeHandleMethod::TO_KEEP == edgeFlags.back())
            {
                pointChains.push_back(std::move(pointChain));
                edgeFlags.clear();

                pointChain.push_back(edge.start);
                pointChain.push_back(edge.end);
                edgeFlags.push_back(flag);
                chainFlags.push_back(EdgeHandleMethod::TO_KEEP);
            }
        }

        if (EdgeHandleMethod::TO_KEEP == flag)
        {
            if (edgeFlags.size() == 0 || EdgeHandleMethod::TO_KEEP == edgeFlags.back())
            {
                if (edgeFlags.size() == 0)
                {
                    pointChain.push_back(edge.start);
                }

                pointChain.push_back(edge.end);
                edgeFlags.push_back(flag);

                continue;
            }

            // last chain: smooth
            if (edgeFlags.size() > 0 && EdgeHandleMethod::TO_SMOOTH == edgeFlags.back())
            {
                //pointChain.push_back(edge.start);
                pointChain.push_back(edge.end);
                pointChains.push_back(std::move(pointChain));
                chainFlags.push_back(EdgeHandleMethod::TO_SMOOTH);
                edgeFlags.clear();

                edgeFlags.push_back(flag);
                pointChain.push_back(edge.end);

                //if (pointChains.size() > 0)
                //{
                //	if (handleSmoothAndKeep(pointChains[pointChains.size() - 1], pointChain))
                //	{
                //		continue;
                //	}
                //}
            }
        }
    }

    //pointChains.push_back(std::move(pointChain));
    //chainFlags.push_back(handleFlags.back());
    if (edgeFlags.size() > 0)
    {
        savePointChain(pointChains, chainFlags, pointChain, edgeFlags[0]);
    }

    return;
}

void buildLineArcs(const std::vector<FitLineArc>& lineArcs, std::deque<INNER::Section>& sections, double totalLength,
    int smoothMethod, double precision, double minSmoothAngle, int iteration)
{
    std::vector<EdgeHandleMethod> handleFlags = calcHandleFlags(lineArcs, precision, minSmoothAngle);

    std::vector<std::vector<FILE_OUTPUT::Point>> pointChains;
    std::vector<EdgeHandleMethod> chainFlags;
    splitEdgesToPointChains(lineArcs, handleFlags, pointChains, chainFlags);
    if (pointChains.size() != chainFlags.size())
    {
        sections = lineArcsToSections(lineArcs);
        return;
    }

    for (int i = 0; i < pointChains.size(); i++)
    {
        auto& ptChain = pointChains[i];
        EdgeHandleMethod flag = chainFlags[i];

        if (EdgeHandleMethod::TO_KEEP == flag)
        {
            for (int j = 0; j < ptChain.size() - 1; j++)
            {
                sections.push_back(ptsToSection(ptChain[j], ptChain[j + 1]));
            }
        }
        else if (EdgeHandleMethod::TO_SMOOTH == flag)
        {
            std::deque<INNER::Section> localSections;
            buildLineArcsInner2(ptChain, localSections, totalLength, smoothMethod, precision, minSmoothAngle, iteration);
            sections.insert(sections.end(), localSections.begin(), localSections.end());
        }
    }

    return;
}

uint64_t g_totalData = 0;
uint64_t g_curData = 0;

std::vector<FILE_OUTPUT::Point> sectionsToPoints(const std::deque<INNER::Section>& __sections)
{
	std::vector<FILE_OUTPUT::Point> retPts;
	FILE_OUTPUT::Point pt;
	if (!__sections.empty())
	{
		memcpy(&pt, &(__sections[0].start), sizeof(FILE_OUTPUT::Point));
		retPts.push_back(pt);
		for (const auto& sec : __sections)
		{
			if (sec.getPathType() == INNER::LINE)
			{
				memcpy(&pt, &(sec.end), sizeof(FILE_OUTPUT::Point));
				retPts.push_back(pt);
			}
			else if (sec.getPathType() == INNER::CLOCKWISE_ARC || sec.getPathType() == INNER::COUNTER_CLOCKWISE_ARC)
			{
				FitLineArc input;
				memcpy(&input.start, &sec.start, sizeof(FILE_OUTPUT::Point));
				memcpy(&input.end, &sec.end, sizeof(FILE_OUTPUT::Point));
				memcpy(&input.center, &sec.center, sizeof(FILE_OUTPUT::Point));
				input.pathType = sec.getPathType();
				auto arcLines = cutArcToLines(input);
				for (size_t i = 0; i < arcLines.size(); i++)
				{
					memcpy(&pt, &(arcLines[i].end), sizeof(FILE_OUTPUT::Point));
					retPts.push_back(pt);
				}
			}
		}
	}
	return retPts;
}

//点序列拟合成直线圆弧
void fitPointsAbs(const std::vector<FILE_OUTPUT::Point>& __points, std::vector<FitLineArc>& __sections, double epsilon)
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
    bool circle = false;

    while (true)
    {
        endIdx = points.size();
        while (true)
        {
            //如果小于三个点，则直接输出两点直线
            if (endIdx < 2)
            {
                FitLineArc section(FIT_LNE, points[0], points[1]);
                __sections.push_back(section);
                break;
            }
            endIdx -= 1;
            endPt = points[endIdx];
            //找到离线段最远的点
            index = 0;
            maxDist = 0;
            for (int i = 1; i < endIdx; ++i) {
                dist = perpendicularDistance(points[i], points[0], endPt);
                if (dist > maxDist) {
                    index = i;
                    maxDist = dist;
                }
            }

            //用点序列的首尾和最远点画圆
            if (circleFromThreePoints(points[0], points[index], endPt, cx, cy, radius))
            {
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
                    INNER::Point midPoint(points[index].x, points[index].y);
                    INNER::Point start(points[0].x, points[0].y);
                    INNER::Point end(points[endIdx].x, points[endIdx].y);
                    INNER::Point center(cx, cy);
                    INNER::Section arc;
                    arc.start = start;
                    arc.end = end;
                    arc.center = center;
                    arc.pathType = INNER::CLOCKWISE_ARC;
                    bool isClockwise = true;
                    if (!isPointOnSection(midPoint, arc))
                    {
                        arc.pathType = INNER::COUNTER_CLOCKWISE_ARC;
                        isClockwise = false;
                    }
                    //检查弓高
                    double height = calculateArcHeight(center, start, end, isClockwise);
                    if (height < 5e-4)
                    {
                        arc.pathType = INNER::LINE;
                    }

                    FitLineArc fitArc;
                    memcpy(&fitArc.start, &arc.start, sizeof(INNER::Point));
                    memcpy(&fitArc.end, &arc.end, sizeof(INNER::Point));
                    memcpy(&fitArc.center, &arc.center, sizeof(INNER::Point));
                    fitArc.pathType = arc.pathType;
                    __sections.push_back(fitArc);
                    break;
                }
            }
            else
            {
                circle = true;
            }
        }
        if (endIdx >= points.size() - 1) break;
        startIdx += endIdx;
        points.clear();
        points.insert(points.end(), __points.begin() + startIdx, __points.end());
    }
    if (circle && __sections.size() == 2)
    {
        if (__sections[0].pathType != FIT_LNE && __sections[1].pathType == FIT_LNE)
        {
            if (distance(__sections[0].start, __sections[1].end) < 1e-5)
            {
                double angle = getCornerAngle(__sections[0], __sections[1]);
                if (angle > 179 || Equal_Float(angle, 179))
                {
                    __sections[0].end = __sections[1].end;
                    __sections.pop_back();
                }
            }
        }
    }
}

std::deque<INNER::Section> sectionsToArcs(const std::deque<INNER::Section>& __sections, uint64_t __idx)
{
	std::deque<INNER::Section> retSecs;
	bool condition1 = __sections.size() > 2;
	bool condition2 = __sections.size() > 1 && __sections[0].getPathType() != INNER::LINE && __sections[1].getPathType() != INNER::LINE;
	if (condition1 || condition2)
	{
		INNER::Section secTemp;
		double precision = 0.01;
		auto points = sectionsToPoints(__sections);
		std::vector<FitLineArc> lineArcs;
		/*while (distance(points[0], points.back()) < 1e-3)
		{
			points.pop_back();
		}*/
		fitPointsAbs(points, lineArcs, precision);
		if (lineArcs.size() == 2)
		{
			if (lineArcs[0].pathType != FIT_LNE && lineArcs[1].pathType == FIT_LNE)
			{
				double arcLength = distance(lineArcs[0]);
				double cirLength = 2 * PI * distance(lineArcs[0].start, lineArcs[0].center);
				auto ratio = arcLength / cirLength;
				if (ratio > 0.9)
				{
					if (distance(lineArcs[1].end, lineArcs[0].start) < 1e-6)
					{
						lineArcs[0].end = lineArcs[1].end;
						lineArcs.pop_back();
					}
				}
			}
		}

        //整圆拆半圆
        if (lineArcs.size() == 1)
        {
            if (distance(lineArcs[0].start, lineArcs[0].end) < 1e-6)
            {
                INNER::Point midPoint;
                midPoint.x = lineArcs[0].start.x + (lineArcs[0].center.x - lineArcs[0].start.x) * 2;
                midPoint.y = lineArcs[0].start.y + (lineArcs[0].center.y - lineArcs[0].start.y) * 2;
                FitLineArc lnArcTemp;
                lnArcTemp = lineArcs[0];
                memcpy(&lnArcTemp.end, &midPoint, sizeof(INNER::Point));
                lineArcs.clear();
                lineArcs.push_back(lnArcTemp);
                std::swap(lnArcTemp.end, lnArcTemp.start);
                lineArcs.push_back(lnArcTemp);
            }
        }

        std::vector<FitLineArc> lineArcsTemp;
        double dist = 0.0;
        for (const auto& lnArc : lineArcs)
        {
            secTemp.pathType = (INNER::PathType)lnArc.pathType;
            secTemp.start = lnArc.start;
            secTemp.end = lnArc.end;
            secTemp.center = lnArc.center;
            dist = distance(secTemp);
            if (dist > 1e-4)
            {
                lineArcsTemp.push_back(lnArc);
            }
            else
            {
                if (!lineArcsTemp.empty())
                {
                    lineArcsTemp.back().end = lnArc.end;
                }
            }
        }
        lineArcs = lineArcsTemp;

        if (lineArcs.empty())
        {
            retSecs.insert(retSecs.end(), __sections.begin(), __sections.end());
        }
        else
        {
            for (const auto& sec : lineArcs)
            {
                secTemp.pathType = (INNER::PathType)sec.pathType;
                secTemp.start = sec.start;
                secTemp.end = sec.end;
                secTemp.center = sec.center;
                if (sec.pathType == FIT_LNE && distance(sec.start, sec.end) < 1e-6)
                {
                    secTemp.pathType = INNER::PathType::DOT;
                }
                retSecs.push_back(secTemp);
            }
        }
    }
    else
    {
        retSecs = __sections;
    }
    return retSecs;
}

std::deque<INNER::Section> fitSectionToArcs(const std::deque<INNER::Section>& __sections, uint64_t __idx)
{
    std::deque<INNER::Section> retSecs;
    std::deque<INNER::Section> tempSecs;
    std::deque<INNER::Section> arcs;
    INNER::Section lastSec;
    double angle = 0.0;
    double lastDist = 0.0;
    double curDist = 0.0;
    double refDist = 0.0;
    for (size_t i = 0; i < __sections.size(); i++)
    {
        if (i == 0)
        {
            tempSecs.push_back(__sections[i]);
        }
        else
        {
            angle = getCornerAngle(lastSec, __sections[i]);
            lastDist = distance(lastSec);
            curDist = distance(__sections[i]);
            refDist = lastDist;
            if (lastDist > curDist) refDist = curDist;
            if (angle < 170 || fabs(lastDist - curDist) > refDist * 1.5)
            {
                //排除直线加圆弧混杂的情况
                bool doFit = true;
                auto lastType = INNER::PathType::DOT;
                for (size_t i = 0; i < tempSecs.size(); i++)
                {
                    if (lastType == INNER::PathType::DOT)
                    {
                        lastType = tempSecs[i].pathType;
                    }
                    else
                    {
                        if (tempSecs[i].pathType != lastType)
                        {
                            doFit = false;
                        }
                    }
                }
                if (tempSecs.size() == 2)
                {
                    if (tempSecs[0].pathType == tempSecs[1].pathType)
                    {
                        if (tempSecs[0].pathType != INNER::LINE)
                        {
                            if (distance(tempSecs[0].start, tempSecs[1].end) < 1e-4)
                            {
                                doFit = false;
                            }
                        }
                    }
                }
                if (doFit)
                {
                    arcs = sectionsToArcs(tempSecs, __idx);
                    //轨迹跟踪
                    if (!tempSecs.empty())
                    {
                        for (auto& sec : arcs)
                        {
                            sec.controls[0].x = tempSecs[0].controls[0].x;
                            sec.controls[1].x = tempSecs[0].controls[1].x;
                        }
                    }
                }
                else
                {
                    arcs = tempSecs;
                }
                retSecs.insert(retSecs.end(), arcs.begin(), arcs.end());
                tempSecs.clear();
            }
            tempSecs.push_back(__sections[i]);
        }
        lastSec = __sections[i];
    }
    if (!tempSecs.empty())
    {
        //排除直线加圆弧混杂的情况
        bool doFit = true;
        auto lastType = INNER::PathType::DOT;
        for (size_t i = 0; i < tempSecs.size(); i++)
        {
            if (lastType == INNER::PathType::DOT)
            {
                lastType = tempSecs[i].pathType;
            }
            else
            {
                if (tempSecs[i].pathType != lastType)
                {
                    doFit = false;
                }
            }
        }
        if (tempSecs.size() == 2)
        {
            if (tempSecs[0].pathType == tempSecs[1].pathType)
            {
                if (tempSecs[0].pathType != INNER::LINE)
                {
                    if (distance(tempSecs[0].start, tempSecs[1].end) < 1e-4)
                    {
                        doFit = false;
                    }
                }
            }
        }
        if (doFit)
        {
            arcs = sectionsToArcs(tempSecs, __idx);
            //轨迹跟踪
            if (!tempSecs.empty())
            {
                for (auto& sec : arcs)
                {
                    sec.controls[0].x = tempSecs[0].controls[0].x;
                    sec.controls[1].x = tempSecs[0].controls[1].x;
                }
            }
        }
        else
        {
            arcs = tempSecs;
        }
        retSecs.insert(retSecs.end(), arcs.begin(), arcs.end());
    }

    return retSecs;
}

INNER::Entity specFlowerProcess(const INNER::Entity& __ent, const INNER::Point& __startPoint, double __paramLength)
{
    uint64_t maxLineNum = __ent.sections.back().controls[0].x;
    uint64_t minLineNum = __ent.sections[0].controls[0].x;
    double shiftX = 0.0;
    double shiftY = 0.0;
    double rotate = 0.0;
    double zoom = 1.0;
    INNER::Entity ret = __ent;
    ret.sections.clear();
    std::deque<INNER::Section> sections;
    std::deque<FILE_OUTPUT::Entity> data;

    std::wstring dataPath;
    {
        WCHAR curPath[MAX_PATH];
        GetModuleFileNameW(NULL, curPath, MAX_PATH);
        std::wstring exePath = curPath;
        auto idx = exePath.find_last_of(L'\\');
        exePath.erase(exePath.begin() + idx, exePath.end());
        exePath.append(L"\\splineSmooth.dll");
        if (isDirExists(exePath))
        {
            dataPath = exePath;
        }
        else
        {
            for (size_t i = 0; i < 3; i++)
            {
                idx = exePath.find_last_of(L'\\');
                exePath.erase(exePath.begin() + idx, exePath.end());
            }
            exePath.append(L"\\FileMgeCad2D\\Libs\\splineSmooth.dll");
            if (isDirExists(exePath))
            {
                dataPath = exePath;
            }
            else
            {
                dataPath = L"c:\\RDTECH\\splineSmooth.dll";
            }
        }
    }

    readData(dataPath, data);
    INNER::Point entStartPoint;
    if (!data.empty())
    {
        uint64_t curIdx = 0;
        uint64_t nxtIdx = 0;
        double lneLength = 0.0;
        double arcLength = 0.0;
        for (uint64_t i = 0; i < __ent.sections.size(); ++i)
        {
            curIdx = i;
            nxtIdx = i + 1;
            if (i == __ent.sections.size() - 1) nxtIdx = 0;
            if (__ent.sections[curIdx].pathType != __ent.sections[nxtIdx].pathType)
            {
                if (__ent.sections[curIdx].pathType == INNER::LINE)
                {
                    double angle = getCornerAngle(__ent.sections[curIdx], __ent.sections[nxtIdx]);
                    lneLength += distance(__ent.sections[curIdx]);
                    if (angle < 60)
                    {
                        arcLength = 0.0;
                        uint64_t shiftIdx = nxtIdx;
                        while (__ent.sections[shiftIdx].pathType != INNER::LINE)
                        {
                            arcLength += distance(__ent.sections[shiftIdx]);
                            ++shiftIdx;
                            if (shiftIdx >= __ent.sections.size())
                            {
                                shiftIdx -= __ent.sections.size();
                            }
                        }
                        double ratio = lneLength / arcLength;
                        if (ratio > 1.0)
                        {
                            entStartPoint = __ent.sections[curIdx].end;
                            break;
                        }
                    }
                }
                else
                {
                    lneLength = 0.0;
                }
            }
        }
        shiftX = entStartPoint.x - data[0].sections[0].start.x;
        shiftY = entStartPoint.y - data[0].sections[0].start.y;
        INNER::Section left = __ent.sections[curIdx];
        INNER::Section right;
        FILE_OUTPUT::Section rightTemp = data[0].sections.back();
        rightTemp.start.x += shiftX;
        rightTemp.start.y += shiftY;
        rightTemp.end.x += shiftX;
        rightTemp.end.y += shiftY;
        memcpy(&right, &rightTemp, sizeof(FILE_OUTPUT::Section));
        std::swap(right.start, right.end);
        rotate = getCornerAngle(left, right);
        rotate *= -1;

        //计算缩放倍率
        zoom = __paramLength / 8.516881;

        INNER::Section section;
        INNER::Point basePoint;
        INNER::Point checkPoint;
        INNER::Point orgPoint;
        double deltaX = 0.0;
        double deltaY = 0.0;
        INNER::Point lastEnd;
        for (size_t i = 0; i < 2; i++)
        {
            basePoint = entStartPoint;
            orgPoint = data[0].sections[0].start;
            for (const auto& sec : data[0].sections)
            {
                memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
                //缩放
                if (section.pathType == INNER::LINE)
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

                section.controls[0].x = 0.0;
                section.controls[1].x = 0.0;
                sections.push_back(section);
            }
            ret.sections = sections;
            checkPoint = sections[0].end;

            if (isPointOnEntity(checkPoint, __ent) == UINT64_MAX)
            {
                sections.clear();
                rotate *= -1;
            }
            else
            {
                break;
            }
        }

        INNER::Section secHeadPart;
        INNER::Section secTailPart;
        std::deque<INNER::Section> newSecs;
        uint64_t leadInSecIdx = 0;
        INNER::Point leadInPoint;
        INNER::Point startPoint = __startPoint;

        std::vector<NearestInfo> nearestInfos;
        NearestInfo info;
        for (size_t i = 0; i < ret.sections.size(); i++)
        {
            info.idx = i;
            info.dist = getNearestPoint(startPoint, ret.sections[i], info.x, info.y);
            nearestInfos.push_back(info);
        }

        std::sort(nearestInfos.begin(), nearestInfos.end(), acend<NearestInfo, double>());
        leadInSecIdx = nearestInfos[0].idx;
        leadInPoint.x = nearestInfos[0].x;
        leadInPoint.y = nearestInfos[0].y;

        section = *(ret.sections.begin() + leadInSecIdx);
        if (distance(leadInPoint, section.start) < 1e-3)
        {
            secHeadPart = section;
        }
        else if (distance(leadInPoint, section.end) < 1e-3)
        {
            secTailPart = section;
        }
        else
        {
            secHeadPart.start = leadInPoint;
            secHeadPart.end = section.end;
            secHeadPart.center = section.center;
            secHeadPart.pathType = section.pathType;
            secTailPart.start = section.start;
            secTailPart.end = leadInPoint;
            secTailPart.center = section.center;
            secTailPart.pathType = section.pathType;
        }
        if (leadInSecIdx == ret.sections.size() - 1)
        {
            if (secHeadPart.start.x != DBL_MAX) newSecs.push_back(secHeadPart);
            newSecs.insert(newSecs.end(), ret.sections.begin(), ret.sections.begin() + leadInSecIdx);
            if (secTailPart.start.x != DBL_MAX) newSecs.push_back(secTailPart);
        }
        else
        {
            if (secHeadPart.start.x != DBL_MAX) newSecs.push_back(secHeadPart);
            newSecs.insert(newSecs.end(), ret.sections.begin() + leadInSecIdx + 1, ret.sections.end());
            newSecs.insert(newSecs.end(), ret.sections.begin(), ret.sections.begin() + leadInSecIdx);
            if (secTailPart.start.x != DBL_MAX) newSecs.push_back(secTailPart);
        }
        ret.sections = newSecs;
    }
    size_t i = 0;
    for (; i < ret.sections.size() * 0.25; i++)
    {
        ret.sections[i].controls[0].x = minLineNum + (maxLineNum - minLineNum) * 0.25;
        ret.sections[i].controls[1].x = 0;
    }
    for (; i < ret.sections.size() * 0.5; i++)
    {
        ret.sections[i].controls[0].x = minLineNum + (maxLineNum - minLineNum) * 0.5;
        ret.sections[i].controls[1].x = 0;
    }
    for (; i < ret.sections.size() * 0.75; i++)
    {
        ret.sections[i].controls[0].x = minLineNum + (maxLineNum - minLineNum) * 0.75;
        ret.sections[i].controls[1].x = 0;
    }
    for (; i < ret.sections.size(); i++)
    {
        ret.sections[i].controls[0].x = maxLineNum;
        ret.sections[i].controls[1].x = 0;
    }
    return ret;
}

bool almostIsLine(const INNER::Section& sec)
{
    bool ret = false;
    if (sec.pathType == INNER::LINE)
    {
        ret = true;
    }
    else
    {
        double radius = distance(sec.start, sec.center);
        bool isClockWise = true;
        if (sec.pathType == INNER::COUNTER_CLOCKWISE_ARC) isClockWise = false;
        double arcHeight = calculateArcHeight(sec.center, sec.start, sec.end, isClockWise);
        double raito = arcHeight / radius;
        if (raito < 1e-3)
        {
            ret = true;
        }
    }
    return ret;
}

bool secsIsCircle(const std::vector<FitLineArc>& __secs)
{
    if (__secs.size() < 2) return false;
    if (distance(__secs[0].start, __secs.back().end) > 1e-4) return false;

    auto pathType = __secs[0].pathType;
    FILE_OUTPUT::Point center;
    if (pathType == 0) return false;

    center = __secs[0].center;
    for (const auto& sec : __secs)
    {
        if (sec.pathType != pathType || distance(sec.center, center) > 1e-2)
        {
            return false;
        }
    }

    return true;
}
void smoothingProcess(INNER::FileData* pData, uint64_t low, uint64_t high, int smoothMethod, double precision, double minSmoothAngle, double iteration, double dashLength)
{
    FitLineArc lineArc;
    std::deque<INNER::Section> sections;
    std::vector<FitLineArc> lineArcs;
    double totalLength = 0.0;

    transformLineArcs(pData, 0.001, low, high);

    uint64_t progress = 0;

    //测试
    //pData->entities[0].sections.erase(pData->entities[0].sections.begin() + 2, pData->entities[0].sections.end());
    //pData->entities[0].sections.erase(pData->entities[0].sections.begin() + 0, pData->entities[0].sections.begin() + 1);

    INNER::Section secTemp;
    INNER::Point startPoint;
    for (size_t i = low; i <= high; i++)
    {
        //pData->entities[i] = shiftRotateEnt(pData->entities[i], 3.5, 0, 0, 65, INNER::Point{0, 0});
        bool fit = true;
        if (pData->entities[i].sections.size() > 2000)
        {
            double dist = 0.0;
            for (size_t p = 0; p < 2000; p++)
            {
                if (pData->entities[i].sections[p].pathType != INNER::LINE)
                {
                    goto FIT_PART;
                }
                if (dist > 0.2) goto FIT_PART;
            }
            fit = false;
        }
    FIT_PART:
        if (fit)
        {
            simplifyEnt(pData->entities[i]);
            //pData->entities[i].sections = fitSectionToArcs(pData->entities[i].sections, i);
        }
        startPoint = pData->entities[i].sections[0].start;
        sections.clear();
        lineArcs.clear();
        bool isSpec = false;
        sections = pData->entities[i].sections;
        double paramLength = 0.0;
        if (sections.size() > 40)
        {
            if (/*distance(sections[0].start, sections.back().end) < 1e-4*/1)
            {
                double secLength = 0.0;
                for (uint64_t idx = 0; idx < sections.size(); ++idx)
                {
                    if (sections[idx].pathType == INNER::LINE)
                    {
                        paramLength = distance(sections[idx]);//8.516881

                        uint64_t nexIdx = idx + 1;
                        if (nexIdx >= sections.size())
                        {
                            nexIdx -= sections.size();
                        }
                        if (sections[nexIdx].pathType == INNER::CLOCKWISE_ARC)
                        {
                            auto angle = getCornerAngle(sections[idx], sections[nexIdx]);
                            if (angle > 158 && angle < 162)
                            {
                                secLength = 0;
                                while (!almostIsLine(sections[nexIdx]))
                                {
                                    secLength += distance(sections[nexIdx]);//2.4036
                                    ++nexIdx;
                                    if (nexIdx >= sections.size()) nexIdx -= sections.size();
                                }
                                if (Equal_Float(secLength, 0.0))
                                {
                                    isSpec = false;
                                    break;
                                }
                                double ratio = paramLength / secLength;//5.21621
                                if (ratio > 4.9 && ratio < 5.3)
                                {
                                    uint64_t lineIdx = 0;
                                    uint64_t ArcIdx = nexIdx;
                                    uint64_t checkCount = 14;
                                    double lineLength = 0.0;
                                    double arcLength = 0.0;
                                    double cornerAngle = 0.0;
                                    isSpec = true;
                                    while (checkCount > 0)
                                    {
                                        lineIdx = ArcIdx;
                                        ArcIdx = lineIdx + 1;
                                        if (lineIdx >= sections.size()) lineIdx -= sections.size();
                                        if (ArcIdx >= sections.size()) ArcIdx -= sections.size();
                                        if (checkCount % 2 == 0)
                                        {
                                            cornerAngle = getCornerAngle(sections[lineIdx], sections[ArcIdx]);//>178
                                            lineLength = distance(sections[lineIdx]);//4.7386
                                            arcLength = 0;
                                            while (!almostIsLine(sections[ArcIdx]))
                                            {
                                                arcLength += distance(sections[ArcIdx]);//2.4036
                                                ++ArcIdx;
                                                if (ArcIdx >= sections.size()) ArcIdx -= sections.size();
                                            }
                                            if (Equal_Float(arcLength, 0.0))
                                            {
                                                isSpec = false;
                                                break;
                                            }
                                            ratio = lineLength / arcLength;//1.97145
                                            if (fabs(ratio - 1.8) > 0.2 || cornerAngle < 175)
                                            {
                                                isSpec = false;
                                                break;
                                            }
                                        }
                                        else
                                        {
                                            cornerAngle = getCornerAngle(sections[lineIdx], sections[ArcIdx]);//>177
                                            lineLength = distance(sections[lineIdx]);//4.7172
                                            arcLength = 0;
                                            while (!almostIsLine(sections[ArcIdx]))
                                            {
                                                arcLength += distance(sections[ArcIdx]);//2.4036
                                                ++ArcIdx;
                                                if (ArcIdx >= sections.size()) ArcIdx -= sections.size();
                                            }
                                            if (Equal_Float(arcLength, 0.0))
                                            {
                                                isSpec = false;
                                                break;
                                            }
                                            ratio = lineLength / arcLength;//3.02415
                                            if (fabs(ratio - 2.9) > 0.2 || cornerAngle < 175)
                                            {
                                                isSpec = false;
                                                break;
                                            }
                                        }
                                        checkCount -= 1;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }

        sections.clear();
        if (isSpec)
        {
            auto ent = specFlowerProcess(pData->entities[i], startPoint, paramLength);
            if (!ent.sections.empty())
            {
                ent.sections[0].start = pData->entities[i].sections[0].start;
                ent.sections.back().end = pData->entities[i].sections.back().end;
                pData->entities[i].sections = ent.sections;
            }
        }

        //测试
        //pData->entities[i].sections.erase(pData->entities[i].sections.begin() + 3, pData->entities[0].sections.end());
        //pData->entities[i].sections.erase(pData->entities[i].sections.begin() + 0, pData->entities[0].sections.begin() + 5);

        for (size_t j = 0; j < pData->entities[i].sections.size(); j++)
        {
            if (pData->entities[i].sections[j].pathType == INNER::CLOCKWISE_ARC || pData->entities[i].sections[j].pathType == INNER::COUNTER_CLOCKWISE_ARC)
            {
                lineArc.pathType = pData->entities[i].sections[j].pathType;
            }
            else
            {
                lineArc.pathType = FIT_LNE;
            }
            lineArc = pData->entities[i].sections[j];
            lineArcs.push_back(lineArc);
        }

        //整圆不平滑
        if (!secsIsCircle(lineArcs))
        {
            lineArcs = smoothEx(lineArcs, minSmoothAngle, precision, iteration);
        }
        //

        for (const auto& sec : lineArcs)
        {
            secTemp.pathType = (INNER::PathType)sec.pathType;
            secTemp.start = sec.start;
            secTemp.end = sec.end;
            secTemp.center = sec.center;
            secTemp.controls[0].x = sec.reserved[0];
            secTemp.controls[1].x = sec.reserved[1];
            secTemp.controls[0].x += 0.1;
            secTemp.controls[1].x += 0.1;
            if (sec.pathType == FIT_LNE && distance(sec.start, sec.end) < 1e-5)
            {
                if (!sections.empty())
                {
                    sections.back().end = secTemp.end;
                }
                continue;
            }
            sections.push_back(secTemp);
        }

        //合并圆弧
        {
            std::deque<INNER::Section> secTemp;
            bool doArcSimplify = true;
            for (size_t i = 0; i < sections.size(); i++)
            {
                if (i != sections.size() - 1)
                {
                    if (sections[i].pathType == sections[i + 1].pathType)
                    {
                        doArcSimplify = true;
                        if (sections[i].controls[1].x > 0.5 && sections[i].controls[1].x < 100 ||
                            sections[i + 1].controls[1].x > 0.5 && sections[i + 1].controls[1].x < 100)
                        {
                            doArcSimplify = false;
                        }
                        if (doArcSimplify && (sections[i].pathType == INNER::CLOCKWISE_ARC || sections[i + 1].pathType == INNER::COUNTER_CLOCKWISE_ARC))
                        {
                            if (distance(sections[i].start, sections[i + 1].end) > 1e-3)
                            {
                                double radius1 = distance(sections[i].center, sections[i].start);
                                double radius2 = distance(sections[i + 1].center, sections[i + 1].start);
                                if (fabs(radius1 - radius2) < 1e-3)
                                {
                                    double raidus = (radius1 + radius2) * 0.5;
                                    double dist = distance(sections[i].center, sections[i + 1].center);
                                    double ratio = dist / raidus;
                                    if (ratio < 1e-3)
                                    {
                                        sections[i + 1].start = sections[i].start;
                                        continue;
                                    }
                                }
                            }
                        }
                    }
                }
                secTemp.push_back(sections[i]);
            }
            sections = secTemp;
        }

        //打散成小线段
        if (smoothMethod == 1)
        {
            if (isSpec)
            {
                sections = cutEntToLines(sections, dashLength, false, true);
            }
            else
            {
                sections = cutEntToLines(sections, dashLength, true, false);
            }
        }
        /*else if (smoothMethod == 2)
        {
            sections = cutEntToLines(sections, dashLength, false, true);
        }*/

        //去除极小线段
        /*{
            std::deque<INNER::Section> secsTemp;
            double dist = 0.0;
            for (size_t i = 0; i < sections.size(); i++)
            {
                dist = distance(sections[i]);
                if (dist < 0.01)
                {
                    if (secsTemp.empty()) continue;
                    secsTemp.back().end = sections[i].end;
                    continue;
                }
                secsTemp.push_back(sections[i]);
            }
            sections = secsTemp;
        }*/

        pData->entities[i].sections = sections;

        g_curData += 1;
        progress = (double)g_curData / g_totalData * 100;
        if (progress > 100) progress = 100;
        g_curveSmoothProgress = progress;
    }
    /*
    else
    {
        for (size_t i = low; i <= high; i++)
        {
            lineArcs.clear();
            sections.clear();
            for (size_t j = 0; j < pData->entities[i].sections.size(); j++)
            {
                if (pData->entities[i].sections[j].pathType == INNER::LINE || pData->entities[i].sections[j].pathType == INNER::DOT)
                {
                    if (distance(pData->entities[i].sections[j].start, pData->entities[i].sections[j].end) > 1e-6)
                    {
                        lineArc.pathType = pData->entities[i].sections[j].pathType;
                        lineArc.start.x = pData->entities[i].sections[j].start.x;
                        lineArc.start.y = pData->entities[i].sections[j].start.y;
                        lineArc.start.z = pData->entities[i].sections[j].start.z;
                        lineArc.end.x = pData->entities[i].sections[j].end.x;
                        lineArc.end.y = pData->entities[i].sections[j].end.y;
                        lineArc.end.z = pData->entities[i].sections[j].end.z;
                        lineArcs.push_back(lineArc);
                        totalLength += distance(lineArc.start, lineArc.end);
                    }
                    else
                    {
                        pData->entities[i].sections[j].pathType = INNER::PathType::DOT;
                        sections.push_back(pData->entities[i].sections[j]);
                    }
                }
                else
                {
                    //圆弧转成小线段
                    if (cutArc)
                    {
                        if (pData->entities[i].sections[j].pathType == INNER::CLOCKWISE_ARC || pData->entities[i].sections[j].pathType == INNER::COUNTER_CLOCKWISE_ARC)
                        {
                            writeArcInfo(pData->entities[i].sections[j]);
                            auto angle1 = GetAngle180(pData->entities[i].sections[j].start, pData->entities[i].sections[j].center);
                            double rStartAngle = angle1;
                            double rSpanAngle = fabs(pData->entities[i].sections[j].dRotateAngle);
                            uint64_t arcNum = rSpanAngle + 1;
                            double x = 0.0;
                            double y = 0.0;
                            double endAngle = 0.0;
                            bool endLoop = false;
                            INNER::Point ptStart;
                            INNER::Point ptEnd;
                            for (uint64_t k = 0; k < arcNum; ++k)
                            {
                                int64_t addAngle = k;
                                int64_t overAngle = 1;
                                if (pData->entities[i].sections[j].pathType == INNER::CLOCKWISE_ARC)
                                {
                                    addAngle *= -1;
                                    overAngle *= -1;
                                }
                                if (k == 0)
                                {
                                    ptStart = pData->entities[i].sections[j].start;
                                }
                                else
                                {
                                    x = pData->entities[i].sections[j].center.x + pData->entities[i].sections[j].longRadius * std::cos((rStartAngle + addAngle) * PI / 180);
                                    y = pData->entities[i].sections[j].center.y + pData->entities[i].sections[j].longRadius * std::sin((rStartAngle + addAngle) * PI / 180);
                                    ptStart.x = x;
                                    ptStart.y = y;
                                }

                                if ((rStartAngle + abs(addAngle) + abs(overAngle)) > rStartAngle + rSpanAngle || doubleEqualTo(rStartAngle + abs(addAngle) + abs(overAngle), rStartAngle + rSpanAngle))
                                {
                                    ptEnd = pData->entities[i].sections[j].end;
                                    endLoop = true;
                                }
                                else
                                {
                                    endAngle = rStartAngle + addAngle + overAngle;
                                    x = pData->entities[i].sections[j].center.x + pData->entities[i].sections[j].longRadius * std::cos(endAngle * PI / 180);
                                    y = pData->entities[i].sections[j].center.y + pData->entities[i].sections[j].longRadius * std::sin(endAngle * PI / 180);
                                    ptEnd.x = x;
                                    ptEnd.y = y;
                                }

                                lineArc.pathType = FIT_LNE;
                                lineArc.start.x = ptStart.x;
                                lineArc.start.y = ptStart.y;
                                lineArc.start.z = ptStart.z;
                                lineArc.end.x = ptEnd.x;
                                lineArc.end.y = ptEnd.y;
                                lineArc.end.z = ptEnd.z;
                                lineArcs.push_back(lineArc);
                                totalLength += distance(lineArc.start, lineArc.end);
                                if (endLoop) break;
                            }
                        }
                    }

                    std::deque<INNER::Section> outRes;
                    if (!lineArcs.empty())
                    {
                        buildLineArcs(lineArcs, outRes, totalLength, smoothMethod, precision, minSmoothAngle, iteration);
                    }
                    sections.insert(sections.end(), outRes.begin(), outRes.end());
                    if (!cutArc)
                    {
                        sections.push_back(pData->entities[i].sections[j]);
                    }
                    lineArcs.clear();
                    totalLength = 0.0;
                }
                g_curData += 1;
                g_curveSmoothProgress = (double)g_curData / g_totalData * 100;
            }
            if (!lineArcs.empty())
            {
                std::deque<INNER::Section> outRes;
                buildLineArcs(lineArcs, outRes, totalLength, smoothMethod, precision, minSmoothAngle, iteration);
                sections.insert(sections.end(), outRes.begin(), outRes.end());
            }
            pData->entities[i].sections = sections;
        }
    }
    */
}

void smthThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smoothingProcess(g_rawData, low, high, g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
}

void smthThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smoothingProcess(g_rawData, low, high, g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
}

void smthThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smoothingProcess(g_rawData, low, high, g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
}

void smthThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smoothingProcess(g_rawData, low, high, g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
}

void smthThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smoothingProcess(g_rawData, low, high, g_smoothMethod, g_precision, g_minSmoothAngle, g_iteration, g_dashLength);
}

//曲线平滑入口
uint64_t g_totalTime = 0;
void curveSmoothingThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    writeData(L"d:\\curveSmoothing(IN).cam", g_entities.entities);

    auto enterTime = clock();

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

	if (g_entities.entities.empty())
	{
		GdiplusShutdown(gdiplusToken);
		g_curveSmoothProgress = (uint64_t)g_data;
		return;
	}
	//引入引出线不参与
	std::deque<std::deque<FILE_OUTPUT::Section>> leadIn;
	std::deque<std::deque<FILE_OUTPUT::Section>> leadOut;
	std::deque<FILE_OUTPUT::Section> leadInLines;
	std::deque<FILE_OUTPUT::Section> leadOutLines;

	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	uint64_t id = 0;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		entity.id = id;
		id += 1;
		leadInLines.clear();
		leadOutLines.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			if (iPathType >= 2000)
			{
				leadOutLines.push_back(sec);
				continue;
			}
			else if (iPathType >= 1000)
			{
				leadInLines.push_back(sec);
				continue;
			}
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		leadIn.push_back(leadInLines);
		leadOut.push_back(leadOutLines);
		g_rawData->entities.push_back(entity);
	}

	//简化节点
	simplifyRawData();

	//测试
	//g_rawData->entities.erase(g_rawData->entities.begin() + 2, g_rawData->entities.end());
	//g_rawData->entities.erase(g_rawData->entities.begin(), g_rawData->entities.begin() + 1);
	//g_rawData->entities[0].sections.erase(g_rawData->entities[0].sections.begin() + 9, g_rawData->entities[0].sections.end());
	//g_rawData->entities[0].sections.erase(g_rawData->entities[0].sections.begin(), g_rawData->entities[0].sections.begin() + 7);
	//

    g_curData = 0;
    g_totalData = g_rawData->entities.size();

	std::thread trd1(smthThread1);
	std::thread trd2(smthThread2);
	std::thread trd3(smthThread3);
	std::thread trd4(smthThread4);
	std::thread trd5(smthThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	{
		//将g_rawData->entities的元素按照id从小到大排序
		std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
			return a.id < b.id;
			});

		//将 g_rawData 转成 g_data
		g_data->entities.clear();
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
				entity.sections.push_back(section);
			}
			g_data->entities.push_back(entity);
		}
	}
	//将引入线放回g_data
	if (leadIn.size() > 0)
	{
		for (size_t i = 0; i < leadIn.size(); i++)
		{
			if (leadIn[i].size() > 0)
			{
				g_data->entities[i].sections.insert(g_data->entities[i].sections.begin(), leadIn[i].begin(), leadIn[i].end());
			}
		}
	}

	//将引出线放回g_data
	if (leadOut.size() > 0)
	{
		for (size_t i = 0; i < leadOut.size(); i++)
		{
			if (leadOut[i].size() > 0)
			{
				g_data->entities[i].sections.insert(g_data->entities[i].sections.end(), leadOut[i].begin(), leadOut[i].end());
			}
		}
	}

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

    g_totalTime = clock() - enterTime;

    writeData(L"d:\\curveSmoothing(OUT).cam", g_data->entities);

#ifndef QT_VERSION
    //时间戳
    std::string versionStr = VERSION_STR;
    Buffer buf(versionStr.size());
    for (size_t i = 0; i < versionStr.size(); i++)
    {
        buf.addr[i] = versionStr[i];
    }
    writeBinaryFile(L"C:\\RDTECH\\logC", buf);
    buf.destroy();
#endif // !QT_VERSION

    g_curveSmoothProgress = (uint64_t)g_data;
}

void curveSmoothing(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    g_curveSmoothProgress = 0;
    std::thread trd(curveSmoothingThread);
    trd.detach();
}

uint64_t curveSmoothingProgress()
{
    return g_curveSmoothProgress;
}

uint64_t getCurveSmoothingTime()
{
    return g_totalTime;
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
	else if (iPathType >= 10 && iPathType < 100)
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

void saveFile(const wchar_t* filePath, uint64_t entities)
{
    int m_saveFilePercent = 0;
    FileData* pEntities = (FileData*)entities;
    //writeData(L"d:\\saveFile(IN).cam", pEntities->entities);
    for (auto& entity : pEntities->entities)
    {
        try
        {
            entity = circleToArcs(entity);
        }
        catch (const std::exception& e)
        {
            g_sysErrStr = L"CAM数据异常，生成加工数据失败";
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
            //m_errMsg = TEXT("生成dxf失败");
            //CREATE_THREAD(2, printErrorThread);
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

        //创建Layer
        int numberOfLayers = pEntities->layers.size() + 1;
        dw->tableLayers(numberOfLayers);

        dxf->writeLayer(*dw,
            DL_LayerData("0", 0),
            DL_Attributes(
                std::string(""),      // leave empty
                DL_Codes::white,        // default color
                100,                  // default width
                "CONTINUOUS", 1.0));       // default line style

        std::string layerName;
        for (size_t i = 0; i < /*pEntities->layers.size()*/24; i++)
        {
            layerName = std::string("layer").append(std::to_string(i + 1));
            dxf->writeLayer(*dw,
                DL_LayerData(layerName, 0),
                DL_Attributes(
                    std::string(""),
                    4,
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
            layerName = std::string("layer").append(std::to_string(img.layer));
            for (const auto& section : img.sections)
            {
                if (/*m_stopCreateNc*/false)
                {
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

                if (section.pathType == FILE_OUTPUT::LINE)
                {
                    dxf->writeLine(
                        *dw,
                        DL_LineData(
                            section.start.x,		// start point
                            section.start.y,
                            0.0,
                            section.end.x,		// end point
                            section.end.y,
                            0.0),
                        DL_Attributes(layerName, 256, -1, "BYLAYER", 1.0));
                }
                else if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC ||
                    section.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC)
                {
                    INNER::Section secIn;
                    memcpy(&secIn, &section, sizeof(FILE_OUTPUT::Section));
                    writeArcInfo(secIn);
                    auto angle1 = GetAngle180(secIn.start, secIn.center);
                    auto angle2 = GetAngle180(secIn.end, secIn.center);
                    if (secIn.dAngleStart < secIn.dAngleEnd)
                    {
                        std::swap(angle1, angle2);
                    }
                    dxf->writeArc(
                        *dw,
                        DL_ArcData(
                            secIn.center.x,	//circle center
                            secIn.center.y,
                            0.0,
                            secIn.longRadius,	//radius
                            angle1,					//start angle
                            angle2					//end angle
                        ),
                        DL_Attributes(layerName, 256, -1, "BYLAYER", 1.0));
                }
                else
                {
                    dxf->writePoint(
                        *dw,
                        DL_PointData(
                            section.start.x,
                            section.start.y,
                            0.0),
                        DL_Attributes(layerName, 256, -1, "BYLAYER", 1.0));
                }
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

//uint8_t isShow(uint64_t resX, uint64_t resY, uint8_t pathType, double* points)
//{
//	uint64_t minTol = 3;
//	uint8_t ret = 1;
//	INNER::Entity screenEnt;
//	INNER::Section section;
//	section.pathType = INNER::LINE;
//	section.start = { 0, 0 };
//	section.end = { 0, (double)resY };
//	screenEnt.sections.push_back(section);
//	section.start = { 0, (double)resY };
//	section.end = { (double)resX, (double)resY };
//	screenEnt.sections.push_back(section);
//	section.start = { (double)resX, (double)resY };
//	section.end = { (double)resX, 0 };
//	screenEnt.sections.push_back(section);
//	section.start = { (double)resX, 0 };
//	section.end = { 0, 0 };
//	screenEnt.sections.push_back(section);

//	if (pathType == 0)//直线
//	{
//		section.pathType = INNER::LINE;
//		section.start = { points[0], points[1] };
//		section.end = { points[2], points[3] };
//	}
//	else if (pathType == 1)//顺弧
//	{
//		section.pathType = INNER::CLOCKWISE_ARC;
//		section.start = { points[0], points[1] };
//		section.end = { points[2], points[3] };
//		section.center = { points[4], points[5] };
//	}
//	else if (pathType == 2)//逆弧
//	{
//		section.pathType = INNER::COUNTER_CLOCKWISE_ARC;
//		section.start = { points[0], points[1] };
//		section.end = { points[2], points[3] };
//		section.center = { points[4], points[5] };
//	}
//	else if (pathType == 3)//边框矩形
//	{
//		INNER::Entity frameEnt;
//		section.pathType = INNER::LINE;
//		section.start = { points[0], points[1] };
//		section.end = { points[0], points[3] };
//		frameEnt.sections.push_back(section);
//		section.start = { points[0], points[3] };
//		section.end = { points[2], points[3] };
//		frameEnt.sections.push_back(section);
//		section.start = { points[2], points[3] };
//		section.end = { points[2], points[1] };
//		frameEnt.sections.push_back(section);
//		section.start = { points[2], points[1] };
//		section.end = { points[0], points[1] };
//		frameEnt.sections.push_back(section);
//		if (distance(frameEnt.sections[0]) < minTol && distance(frameEnt.sections[1]) < minTol)
//		{
//			return 2;
//		}
//		std::vector<INNER::Point> intersections;
//		if (!isCross(frameEnt, screenEnt, intersections))
//		{
//			if (frameEnt.sections[0].start.x > resX || frameEnt.sections[0].start.x < 0 ||
//				frameEnt.sections[0].start.y > resY || frameEnt.sections[0].start.y < 0)
//			{
//				ret = 0;
//			}
//		}
//		return ret;
//	}
//	if (distance(section) < minTol)
//	{
//		return 2;
//	}

//	std::vector<INNER::Point> intersections;
//	if (!isCross(section, screenEnt, intersections))
//	{
//		if (section.start.x > resX || section.start.x < 0 || section.start.y > resY || section.start.y < 0)
//		{
//			ret = 0;
//		}
//	}
//	return ret;
//}

uint8_t findCorrectLead(const INNER::Section& leadLine1, const INNER::Section& leadLine2, const INNER::Entity& ent, bool isClosedEnt, uint64_t leadInSecIdx)
{
    uint8_t correctLine = 0;
    if (isClosedEnt)
    {
        uint8_t isInEnt[2]{ 0 };

		std::vector<INNER::Point> crossPoints1;
		std::vector<INNER::Point> crossPoints2;
		auto checkLine1 = leadLine1;
		auto checkLine2 = leadLine2;
		while (true)
		{
			isCross(checkLine1, ent, crossPoints1, 0.01);
			if (crossPoints1.size() > 1)
			{
				checkLine1.start.x = checkLine1.end.x + (checkLine1.start.x - checkLine1.end.x) * 0.5;
				checkLine1.start.y = checkLine1.end.y + (checkLine1.start.y - checkLine1.end.y) * 0.5;
			}
			else
			{
				break;
			}
		}
		while (true)
		{
			isCross(checkLine2, ent, crossPoints2, 0.01);
			if (crossPoints2.size() > 1)
			{
				checkLine2.start.x = checkLine2.end.x + (checkLine2.start.x - checkLine2.end.x) * 0.5;
				checkLine2.start.y = checkLine2.end.y + (checkLine2.start.y - checkLine2.end.y) * 0.5;
			}
			else
			{
				break;
			}
		}
		if (isPointInEnt(checkLine1.start, ent)) isInEnt[0] = 1;
		if (isPointInEnt(checkLine2.start, ent)) isInEnt[1] = 1;
		//如果引线起点一个轮廓外，一个轮廓内，取轮廓外的
		if (isInEnt[0] == 0 && isInEnt[1] == 1)
		{
			correctLine = 0;
		}
		else if (isInEnt[0] == 1 && isInEnt[1] == 0)
		{
			correctLine = 1;
		}
		//如果两个引线起点都在轮廓外
		else if (isInEnt[0] == 0 && isInEnt[1] == 0)
		{
			//求引线起点到引入点构成的线段与轮廓的交点
			std::vector<INNER::Point> crossPoints1;
			std::vector<INNER::Point> crossPoints2;
			uint8_t isLead1Cross = isCross(leadLine1, ent, crossPoints1);
			uint8_t isLead2Cross = isCross(leadLine2, ent, crossPoints2);
			uint64_t crossNum1 = crossPoints1.size();
			uint64_t crossNum2 = crossPoints2.size();
			if (crossNum1 == 1)
			{
				isLead1Cross = false;
			}
			else
			{
				crossNum1 -= 1;
			}
			if (crossNum2 == 1)
			{
				isLead2Cross = false;
			}
			else
			{
				crossNum2 -= 1;
			}

            //如果一个有交点一个没有交点，取没有交点的
            if (isLead1Cross && !isLead2Cross)
            {
                correctLine = 1;
            }
            else if (!isLead1Cross && isLead2Cross)
            {
                correctLine = 0;
            }
            //如果都有交点
            else if (isLead1Cross && isLead2Cross)
            {
                //取交点为偶数的
                if (crossNum1 % 2 == 0)
                {
                    correctLine = 0;
                }
                else
                {
                    correctLine = 1;
                }
            }
            //如果都没有交点
            else
            {
                if (isClosedEnt)//如果是闭合图形
                {
                    //求上一段与引线的拐角，取拐角更大的
                    double angle1 = 0.0;
                    double angle2 = 0.0;
                    INNER::Section secA;
                    auto secB1 = leadLine1;
                    auto secB2 = leadLine2;
                    std::swap(secB1.start, secB1.end);
                    std::swap(secB2.start, secB2.end);
                    if (leadInSecIdx == 0)
                    {
                        secA = ent.sections.back();
                    }
                    else
                    {
                        secA = ent.sections[leadInSecIdx - 1];
                    }
                    angle1 = getCornerAngle(secA, secB1);
                    angle2 = getCornerAngle(secA, secB2);
                    if (angle1 > angle2)
                    {
                        correctLine = 0;
                    }
                    else
                    {
                        correctLine = 1;
                    }
                }
            }
        }
        //如果两个轮廓起点都在轮廓内
        else
        {
            //求引线起点到引入点构成的线段与轮廓的交点
            std::vector<INNER::Point> crossPoints1;
            std::vector<INNER::Point> crossPoints2;
            uint8_t isLead1Cross = isCross(leadLine1, ent, crossPoints1);
            uint8_t isLead2Cross = isCross(leadLine2, ent, crossPoints2);
            uint64_t crossNum1 = crossPoints1.size();
            uint64_t crossNum2 = crossPoints2.size();
            if (crossNum1 == 1)
            {
                isLead1Cross = false;
            }
            else
            {
                crossNum1 -= 1;
            }
            if (crossNum2 == 1)
            {
                isLead2Cross = false;
            }
            else
            {
                crossNum2 -= 1;
            }
            //如果一个有交点一个没有交点，取有交点的
            if (isLead1Cross && !isLead2Cross)
            {
                correctLine = 0;
            }
            else if (!isLead1Cross && isLead2Cross)
            {
                correctLine = 1;
            }
            //如果都有交点
            else if (isLead1Cross && isLead2Cross)
            {
                //取交点为奇数的
                if (crossNum1 % 2 == 0)
                {
                    correctLine = 1;
                }
                else
                {
                    correctLine = 0;
                }
            }
            //如果都没有交点（大概不会有这种情况，跳过）
            else
            {
            }
        }
    }
    //如果是非闭合圆弧，则取引线起点距离圆心远的那个
    else if (ent.sections[leadInSecIdx].pathType == INNER::CLOCKWISE_ARC || ent.sections[leadInSecIdx].pathType == INNER::COUNTER_CLOCKWISE_ARC)
    {
        double dist1 = distance(leadLine1.start, ent.sections[leadInSecIdx].center);
        double dist2 = distance(leadLine2.start, ent.sections[leadInSecIdx].center);
        if (dist1 < dist2)
        {
            correctLine = 1;
        }
        else
        {
            correctLine = 0;
        }
    }
    return correctLine;
}

void addLeadProcess(uint64_t low, uint64_t high);
void adldThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addLeadProcess(low, high);
}
void adldThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addLeadProcess(low, high);
}
void adldThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addLeadProcess(low, high);
}
void adldThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addLeadProcess(low, high);
}
void adldThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addLeadProcess(low, high);
}

std::deque<INNER::Section> getLeadInSecs(INNER::Point& leadInPoint, const INNER::Entity& ent, uint64_t leadInSecIdx, bool isClosedEnt, uint8_t isInner, uint64_t settingIdx)
{
	Line baseLine;
	INNER::Section section;
	LeadSetting& g_leadSetting = g_leadSettings[settingIdx];
	std::deque<INNER::Section> leadInSecs1;
	std::deque<INNER::Section> leadInSecs2;
	std::deque<INNER::Section> leadInSecs;
	INNER::Section leadLine1;
	INNER::Section leadLine2;
	bool innerAdjust = false;

	//引入线处理
PROCESS_LEADIN:
	if (g_leadSetting.leadInType > 0)
	{
		//找出切线 baseLine
		INNER::Point pt[2];
		section = *(ent.sections.begin() + leadInSecIdx);
        int pathType = section.pathType;
        section.pathType = INNER::PathType(pathType % 10);
		if (section.pathType == INNER::LINE)
		{
			double ratio = g_leadSetting.leadInLineLength / distance(section.start, section.end);
			double x1 = leadInPoint.x + (section.end.x - section.start.x) * ratio;
			double y1 = leadInPoint.y + (section.end.y - section.start.y) * ratio;
			double x2 = leadInPoint.x - (section.end.x - section.start.x) * ratio;
			double y2 = leadInPoint.y - (section.end.y - section.start.y) * ratio;
			pt[0] = INNER::Point{ x1, y1 };
			pt[1] = INNER::Point{ x2, y2 };
		}
		else if (section.pathType == INNER::CLOCKWISE_ARC || section.pathType == INNER::COUNTER_CLOCKWISE_ARC)
		{
			Line radiusLine = { section.center, leadInPoint };
			getOutPoint(radiusLine, leadInPoint, g_leadSetting.leadInLineLength, pt);
		}
		baseLine = { pt[0], pt[1] };
		//调整切线 baseLine 方向
		{
			FitLineArc left(FIT_LNE, baseLine.start, leadInPoint);
			FitLineArc right(FIT_LNE, baseLine.end, leadInPoint);
			FitLineArc ref(section.pathType, leadInPoint, section.end, section.center);
			double angle1 = getCornerAngle(left, ref);
			double angle2 = getCornerAngle(right, ref);
			if (angle1 < angle2)
			{
				std::swap(baseLine.start, baseLine.end);
			}
		}
		uint8_t correctLine = 0;
		bool passed = false;
		double lastLoopAngle = -1;
	RECLAIM_LEADIN:
		leadInSecs1.clear();
		leadInSecs2.clear();
		leadInSecs.clear();
		if (g_leadSetting.leadInType <= 2)//引入线类型为直线或圆弧
		{
			double arcLength = g_leadSetting.leadInLineAngle / 360 * (2 * g_leadSetting.leadInLineLength * PI);
			getMidPoint(baseLine.start, baseLine.end, leadInPoint, INNER::CLOCKWISE_ARC, arcLength, pt[0]);
			getMidPoint(baseLine.start, baseLine.end, leadInPoint, INNER::COUNTER_CLOCKWISE_ARC, arcLength, pt[1]);
		}
		else //引入线带圆弧
		{
			//找出两个可能的圆心 pt[0] pt[1]
			getOutPoint(baseLine, leadInPoint, g_leadSetting.leadInArcRadius, pt);
		}
		leadLine1.pathType = INNER::LINE;
		leadLine1.end = leadInPoint;
		leadLine2 = leadLine1;
		leadLine1.start = pt[0];
		leadLine2.start = pt[1];

			//找出轮廓外的引入线起点
			correctLine = findCorrectLead(leadLine1, leadLine2, ent, isClosedEnt, leadInSecIdx);
			//区分内外膜
			if (isInner && isClosedEnt)
			{
				correctLine = 1 - correctLine;
				INNER::Section leadSec;
				leadSec.pathType = INNER::LINE;
				leadSec.end = leadInPoint;
				leadSec.start = leadLine1.start;
				if (correctLine == 1) leadSec.start = leadLine2.start;
				std::vector<INNER::Point> crossPoints;
				isCross(leadSec, ent, crossPoints);
				double ratio = 1;
				while (crossPoints.size() > 1)
				{
					ratio *= 0.8;
					leadSec.start.x = leadSec.end.x + (leadSec.start.x - leadSec.end.x) * ratio;
					leadSec.start.y = leadSec.end.y + (leadSec.start.y - leadSec.end.y) * ratio;
					isCross(leadSec, ent, crossPoints, 0.01);
				}

                if (!isPointInEnt(leadSec.start, ent) && !passed)
                {
                    bool doLoop = true;
                    if (lastLoopAngle < 0)
                    {
                        lastLoopAngle = g_leadSetting.leadInLineAngle;
                    }

                    if (g_leadSetting.leadInLineAngle < 90)
                    {
                        g_leadSetting.leadInLineAngle = 90 + fabs(g_leadSetting.leadInLineAngle - 90);
                    }
                    else
                    {
                        g_leadSetting.leadInLineAngle = 90 - fabs(g_leadSetting.leadInLineAngle - 90);
                    }

                    if (Equal_Float(g_leadSetting.leadInLineAngle, lastLoopAngle))
                    {
                        doLoop = false;
                    }
                    if (doLoop) goto RECLAIM_LEADIN;
                }
                passed = true;
                if (correctLine == 0)
                {
                    leadLine1 = leadSec;
                }
                else
                {
                    leadLine2 = leadSec;
                }
            }
            leadInSecs1.push_back(leadLine1);
            leadInSecs2.push_back(leadLine2);

            if (correctLine == 0)
            {
                leadInSecs = leadInSecs1;
            }
            else
            {
                leadInSecs = leadInSecs2;
            }

		//如果引入线类型为圆弧，则找出与baseLine相切的圆
		if (g_leadSetting.leadInType == 2)
		{
			double radius = distance(leadInSecs[0].start, leadInSecs[0].end) * 0.5 / sin(g_leadSetting.leadInLineAngle * PI / 180);
			getOutPoint(baseLine, leadInPoint, radius, pt);
			double dist1 = distance(pt[0], leadInSecs[0].start);
			double dist2 = distance(pt[1], leadInSecs[0].start);
			INNER::Point center = pt[0];
			if (dist1 > dist2) center = pt[1];
			leadInSecs[0].center = center;
			INNER::Section sec1 = leadInSecs[0];
			INNER::Section sec2 = leadInSecs[0];
			INNER::Section ref;
			ref.pathType = section.pathType;
			ref.start = leadInPoint;
			ref.end = section.end;
			ref.center = section.center;
			sec1.pathType = INNER::CLOCKWISE_ARC;
			sec2.pathType = INNER::COUNTER_CLOCKWISE_ARC;
			double angle1 = getCornerAngle(sec1, ref);
			double angle2 = getCornerAngle(sec2, ref);
			leadInSecs[0] = sec2;
			if (angle1 > angle2) leadInSecs[0] = sec1;

                if (!isInner)
                {
                    std::vector<INNER::Point> crossPoints;
                    isCross(leadInSecs[0], ent, crossPoints, 1e-2);
                    if (crossPoints.size() > 1 || isPointInEnt(leadInSecs[0].start, ent))
                    {
                        g_leadSetting.leadInLineLength *= 0.8;
                        goto PROCESS_LEADIN;
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadInPoint) > 1e-2)
                        {
                            g_leadSetting.leadInLineLength *= 0.8;
                            goto PROCESS_LEADIN;
                        }
                    }
                }
            }
            else if (g_leadSetting.leadInType == 3)
            {
                INNER::Section arcSec1;
                INNER::Section arcSec2;
                INNER::Section arcSec;
                INNER::Section lineSec1;
                INNER::Section lineSec2;
                INNER::Section lineSec;
                //找圆弧起点
                INNER::Point endPoint;
                INNER::Point center = leadInSecs[0].start;
                endPoint.x = leadInPoint.x + (center.x - leadInPoint.x) * 2;
                endPoint.y = leadInPoint.y + (center.y - leadInPoint.y) * 2;
                double arcLength = g_leadSetting.leadInLineAngle / 360 * 2 * g_leadSetting.leadInArcRadius * PI;
                INNER::Point arcStart1;
                INNER::Point arcStart2;
                INNER::Point arcStart;
                getMidPoint(leadInPoint, endPoint, center, INNER::CLOCKWISE_ARC, arcLength, arcStart1);
                getMidPoint(leadInPoint, endPoint, center, INNER::COUNTER_CLOCKWISE_ARC, arcLength, arcStart2);
                INNER::Section sec1;
                INNER::Section sec2;
                INNER::Section ref;
                ref.pathType = section.pathType;
                ref.start = leadInPoint;
                ref.end = section.end;
                ref.center = section.center;
                sec1.pathType = INNER::LINE;
                sec1.end = leadInPoint;
                sec2 = sec1;
                sec1.start = arcStart1;
                sec2.start = arcStart2;
                double angle1 = getCornerAngle(sec1, ref);
                double angle2 = getCornerAngle(sec2, ref);
                arcStart = arcStart2;
                if (angle1 > angle2) arcStart = arcStart1;

                arcSec1.start = arcStart;
                arcSec1.end = leadInPoint;
                arcSec1.center = center;
                arcSec1.pathType = INNER::CLOCKWISE_ARC;

                arcSec2 = arcSec1;
                arcSec2.pathType = INNER::COUNTER_CLOCKWISE_ARC;

                //找圆弧方向
                angle1 = getCornerAngle(arcSec1, ref);
                angle2 = getCornerAngle(arcSec2, ref);
                arcSec = arcSec2;
                if (angle1 > angle2) arcSec = arcSec1;

                //求直线
                Line radiusRef = { center, arcStart };
                getOutPoint(radiusRef, arcStart, g_leadSetting.leadInLineLength, pt);
                lineSec1.pathType = INNER::LINE;
                lineSec1.end = arcStart;
                lineSec2 = lineSec1;
                lineSec1.start = pt[0];
                lineSec2.start = pt[1];
                angle1 = getCornerAngle(lineSec1, arcSec);
                angle2 = getCornerAngle(lineSec2, arcSec);
                lineSec = lineSec2;
                if (angle1 > angle2) lineSec = lineSec1;

                //如果是内膜，看引线长度是否合法
                if (isInner)
                {
                    std::vector<INNER::Point> crossPoints;
                    INNER::Entity leadEnt;
                    leadEnt.sections.push_back(lineSec);
                    leadEnt.sections.push_back(arcSec);
                    isCross(leadEnt, ent, crossPoints);
                    bool haveIntersect = false;
                    if (crossPoints.size() > 1)
                    {
                        haveIntersect = true;
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadInPoint) > 1e-3)
                        {
                            haveIntersect = true;
                        }
                    }
                    if (!isPointInEnt(lineSec.start, ent) || haveIntersect)
                    {
                        double minVal = g_leadSetting.leadInLineLength;
                        if (minVal > g_leadSetting.leadInArcRadius)
                        {
                            minVal = g_leadSetting.leadInArcRadius;
                        }
                        minVal *= 0.8;
                        g_leadSetting.leadInLineLength = minVal;
                        g_leadSetting.leadInArcRadius = minVal;
                        if (g_leadSetting.leadInLineLength < 0.1 && g_leadSetting.leadInArcRadius < 0.1)
                        {
                            g_leadSetting.leadInType = 1;
                            g_leadSetting.leadInLineLength = 100;
                            goto PROCESS_LEADIN;
                        }
                        goto RECLAIM_LEADIN;
                    }
                }
                else
                {
                    std::vector<INNER::Point> crossPoints;
                    INNER::Entity leadEnt;
                    leadEnt.sections.push_back(lineSec);
                    leadEnt.sections.push_back(arcSec);
                    isCross(leadEnt, ent, crossPoints);
                    bool haveIntersect = false;
                    if (crossPoints.size() > 1)
                    {
                        auto dist = distance(crossPoints[0], crossPoints[1]);
                        if (distance(crossPoints[0], crossPoints[1]) < 5e-2)
                        {
                            auto dist1 = distance(crossPoints[0], leadInPoint);
                            auto dist2 = distance(crossPoints[1], leadInPoint);
                            if (dist1 < dist2)
                            {
                                crossPoints.erase(crossPoints.begin() + 1);
                            }
                            else
                            {
                                crossPoints.erase(crossPoints.begin());
                            }
                        }
                        else
                        {
                            haveIntersect = true;
                        }
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadInPoint) > 1e-3)
                        {
                            haveIntersect = true;
                        }
                    }
                    if (isPointInEnt(lineSec.start, ent) || haveIntersect)
                    {
                        double minVal = g_leadSetting.leadInLineLength;
                        if (minVal > g_leadSetting.leadInArcRadius)
                        {
                            minVal = g_leadSetting.leadInArcRadius;
                        }
                        minVal *= 0.8;
                        if (minVal > 0.1)
                        {
                            g_leadSetting.leadInLineLength = minVal;
                            g_leadSetting.leadInArcRadius = minVal;
                            goto RECLAIM_LEADIN;
                        }
                    }
                }

			//取得直线 + 圆弧的引线
			leadInSecs.clear();
			leadInSecs.push_back(lineSec);
			leadInSecs.push_back(arcSec);
		}

		//如果阳切的图形最后引线还加在轮廓内
		if (!isInner && !innerAdjust)
		{
			innerAdjust = true;
			bool haveCross = false;
			std::vector<INNER::Point> pts;
			for (size_t i = 0; i < leadInSecs.size(); i++)
			{
				if (haveCross) break;
				if (isCross(leadInSecs[i], ent, pts))
				{
					for (const auto& pt : pts)
					{
						if (distance(pt, leadInPoint) > 1e-5)
						{
							haveCross = true;
							break;
						}
					}
				}
			}
			if (haveCross || isPointInEnt(leadInSecs.front().start, ent))
			{
				//如果引线终点恰好在引线段的起点
				if (distance(leadInSecs.back().end, section.start) < 1e-5)
				{
					auto prevSecIdx = leadInSecIdx - 1;
					if (prevSecIdx == -1) prevSecIdx = ent.sections.size() - 1;
					auto prevSec = *(ent.sections.begin() + prevSecIdx);
					auto angle = getCornerAngle(prevSec, section);
					angle *= 0.5;
					g_leadSetting.leadInLineAngle = 180 - angle;
					goto PROCESS_LEADIN;
				}
			}
		}
	}
	return leadInSecs;
}
std::deque<INNER::Section> getLeadOutSecs(INNER::Point& leadOutPoint, const INNER::Entity& ent, uint64_t leadOutSecIdx, bool isClosedEnt, uint8_t isInner, uint64_t settingIdx)
{
	Line baseLine;
	INNER::Section section;
	LeadSetting& g_leadSetting = g_leadSettings[settingIdx];
	std::deque<INNER::Section> leadOutSecs1;
	std::deque<INNER::Section> leadOutSecs2;
	std::deque<INNER::Section> leadOutSecs;
	INNER::Section leadLine1;
	INNER::Section leadLine2;
	bool innerAdjust = false;
	//引出线处理
PROCESS_LEADOUT:
	if (g_leadSetting.leadOutType > 0)
	{
		leadOutSecIdx = ent.sections.size() - 1;
		//找出切线 baseLine
		INNER::Point pt[2];
        section = *(ent.sections.begin() + leadOutSecIdx);
        int pathType = section.pathType;
        section.pathType = INNER::PathType(pathType % 10);
		if (section.pathType == INNER::LINE)
		{
			double ratio = g_leadSetting.leadOutLineLength / distance(section.start, section.end);
			double x1 = leadOutPoint.x + (section.end.x - section.start.x) * ratio;
			double y1 = leadOutPoint.y + (section.end.y - section.start.y) * ratio;
			double x2 = leadOutPoint.x - (section.end.x - section.start.x) * ratio;
			double y2 = leadOutPoint.y - (section.end.y - section.start.y) * ratio;
			pt[0] = INNER::Point{ x1, y1 };
			pt[1] = INNER::Point{ x2, y2 };
		}
		else if (section.pathType == INNER::CLOCKWISE_ARC || section.pathType == INNER::COUNTER_CLOCKWISE_ARC)
		{
			Line radiusLine = { section.center, leadOutPoint };
			getOutPoint(radiusLine, leadOutPoint, g_leadSetting.leadOutLineLength, pt);
		}
		baseLine = { pt[0], pt[1] };
		//调整切线 baseLine 方向
		{
			FitLineArc left(FIT_LNE, leadOutPoint, baseLine.start);
			FitLineArc right(FIT_LNE, leadOutPoint, baseLine.end);
			FitLineArc ref(section.pathType, section.start, leadOutPoint, section.center);
			double angle1 = getCornerAngle(ref, left);
			double angle2 = getCornerAngle(ref, right);
			if (angle1 > angle2)
			{
				std::swap(baseLine.start, baseLine.end);
			}
		}
		uint8_t correctLine = 0;
		bool passed = false;
		double lastLoopAngle = -1;
	RECLAIM_LEADOUT:
		leadOutSecs1.clear();
		leadOutSecs2.clear();
		leadOutSecs.clear();
		if (g_leadSetting.leadOutType <= 2)//引出线类型为直线或圆弧
		{
			//找出两个可能的引出线终点
			double arcLength = (180 - g_leadSetting.leadOutLineAngle) / 360 * (2 * g_leadSetting.leadOutLineLength * PI);
			getMidPoint(baseLine.start, baseLine.end, leadOutPoint, INNER::CLOCKWISE_ARC, arcLength, pt[0]);
			getMidPoint(baseLine.start, baseLine.end, leadOutPoint, INNER::COUNTER_CLOCKWISE_ARC, arcLength, pt[1]);
		}
		else //引出线带圆弧
		{
			//找出两个可能的圆心 pt[0] pt[1]
			getOutPoint(baseLine, leadOutPoint, g_leadSetting.leadOutArcRadius, pt);
		}
		leadLine1.pathType = INNER::LINE;
		leadLine1.end = leadOutPoint;
		leadLine2 = leadLine1;
		leadLine1.start = pt[0];
		leadLine2.start = pt[1];

			//找出轮廓外的引出线起点
			correctLine = findCorrectLead(leadLine1, leadLine2, ent, isClosedEnt, leadOutSecIdx);
			//区分内外膜
			if (isInner && isClosedEnt)
			{
				correctLine = 1 - correctLine;
				INNER::Section leadSec;
				leadSec.pathType = INNER::LINE;
				leadSec.end = leadOutPoint;
				leadSec.start = leadLine1.start;
				if (correctLine == 1) leadSec.start = leadLine2.start;
				std::vector<INNER::Point> crossPoints;
				isCross(leadSec, ent, crossPoints);
				double ratio = 1;
				while (crossPoints.size() > 1)
				{
					ratio *= 0.8;
					leadSec.start.x = leadSec.end.x + (leadSec.start.x - leadSec.end.x) * ratio;
					leadSec.start.y = leadSec.end.y + (leadSec.start.y - leadSec.end.y) * ratio;
					isCross(leadSec, ent, crossPoints, 0.01);
				}

                if (!isPointInEnt(leadSec.start, ent) && !passed)
                {
                    bool doLoop = true;
                    if (lastLoopAngle < 0)
                    {
                        lastLoopAngle = g_leadSetting.leadOutLineAngle;
                    }

                    if (g_leadSetting.leadOutLineAngle < 90)
                    {
                        g_leadSetting.leadOutLineAngle = 90 + fabs(g_leadSetting.leadOutLineAngle - 90);
                    }
                    else
                    {
                        g_leadSetting.leadOutLineAngle = 90 - fabs(g_leadSetting.leadOutLineAngle - 90);
                    }

                    if (Equal_Float(g_leadSetting.leadOutLineAngle, lastLoopAngle))
                    {
                        doLoop = false;
                    }
                    if (doLoop) goto RECLAIM_LEADOUT;
                }
                passed = true;
                if (correctLine == 0)
                {
                    leadLine1 = leadSec;
                }
                else
                {
                    leadLine2 = leadSec;
                }
            }

            leadOutSecs1.push_back(leadLine1);
            leadOutSecs2.push_back(leadLine2);

            if (correctLine == 0)
            {
                leadOutSecs = leadOutSecs1;
            }
            else
            {
                leadOutSecs = leadOutSecs2;
            }
            std::swap(leadOutSecs[0].start, leadOutSecs[0].end);

            //如果引出线类型为圆弧，则找出与baseLine相切的圆
            if (g_leadSetting.leadOutType == 2)
            {
                double radius = distance(leadOutSecs[0].start, leadOutSecs[0].end) * 0.5 / sin(g_leadSetting.leadOutLineAngle * PI / 180);
                getOutPoint(baseLine, leadOutPoint, radius, pt);
                double dist1 = distance(pt[0], leadOutSecs[0].end);
                double dist2 = distance(pt[1], leadOutSecs[0].end);
                INNER::Point center = pt[0];
                if (dist1 > dist2) center = pt[1];
                leadOutSecs[0].center = center;
                INNER::Section sec1 = leadOutSecs[0];
                INNER::Section sec2 = leadOutSecs[0];
                INNER::Section ref;
                ref.pathType = section.pathType;
                ref.start = section.start;
                ref.end = leadOutPoint;
                ref.center = section.center;
                sec1.pathType = INNER::CLOCKWISE_ARC;
                sec2.pathType = INNER::COUNTER_CLOCKWISE_ARC;
                double angle1 = getCornerAngle(ref, sec1);
                double angle2 = getCornerAngle(ref, sec2);
                leadOutSecs[0] = sec2;
                if (angle1 > angle2) leadOutSecs[0] = sec1;

                if (!isInner)
                {
                    std::vector<INNER::Point> crossPoints;
                    isCross(leadOutSecs[0], ent, crossPoints, 1e-2);
                    if (crossPoints.size() > 1 || isPointInEnt(leadOutSecs[0].end, ent))
                    {
                        g_leadSetting.leadOutLineLength *= 0.8;
                        goto PROCESS_LEADOUT;
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadOutPoint) > 1e-2)
                        {
                            g_leadSetting.leadOutLineLength *= 0.8;
                            goto PROCESS_LEADOUT;
                        }
                    }
                }
            }
            else if (g_leadSetting.leadOutType == 3)
            {
                INNER::Section arcSec1;
                INNER::Section arcSec2;
                INNER::Section arcSec;
                INNER::Section lineSec1;
                INNER::Section lineSec2;
                INNER::Section lineSec;
                //找圆弧起点
                INNER::Point endPoint;
                INNER::Point center = leadOutSecs[0].end;
                endPoint.x = leadOutPoint.x + (center.x - leadOutPoint.x) * 2;
                endPoint.y = leadOutPoint.y + (center.y - leadOutPoint.y) * 2;
                double arcLength = g_leadSetting.leadOutLineAngle / 360 * 2 * g_leadSetting.leadOutArcRadius * PI;
                INNER::Point arcStart1;
                INNER::Point arcStart2;
                INNER::Point arcStart;
                getMidPoint(leadOutPoint, endPoint, center, INNER::CLOCKWISE_ARC, arcLength, arcStart1);
                getMidPoint(leadOutPoint, endPoint, center, INNER::COUNTER_CLOCKWISE_ARC, arcLength, arcStart2);
                INNER::Section sec1;
                INNER::Section sec2;
                INNER::Section ref;
                ref.pathType = section.pathType;
                ref.start = section.start;
                ref.end = leadOutPoint;
                ref.center = section.center;
                sec1.pathType = INNER::LINE;
                sec1.start = leadOutPoint;
                sec2 = sec1;
                sec1.end = arcStart1;
                sec2.end = arcStart2;
                double angle1 = getCornerAngle(ref, sec1);
                double angle2 = getCornerAngle(ref, sec2);
                arcStart = arcStart2;
                if (angle1 > angle2) arcStart = arcStart1;//待定

                arcSec1.start = leadOutPoint;
                arcSec1.end = arcStart;
                arcSec1.center = center;
                arcSec1.pathType = INNER::CLOCKWISE_ARC;

                arcSec2 = arcSec1;
                arcSec2.pathType = INNER::COUNTER_CLOCKWISE_ARC;

                //找圆弧方向
                angle1 = getCornerAngle(ref, arcSec1);
                angle2 = getCornerAngle(ref, arcSec2);
                arcSec = arcSec2;
                if (angle1 > angle2) arcSec = arcSec1;//待定

                //求直线
                Line radiusRef = { center, arcStart };
                getOutPoint(radiusRef, arcStart, g_leadSetting.leadOutLineLength, pt);
                lineSec1.pathType = INNER::LINE;
                lineSec1.start = arcStart;
                lineSec2 = lineSec1;
                lineSec1.end = pt[0];
                lineSec2.end = pt[1];
                angle1 = getCornerAngle(arcSec, lineSec1);
                angle2 = getCornerAngle(arcSec, lineSec2);
                lineSec = lineSec2;
                if (angle1 > angle2) lineSec = lineSec1;//待定

                //如果是内膜，看引线长度是否合法
                if (isInner)
                {
                    std::vector<INNER::Point> crossPoints;
                    INNER::Entity leadEnt;
                    leadEnt.sections.push_back(arcSec);
                    leadEnt.sections.push_back(lineSec);
                    isCross(leadEnt, ent, crossPoints);
                    bool haveIntersect = false;
                    if (crossPoints.size() > 1)
                    {
                        haveIntersect = true;
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadOutPoint) > 1e-3)
                        {
                            haveIntersect = true;
                        }
                    }
                    if (!isPointInEnt(lineSec.end, ent) || haveIntersect)
                    {
                        double minVal = g_leadSetting.leadOutLineLength;
                        if (minVal > g_leadSetting.leadOutArcRadius)
                        {
                            minVal = g_leadSetting.leadOutArcRadius;
                        }
                        minVal *= 0.8;
                        g_leadSetting.leadOutLineLength = minVal;
                        g_leadSetting.leadOutArcRadius = minVal;
                        if (g_leadSetting.leadOutLineLength < 0.1 && g_leadSetting.leadOutArcRadius < 0.1)
                        {
                            g_leadSetting.leadOutType = 1;
                            g_leadSetting.leadOutLineLength = 100;
                            goto PROCESS_LEADOUT;
                        }
                        goto RECLAIM_LEADOUT;
                    }
                }
                else
                {
                    std::vector<INNER::Point> crossPoints;
                    INNER::Entity leadEnt;
                    leadEnt.sections.push_back(arcSec);
                    leadEnt.sections.push_back(lineSec);
                    isCross(leadEnt, ent, crossPoints);
                    bool haveIntersect = false;
                    if (crossPoints.size() > 1)
                    {
                        auto dist = distance(crossPoints[0], crossPoints[1]);
                        if (distance(crossPoints[0], crossPoints[1]) < 5e-2)
                        {
                            auto dist1 = distance(crossPoints[0], leadOutPoint);
                            auto dist2 = distance(crossPoints[1], leadOutPoint);
                            if (dist1 < dist2)
                            {
                                crossPoints.erase(crossPoints.begin() + 1);
                            }
                            else
                            {
                                crossPoints.erase(crossPoints.begin());
                            }
                        }
                        else
                        {
                            haveIntersect = true;
                        }
                    }
                    else if (crossPoints.size() > 0)
                    {
                        if (distance(crossPoints[0], leadOutPoint) > 1e-3)
                        {
                            haveIntersect = true;
                        }
                    }
                    if (isPointInEnt(lineSec.end, ent) || haveIntersect)
                    {
                        double minVal = g_leadSetting.leadOutLineLength;
                        if (minVal > g_leadSetting.leadOutArcRadius)
                        {
                            minVal = g_leadSetting.leadOutArcRadius;
                        }
                        minVal *= 0.8;
                        if (minVal > 0.1)
                        {
                            g_leadSetting.leadOutLineLength = minVal;
                            g_leadSetting.leadOutArcRadius = minVal;
                            goto RECLAIM_LEADOUT;
                        }
                    }
                }

			//取得直线 + 圆弧的引线
			leadOutSecs.clear();
			leadOutSecs.push_back(arcSec);
			leadOutSecs.push_back(lineSec);
		}

		//如果阳切的图形最后引线还加在轮廓内
		if (!isInner && !innerAdjust)
		{
			innerAdjust = true;
			bool haveCross = false;
			std::vector<INNER::Point> pts;
			for (size_t i = 0; i < leadOutSecs.size(); i++)
			{
				if (haveCross) break;
				if (isCross(leadOutSecs[i], ent, pts))
				{
					for (const auto& pt : pts)
					{
						if (distance(pt, leadOutPoint) > 1e-5)
						{
							haveCross = true;
							break;
						}
					}
				}
			}
			if (haveCross || isPointInEnt(leadOutSecs[0].end, ent))
			{
				//如果引线起点恰好在引线段的终点
				if (distance(leadOutSecs.front().start, section.end) < 1e-5)
				{
					auto nextSecIdx = leadOutSecIdx + 1;
					if (nextSecIdx == ent.sections.size()) nextSecIdx = 0;
					auto nextSec = *(ent.sections.begin() + nextSecIdx);
					auto angle = getCornerAngle(section, nextSec);
					angle *= 0.5;
					g_leadSetting.leadOutLineAngle = 180 - angle;
					goto PROCESS_LEADOUT;
				}
			}
		}
	}
	return leadOutSecs;
}
//引线算法入口
void addLeadProcess(uint64_t low, uint64_t high)
{
	INNER::Section section;
	uint64_t settingIdx = low;
	//引入线的终点(原图形引入点)
	INNER::Point leadInPoint;
	uint64_t leadInSecIdx = 0;
	double entTolLength = 0.0;
	double reqLength = 0.0;
	double curSecLength = 0.0;
	Line baseLine;
	//引入线线段集
	std::deque<INNER::Section> leadInSecs1;
	std::deque<INNER::Section> leadInSecs2;
	std::deque<INNER::Section> leadInSecs;
	INNER::Section leadLine1;
	INNER::Section leadLine2;
	bool isClosedEnt = false;
	bool isEdgesEnt = false;

	//引出点（轮廓终点）
	INNER::Point leadOutPoint;
	//引出段（轮廓最后一段）
	uint64_t leadOutSecIdx = 0;
	//引出线线段集
	std::deque<INNER::Section> leadOutSecs1;
	std::deque<INNER::Section> leadOutSecs2;
	std::deque<INNER::Section> leadOutSecs;

	//内外膜
	uint8_t isInner = 0;
	uint8_t isMatrix = 0;
	bool isOvercut = false;
	for (size_t entIdx = low; entIdx <= high; ++entIdx)
	{
		g_addLeadPgLock.lock();
		g_curAddLeadPg += 1;
		g_addLeadProgress = (uint64_t)(g_curAddLeadPg / g_tolAddLeadPg * 100);
		g_addLeadPgLock.unlock();
		INNER::Entity& ent = g_rawData->entities[entIdx];
		LeadSetting& g_leadSetting = g_leadSettings[settingIdx];
		settingIdx += 1;

		//参数检查
		if (g_leadSetting.leadInPos > 103) g_leadSetting.leadInPos = 103;
		if (g_leadSetting.leadInType > 3) g_leadSetting.leadInType = 3;
		if (g_leadSetting.leadInLineLength < 0.1) g_leadSetting.leadInLineLength = 0.1;
		if (g_leadSetting.leadInLineAngle < 1) g_leadSetting.leadInLineAngle = 1;
		if (g_leadSetting.leadInLineAngle > 179) g_leadSetting.leadInLineAngle = 179;
		if (g_leadSetting.leadInArcRadius < 0.1) g_leadSetting.leadInArcRadius = 0.1;

		if (g_leadSetting.leadOutType > 3) g_leadSetting.leadOutType = 3;
		if (g_leadSetting.leadOutLineLength < 0.1) g_leadSetting.leadOutLineLength = 0.1;
		if (g_leadSetting.leadOutLineAngle < 1) g_leadSetting.leadOutLineAngle = 1;
		if (g_leadSetting.leadOutLineAngle > 179) g_leadSetting.leadOutLineAngle = 179;
		if (g_leadSetting.leadOutArcRadius < 0.1) g_leadSetting.leadOutArcRadius = 0.1;

		leadInSecs.clear();
		//判断是否是封闭图形
		isClosedEnt = false;
		isOvercut = false;
		if (ent.sections.size() == 0) continue;
		if (ent.sections.size() > 1)
		{
			if (ent.sections[0].start == ent.sections.back().end)
			{
				isClosedEnt = true;
			}
			else
			{
				auto idx = isPointOnEntity(ent.sections.back().end, ent, 1e-3);
				if (idx != SIZE_MAX && idx != ent.sections.size() - 1)
				{
					isOvercut = true;
				}
			}
		}
		//判断是否是全直线图形
		isEdgesEnt = true;
		for (const auto& sec : ent.sections)
		{
			if (sec.getPathType() != INNER::LINE)
			{
				isEdgesEnt = false;
				break;
			}
		}
		leadInPoint = ent.sections[0].start;
		leadInSecIdx = 0;
		leadOutPoint = ent.sections.back().end;
		leadOutSecIdx = ent.sections.size() - 1;
		//区分内外膜
		isInner = 0;
		if (ent.color < -1)
		{
			ent.color += 2;
		}
		if (ent.color != -1 && ent.color % 2 == 0)
		{
			isInner = 1;
		}
		if (g_leadSetting.activatedType == 1)//仅作用于外膜图形
		{
			if (isInner) continue;
		}
		else if (g_leadSetting.activatedType == 2)//仅作用于内膜图形
		{
			if (!isInner) continue;
		}
		//找引入点和引入线段编号
		if (isClosedEnt)
		{
			//按照图形总长设定统一的位置
			//if (g_leadSetting.leadInPos == 0) g_leadSetting.leadInPos = 101;
			if (g_leadSetting.leadInPos == 103) g_leadSetting.leadInPos = 0;
			//如果是全直线图形并且是从顶点引入的，则引入角和引出角强制为0度
			if (g_leadSetting.leadInPos == 101 && isEdgesEnt)
			{
				g_leadSetting.leadInLineAngle = 0.1;
				//g_leadSetting.leadOutLineAngle = 0.1;
			}
			if (g_leadSetting.leadInPos <= 100)
			{
				entTolLength = 0.0;
				leadInSecIdx = 0;
				for (const auto& sec : ent.sections)
				{
					if (sec.getPathType() == INNER::LINE)
					{
						entTolLength += distance(sec.start, sec.end);
					}
					else if (sec.getPathType() == INNER::CLOCKWISE_ARC || sec.getPathType() == INNER::COUNTER_CLOCKWISE_ARC)
					{
						entTolLength += calculateArcLength(sec.center, sec.start, sec.end, sec.getPathType());
					}
				}
				reqLength = entTolLength * g_leadSetting.leadInPos * 0.01;
				while (true)
				{
					section = *(ent.sections.begin() + leadInSecIdx);
					if (section.getPathType() == INNER::LINE)
					{
						curSecLength = distance(section.start, section.end);
					}
					else if (section.getPathType() == INNER::CLOCKWISE_ARC || section.getPathType() == INNER::COUNTER_CLOCKWISE_ARC)
					{
						curSecLength = calculateArcLength(section.center, section.start, section.end, section.getPathType());
					}
					if (reqLength - curSecLength > 1e-6)
					{
						reqLength -= curSecLength;
					}
					else
					{
						getMidPoint(section.start, section.end, section.center, section.getPathType(), reqLength, leadInPoint);
						break;
					}
					leadInSecIdx += 1;
					if (leadInSecIdx == ent.sections.size())
					{
						break;
					}
				}
				if (distance(leadInPoint, section.start) < 1e-3 || distance(leadInPoint, section.end) < 1e-3)
				{
					//如果引入点所在线段且轮廓尾段都是直线
					if (section.getPathType() == INNER::LINE && ent.sections.back().getPathType() == INNER::LINE)
					{
						//获得引入点斜率
						double slopeStart = lineSlope(section.start, section.end);
						//获得轮廓尾段斜率
						double slopeEnd = lineSlope(ent.sections.back().start, ent.sections.back().end);
						//如果引入点斜率和轮廓尾段斜率不相同，则引入点是在顶点上
						if (fabs(slopeStart - slopeEnd) > 1e-3)
						{
							isMatrix = true;
							if (!isInner) g_leadSetting.leadInLineAngle = 0.1;
						}
					}
				}
			}
			//优先从顶点进入
			if (g_leadSetting.leadInPos == 101/* || isMatrix*/)
			{
				g_leadSetting.leadInPos = 101;
				//找合适的顶点
				if (!isClosedEnt)
				{
					leadInPoint = ent.sections[0].start;
					leadInSecIdx = 0;
				}
				else
				{
					INNER::Section left;
					INNER::Section right;
					INNER::Point pt1;
					INNER::Point pt2;
					INNER::Point checkPoint;
					double leftLength = 0;
					double rightLength = 0;
					double length = 0;
					uint64_t leftIdx = ent.sections.size() - 2;
					uint64_t rightIdx = -1;
					double cornerAngle = 0.0;
					while (true)
					{
						leftIdx += 1;
						rightIdx += 1;
						if (rightIdx >= ent.sections.size())
						{
							rightIdx -= 1;
							break;
						}
						if (leftIdx >= ent.sections.size()) leftIdx = 0;
						left = ent.sections[leftIdx];
						right = ent.sections[rightIdx];
						cornerAngle = getCornerAngle(left, right);
						if (fabs(cornerAngle - 180) < 1e-3 || cornerAngle < 60)
						{
							continue;
						}
						leftLength = distance(left);
						rightLength = distance(right);
						length = leftLength;
						if (leftLength > rightLength) length = rightLength;
						length *= 0.1;
						getMidPoint(left.start, left.end, left.center, left.getPathType(), leftLength - length, pt1);
						getMidPoint(right.start, right.end, right.center, right.getPathType(), length, pt2);
						checkPoint.x = pt1.x + (pt2.x - pt1.x) * 0.5;
						checkPoint.y = pt1.y + (pt2.y - pt1.y) * 0.5;
						if (isPointInEnt(checkPoint, ent))
						{
							break;
						}
					}
					leadInPoint = ent.sections[rightIdx].start;
					leadInSecIdx = rightIdx;
					if (isInner)
					{
						g_leadSetting.leadInLineAngle = 180 - cornerAngle * 0.5;
						g_leadSetting.leadOutLineAngle = 180 - cornerAngle * 0.5;
						if (left.getPathType() == INNER::LINE && right.getPathType() == INNER::LINE)
						{
							if (g_leadSetting.leadInType > 0) g_leadSetting.leadInType = 1;
							if (g_leadSetting.leadOutType > 0) g_leadSetting.leadOutType = 1;
						}
					}
				}

				isMatrix = true;
			}
			//优先从长边进入
			else if (g_leadSetting.leadInPos == 102)
			{
				std::pair<double, uint64_t> lengthData;
				std::vector<std::pair<double, uint64_t>> secsLengthData;
				leadInSecIdx = 0;
				for (const auto& sec : ent.sections)
				{
					if (sec.getPathType() == INNER::LINE)
					{
						curSecLength = distance(sec.start, sec.end);
					}
					else if (sec.getPathType() == INNER::CLOCKWISE_ARC || sec.getPathType() == INNER::COUNTER_CLOCKWISE_ARC)
					{
						curSecLength = calculateArcLength(sec.center, sec.start, sec.end, sec.getPathType());
					}
					lengthData.first = curSecLength;
					lengthData.second = leadInSecIdx;
					secsLengthData.push_back(lengthData);
					leadInSecIdx += 1;
				}
				if (!secsLengthData.empty())
				{
					//从小到大排序
					std::sort(secsLengthData.begin(), secsLengthData.end(), acend<std::pair<double, uint64_t>, double>());
					leadInSecIdx = secsLengthData.back().second;
					section = ent.sections[leadInSecIdx];
					getMidPoint(section.start, section.end, section.center, section.getPathType(), secsLengthData.back().first * 0.5, leadInPoint);
				}

			}

			//引出线赋值
			leadOutPoint = leadInPoint;
			leadOutSecIdx = leadInSecIdx;
			//如果引入点在线段的终点，则自动匹配到下一线段
			if (distance(leadInPoint, (ent.sections.begin() + leadInSecIdx)->end) < 1e-3)
			{
				leadInSecIdx += 1;
				if (leadInSecIdx == ent.sections.size())
				{
					leadInSecIdx = 0;
				}
				leadInPoint = (ent.sections.begin() + leadInSecIdx)->start;
			}
		}
		else if (g_leadSetting.activatedOnClosedCurve && !isOvercut)//非闭合图形
		{
			continue;
		}

		std::deque<INNER::Section> newSecs;
		INNER::Section secHeadPart;
		INNER::Section secTailPart;
		if (isClosedEnt)
		{
			section = *(ent.sections.begin() + leadInSecIdx);
			if (distance(leadInPoint, section.start) < 1e-3)
			{
				secHeadPart = section;
			}
			else if (distance(leadInPoint, section.end) < 1e-3)
			{
				secTailPart = section;
			}
			else
			{
				secHeadPart.start = leadInPoint;
				secHeadPart.end = section.end;
				secHeadPart.center = section.center;
				secHeadPart.pathType = section.pathType;
				secTailPart.start = section.start;
				secTailPart.end = leadInPoint;
				secTailPart.center = section.center;
				secTailPart.pathType = section.pathType;
			}
			if (leadInSecIdx == ent.sections.size() - 1)
			{
				if (secHeadPart.start.x != DBL_MAX) newSecs.push_back(secHeadPart);
				newSecs.insert(newSecs.end(), ent.sections.begin(), ent.sections.begin() + leadInSecIdx);
				if (secTailPart.start.x != DBL_MAX) newSecs.push_back(secTailPart);
			}
			else
			{
				if (secHeadPart.start.x != DBL_MAX) newSecs.push_back(secHeadPart);
				newSecs.insert(newSecs.end(), ent.sections.begin() + leadInSecIdx + 1, ent.sections.end());
				newSecs.insert(newSecs.end(), ent.sections.begin(), ent.sections.begin() + leadInSecIdx);
				if (secTailPart.start.x != DBL_MAX) newSecs.push_back(secTailPart);
			}
		}
		else
		{
			newSecs = ent.sections;
		}

		//如果首尾是90度角
		if (isClosedEnt)
		{
			if (isInner)
			{
				if (newSecs.back().getPathType() == INNER::LINE && newSecs[0].getPathType() == INNER::LINE)
				{
					double headTailAngle = getCornerAngle(newSecs.back(), newSecs[0]);
					//如果在顶点上，强制变成直线引线
					if (isMatrix && fabs(headTailAngle - 180) > 1e-2)
					{
						if (g_leadSetting.leadInType > 0) g_leadSetting.leadInType = 1;
						if (g_leadSetting.leadOutType > 0) g_leadSetting.leadOutType = 1;
					}
					if (fabs(headTailAngle - 90) < 1e-2)
					{
						if (g_leadSetting.leadInType > 0 && fabs(g_leadSetting.leadInLineAngle - 90) < 1e-2)
						{
							g_leadSetting.leadInLineAngle = 45;
						}
						if (g_leadSetting.leadOutType > 0 && fabs(g_leadSetting.leadOutLineAngle - 90) < 1e-2)
						{
							g_leadSetting.leadOutLineAngle = 45;
						}
					}
				}
			}
		}

		//引入线添加
		leadInSecs = getLeadInSecs(leadInPoint, ent, leadInSecIdx, isClosedEnt, isInner, settingIdx - 1);

		//刷新图元
		if (g_leadSetting.leadInType > 0 || g_leadSetting.leadOutType > 0)
		{
			if (isClosedEnt || !leadInSecs.empty())
			{
				ent.sections = newSecs;
			}
		}

		//引出线添加
		leadOutSecs = getLeadOutSecs(leadOutPoint, ent, leadOutSecIdx, isClosedEnt, isInner, settingIdx - 1);

		if (!leadOutSecs.empty())
		{
			//插入引出线
			int pathType = 0;
			for (auto& outSec : leadOutSecs)
			{
				pathType = outSec.getPathType();
				pathType += 2000;
				memcpy(&outSec, &pathType, sizeof(pathType));
			}
			leadOutSecs[0].start = ent.sections.back().end;
			ent.sections.insert(ent.sections.end(), leadOutSecs.begin(), leadOutSecs.end());
		}

		if (!leadInSecs.empty())
		{
			//插入引入线
			int pathType = 0;
			for (auto& inSec : leadInSecs)
			{
				pathType = inSec.getPathType();
				pathType += 1000;
				memcpy(&inSec, &pathType, sizeof(pathType));
			}
			leadInSecs.back().end = ent.sections[0].start;
			ent.sections.insert(ent.sections.begin(), leadInSecs.begin(), leadInSecs.end());
		}
	}
}
std::mutex g_checkCrossLock;
std::vector<ClossElem> g_crossPoints;

void checkCross(uint64_t __low, uint64_t __high);
void ckcrosThread1()
{
	uint64_t total = BLOCK_MAP_ROW * BLOCK_MAP_COLUMN;
	uint64_t span = total * 0.2;
	uint64_t low = 0 * (span + 1);
	uint64_t high = low + span;
	if (low >= total) low = total - 1;
	if (high >= total) high = total - 1;
	checkCross(low, high);
}
void ckcrosThread2()
{
	uint64_t total = BLOCK_MAP_ROW * BLOCK_MAP_COLUMN;
	uint64_t span = total * 0.2;
	uint64_t low = 1 * (span + 1);
	uint64_t high = low + span;
	if (low >= total) low = total - 1;
	if (high >= total) high = total - 1;
	checkCross(low, high);
}
void ckcrosThread3()
{
	uint64_t total = BLOCK_MAP_ROW * BLOCK_MAP_COLUMN;
	uint64_t span = total * 0.2;
	uint64_t low = 2 * (span + 1);
	uint64_t high = low + span;
	if (low >= total) low = total - 1;
	if (high >= total) high = total - 1;
	checkCross(low, high);
}
void ckcrosThread4()
{
	uint64_t total = BLOCK_MAP_ROW * BLOCK_MAP_COLUMN;
	uint64_t span = total * 0.2;
	uint64_t low = 3 * (span + 1);
	uint64_t high = low + span;
	if (low >= total) low = total - 1;
	if (high >= total) high = total - 1;
	checkCross(low, high);
}
void ckcrosThread5()
{
	uint64_t total = BLOCK_MAP_ROW * BLOCK_MAP_COLUMN;
	uint64_t span = total * 0.2;
	uint64_t low = 4 * (span + 1);
	uint64_t high = low + span;
	if (low >= total) low = total - 1;
	if (high >= total) high = total - 1;
	checkCross(low, high);
}

void smpfyThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	transformLineArcs(g_rawData, 0.001, low, high);
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].iImgFlag = i + 1;
	}
}
void smpfyThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	transformLineArcs(g_rawData, 0.001, low, high);
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].iImgFlag = i + 1;
	}
}
void smpfyThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	transformLineArcs(g_rawData, 0.001, low, high);
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].iImgFlag = i + 1;
	}
}
void smpfyThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	transformLineArcs(g_rawData, 0.001, low, high);
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].iImgFlag = i + 1;
	}
}
void smpfyThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	transformLineArcs(g_rawData, 0.001, low, high);
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].iImgFlag = i + 1;
	}
}

//干涉检查执行
void checkCross(uint64_t __low, uint64_t __high)
{
    uint64_t curId = 0;
    uint64_t shift = 0;
    INNER::Section section1;
    INNER::Section section2;
    std::vector<INNER::Point> crossPoints;
    ClossElem structElm;
    for (uint64_t i = __low; i <= __high; ++i)
    {
        if (m_orgBlockMap[i].size() > 1)
        {
            curId = 0;
            while (curId < m_orgBlockMap[i].size() - 1)
            {
                shift = curId + 1;
                while (shift < m_orgBlockMap[i].size())
                {
                    for (const auto& sec1 : m_orgBlockMap[i][curId])
                    {
                        for (const auto& sec2 : m_orgBlockMap[i][shift])
                        {
                            auto imgId1 = sec1.first - 1;
                            auto imgId2 = sec2.first - 1;
                            section1 = g_rawData->entities[imgId1].sections[sec1.second];
                            section2 = g_rawData->entities[imgId2].sections[sec2.second];
                            if (isCross(section1, section2, crossPoints))
                            {
                                for (int i = 0; i < crossPoints.size(); ++i)
                                {
                                    if (crossPoints[i] == g_rawData->entities[imgId1].sections.begin()->start ||
                                        crossPoints[i] == g_rawData->entities[imgId1].sections.rbegin()->end ||
                                        crossPoints[i] == g_rawData->entities[imgId2].sections.begin()->start ||
                                        crossPoints[i] == g_rawData->entities[imgId2].sections.rbegin()->end)
                                    {
                                        crossPoints.erase(crossPoints.begin() + i);
                                        i -= 1;
                                    }
                                }

                                for (const auto& pt : crossPoints)
                                {
                                    auto block = getMapBlock(pt);
                                    if (block.first * BLOCK_MAP_ROW + block.second == i)
                                    {
                                        structElm.clossPoint = pt;
                                        structElm.secs[0] = std::pair<uint64_t, uint64_t>(imgId1, sec1.second);
                                        structElm.secs[1] = std::pair<uint64_t, uint64_t>(imgId2, sec2.second);
                                        g_checkCrossLock.lock();
                                        g_crossPoints.push_back(structElm);
                                        g_checkCrossLock.unlock();
                                    }
                                }
                            }
                        }
                    }
                    shift += 1;
                }
                curId += 1;
            }
        }

		if (m_orgBlockMap[i].size() > 0)
		{
			//图元内自检
			uint64_t entIdx = 0;
			for (const auto& entSecs : m_orgBlockMap[i])
			{
				entIdx = entSecs[0].first - 1;
				for (size_t l = 0; l < entSecs.size(); l++)
				{
					for (size_t j = l + 1; j < entSecs.size(); j++)
					{
						if (abs((int64_t)entSecs[l].second - (int64_t)entSecs[j].second) != 1)
						{
							if (isCross(g_rawData->entities[entIdx].sections[entSecs[l].second], g_rawData->entities[entIdx].sections[entSecs[j].second], crossPoints))
							{
								bool doCheck = true;
								if (g_rawData->entities[entIdx].sections[entSecs[l].second].getPathType() != INNER::LINE &&
									g_rawData->entities[entIdx].sections[entSecs[j].second].getPathType() != INNER::LINE)
								{
									if (crossPoints.size() > 1)
									{
										if (distance(crossPoints[0], crossPoints[1]) < 5e-2)
										{
											doCheck = false;
										}
									}
								}
								if (doCheck)
								{
									for (int k = 0; k < crossPoints.size(); ++k)
									{
										if (crossPoints[k] == g_rawData->entities[entIdx].sections.begin()->start ||
											crossPoints[k] == g_rawData->entities[entIdx].sections.rbegin()->end)
										{
											crossPoints.erase(crossPoints.begin() + k);
											k -= 1;
										}
									}

                                    for (const auto& pt : crossPoints)
                                    {
                                        auto block = getMapBlock(pt);
                                        if (block.first * BLOCK_MAP_ROW + block.second == i)
                                        {
                                            structElm.clossPoint = pt;
                                            structElm.secs[0] = std::pair<uint64_t, uint64_t>(entIdx, entSecs[l].second);
                                            structElm.secs[1] = std::pair<uint64_t, uint64_t>(entIdx, entSecs[j].second);
                                            g_checkCrossLock.lock();
                                            g_crossPoints.push_back(structElm);
                                            g_checkCrossLock.unlock();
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
}

void changeLeadLine(uint64_t entIdx, uint64_t secIdx, const INNER::Point& point, bool isLeadIn)
{
	int iPathType = g_rawData->entities[entIdx].sections[secIdx].pathType;
	iPathType %= 10;
	INNER::PathType pathType = (INNER::PathType)iPathType;
	double newLength = 0.0;
	INNER::Section leadTemp = g_rawData->entities[entIdx].sections[secIdx];
	leadTemp.pathType = pathType;
	double length = distance(leadTemp);
	if (isLeadIn)
	{
		leadTemp.start = point;
		newLength = distance(leadTemp);
	}
	else
	{
		leadTemp.end = point;
		newLength = distance(leadTemp);
	}
	if (newLength < length)
	{
		INNER::Point outPoint;
		newLength *= 0.8;
		if (isLeadIn)
		{
			if (pathType == INNER::CLOCKWISE_ARC)
			{
				pathType = INNER::COUNTER_CLOCKWISE_ARC;
			}
			else if (pathType == INNER::COUNTER_CLOCKWISE_ARC)
			{
				pathType = INNER::CLOCKWISE_ARC;
			}
			getMidPoint(g_rawData->entities[entIdx].sections[secIdx].end,
				g_rawData->entities[entIdx].sections[secIdx].start,
				g_rawData->entities[entIdx].sections[secIdx].center, pathType, newLength, outPoint);
			g_rawData->entities[entIdx].sections[secIdx].start = outPoint;

            if (secIdx != 0)
            {
                g_rawData->entities[entIdx].sections.erase(g_rawData->entities[entIdx].sections.begin());
                g_rawData->entities[entIdx].dReserved[0] = 1;
            }
        }
        else
        {
            getMidPoint(g_rawData->entities[entIdx].sections[secIdx].start,
                g_rawData->entities[entIdx].sections[secIdx].end,
                g_rawData->entities[entIdx].sections[secIdx].center, pathType, newLength, outPoint);
            g_rawData->entities[entIdx].sections[secIdx].end = outPoint;
            if (secIdx != g_rawData->entities[entIdx].sections.size() - 1)
            {
                g_rawData->entities[entIdx].sections.pop_back();
                g_rawData->entities[entIdx].dReserved[1] = 1;
            }
        }
    }
}

void hrchyProcess(uint64_t low, uint64_t high);
void hrchyThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	hrchyProcess(low, high);
}
void hrchyThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	hrchyProcess(low, high);
}
void hrchyThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	hrchyProcess(low, high);
}
void hrchyThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	hrchyProcess(low, high);
}
void hrchyThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	hrchyProcess(low, high);
}
void hrchyProcess(uint64_t low, uint64_t high)
{
    for (size_t i = low; i <= high; ++i)
    {
        auto& ent = g_rawData->entities[i];
        if (ent.color >= -1)
        {
            ent.color = -1;
            for (size_t j = 0; j < g_rawData->entities.size(); ++j)
            {
                if (i == j) continue;
                auto& targetEnt = g_rawData->entities[j];
                if (isPointInEnt(ent.sections[0].start, targetEnt))
                {
                    std::vector<INNER::Point> intersections;
                    if (isCross(ent, targetEnt, intersections) == 0)
                    {
                        ent.color += 1;
                    }
                }
            }
        }
    }
}

void fillInHierarchy()
{
	std::thread trd1(hrchyThread1);
	std::thread trd2(hrchyThread2);
	std::thread trd3(hrchyThread3);
	std::thread trd4(hrchyThread4);
	std::thread trd5(hrchyThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();
}

//引线圆干涉检查及处理
void checkLeadInCircle()
{
	g_crossPoints.clear();
	//先保存原始数据
	auto dataBk = *g_rawData;
	std::deque<INNER::Entity> tempData;

	//将所有图形的引线圆部分剥离出来，添加到tempData中
	INNER::Entity leadCircleEnt;
	uint8_t leadCount = 0;
	bool addCircle = false;
	for (auto& ent : g_rawData->entities)
	{
		leadCircleEnt.color = ent.color;
		leadCircleEnt.layer = ent.layer;
		leadCircleEnt.id = UINT64_MAX;
		leadCircleEnt.dReserved[16] = ent.id;
		leadCircleEnt.sections.clear();
		addCircle = false;
		leadCount = 0;
		for (size_t i = 0; i < ent.sections.size(); ++i)
		{
			int iPathType = ent.sections[i].pathType;
			if (iPathType >= 1000 && iPathType < 2000)//引入线
			{
				leadCount += 1;
				leadCircleEnt.sections.push_back(ent.sections[i]);
			}
			else
			{
				break;
			}
			if (leadCount > 3)
			{
				leadCircleEnt.sections.pop_back();
				leadCircleEnt.sections.pop_front();
				addCircle = true;
				break;
			}
		}
		if (addCircle)
		{
			tempData.push_back(leadCircleEnt);
		}
	}

	//如果没有引线圆，则退出
	if (tempData.empty()) return;

	//将所有图形的引线部分去掉，添加到tempData中
	INNER::Entity mainEnt;
	for (auto& ent : g_rawData->entities)
	{
		mainEnt.color = ent.color;
		mainEnt.layer = ent.layer;
		mainEnt.id = ent.id;
		mainEnt.sections.clear();
		for (size_t i = 0; i < ent.sections.size(); ++i)
		{
			if (ent.sections[i].pathType >= 1000)//引入线
			{
				continue;
			}
			mainEnt.sections.push_back(ent.sections[i]);
		}
		tempData.push_back(mainEnt);
	}
	
	//按顺序递增tempData的imgFlag
	for (size_t i = 0; i < tempData.size(); ++i)
	{
		tempData[i].iImgFlag = i + 1;
	}

	g_rawData->entities = tempData;
	fillInBounds(g_rawData);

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

	for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
	{
		m_orgBlockMap[i].clear();
	}

	std::thread trd1(addMapBlkThread1);
	std::thread trd2(addMapBlkThread2);
	std::thread trd3(addMapBlkThread3);
	std::thread trd4(addMapBlkThread4);
	std::thread trd5(addMapBlkThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	std::thread trd6(ckcrosThread1);
	std::thread trd7(ckcrosThread2);
	std::thread trd8(ckcrosThread3);
	std::thread trd9(ckcrosThread4);
	std::thread trd0(ckcrosThread5);
	trd6.join();
	trd7.join();
	trd8.join();
	trd9.join();
	trd0.join();

	//          ↓引线圆的图元id         ↓引线圆对应干涉的图元id列表
	std::map<uint64_t, std::vector<uint64_t>> entIds;
	g_crossPoints;
	uint64_t id = 0;
	uint64_t leadCircleEntId = 0;
	uint64_t crossEntId = 0;
	std::vector<uint64_t> crossEntIds;
	bool matched = false;
	for (size_t i = 0; i < g_crossPoints.size(); i++)
	{
		matched = false;
		id = g_crossPoints[i].secs[0].first;
		crossEntIds.clear();
		if (g_rawData->entities[id].id == UINT64_MAX)
		{
			matched = true;
			leadCircleEntId = g_rawData->entities[id].dReserved[16];
			crossEntId = g_rawData->entities[g_crossPoints[i].secs[1].first].id;
			auto it = std::find(crossEntIds.begin(), crossEntIds.end(), crossEntId);
			if (it == crossEntIds.end())
			{
				crossEntIds.push_back(crossEntId);
			}
		}
		if (!matched)
		{
			id = g_crossPoints[i].secs[1].first;
			if (g_rawData->entities[id].id == UINT64_MAX)
			{
				matched = true;
				leadCircleEntId = g_rawData->entities[id].dReserved[16];
				crossEntId = g_rawData->entities[g_crossPoints[i].secs[0].first].id;
				auto it = std::find(crossEntIds.begin(), crossEntIds.end(), crossEntId);
				if (it == crossEntIds.end())
				{
					crossEntIds.push_back(crossEntId);
				}
			}
		}
		if (matched)
		{
			//先看entIds里有没有该引线圆的记录
			auto it = entIds.find(leadCircleEntId);
			if (it != entIds.end())
			{
				auto& vecIds = entIds[leadCircleEntId];
				vecIds.insert(vecIds.end(), crossEntIds.begin(), crossEntIds.end());
				//删除重复vecIds里相同的元素，仅保留一个
				std::sort(vecIds.begin(), vecIds.end());
				vecIds.erase(std::unique(vecIds.begin(), vecIds.end()), vecIds.end());
			}
			else
			{
				entIds[leadCircleEntId] = crossEntIds;
			}
		}
	}
	*g_rawData = dataBk;
	//调整引线圆
	double length = 0.0;
	double adjustLength = 0.0;
	uint64_t circleId = 0;
	INNER::Entity circleEnt;
	INNER::Entity targetEnt;
	double shiftX = 0.0;
	double shiftY = 0.0;
	bool isIntersect = false;
	std::vector<INNER::Point> crossPoints;
	for (auto iter = entIds.begin(); iter != entIds.end(); ++iter)
	{
		circleId = iter->first;
		auto& circleLeadEnt = g_rawData->entities[circleId].sections;
		if (circleLeadEnt.size() > 3)
		{
			//创建引线圆实体
			circleEnt.sections.clear();
			circleEnt.sections.push_back(circleLeadEnt[1]);
			circleEnt.sections.push_back(circleLeadEnt[2]);
			auto circleEntDef = circleEnt;

			//获取引线圆后面一段直线部分的长度
			INNER::Section line;
			line.pathType = INNER::LINE;
			line.start = circleLeadEnt[0].start;
			line.end = circleLeadEnt[3].end;
			length = distance(line);
			adjustLength = length;
			INNER::Point adjustPoint;

			//开始调整
			while (true)
			{
				//将引线圆后的直线部分缩短80%
				adjustLength *= 0.8;
				//如果缩短后直线部分小于1毫米
				if (adjustLength < 1)
				{
					//删除前三段
					circleLeadEnt.erase(circleLeadEnt.begin(), circleLeadEnt.begin() + 3);
					break;
				}
				getMidPoint(line.start, line.end, line.center, line.getPathType(), length - adjustLength, adjustPoint);
				shiftX = adjustPoint.x - line.start.x;
				shiftY = adjustPoint.y - line.start.y;
				//移动引线的圆部分到调整的位置
				auto newCircle = shiftRotateEnt(circleEntDef, 1.0, shiftX, shiftY, 0, INNER::Point{ 0, 0 });
				circleEnt.sections = newCircle.sections;

				//先判断调整后的圆是否和自身(去除引线)有交点，如果有，则删除引线圆
				targetEnt.sections.clear();
				for (const auto& sec : circleLeadEnt)
				{
					if (sec.pathType >= 1000)
					{
						continue;
					}
					targetEnt.sections.push_back(sec);
				}

				if (isCross(circleEnt, targetEnt, crossPoints))
				{
					//删除前三段
					circleLeadEnt.erase(circleLeadEnt.begin(), circleLeadEnt.begin() + 3);
					break;
				}

				//判断圆是否和干涉图元有交点
				isIntersect = false;
				for (size_t i = 0; i < iter->second.size(); i++)
				{
					targetEnt.sections.clear();
					for (const auto& sec : g_rawData->entities[iter->second[i]].sections)
					{
						if (sec.pathType >= 1000)
						{
							continue;
						}
						targetEnt.sections.push_back(sec);
					}
					if (isCross(circleEnt, targetEnt, crossPoints))
					{
						isIntersect = true;
						break;
					}
				}
				//如果调整后的圆没有干涉了，则替换原图形的引线圆，并退出
				if (!isIntersect)
				{
					std::vector<INNER::Section> newLead;
					INNER::Section sec;
					INNER::Point endPoint;
					double endLength = length - adjustLength + distance(circleEnt.sections[0].start, circleEnt.sections[0].center);
					getMidPoint(line.start, line.end, line.center, line.getPathType(), endLength, endPoint);
					//第一段为直线，起点是adjustPoint，终点是endPoint
					sec.pathType = (INNER::PathType)1000;
					sec.start = adjustPoint;
					sec.end = endPoint;
					newLead.push_back(sec);
					//第二第三段则将circleEnt里的两段圆弧直接添加进来
					newLead.push_back(circleEnt.sections[0]);
					newLead.push_back(circleEnt.sections[1]);
					//第四段则是原引线的第四段，但是起点改成endPoint
					sec = circleLeadEnt[3];
					sec.start = endPoint;
					newLead.push_back(sec);
					//替换原图形的引线圆部分
					circleLeadEnt.erase(circleLeadEnt.begin(), circleLeadEnt.begin() + 4);
					circleLeadEnt.insert(circleLeadEnt.begin(), newLead.begin(), newLead.end());
					break;
				}
			}
		}
	}
}

//将环切放回g_data
void putRingCutBack(std::deque<std::deque<FILE_OUTPUT::Section>>& ringCut)
{
	if (ringCut.size() > 0)
	{
		for (size_t i = 0; i < ringCut.size(); i++)
		{
			if (ringCut[i].size() > 0)
			{
				auto& secs = g_data->entities[i].sections;
				auto secIter = secs.begin();
				while (ringCut[i].size() > 0)
				{
					std::deque<FILE_OUTPUT::Section> ringSecs;
					for (const auto& sec : ringCut[i])
					{
						ringSecs.push_back(sec);
						//如果ringSecs的终点和起点相同，则退出循环
						if (distance(ringSecs.back().end, ringSecs.front().start) < 1e-5)
						{
							break;
						}
					}
					//ringCut[i]删除ringSecs.size()个元素
					ringCut[i].erase(ringCut[i].begin(), ringCut[i].begin() + ringSecs.size());

					while (true)
					{
						//检测ringSecs的起点是否和secIter的终点相同, 如果相同，则将ringSecs插入tempSecs的末尾
						if (distance(ringSecs.front().start, secIter->end) < 1e-5)
						{
							secs.insert(secIter + 1, ringSecs.begin(), ringSecs.end());
							secIter = secs.begin();
							ringSecs.clear();
							break;
						}
						++secIter;
						if (ringSecs.empty() || secIter == g_data->entities[i].sections.end()) break;
					}
				}
			}
		}
	}
}

template<typename _Section, typename _Point>
std::deque<_Section> addPointToSecs(const _Point& point, const std::deque<_Section>& secs)
{
	std::deque<_Section> newSecs;
	_Section sec1;
	_Section sec2;
	_Section addPoint;
	int pathType = 300;
	memcpy(&addPoint.pathType, &pathType, sizeof(int));
	bool added = false;
	for (const auto& sec : secs)
	{
		if (added)
		{
			newSecs.push_back(sec);
		}
		else
		{
			if (isPointOnSection(point, sec))
			{
				added = true;
				if ((int)sec.pathType < 100)
				{
					sec1 = sec;
					sec1.end = point;
					newSecs.push_back(sec1);
					addPoint.start = point;
					addPoint.end = point;
					newSecs.push_back(addPoint);
					sec2 = sec;
					sec2.start = point;
					newSecs.push_back(sec2);
					continue;
				}
				newSecs.push_back(sec);
			}
			else
			{
				newSecs.push_back(sec);
			}
		}
	}
	return newSecs;
}

//将冷却点放回g_data
void putCoolingPointsBack(std::deque<std::deque<FILE_OUTPUT::Section>>& coolingPoints)
{
	std::deque<FILE_OUTPUT::Section> tempSecs;
	auto cpIter = coolingPoints.begin();
	for (size_t i = 0; i < g_data->entities.size(); i++)
	{
		auto& ent = g_data->entities[i];
		if (!cpIter->empty())
		{
			tempSecs = ent.sections;
			for (const auto& point : *cpIter)
			{
				tempSecs = addPointToSecs(point.start, tempSecs);
			}
			ent.sections = tempSecs;
		}
		cpIter += 1;
	}
}

//引线入口
void addLeadThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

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

    if (g_entities.entities.empty())
    {
        GdiplusShutdown(gdiplusToken);
        g_addLeadProgress = (uint64_t)g_data;
        return;
    }

	std::deque<std::deque<FILE_OUTPUT::Section>> ringCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> coldPoint;
	std::deque<FILE_OUTPUT::Section> ring;
	std::deque<FILE_OUTPUT::Section> cpts;

    //将 g_data 转成 g_rawData
    int iPathType = 0;
    INNER::Section section;
    INNER::Entity entity;
    uint64_t id = 0;
    for (auto& ent : g_entities.entities)
    {
        ent = circleToArcs(ent);
        entity.color = ent.color;
        entity.layer = ent.layer;
        entity.sections.clear();
        entity.id = id;
        id += 1;
		ring.clear();
		cpts.clear();
        for (const auto& sec : ent.sections)
        {
            memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
            iPathType = section.pathType;
            //去除引入引出线
			if (iPathType >= 1000)
			{
				continue;
			}
			else if (iPathType >= 300)// 冷却点
			{
				cpts.push_back(sec);
				continue;
			}
			else if (iPathType >= 100 && iPathType < 200)// 环切
			{
				ring.push_back(sec);
				continue;
			}
            //iPathType %= 10;
            //section.pathType = (INNER::PathType)iPathType;
            entity.sections.push_back(section);
        }
		ringCut.push_back(ring);
		coldPoint.push_back(cpts);
        g_rawData->entities.push_back(entity);
    }

    writeData(L"d:\\addLead(IN).cam", g_entities.entities);

	//简化节点
	simplifyRawData();

    //保存参数
    {
        Buffer buffer(sizeof(LeadSetting) * g_entities.entities.size());
        uint64_t shift = 0;
        for (size_t i = 0; i < g_leadSettings.size(); i++)
        {
            memcpy(buffer.addr + shift, &(g_leadSettings[i]), sizeof(LeadSetting));
            shift += sizeof(LeadSetting);
        }

        std::string stdStr = ws2s(L"d:\\leadSetting.cam");
        std::wstring stdStrW = L"d:\\leadSetting.cam";
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif

        DeleteFile(cStr);

        writeBinaryFile(L"d:\\leadSetting.cam", buffer);
        buffer.destroy();
    }

    //引线测试
    //g_rawData->entities.erase(g_rawData->entities.begin() + 1, g_rawData->entities.end());
    //g_rawData->entities.erase(g_rawData->entities.begin(), g_rawData->entities.begin() + 112);
    /*g_rawData->entities.erase(g_rawData->entities.begin() + 2, g_rawData->entities.end());
    g_rawData->entities.erase(g_rawData->entities.begin(), g_rawData->entities.begin() + 1);
    for (size_t i = 0; i < g_leadSettings.size(); i++)
    {
        g_leadSettings[i].leadInType = 0;
        g_leadSettings[i].checkCross = 0;
    }*/

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

    if (g_leadSettings[0].adjustPos == 1)
    {
        fillInHierarchy();
    }
    //测试
    /*for (size_t i = 0; i < g_rawData->entities.size(); i++)
    {
        g_rawData->entities[i].color = 0;
        g_leadSettings[i].leadOutType = 0;
    }*/

	g_curAddLeadPg = 0.0;
	g_tolAddLeadPg = g_rawData->entities.size();
	
	std::thread trd1(adldThread1);
	std::thread trd2(adldThread2);
	std::thread trd3(adldThread3);
	std::thread trd4(adldThread4);
	std::thread trd5(adldThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

    g_addLeadProgress = 99;

    //检查引线干涉
    if (g_leadSettings[0].checkCross)
    {
        g_crossPoints.clear();
        auto dataBk = *g_rawData;
        fillInBounds(g_rawData);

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

        for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
        {
            m_orgBlockMap[i].clear();
        }

		std::thread trd1(addMapBlkThread1);
		std::thread trd2(addMapBlkThread2);
		std::thread trd3(addMapBlkThread3);
		std::thread trd4(addMapBlkThread4);
		std::thread trd5(addMapBlkThread5);
		trd1.join();
		trd2.join();
		trd3.join();
		trd4.join();
		trd5.join();

		
		std::thread trd6(ckcrosThread1);
		std::thread trd7(ckcrosThread2);
		std::thread trd8(ckcrosThread3);
		std::thread trd9(ckcrosThread4);
		std::thread trd0(ckcrosThread5);
		trd6.join();
		trd7.join();
		trd8.join();
		trd9.join();
		trd0.join();

        *g_rawData = dataBk;
        bool minus1 = false;
        bool minus2 = false;
        for (auto& pt : g_crossPoints)
        {
            minus1 = false;
            minus2 = false;
            if (g_rawData->entities[pt.secs[0].first].dReserved[0] == 1)
            {
                if (pt.secs[0].second == 0)
                {
                    continue;
                }
                minus1 = true;
            }
            if (g_rawData->entities[pt.secs[0].first].dReserved[1] == 1)
            {
                if (pt.secs[0].second == dataBk.entities[pt.secs[0].first].sections.size() - 1)
                {
                    continue;
                }
            }
            if (g_rawData->entities[pt.secs[1].first].dReserved[0] == 1)
            {
                if (pt.secs[1].second == 0)
                {
                    continue;
                }
                minus2 = true;
            }
            if (g_rawData->entities[pt.secs[1].first].dReserved[1] == 1)
            {
                if (pt.secs[1].second == dataBk.entities[pt.secs[1].first].sections.size() - 1)
                {
                    continue;
                }
            }
            if (minus1) pt.secs[0].second -= 1;
            if (minus2) pt.secs[1].second -= 1;

            //如果是同一个图形自交，交点接近引入引出线的引入点，且引入引出线和引入线段都是圆弧，则做容差处理
            if (pt.secs[0].first == pt.secs[1].first)
            {
                if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 1000 ||
                    g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 1000)
                {
                    int pathTypeLead1 = g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType;
                    int pathTypeLead2 = g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType;
                    if ((pathTypeLead1 % 1000 != 1 && pathTypeLead1 % 1000 != 4) || (pathTypeLead2 % 1000 != 1 && pathTypeLead2 % 1000 != 4))
                    {
                        if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType < 1000 ||
                            g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType < 1000)
                        {
                            INNER::Section leadSec;
                            INNER::Section normSec;
                            leadSec = g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second];
                            normSec = g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second];
                            if (g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 1000)
                            {
                                std::swap(leadSec, normSec);
                            }
                            INNER::Point leadPoint = leadSec.end;
                            if (leadSec.pathType >= 2000)
                            {
                                leadPoint = leadSec.start;
                            }
                            if (distance(pt.clossPoint, leadPoint) < 5e-2)
                            {
                                continue;
                            }
                        }
                    }
                }
            }

            if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 1000 ||
                g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 1000)
            {
                if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 2000)
                {
                    if (distance(pt.clossPoint, g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].start) < 1e-2)
                    {
                        continue;
                    }
                }
                else if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 1000)
                {
                    auto dist = distance(pt.clossPoint, g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].end);
                    if (distance(pt.clossPoint, g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].end) < 1e-2)
                    {
                        continue;
                    }
                }

                if (g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 2000)
                {
                    if (distance(pt.clossPoint, g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].start) < 1e-2)
                    {
                        continue;
                    }
                }
                else if (g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 1000)
                {
                    if (distance(pt.clossPoint, g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].end) < 1e-2)
                    {
                        continue;
                    }
                }
            }
            //std::cout << "(" << pt.clossPoint.x << ", " << pt.clossPoint.y << ")  [" << pt.secs[0].first << "#" << pt.secs[0].second << "] X [" << pt.secs[1].first << "#" << pt.secs[1].second << "]" << std::endl;

            bool condition[4]{ 0 };
            if (g_leadSettings[0].adjustLength)
            {
                if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 2000)
                {
                    condition[0] = 1;
                }
                else if (g_rawData->entities[pt.secs[0].first].sections[pt.secs[0].second].pathType >= 1000)
                {
                    condition[1] = 1;
                }

                if (g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 2000)
                {
                    condition[2] = 1;
                }
                else if (g_rawData->entities[pt.secs[1].first].sections[pt.secs[1].second].pathType >= 1000)
                {
                    condition[3] = 1;
                }

                if ((condition[0] == 1 || condition[1] == 1) && (condition[2] == 1 || condition[3] == 1))
                {
                }
                else
                {
                    if (condition[0] == 1)
                    {
                        changeLeadLine(pt.secs[0].first, pt.secs[0].second, pt.clossPoint, false);
                    }
                    else if (condition[1] == 1)
                    {
                        changeLeadLine(pt.secs[0].first, pt.secs[0].second, pt.clossPoint, true);
                    }
                    if (condition[2] == 1)
                    {
                        changeLeadLine(pt.secs[1].first, pt.secs[1].second, pt.clossPoint, false);
                    }
                    else if (condition[3] == 1)
                    {
                        changeLeadLine(pt.secs[1].first, pt.secs[1].second, pt.clossPoint, true);
                    }
                }
            }
        }
    }
    //std::cout << "add lead end" << std::endl;

    //添加小圆孔
    for (size_t i = 0; i < g_rawData->entities.size(); ++i)
    {
        LeadSetting& g_leadSetting = g_leadSettings[i];
        INNER::Entity& ent = g_rawData->entities[i];
        if (g_leadSetting.leadInCircle > 1e-3 && g_leadSetting.leadInType > 0 && g_leadSetting.leadInType != 2)
        {
            double maxLength = distance(ent.sections[0]);
            if (g_leadSetting.leadInCircle > maxLength)
            {
                g_leadSetting.leadInCircle = maxLength;
            }
            INNER::Section ln;
            INNER::Section arc1;
            INNER::Section arc2;
            ln.pathType = INNER::LINE;
            ln.start = ent.sections[0].start;
            arc1.pathType = INNER::CLOCKWISE_ARC;
            arc2.pathType = arc1.pathType;
            arc1.center = ln.start;
            arc2.center = arc1.center;

            INNER::Point points[2];
            Line line(ent.sections[0].start, ent.sections[0].end);
            getCirPoint(line, g_leadSetting.leadInCircle, ent.sections[0].start, false, points);
            if (!isPointOnLine(points[0], line))
            {
                std::swap(points[0], points[1]);
            }
            ln.end = points[0];
            arc1.start = ln.end;
            arc1.end = points[1];
            arc2.start = arc1.end;
            arc2.end = arc1.start;
            ent.sections[0].start = arc2.end;
            if (distance(ent.sections[0]) < 1e-3)
            {
                ent.sections.pop_front();
            }
            ent.sections.push_front(arc2);
            ent.sections.push_front(arc1);
            ent.sections.push_front(ln);
            int pathType = 0;
            for (size_t i = 0; i < 3; i++)
            {
                pathType = ent.sections[i].pathType;
                pathType += 1000;
                ent.sections[i].pathType = (INNER::PathType)pathType;
            }
        }
    }

    {
        //将g_rawData->entities的元素按照id从小到大排序
        std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
            return a.id < b.id;
            });

		//引线圆干涉检查及处理
		checkLeadInCircle();

		//将 g_rawData 转成 g_data
		g_data->entities.clear();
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
				entity.sections.push_back(section);
			}
			g_data->entities.push_back(entity);
		}
	}

	//将环切放回g_data
	putRingCutBack(ringCut);

	//将冷却点放回g_data
	putCoolingPointsBack(coldPoint);

	//添加内外膜属性
	for (auto& ent : g_data->entities)
	{
		if (ent.color != -1 && ent.color % 2 == 0)
		{
			ent.color = 1;//是内膜图形，color赋值为1
		}
		else
		{
			ent.color = 0;//是外膜图形，color赋值为0
		}
	}

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\addLead(OUT).cam", g_data->entities);

    g_addLeadProgress = (uint64_t)g_data;
}

void addLead(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    auto pSetting = (LeadSetting*)g_leadSettingAddr;
    g_leadSettings.clear();
    LeadSetting setting;
    for (size_t i = 0; i < g_entities.entities.size(); i++)
    {
        memcpy(&setting, pSetting + i, sizeof(LeadSetting));
        g_leadSettings.push_back(setting);
    }
    g_addLeadProgress = 0;
    std::thread trd(addLeadThread);
    trd.detach();
}

uint64_t addLeadProgress()
{
    return g_addLeadProgress;
}

std::mutex overCutLock;
void findOverCutPoints(uint64_t low, uint64_t high);
void ovrcThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	findOverCutPoints(low, high);
}
void ovrcThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	findOverCutPoints(low, high);
}
void ovrcThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	findOverCutPoints(low, high);
}
void ovrcThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	findOverCutPoints(low, high);
}
void ovrcThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	findOverCutPoints(low, high);
}

uint8_t g_haveOverCut = 0;
void findOverCutPoints(uint64_t low, uint64_t high)
{
    FILE_OUTPUT::Entity entity;
    FILE_OUTPUT::Section pointSec;
    pointSec.pathType = FILE_OUTPUT::DOT;

    for (size_t i = low; i <= high; i++)
    {
        if (i != 0)
        {
            for (size_t j = i - 1; j != SIZE_MAX; j--)
            {
                uint64_t k = 0;
                INNER::Point checkPoint;
                bool found = false;
                //bool isOverCutPoint = false;
                for (size_t m = g_rawData->entities[j].sections.size() - 1; m != SIZE_MAX; m--)
                {
                    if (isPointOnSection(g_rawData->entities[i].sections[k].start, g_rawData->entities[j].sections[m]))
                    {
                        checkPoint = g_rawData->entities[i].sections[k].start;

                        FILE_OUTPUT::Section ptSec;
                        ptSec.start.x = i;
                        ptSec.pathType = FILE_OUTPUT::DOT;

                        bool noMelt = false;
                        if (g_haveOverCut && (j == i - 1 || j == i - 2))
                        {
                            //一定不穿
                            bool isOnHead = distance(checkPoint, g_rawData->entities[j].sections[m].start) < 1e-3;
                            bool isOnTail = distance(checkPoint, g_rawData->entities[j].sections[m].end) < 1e-3;
                            if (isOnHead || isOnTail)
                            {
                                noMelt = true;
                                if (isOnTail && m == g_rawData->entities[j].sections.size() - 1)
                                {
                                    noMelt = false;
                                }
                            }
                            else
                            {
                                INNER::Section left = g_rawData->entities[i].sections[k];
                                INNER::Section right = g_rawData->entities[j].sections[m];
                                if (left.pathType == INNER::LINE && right.pathType == INNER::LINE)
                                {
                                    auto k1 = lineSlope(left.start, left.end);
                                    auto k2 = lineSlope(right.start, right.end);
                                    if (fabs(k1 - k2) > 1e-3)
                                    {
                                        noMelt = true;
                                    }
                                }
                                else if ((left.pathType == INNER::CLOCKWISE_ARC || left.pathType == INNER::COUNTER_CLOCKWISE_ARC) &&
                                    (right.pathType == INNER::CLOCKWISE_ARC || right.pathType == INNER::COUNTER_CLOCKWISE_ARC))
                                {
                                    if (distance(left.center, right.center) > 1e-3)
                                    {
                                        noMelt = true;
                                    }
                                }
                            }
                        }

                        if (!noMelt)
                        {
                            //开关控制
                            overCutLock.lock();
                            g_data->entities[0].sections.push_back(ptSec);
                            overCutLock.unlock();
                        }
                        else
                        {
                            overCutLock.lock();
                            g_data->entities[1].sections.push_back(ptSec);
                            overCutLock.unlock();
                        }
                        found = true;
                        break;
                    }
                }
                if (found) break;
                /*if (isOverCutPoint)
                {
                    memcpy(&pointSec.start, &checkPoint, sizeof(FILE_OUTPUT::Point));
                    pointSec.end = pointSec.start;
                    overCutLock.lock();
                    g_data->entities[0].sections.push_back(pointSec);
                    g_data->entities[1].sections.pop_back();
                    overCutLock.unlock();
                }*/
            }
        }
    }
}

uint64_t getOverCutPoints(uint64_t entities)
{
    g_entities = *(FileData*)entities;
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

    //将 g_data 转成 g_rawData
    int iPathType = 0;
    INNER::Section section;
    INNER::Entity entity;
    for (auto& ent : g_entities.entities)
    {
        ent = circleToArcs(ent);
        entity.color = ent.color;
        entity.layer = ent.layer;
        entity.sections.clear();
        for (const auto& sec : ent.sections)
        {
            memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
            iPathType = section.pathType;
            iPathType %= 10;
            section.pathType = (INNER::PathType)iPathType;
            entity.sections.push_back(section);
        }
        g_rawData->entities.push_back(entity);
    }

    writeData(L"d:\\overcut(IN).cam", g_entities.entities);

    if (!g_entities.entities.empty())
    {
        g_haveOverCut = g_entities.entities[0].layer;
    }

    FILE_OUTPUT::Entity entDef;
    g_data->entities.push_back(entDef);
    g_data->entities.push_back(entDef);

	std::thread trd1(ovrcThread1);
	std::thread trd2(ovrcThread2);
	std::thread trd3(ovrcThread3);
	std::thread trd4(ovrcThread4);
	std::thread trd5(ovrcThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

    {
        //将 g_rawData 转成 g_data
        /*g_data->entities.clear();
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
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }*/
    }

    writeData(L"d:\\overcut(OUT).cam", g_data->entities);
    return (uint64_t)g_data;
}

//干涉检查入口
uint64_t ICheckCross(uint64_t entities)
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	g_entities = *(FileData*)entities;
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

	if (g_entities.entities.empty())
	{
		return (uint64_t)g_data;
	}

	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}

	//简化节点
	simplifyRawData();

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

    g_crossPoints.clear();
    fillInBounds(g_rawData);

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

    for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
    {
        m_orgBlockMap[i].clear();
    }

	std::thread trd1(addMapBlkThread1);
	std::thread trd2(addMapBlkThread2);
	std::thread trd3(addMapBlkThread3);
	std::thread trd4(addMapBlkThread4);
	std::thread trd5(addMapBlkThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	std::thread trd6(ckcrosThread1);
	std::thread trd7(ckcrosThread2);
	std::thread trd8(ckcrosThread3);
	std::thread trd9(ckcrosThread4);
	std::thread trd0(ckcrosThread5);
	trd6.join();
	trd7.join();
	trd8.join();
	trd9.join();
	trd0.join();
	

    {
        g_data->entities.clear();
        FILE_OUTPUT::Section section;
        FILE_OUTPUT::Entity entity;
        for (const auto& point : g_crossPoints)
        {
            entity.sections.clear();
            memcpy(&section.start, &point.clossPoint, sizeof(FILE_OUTPUT::Point));
            memcpy(&section.end, &point.clossPoint, sizeof(FILE_OUTPUT::Point));
            entity.sections.push_back(section);
            g_data->entities.push_back(entity);
        }
        //将 g_rawData 转成 g_data
        /*g_data->entities.clear();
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
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }*/
    }

    return (uint64_t)g_data;
}

void addMicroProcess(uint64_t low, uint64_t high);
void admcThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMicroProcess(low, high);
}
void admcThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMicroProcess(low, high);
}
void admcThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMicroProcess(low, high);
}
void admcThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMicroProcess(low, high);
}
void admcThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	addMicroProcess(low, high);
}

//微连算法入口
void addMicroProcess(uint64_t low, uint64_t high)
{
    bool targetEnt = false;
    uint8_t entSize = 1;
    uint8_t isInner = 0;
    double length, height = 0.0;
    bool isClosedEnt = false;
    double spanLength = 0.0;
    for (size_t i = low; i <= high; ++i)
    {
        g_addMicroPgLock.lock();
        g_curAddMicroPg += 1;
        g_addMicroProgress = (uint64_t)(g_curAddMicroPg / g_tolAddMicroPg * 100);
        g_addMicroPgLock.unlock();
        auto& ent = g_rawData->entities[i];
        if (ent.sections.size() == 1 && ent.sections[0].pathType == INNER::PathType::DOT)
        {
            //如果是点，则不处理
            continue;
        }

		length = ent.ptUpperRight.x - ent.ptBottomLeft.x;
		height = ent.ptUpperRight.y - ent.ptBottomLeft.y;
		if (length < g_microSetting.smallLength && height < g_microSetting.smallHeight)
		{
			entSize = 0;
		}
		else if (length > g_microSetting.bigLength && length > g_microSetting.bigHeight)
		{
			entSize = 2;
		}
		isClosedEnt = false;
		if (ent.sections.size() > 1)
		{
			if (distance(ent.sections[0].start, ent.sections.back().end) < 1e-5)
			{
				isClosedEnt = true;
			}
		}
		//区分内外膜
		isInner = 0;
		if (ent.color < -1)
		{
			ent.color += 2;
		}
		if (ent.color != -1 && ent.color % 2 == 0)
		{
			isInner = 1;
		}
		//判断是否要加微连
		targetEnt = false;
		if (isInner)
		{
			if (g_microSetting.innerBig && entSize == 2) targetEnt = true;
			if (g_microSetting.innerMid && entSize == 1) targetEnt = true;
			if (g_microSetting.innerSmall && entSize == 0) targetEnt = true;
		}
		else
		{
			if (g_microSetting.frameBig && entSize == 2) targetEnt = true;
			if (g_microSetting.frameMid && entSize == 1) targetEnt = true;
			if (g_microSetting.frameSmall && entSize == 0) targetEnt = true;
		}
		if (targetEnt)
		{
			spanLength = 0.0;
			std::pair<uint64_t, INNER::Point> microInfo;
			std::vector<std::pair<uint64_t, INNER::Point>> microInfos;
			//按最长边中点微连
			if (g_microSetting.microNums == UINT64_MAX)
			{
				INNER::Section maxLenSection;
				INNER::Point microPoint;
				uint64_t maxLenSecIdx = 0;
				double curSecLength = 0.0;
				std::pair<double, uint64_t> lengthData;
				std::vector<std::pair<double, uint64_t>> secsLengthData;
				maxLenSecIdx = 0;
				for (const auto& sec : ent.sections)
				{
					curSecLength = distance(sec);
					lengthData.first = curSecLength;
					lengthData.second = maxLenSecIdx;
					secsLengthData.push_back(lengthData);
					maxLenSecIdx += 1;
				}
				if (!secsLengthData.empty())
				{
					//从小到大排序
					std::sort(secsLengthData.begin(), secsLengthData.end(), acend<std::pair<double, uint64_t>, double>());
					maxLenSecIdx = secsLengthData.back().second;
					maxLenSection = ent.sections[maxLenSecIdx];
					getMidPoint(maxLenSection.start, maxLenSection.end, maxLenSection.center, maxLenSection.pathType, secsLengthData.back().first * 0.5, microPoint);
					microInfo.first = maxLenSecIdx;
					microInfo.second = microPoint;
					microInfos.push_back(microInfo);
				}
			}
			//按数量微连
			else if (g_microSetting.microNums > 0)
			{
				double tolLength = distance(ent.sections);
				spanLength = tolLength / ((double)g_microSetting.microNums + 1);
			}
			//按间距微连
			else
			{
				spanLength = g_microSetting.spanLength;
			}
			if (spanLength > 1e-6)
			{
				if (spanLength < g_microSetting.microLength)
				{
					spanLength = g_microSetting.microLength + 1;
				}
				double delta = spanLength;
				double secLength = 0.0;
				INNER::Point outPoint;
				for (uint64_t i = 0; i < ent.sections.size(); ++i)
				{
					auto& sec = ent.sections[i];
					secLength = distance(sec);
					while (true)
					{
						if (secLength - delta > 1e-3)
						{
							getMidPoint(sec.start, sec.end, sec.center, sec.pathType, delta, outPoint);
							microInfo.first = i;
							microInfo.second = outPoint;
							microInfos.push_back(microInfo);
							delta += spanLength;
						}
						else
						{
							delta -= secLength;
							if (delta < 1e-3)
							{
								delta = 0;
							}
							break;
						}
					}
				}
			}
			//添加微连
			INNER::Section section;
			std::deque<INNER::Section> sections;
			double delta = 0.0;
			double secLength = 0.0;
			int pathType = 0;
			bool calcLimit = true;
			double preLimitLength = 0.0;
			double nxtLimitLength = 0.0;
			INNER::Section orgSec;
			double orgSecLength = 0.0;
			bool skipMicroInfo = false;
			for (uint64_t j = 0; j < ent.sections.size(); ++j)
			{
				auto& sec = ent.sections[j];
				secLength = distance(sec);
				if (Equal_Float(delta, 0.0))
				{
					//如果此段上没有微连点，则直接加入sections
					if (microInfos.empty() || j != microInfos[0].first)
					{
						sections.push_back(sec);
					}
					else
					{
						//拐角避让长度仅在同一条线段 (同一个j) 上计算一次
						if (calcLimit)
						{
							orgSec = sec;
							orgSecLength = secLength;
							//处理拐角避让
							preLimitLength = 0.0;
							nxtLimitLength = 0.0;
							if (g_microSetting.cornerAngle > 1e-2)
							{
								INNER::Section left;
								INNER::Section right;
								double cornerAngle = 0.0;
								//计算前拐角的夹角是否小于拐角避让的角度，如果小于，则设置前拐角避让长度
								if (j == 0)
								{
									if (isClosedEnt)
									{
										left = ent.sections.back();
										right = ent.sections[0];
										//if (left.pathType == INNER::LINE && right.pathType == INNER::LINE)
										{
											cornerAngle = getCornerAngle(left, right);
											if (cornerAngle < g_microSetting.cornerAngle)
											{
												preLimitLength = g_microSetting.cornerLength;
											}
										}
									}
								}
								else
								{
									left = ent.sections[j - 1];
									right = ent.sections[j];
									//if (left.pathType == INNER::LINE && right.pathType == INNER::LINE)
									{
										cornerAngle = getCornerAngle(left, right);
										if (cornerAngle < g_microSetting.cornerAngle)
										{
											preLimitLength = g_microSetting.cornerLength;
										}
									}
								}
								//计算后拐角的夹角是否小于拐角避让的角度，如果小于，则设置后拐角避让长度
								if (j == ent.sections.size() - 1)
								{
									if (isClosedEnt)
									{
										left = ent.sections.back();
										right = ent.sections[0];
										//if (left.pathType == INNER::LINE && right.pathType == INNER::LINE)
										{
											cornerAngle = getCornerAngle(left, right);
											if (cornerAngle < g_microSetting.cornerAngle)
											{
												nxtLimitLength = g_microSetting.cornerLength;
											}
										}
									}
								}
								else
								{
									left = ent.sections[j];
									right = ent.sections[j + 1];
									//if (left.pathType == INNER::LINE && right.pathType == INNER::LINE)
									{
										cornerAngle = getCornerAngle(left, right);
										if (cornerAngle < g_microSetting.cornerAngle)
										{
											nxtLimitLength = g_microSetting.cornerLength;
										}
									}
								}
							}
						}

						//根据拐角避让规则检测此微连信息是否要被跳过
						skipMicroInfo = false;
						if (preLimitLength > 1e-6 && nxtLimitLength > 1e-6)
						{
							if (preLimitLength + nxtLimitLength + g_microSetting.microLength > orgSecLength)
							{
								skipMicroInfo = true;
							}
						}
						else
						{
							//限制避让长度不能超过线段长度减去一个微连长度
							if (preLimitLength > 1e-6)
							{
								if (preLimitLength + g_microSetting.microLength > orgSecLength)
								{
									skipMicroInfo = true;
								}
							}

							//限制避让长度不能超过线段长度减去一个微连长度
							if (nxtLimitLength > 1e-6)
							{
								if (nxtLimitLength + g_microSetting.microLength > orgSecLength)
								{
									skipMicroInfo = true;
								}
							}
						}

						//如果微连没有被拐角避让，则添加微连，否则跳过此微连点
						if (!skipMicroInfo)
						{
							//调整微连点位置，避让拐角
							auto& info = microInfos[0];
							if (preLimitLength > 1e-6)
							{
								INNER::Section microPointSec = orgSec;
								microPointSec.end = info.second;
								double length = distance(microPointSec);
								if (length < preLimitLength)
								{
									INNER::Point newPoint;
									getMidPoint(orgSec.start, orgSec.end, orgSec.center, orgSec.getPathType(), preLimitLength, newPoint);
									info.second = newPoint;
								}
							}

							if (nxtLimitLength > 1e-6)
							{
								INNER::Section microPointSec = orgSec;
								microPointSec.end = info.second;
								double length = distance(microPointSec) + g_microSetting.microLength;
								if (length > orgSecLength - nxtLimitLength)
								{
									INNER::Point newPoint;
									getMidPoint(orgSec.start, orgSec.end, orgSec.center, orgSec.getPathType(), orgSecLength - nxtLimitLength - g_microSetting.microLength, newPoint);
									info.second = newPoint;
								}
							}

							//判断微连有没有重叠的情况(仅在同一段上才判断)
							if (!calcLimit)
							{
								uint64_t prevMicroIdx = UINT64_MAX;
								INNER::Section prevMicro;
								for (size_t m = sections.size(); m > 0; m--)
								{
									if (sections[m - 1].pathType >= 10 && sections[m - 1].pathType < 100)
									{
										prevMicro = sections[m - 1];
										prevMicroIdx = m - 1;
										break;
									}
								}
								//如果当前微连的起点小于上一个微连的终点，则将上一个微连变成正常段
								if (prevMicroIdx != UINT64_MAX)
								{
									double prevMicroEndDist = distance(orgSec.start, prevMicro.end, orgSec);
									double curMicroStartDist = distance(orgSec.start, info.second, orgSec);
									if (curMicroStartDist - prevMicroEndDist < 1e-3)
									{
										sections[prevMicroIdx].pathType = (INNER::PathType)(sections[prevMicroIdx].pathType - 10);
										sections[prevMicroIdx].end = info.second;
										sec.start = info.second;
									}
								}
							}

							//添加前段
							section = sec;
							section.end = info.second;
							sections.push_back(section);

							//如果前段长度为0，则删除
							if (distance(sections.back()) < 1e-6)
							{
								sections.pop_back();
							}

							//添加微连段
							double dist = distance(section);
							if (dist + g_microSetting.microLength > secLength)
							{
								delta = dist + g_microSetting.microLength - secLength;
								section.start = info.second;
								section.end = sec.end;

                            pathType = section.pathType;
                            pathType += 10;
                            section.pathType = (INNER::PathType)pathType;
                            sections.push_back(section);
                        }
                        else
                        {
                            section = sec;
                            section.start = info.second;
                            getMidPoint(section.start, section.end, section.center, section.pathType, g_microSetting.microLength, section.end);

                            pathType = section.pathType;
                            pathType += 10;
                            section.pathType = (INNER::PathType)pathType;
                            sections.push_back(section);

								section = sec;
								section.start = sections.back().end;
								sections.push_back(section);
							}
						}
						else
						{
							sections.push_back(sec);
						}


						//删除已处理的微连点
						microInfos.erase(microInfos.begin());
						//如果下一个微连点不在此段上，则继续计算下一段，否则继续在此段上计算
						if (!microInfos.empty() && !sections.empty())
						{
							if (microInfos[0].first == j)
							{
								sec.start = sections.back().start;
								sections.pop_back();
								--j;
								calcLimit = false;
								continue;
							}
						}
						calcLimit = true;
					}
				}
				else
				{
					if (secLength > delta)
					{
						section = sec;
						getMidPoint(sec.start, sec.end, sec.center, sec.pathType, delta, section.end);

                        pathType = section.pathType;
                        pathType += 10;
                        section.pathType = (INNER::PathType)pathType;
                        sections.push_back(section);

						sec.start = section.end;
						j -= 1;
						delta = 0.0;
					}
					else
					{
						section = sec;
						pathType = section.pathType;
						pathType += 10;
						section.pathType = (INNER::PathType)pathType;
						sections.push_back(section);
						delta -= secLength;
					}
				}
			}
			//起点修改至微连处
			if (g_microSetting.microToStart && isClosedEnt)
			{
				//遍历所有段，找到微连后的起点段
				size_t idx = SIZE_MAX;
				for (size_t j = 0; j < sections.size(); ++j)
				{
					if (sections[j].pathType >= 10 && sections[j].pathType < 100)
					{
						idx = j;
					}
					else
					{
						if (idx != SIZE_MAX)
						{
							break;
						}
					}
				}
				idx += 1;
				if (idx == sections.size()) idx = 0;
				if (idx != 0)
				{
					std::deque<INNER::Section> temp;
					//从idx开始依次将sections里的元素放入temp，如果idx到了sections的最大值，则从0开始，直到将
					//sections里的元素全部放入temp
					for (size_t j = 0; j < sections.size(); ++j)
					{
						temp.push_back(sections[idx]);
						idx += 1;
						if (idx >= sections.size())
						{
							idx = 0;
						}
					}
					sections = temp;
				}
			}

            //检测每段线是否首尾相连，如果不相连则丢掉这段线
            {
                std::deque<INNER::Section> temp;
                for (size_t i = 0; i < sections.size(); i++)
                {
                    if (i != 0)
                    {
                        if (distance(sections[i].start, temp.back().end) > 1e-3)
                        {
                            if (i != sections.size() - 1)
                            {
                                sections[i + 1].start = temp.back().end;
                            }
                            continue;
                        }
                    }
                    temp.push_back(sections[i]);
                }
                sections = temp;
            }

            //最后一段缺口用微连工艺的线段填充
            if (isClosedEnt)
            {
                if (distance(sections.back().end, sections[0].start) > 1e-3)
                {
                    INNER::Section section;
                    section.pathType = sections.back().pathType;
                    int pathType = section.pathType;
                    pathType += 10;
                    section.pathType = (INNER::PathType)pathType;
                    section.center = sections.back().center;
                    section.start = sections.back().end;
                    section.end = sections[0].start;
                    sections.push_back(section);
                }
            }

            ent.sections = sections;
        }
    }

	//如果微连要添加引线
	for (size_t i = low; i <= high; ++i)
	{
		if (g_microSetting.addLead == 1 || g_microSetting.microToStart)
		{
			//变换图形
			std::vector<INNER::Point> leadInPoints;
			std::vector<size_t> leadInSecIdxs;
			bool isClosedEnt = false;
			auto& ent = g_rawData->entities[i];
			//区分内外膜
			isInner = 0;
			if (ent.color < -1)
			{
				ent.color += 2;
			}
			if (ent.color != -1 && ent.color % 2 == 0)
			{
				isInner = 1;
			}
			//找出所有微连点
			leadInPoints.clear();
			for (size_t j = 0; j < ent.sections.size(); ++j)
			{
				auto& sec = ent.sections[j];
				if (sec.pathType >= 10 && sec.pathType < 100)
				{
					//如果上一段是微连段，则不添加此微连点
					if (j > 0)
					{
						if (ent.sections[j - 1].pathType >= 10 && ent.sections[j - 1].pathType < 100)
						{
							continue;
						}
					}
					//微连段
					leadInPoints.push_back(sec.end);
					leadInSecIdxs.push_back(j);
				}
			}
			//检测是否是封闭图形
			isClosedEnt = false;
			if (ent.sections.size() > 1)
			{
				if (distance(ent.sections[0].start, ent.sections.back().end) < 1e-5)
				{
					isClosedEnt = true;
				}
			}
			std::deque<std::deque<INNER::Section>> leadIns;
			std::deque<INNER::Section> leadInSecs;
			//如果勾选了自动修改微连至起点处，并且原图形有引入线，则删除leadInPoints的最后一个元素
			if (g_microSetting.microToStart && g_isEntHaveLeadIn[i] == 1)
			{
				if (!leadInPoints.empty()) leadInPoints.pop_back();
				if (!leadInSecIdxs.empty()) leadInSecIdxs.pop_back();
			}
			//在所有微连点处添加引线
			if (g_microSetting.addLead == 1)
			{
				for (size_t j = 0; j < leadInPoints.size(); ++j)
				{
					auto& leadInPoint = leadInPoints[j];
					auto& leadInSecIdx = leadInSecIdxs[j];
					leadInSecIdx += 1;
					if (leadInSecIdx == ent.sections.size()) leadInSecIdx = 0;
					leadInSecs = getLeadInSecs(leadInPoint, ent, leadInSecIdx, isClosedEnt, isInner, i);
					if (!leadInSecs.empty())
					{
						int pathType = 0;
						for (auto& leadSec : leadInSecs)
						{
							pathType = leadSec.pathType;
							pathType += 1000;
							leadSec.pathType = (INNER::PathType)pathType;
						}
						leadIns.push_back(leadInSecs);
					}
				}
			}
			std::deque<INNER::Section> tempSecs;
			for (size_t j = 0; j < ent.sections.size(); j++)
			{
				auto& sec = ent.sections[j];
				tempSecs.push_back(sec);
				if (sec.pathType >= 10 && sec.pathType < 100)//如果是微连段
				{
					if (!leadIns.empty())
					{
						//如果添加的引线终点刚好是轮廓的起点，则将此引线放到最轮廓最前面
						if (leadIns.front().back().end == tempSecs.front().start)
						{
							tempSecs.insert(tempSecs.begin(), leadIns.front().begin(), leadIns.front().end());
						}
						else
						{
							tempSecs.insert(tempSecs.end(), leadIns.front().begin(), leadIns.front().end());
						}
						
						leadIns.pop_front();
					}
				}
			}
			//如果勾选了自动修改微连至起点处，并且原图形有引入线，则需要在轮廓头添加引入线
			if (g_microSetting.microToStart && g_isEntHaveLeadIn[i] == 1)
			{
				INNER::Point leadInPoint = tempSecs.front().start;
				uint64_t leadInSecIdx = 0;
				auto leadInSecs = getLeadInSecs(leadInPoint, ent, leadInSecIdx, isClosedEnt, isInner, i);
				if (!leadInSecs.empty())
				{
					int pathType = 0;
					for (auto& leadSec : leadInSecs)
					{
						pathType = leadSec.pathType;
						pathType += 1000;
						leadSec.pathType = (INNER::PathType)pathType;
					}
				}
				tempSecs.insert(tempSecs.begin(), leadInSecs.begin(), leadInSecs.end());
			}

			//如果勾选了自动修改微连至起点处，并且原图形有引出线，则需要在轮廓末尾添加引出线
			if (g_microSetting.microToStart && g_isEntHaveLeadOut[i] == 1)
			{
				INNER::Point leadOutPoint = tempSecs.back().end;
				uint64_t leadOutSecIdx = tempSecs.size() - 1;
				auto leadOutSecs = getLeadOutSecs(leadOutPoint, ent, leadOutSecIdx, isClosedEnt, isInner, i);
				if (!leadOutSecs.empty())
				{
					int pathType = 0;
					for (auto& leadSec : leadOutSecs)
					{
						pathType = leadSec.pathType;
						pathType += 2000;
						leadSec.pathType = (INNER::PathType)pathType;
					}
				}
				tempSecs.insert(tempSecs.end(), leadOutSecs.begin(), leadOutSecs.end());
			}

			ent.sections = tempSecs;
		}
	}
}

//微连入口
void addMicroThread()
{
	// 初始化GDI+
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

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

	if (g_entities.entities.empty())
	{
		GdiplusShutdown(gdiplusToken);
		g_addMicroProgress = (uint64_t)g_data;
		return;
	}

	std::deque<std::deque<FILE_OUTPUT::Section>> leadIn;
	std::deque<std::deque<FILE_OUTPUT::Section>> leadOut;
	std::deque<std::deque<FILE_OUTPUT::Section>> ringCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> overCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> coldPoint;
	std::deque<FILE_OUTPUT::Section> leadInLines;
	std::deque<FILE_OUTPUT::Section> leadOutLines;
	std::deque<FILE_OUTPUT::Section> ring;
	std::deque<FILE_OUTPUT::Section> overOutLines;
	std::deque<FILE_OUTPUT::Section> cpts;


	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	uint64_t id = 0;
	if (g_isEntHaveLeadIn) delete[] g_isEntHaveLeadIn;
	if (g_isEntHaveLeadOut) delete[] g_isEntHaveLeadOut;
	g_isEntHaveLeadIn = new uint8_t[g_entities.entities.size()];
	g_isEntHaveLeadOut = new uint8_t[g_entities.entities.size()];
	memset(g_isEntHaveLeadIn, 0, g_entities.entities.size());
	memset(g_isEntHaveLeadOut, 0, g_entities.entities.size());
	bool normalLineStart = false;
	for (auto& ent : g_entities.entities)
	{
		normalLineStart = false;
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		entity.id = id;
		id += 1;
		leadInLines.clear();
		leadOutLines.clear();
		ring.clear();
		overOutLines.clear();
		cpts.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			if (iPathType >= 2000)
			{
				g_isEntHaveLeadOut[id - 1] = 1;
				leadOutLines.push_back(sec);
				continue;
			}
			else if (iPathType >= 1000)
			{
				if (!normalLineStart)
				{
					g_isEntHaveLeadIn[id - 1] = 1;
					leadInLines.push_back(sec);
				}
				continue;
			}
			else if (iPathType >= 300)// 冷却点
			{
				cpts.push_back(sec);
				continue;
			}
			else if (iPathType >= 200)// 过切
			{
				overOutLines.push_back(sec);
				continue;
			}
			else if (iPathType >= 100)// 环切
			{
				ring.push_back(sec);
				continue;
			}
			normalLineStart = true;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		leadIn.push_back(leadInLines);
		leadOut.push_back(leadOutLines);
		ringCut.push_back(ring);
		overCut.push_back(overOutLines);
		coldPoint.push_back(cpts);
		g_rawData->entities.push_back(entity);
	}

	//如果勾选了微连处添加引线，或自动修改微连至起点处，则清空leadIn和leadOut
	if (g_microSetting.microToStart)
	{
		leadIn.clear();
		leadOut.clear();
	}

    writeData(L"d:\\addMicro(IN).cam", g_entities.entities);

    //保存参数
    {
        Buffer buffer(sizeof(Micro));
        memcpy(buffer.addr, &(g_microSetting), sizeof(Micro));

        std::string stdStr = ws2s(L"d:\\microSetting.cam");
        std::wstring stdStrW = L"d:\\microSetting.cam";
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif

        DeleteFile(cStr);

        writeBinaryFile(L"d:\\microSetting.cam", buffer);
        buffer.destroy();
    }

	//简化节点
	simplifyRawData();

	//填充内外膜信息
	fillInHierarchy();

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

    //填充最大最小值
    fillInBounds(g_rawData);

	g_curAddMicroPg = 0.0;
	g_tolAddMicroPg = g_rawData->entities.size();
	
	std::thread trd1(admcThread1);
	std::thread trd2(admcThread2);
	std::thread trd3(admcThread3);
	std::thread trd4(admcThread4);
	std::thread trd5(admcThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	//简化节点
	simplifyRawData();

	{
		//将g_rawData->entities的元素按照id从小到大排序
		std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
			return a.id < b.id;
			});

        //将 g_rawData 转成 g_data
        g_data->entities.clear();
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
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }
    }

    //将引入线放回g_data
    if (leadIn.size() > 0)
    {
        for (size_t i = 0; i < leadIn.size(); i++)
        {
            if (leadIn[i].size() > 0)
            {
                g_data->entities[i].sections.insert(g_data->entities[i].sections.begin(), leadIn[i].begin(), leadIn[i].end());
            }
        }
    }

	//将过切放回g_data
	if (overCut.size() > 0)
	{
		for (size_t i = 0; i < overCut.size(); i++)
		{
			if (overCut[i].size() > 0)
			{
				g_data->entities[i].sections.insert(g_data->entities[i].sections.end(), overCut[i].begin(), overCut[i].end());
			}
		}
	}

	//将引出线放回g_data
	if (leadOut.size() > 0)
	{
		for (size_t i = 0; i < leadOut.size(); i++)
		{
			if (leadOut[i].size() > 0)
			{
				g_data->entities[i].sections.insert(g_data->entities[i].sections.end(), leadOut[i].begin(), leadOut[i].end());
			}
		}
	}

	//将环切放回g_data
	putRingCutBack(ringCut);

	//将冷却点放回g_data
	putCoolingPointsBack(coldPoint);

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\addMicro(OUT).cam", g_data->entities);

    g_addMicroProgress = (uint64_t)g_data;
}

void addMicro(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    auto pSetting = (LeadSetting*)g_leadSettingAddr;
    g_leadSettings.clear();
    LeadSetting setting;
    for (size_t i = 0; i < g_entities.entities.size(); i++)
    {
        memcpy(&setting, pSetting + i, sizeof(LeadSetting));
        g_leadSettings.push_back(setting);
    }
    g_addMicroProgress = 0;
    std::thread trd(addMicroThread);
    trd.detach();
}

uint64_t addMicroProgress()
{
    return g_addMicroProgress;
}

void rmvDupProcess(uint64_t low, uint64_t high);
void rmvDupThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvDupProcess(low, high);
}
void rmvDupThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvDupProcess(low, high);
}
void rmvDupThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvDupProcess(low, high);
}
void rmvDupThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvDupProcess(low, high);
}
void rmvDupThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvDupProcess(low, high);
}

void rmvTinyProcess(uint64_t low, uint64_t high);
void rmvTinyThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvTinyProcess(low, high);
}
void rmvTinyThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvTinyProcess(low, high);
}
void rmvTinyThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvTinyProcess(low, high);
}
void rmvTinyThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvTinyProcess(low, high);
}
void rmvTinyThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	rmvTinyProcess(low, high);
}
void rmvTinyProcess(uint64_t low, uint64_t high)
{
    for (size_t i = low; i <= high; i++)
    {
        g_rmvPgLock.lock();
        g_curRmvTinyPg += 1;
        g_rmvTinyProgress = (uint64_t)(g_curRmvTinyPg / g_tolRmvTinyPg * 100);
        g_rmvPgLock.unlock();
        fillInBounds(g_rawData->entities[i]);
        if (g_rawData->entities[i].ptUpperRight.x - g_rawData->entities[i].ptBottomLeft.x < g_rmvtnyPrecison &&
            g_rawData->entities[i].ptUpperRight.y - g_rawData->entities[i].ptBottomLeft.y < g_rmvtnyPrecison)
        {
            continue;
        }
        else
        {
            g_rmvTnyLock.lock();
            g_tempData->entities.push_back(g_rawData->entities[i]);
            g_rmvTnyLock.unlock();
        }
    }
}

//去除重复线算法入口
void rmvDupProcess(uint64_t low, uint64_t high)
{
	FILE_OUTPUT::Section section;
	FILE_OUTPUT::Entity entity;
	std::vector<INNER::Point> checkPoints;
	std::deque<INNER::Section> sections;
	double tolLength = 0.0;
	double uintLength = 0.0;
	std::vector<uint64_t> entIdxs;
	uint64_t rmvDupProgress = 0;
	for (size_t i = low; i <= high; ++i)
	{
		g_rmvPgLock.lock();
		g_curRmvEntPg += 1;
		rmvDupProgress = (uint64_t)(g_curRmvEntPg / g_tolRmvEntPg * 100);
		if (rmvDupProgress > 99) rmvDupProgress = 99;
		if (rmvDupProgress < g_rmvDupProgress) rmvDupProgress = g_rmvDupProgress;
		g_rmvDupProgress = rmvDupProgress;
		g_rmvPgLock.unlock();

		// 边界检查：跳过空实体
		if (g_rawData->entities[i].sections.empty()) continue;

		// 优化：提前计算 tolLength，避免内层循环重复计算
		tolLength = distance(g_rawData->entities[i].sections);
		if (tolLength < 1e-2) continue;

		entIdxs = getBlockEntities(g_rawData->entities[i], m_orgBlockMap);
		std::deque<INNER::Entity> ents;
		INNER::Entity ent = g_rawData->entities[i];
		for (const auto& entIdx : entIdxs)
		{
			if (entIdx < i)
			{
				// 边界检查：跳过空目标实体
				if (g_rawData->entities[entIdx].sections.empty()) continue;

				// 优化：使用 const 引用避免不必要的拷贝
				const auto& targetEnt = g_rawData->entities[entIdx];
				INNER::Section left;
				INNER::Section right;
				bool isContinuous = false;
				if (distance(targetEnt.sections[0].start, g_rawData->entities[i].sections[0].end) < 1e-5)
				{
					left = g_rawData->entities[i].sections[0];
					right = targetEnt.sections[0];
					isContinuous = true;
				}
				else if (distance(targetEnt.sections[0].end, g_rawData->entities[i].sections[0].start) < 1e-5)
				{
					left = targetEnt.sections[0];
					right = g_rawData->entities[i].sections[0];
					isContinuous = true;
				}
				if (isContinuous)
				{
					bool doContinue = true;
					if (left.getPathType() != INNER::LINE || right.getPathType() != INNER::LINE)
					{
						if (left.getPathType() != INNER::LINE && right.getPathType() != INNER::LINE)
						{
							//如果两段是连在一起的几乎重叠的圆弧，则执行去除重复线逻辑
							if (distance(left.center, right.center) < 1e-2)
							{
								if (left.start == right.end || left.end == right.start)
								{
									doContinue = false;
								}
							}
							if (doContinue) continue;
						}
						else
						{
							//如果两段是连在一起且几乎重叠的段，则执行去除重复线逻辑
							double angle = getCornerAngle(left, right);
							if (angle > 10) continue;
						}
					}
					else
					{
						//如果两段是连在一起且几乎重叠的直线，则执行去除重复线逻辑
						double angle = getCornerAngle(left, right);
						if (angle > 10) continue;
					}
				}

				uintLength = tolLength * 0.01;
				if (uintLength < 0.01) uintLength = 0.01;
				if (uintLength > tolLength) uintLength = tolLength;
				sections = cutEntToLines(g_rawData->entities[i].sections, uintLength, false, true);

				checkPoints.clear();
				for (uint64_t idx = 0; idx != sections.size(); ++idx)
				{
					if (idx == 0)
					{
						checkPoints.push_back(sections[idx].start);
					}
					checkPoints.push_back(sections[idx].end);
				}

				uint64_t dupCount = 0;
				INNER::Point entrancePoint;
				INNER::Point exitPoint;
				uint64_t dupRatio = 2;
				uint64_t secIdx = 0;
				double fixX = 0.0;
				double fixY = 0.0;
				std::vector<std::pair<INNER::Point, INNER::Point>> eraseSecs;
				uint64_t lastSecIdx = 0;
				INNER::Point lastCheckPoint{ DBL_MAX, DBL_MAX };  // 显式初始化
				bool isOn = false;
				double nearDist = 0.0;
				for (auto& checkPoint : checkPoints)
				{
					//secIdx = isPointOnEntity(checkPoint, targetEnt, g_rmvDupTol);
					nearDist = getNearestPoint(checkPoint, targetEnt.sections[0], fixX, fixY);
					if (/*secIdx == SIZE_MAX*/nearDist > g_rmvDupTol)
					{
						if (isOn)
						{
							if (dupCount > dupRatio)
							{
								fixX = 0.0;
								fixY = 0.0;
								getNearestPoint(checkPoint, targetEnt.sections[lastSecIdx], fixX, fixY);
								exitPoint = INNER::Point{ fixX, fixY };
								eraseSecs.push_back(std::pair<INNER::Point, INNER::Point>(entrancePoint, exitPoint));
							}
							dupCount = 0;
							isOn = false;
						}
					}
					else
					{
						if (isOn)
						{
							dupCount += 1;
						}
						else
						{
							fixX = 0.0;
							fixY = 0.0;
							if (Equal_Float(lastCheckPoint.x, DBL_MAX))
							{
								lastCheckPoint = checkPoint;
							}
							getNearestPoint(lastCheckPoint, targetEnt.sections[secIdx], fixX, fixY);
							entrancePoint = INNER::Point{ fixX, fixY };
							dupCount += 1;
							isOn = true;
						}
					}
					lastSecIdx = secIdx;
					lastCheckPoint = checkPoint;
				}
				if (isOn && dupCount > dupRatio)
				{
					exitPoint = checkPoints.back();
					eraseSecs.push_back(std::pair<INNER::Point, INNER::Point>(entrancePoint, exitPoint));
				}

                ent = g_rawData->entities[i];
                uint64_t entranceIdx = 0;
                uint64_t exitIdx = 0;
                for (const auto& eraseSec : eraseSecs)
                {
                    if (distance(eraseSec.first, eraseSec.second) < 1e-4)
                    {
                        continue;
                    }
                    ent.sections.clear();
                    //uint64_t entranceIdx = isPointOnEntity(eraseSec.first, g_rawData->entities[i], 1);
                    nearDist = getNearestPoint(eraseSec.first, g_rawData->entities[i].sections[0], fixX, fixY);
                    if (/*entranceIdx != UINT64_MAX*/nearDist < g_rmvDupTol)
                    {
                        getNearestPoint(eraseSec.first, g_rawData->entities[i].sections[entranceIdx], fixX, fixY);
                        entrancePoint = INNER::Point{ fixX, fixY };
						if (distance(entrancePoint, g_rawData->entities[i].sections[entranceIdx].start) < 1e-3)
						{
							entrancePoint = g_rawData->entities[i].sections[entranceIdx].start;
						}
						ent.sections.insert(ent.sections.begin(), g_rawData->entities[i].sections.begin(), g_rawData->entities[i].sections.begin() + entranceIdx + 1);
						ent.sections.back().end = entrancePoint;
						if (distance(g_rawData->entities[i].sections.back().end, entrancePoint) > 1e-3)
						{
							fillInBounds(ent);
							if (ent.ptUpperRight.x - ent.ptBottomLeft.x > g_rmvDupTol ||
								ent.ptUpperRight.y - ent.ptBottomLeft.y > g_rmvDupTol)
							{
								ents.push_back(ent);
							}
						}

                        //uint64_t exitIdx = isPointOnEntity(eraseSec.second, g_rawData->entities[i], 1);
                        nearDist = getNearestPoint(eraseSec.second, g_rawData->entities[i].sections[0], fixX, fixY);
                        if (/*exitIdx != UINT64_MAX*/nearDist < g_rmvDupTol)
                        {
                            getNearestPoint(eraseSec.second, g_rawData->entities[i].sections[exitIdx], fixX, fixY);
                            exitPoint = INNER::Point{ fixX, fixY };
                            if (distance(exitPoint, g_rawData->entities[i].sections[entranceIdx].end) < 1e-3)
                            {
                                exitPoint = g_rawData->entities[i].sections[entranceIdx].end;
                            }
                            if (g_rawData->entities[i].sections[0].end != entrancePoint || entrancePoint != exitPoint)
                            {
                                g_rawData->entities[i].sections.erase(g_rawData->entities[i].sections.begin(), g_rawData->entities[i].sections.begin() + exitIdx);
                                g_rawData->entities[i].sections[0].start = exitPoint;
                            }
                            fillInBounds(g_rawData->entities[i]);
                            if (g_rawData->entities[i].ptUpperRight.x - g_rawData->entities[i].ptBottomLeft.x < g_rmvDupTol &&
                                g_rawData->entities[i].ptUpperRight.y - g_rawData->entities[i].ptBottomLeft.y < g_rmvDupTol)
                            {
                                g_rawData->entities[i].sections[0].start = g_rawData->entities[i].sections[0].end;
                            }
                        }
                    }
                }
            }
        }
        ents.push_back(g_rawData->entities[i]);
        std::deque<INNER::Entity> validEnts;

		for (const auto& ent : ents)
		{
			if (distance(ent.sections) > 1e-3)
			{
				validEnts.push_back(ent);
			}
		}
		for (const auto& ent : validEnts)
		{
			g_rmvLock.lock();
			entity.color = ent.iImgFlag;
			entity.layer = ent.layer;
			entity.sections.clear();
			for (const auto& sec : ent.sections)
			{
				memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
				entity.sections.push_back(section);
			}
			g_dupData->entities.push_back(entity);
			g_rmvLock.unlock();
		}
	}
}

void smpfyNodeThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smpfyProcess(low, high);
}
void smpfyNodeThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smpfyProcess(low, high);
}
void smpfyNodeThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smpfyProcess(low, high);
}
void smpfyNodeThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smpfyProcess(low, high);
}
void smpfyNodeThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	smpfyProcess(low, high);
}
void smpfyProcess(uint64_t low, uint64_t high)
{
	for (size_t i = low; i <= high; i++)
	{
		simplifyEnt(g_rawData->entities[i]);
		g_rawData->entities[i].sections = fitSectionToArcs(g_rawData->entities[i].sections, i);
		//强制让每段线接近的线首尾相连
		double dist = 0.0;
		auto size = g_rawData->entities[i].sections.size();
		size_t refId = 0;
		for (size_t j = 0; j < size; j++)
		{
			if (j == 0) refId = size - 1;
			else refId = j - 1;
			dist = distance(g_rawData->entities[i].sections[j].start, g_rawData->entities[i].sections[refId].end);
			if (dist < 1e-2)
			{
				g_rawData->entities[i].sections[j].start = g_rawData->entities[i].sections[refId].end;
			}
		}
	}
}

std::deque<std::deque<INNER::Section>> g_rmvLeadIn;
std::deque<std::deque<INNER::Section>> g_rmvLeadOut;
std::mutex g_rmvAddLeadInLock;
std::mutex g_rmvAddLeadOutLock;
void resetLeadProcess(uint64_t low, uint64_t high);
void resetLeadThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	resetLeadProcess(low, high);
}
void resetLeadThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	resetLeadProcess(low, high);
}
void resetLeadThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	resetLeadProcess(low, high);
}
void resetLeadThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	resetLeadProcess(low, high);
}
void resetLeadThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	resetLeadProcess(low, high);
}
void resetLeadProcess(uint64_t low, uint64_t high)
{
	INNER::Point checkPoint;
	for (size_t i = low; i <= high; i++)
	{
		auto& ent = g_rawData->entities[i];
		g_rmvAddLeadInLock.lock();
		for (size_t j = 0; j < g_rmvLeadIn.size(); j++)
		{
			//看看 g_rmvLeadIn[j] 的终点是否在 ent 上
			checkPoint = g_rmvLeadIn[j].back().end;
			if (isPointOnEntity(checkPoint, ent) != UINT64_MAX)
			{
				//如果在，则先改变原图形的起点位置，然后将 g_rmvLeadIn[j] 插入 ent.sections 的开头
				resetStartPoint(ent, checkPoint);
				ent.sections.insert(ent.sections.begin(), g_rmvLeadIn[j].begin(), g_rmvLeadIn[j].end());
				//然后从 g_rmvLeadIn 中删除该引入线
				g_rmvLeadIn.erase(g_rmvLeadIn.begin() + j);
				break;
			}
		}
		g_rmvAddLeadInLock.unlock();
		g_rmvAddLeadOutLock.lock();
		for (size_t j = 0; j < g_rmvLeadOut.size(); j++)
		{
			//看看 g_rmvLeadOut[j] 的起点是否在 ent 上
			checkPoint = g_rmvLeadOut[j].front().start;
			if (isPointOnEntity(checkPoint, ent) != UINT64_MAX)
			{
				//将 g_rmvLeadOut[j] 插入 ent.sections 的结尾
				ent.sections.insert(ent.sections.end(), g_rmvLeadOut[j].begin(), g_rmvLeadOut[j].end());
				//然后从 g_rmvLeadOut 中删除该引出线
				g_rmvLeadOut.erase(g_rmvLeadOut.begin() + j);
				break;
			}
		}
		g_rmvAddLeadOutLock.unlock();
	}
}

void resetLead(const std::deque<std::deque<FILE_OUTPUT::Section>>& leadIn, 
			   const std::deque<std::deque<FILE_OUTPUT::Section>>& leadOut)
{
	g_rawData->entities.clear();
	//将 g_data 转成 g_rawData
	INNER::Section section;
	INNER::Entity entity;
	for (auto& ent : g_data->entities)
	{
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}

	std::deque<std::deque<INNER::Section>> rmvLeadIn;
	std::deque<std::deque<INNER::Section>> rmvLeadOut;
	std::deque<INNER::Section> secs;
	INNER::Section sec;
	for (const auto& leadInLine : leadIn)
	{
		if (!leadInLine.empty())
		{
			secs.clear();
			for (const auto& secOut : leadInLine)
			{
				memcpy(&sec, &secOut, sizeof(FILE_OUTPUT::Section));
				secs.push_back(sec);
			}
			rmvLeadIn.push_back(secs);
		}
	}
	for (const auto& leadOutLine : leadOut)
	{
		if (!leadOutLine.empty())
		{
			secs.clear();
			for (const auto& secOut : leadOutLine)
			{
				memcpy(&sec, &secOut, sizeof(FILE_OUTPUT::Section));
				secs.push_back(sec);
			}
			rmvLeadOut.push_back(secs);
		}
	}
	g_rmvLeadIn = rmvLeadIn;
	g_rmvLeadOut = rmvLeadOut;

	std::thread trd1(resetLeadThread1);
	std::thread trd2(resetLeadThread2);
	std::thread trd3(resetLeadThread3);
	std::thread trd4(resetLeadThread4);
	std::thread trd5(resetLeadThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	//将 g_rawData 转成 g_data
	g_data->entities.clear();
	FILE_OUTPUT::Entity outEntity;
	FILE_OUTPUT::Section outSection;
	for (const auto& ent : g_rawData->entities)
	{
		outEntity.color = ent.color;
		outEntity.layer = ent.layer;
		outEntity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&outSection, &sec, sizeof(FILE_OUTPUT::Section));
			outEntity.sections.push_back(outSection);
		}
		g_data->entities.push_back(outEntity);
	}
}

//去除重复线入口
void rmvDupThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    uint64_t lastSize = 0;

    writeData(L"d:\\rmvDup(IN).cam", g_entities.entities);

	std::deque<std::deque<FILE_OUTPUT::Section>> leadIn;
	std::deque<std::deque<FILE_OUTPUT::Section>> leadOut;
	std::deque<FILE_OUTPUT::Section> leadInLines;
	std::deque<FILE_OUTPUT::Section> leadOutLines;

    bool firstRun = true;
    while (true)
    {
        if (g_data)
        {
            for (auto& layer : g_data->layers)
            {
                delete[] layer.layerName;
            }
            delete g_data;
        }
        g_data = new FileData();
        if (g_dupData)
        {
            for (auto& layer : g_dupData->layers)
            {
                delete[] layer.layerName;
            }
            delete g_dupData;
        }
        g_dupData = new FileData();
        if (g_rawData) delete g_rawData;
        g_rawData = new INNER::FileData();

		if (g_entities.entities.empty())
		{
			GdiplusShutdown(gdiplusToken);
			g_rmvDupProgress = (uint64_t)g_data;
			return;
		}

		//简化节点
		{
			INNER::Section section;
			INNER::Entity entity;
			bool normalLineStart = false;
			for (auto& ent : g_entities.entities)
			{
				normalLineStart = false;
				ent = circleToArcs(ent);
				entity.color = ent.color;
				entity.layer = ent.layer;
				entity.sections.clear();
				leadOutLines.clear();
				leadInLines.clear();
				for (const auto& sec : ent.sections)
				{
					memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
					if (firstRun)
					{
						if (section.pathType >= 2000)// 引出线
						{
							leadOutLines.push_back(sec);
							continue;
						}
						else if (section.pathType >= 1000)// 引入线
						{
							if (!normalLineStart)
							{
								leadInLines.push_back(sec);
							}
							continue;
						}
						normalLineStart = true;
					}
					entity.sections.push_back(section);
				}
				if (firstRun)
				{
					leadIn.push_back(leadInLines);
					leadOut.push_back(leadOutLines);
				}
				g_rawData->entities.push_back(entity);
			}

			if (firstRun)
			{
				firstRun = false;
				
				std::thread trda(smpfyNodeThread1);
				std::thread trdb(smpfyNodeThread2);
				std::thread trdc(smpfyNodeThread3);
				std::thread trdd(smpfyNodeThread4);
				std::thread trde(smpfyNodeThread5);
				trda.join();
				trdb.join();
				trdc.join();
				trdd.join();
				trde.join();
			}
		}
		auto tempData = *g_rawData;
		g_rawData->entities.clear();
		

		//将 tempData 转成 g_rawData
		INNER::Section section;
		INNER::Entity entity;
		int32_t imgFlag = 0;
		double minDist = DBL_MAX;
		double dist = 0.0;
		for (auto& ent : tempData.entities)
		{
			//ent = circleToArcs(ent);
			entity.color = ent.color;
			entity.layer = ent.layer;
			for (const auto& sec : ent.sections)
			{
				entity.sections.clear();
				memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
				if (section.getPathType() != INNER::PathType::DOT)
				{
					dist = distance(section);
					if (dist < minDist) minDist = dist;
				}
				entity.sections.push_back(section);
				imgFlag += 1;
				entity.iImgFlag = imgFlag;
				g_rawData->entities.push_back(entity);
			}
        }
		lastSize = g_rawData->entities.size();

        //修改去重公差
        if (minDist < g_rmvDupTol) g_rmvDupTol = minDist;

        //填充最大最小值
        fillInBounds(g_rawData);

        //填充网格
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

        for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
        {
            m_orgBlockMap[i].clear();
        }

		std::thread trd1(addMapBlkThread1);
		std::thread trd2(addMapBlkThread2);
		std::thread trd3(addMapBlkThread3);
		std::thread trd4(addMapBlkThread4);
		std::thread trd5(addMapBlkThread5);
		trd1.join();
		trd2.join();
		trd3.join();
		trd4.join();
		trd5.join();

        g_tolRmvEntPg = g_rawData->entities.size();
		g_curRmvEntPg = 0.0;
		//重复线算法开始
		std::thread trd6(rmvDupThread1);
		std::thread trd7(rmvDupThread2);
		std::thread trd8(rmvDupThread3);
		std::thread trd9(rmvDupThread4);
		std::thread trd0(rmvDupThread5);
		trd6.join();
		trd7.join();
		trd8.join();
		trd9.join();
		trd0.join();

		//将g_dupData->entities的元素按照color从小到大排序
		std::sort(g_dupData->entities.begin(), g_dupData->entities.end(), [](const FILE_OUTPUT::Entity& a, const FILE_OUTPUT::Entity& b) {
			return a.color < b.color;
			});

		if (g_dupData->entities.size() == lastSize)
		{
			break;
		}
		else
		{
			g_entities.entities = g_dupData->entities;
		}
	}
	g_rmvDupProgress = 99;

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

    g_mrgcrvPrecison = g_rmvDupTol;
    mergeCurve((uint64_t)g_dupData);
	uint64_t mergeCurvePg = 0.0;
	while (true)
	{
		mergeCurvePg = mergeCurveProgress();
		if (mergeCurvePg <= 100) Sleep(10);
		else break;
	}

    //如果有引线，则添加回去
    resetLead(leadIn, leadOut);

	g_rmvDupProgress = (uint64_t)g_data;

	writeData(L"d:\\rmvDup(OUT).cam", g_data->entities);
}

void rmvDup(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    g_rmvDupProgress = 0;
    std::thread trd(rmvDupThread);
    trd.detach();
}

uint64_t rmvDupProgress()
{
    return g_rmvDupProgress;
}

void rmvTinyThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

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
    if (g_tempData) delete g_tempData;
    g_tempData = new INNER::FileData();

	if (g_entities.entities.empty())
	{
		GdiplusShutdown(gdiplusToken);
		g_rmvTinyProgress = (uint64_t)g_data;
		return;
	}

	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}

    writeData(L"d:\\rmvTiny(IN).cam", g_entities.entities);

	//简化节点
	simplifyRawData();

	g_curRmvTinyPg = 0.0;
	g_tolRmvTinyPg = g_rawData->entities.size();
	//去除极小
	std::thread trda(rmvTinyThread1);
	std::thread trdb(rmvTinyThread2);
	std::thread trdc(rmvTinyThread3);
	std::thread trdd(rmvTinyThread4);
	std::thread trde(rmvTinyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

    {
        //将 g_rawData 转成 g_data
        g_data->entities.clear();
        FILE_OUTPUT::Section section;
        FILE_OUTPUT::Entity entity;
        for (const auto& ent : g_tempData->entities)
        {
            entity.color = ent.color;
            entity.layer = ent.layer;
            entity.sections.clear();
            for (const auto& sec : ent.sections)
            {
                memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }
    }

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\rmvTiny(OUT).cam", g_data->entities);

    g_rmvTinyProgress = (uint64_t)g_data;
}
void rmvTiny(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    g_rmvTinyProgress = 0;
    std::thread trd(rmvTinyThread);
    trd.detach();
}

uint64_t rmvTinyProgress()
{
    return g_rmvTinyProgress;
}


void simplyfyNodeThread()
{
	// 初始化GDI+
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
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
	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}
	writeData(L"d:\\simplyfyNode(IN).cam", g_entities.entities);

	std::thread trda(smpfyNodeThread1);
	std::thread trdb(smpfyNodeThread2);
	std::thread trdc(smpfyNodeThread3);
	std::thread trdd(smpfyNodeThread4);
	std::thread trde(smpfyNodeThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();
	{
		//将 g_rawData 转成 g_data
		g_data->entities.clear();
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
				entity.sections.push_back(section);
			}
			g_data->entities.push_back(entity);
		}
	}

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\simplyfyNode(OUT).cam", g_data->entities);

    g_simplyfyProgress = (uint64_t)g_data;
}

void simplyfyNode(uint64_t entities)
{
    g_entities = *(FileData*)entities;
    g_simplyfyProgress = 0;
    std::thread trd(simplyfyNodeThread);
    trd.detach();
}

uint64_t simplyfyNodeProgress()
{
    return g_simplyfyProgress;
}

void selSmlrProcess(uint64_t low, uint64_t high);
void selSmlrThread1()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(1, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	selSmlrProcess(low, high);
}
void selSmlrThread2()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(2, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	selSmlrProcess(low, high);
}
void selSmlrThread3()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(3, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	selSmlrProcess(low, high);
}
void selSmlrThread4()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(4, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	selSmlrProcess(low, high);
}
void selSmlrThread5()
{
	if (g_rawData->entities.empty())
	{
		return;
	}
	uint64_t low = 0;
	uint64_t high = 0;
	getMapBlkThreadRange(5, low, high);
	if (low == UINT64_MAX)
	{
		return;
	}
	selSmlrProcess(low, high);
}
//选择相似算法入口
void selSmlrProcess(uint64_t low, uint64_t high)
{
    double notSimilar = 0;
    INNER::Entity cutEnt;
    for (size_t i = low; i <= high; i++)
    {
        //将此图形打散成100段小线段
        cutEnt = g_rawData->entities[i];
        cutEnt.sections = cutEntToLines(cutEnt.sections, distance(cutEnt.sections) / 100, false, true);

        notSimilar = 0;
        double slope = 0.0;
        double angle = 0.0;
        INNER::Section lastSec;
        for (size_t j = 0; j < cutEnt.sections.size(); ++j)
        {
            auto& sec = cutEnt.sections[j];
            slope = getAngleWithXAxis(sec.start, sec.end);
            if (fabs(lastSec.start.x - DBL_MAX) < 1e-6)
            {
                angle = 0.0;
            }
            else
            {
                angle = getCornerAngle(lastSec, sec);
            }
            lastSec = sec;
            if (fabs(slope - g_similarEntXaxisAngle[j]) > g_selSmlrPrecision ||
                fabs(angle - g_similarEntAngle[j]) > g_selSmlrPrecision)
            {
                //如果不匹配，则不相似度+1
                notSimilar += 1;
            }
        }
        //如果不相似度小于一定值，则是相似图形
        if (notSimilar * 0.01 < 0.3)
        {
            g_rawData->entities[i].dReserved[0] = 1;
        }
    }
}

//选择相似入口
void selectSimilarThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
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
    //将 g_data 转成 g_rawData
    int iPathType = 0;
    INNER::Section section;
    INNER::Entity entity;
    uint64_t id = 0;
    for (auto& ent : g_entities.entities)
    {
        ent = circleToArcs(ent);
        entity.color = ent.color;
        entity.layer = ent.layer;
        entity.sections.clear();
        entity.id = id;
        id += 1;
        for (const auto& sec : ent.sections)
        {
            memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
            iPathType = section.pathType;
            //去除引入引出线
            if (iPathType >= 1000) continue;
            iPathType %= 10;
            section.pathType = (INNER::PathType)iPathType;
            entity.sections.push_back(section);
        }
        g_rawData->entities.push_back(entity);
    }
    writeData(L"d:\\selectSimilar(IN).cam", g_entities.entities);

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

    //根据ID获得参考图形
    g_similarEntXaxisAngle.clear();
    g_similarEntAngle.clear();
    auto refEnt = g_rawData->entities[g_similarEntId];
    //将参考图形打散成100段小线段
    refEnt.sections = cutEntToLines(refEnt.sections, distance(refEnt.sections) / 100, false, true);

	INNER::Section lastSec;
	//获得每一段和X轴的夹角和每一段和上一段的夹角
	for (const auto& sec : refEnt.sections)
	{
		g_similarEntXaxisAngle.push_back(getAngleWithXAxis(sec.start, sec.end));
		if (fabs(lastSec.start.x - DBL_MAX) < 1e-6)
		{
			g_similarEntAngle.push_back(0.0);
		}
		else
		{
			g_similarEntAngle.push_back(getCornerAngle(lastSec, sec));
		}
		lastSec = sec;
	}
	
	std::thread trd1(selSmlrThread1);
	std::thread trd2(selSmlrThread2);
	std::thread trd3(selSmlrThread3);
	std::thread trd4(selSmlrThread4);
	std::thread trd5(selSmlrThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

    {
        //将g_rawData->entities的元素按照id从小到大排序
        std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
            return a.id < b.id;
            });

        //将 g_rawData 转成 g_data
        g_data->entities.clear();
        FILE_OUTPUT::Section section;
        FILE_OUTPUT::Entity entity;
        for (const auto& ent : g_rawData->entities)
        {
            if (ent.dReserved[0] == 0) continue;
            entity.color = ent.color;
            entity.layer = ent.layer;
            entity.sections.clear();
            for (const auto& sec : ent.sections)
            {
                memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
            g_similarEntsOutput.push_back(ent.id);
        }
    }

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\selectSimilar(OUT).cam", g_data->entities);

    g_similarProgress = (uint64_t)&g_similarEntsOutput;
}

void selectSimilar(uint64_t entity, uint64_t entities)
{
    g_similarEntId = entity;
    g_entities = *(FileData*)entities;
    g_similarProgress = 0;
    g_similarEntsOutput.clear();
    std::thread trd(selectSimilarThread);
    trd.detach();
}

uint64_t selectSimilarProgress()
{
	return g_similarProgress;
}

//using Polygon1 = std::vector<INNER::Point>;
//
//std::vector<Polygon1> mergePolygons(const std::vector<Polygon1>& inputPolygons) {
//	Clipper clipper;
//	Paths subj;
//
//	// 缩放比例
//	const double scale = 100000.0;
//
//	// 将输入多边形转换为 Clipper 的 Path 类型（整数坐标）
//	for (const auto& poly : inputPolygons) {
//		Path p;
//		for (const auto& pt : poly) {
//			p.emplace_back(IntPoint((cInt)(pt.x * scale), (cInt)(pt.y * scale)));
//		}
//		subj.push_back(p);
//	}
//
//	// 添加输入多边形
//	clipper.AddPaths(subj, ptSubject, true);
//
//	// 执行并集运算，合并重叠部分
//	Paths solution;
//	clipper.Execute(ctUnion, solution, pftNonZero, pftNonZero);
//
//	// 处理结果，返回多边形的外轮廓
//	std::vector<Polygon1> result;
//	for (const auto& path : solution) {
//		Polygon1 poly;
//		for (const auto& ip : path) {
//			poly.push_back({ ip.X / scale, ip.Y / scale });
//		}
//		result.push_back(poly);
//	}
//
//	return result;
//}

// 判断点是否在多边形内
bool isPointInPolygon(const INNER::Point& pt, const std::vector<INNER::Point>& polygon) {
	int n = polygon.size();
	bool inside = false;

	for (int i = 0, j = n - 1; i < n; j = i++) {
		const INNER::Point& pi = polygon[i];
		const INNER::Point& pj = polygon[j];

		// 判断射线是否与边相交
		bool intersect = ((pi.y > pt.y) != (pj.y > pt.y)) &&
			(pt.x < (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x);
		if (intersect) {
			inside = !inside;
		}
	}
	return inside;
}

void fillInPointsType(const INNER::Entity& __ent, const INNER::Entity& __ref, std::map<std::string, PointInfo>& __ptSet, std::map<std::string, PointInfo>& __corssPtSet)
{
	PointInfo ptInfo;
	INNER::Point refPoint;
	std::string nextPtName;
	bool isOnEdge = false;
	//先检查A里面所有的点是否都在B里面，或者在B的边上
	for (size_t i = 0; i < __ent.sections.size(); i++)
	{
		ptInfo.nextPts.clear();
		isOnEdge = false;
		ptInfo.name = std::to_string(__ent.id) + "#" + std::to_string(i);
		ptInfo.point = __ent.sections[i].start;
		for (size_t j = 0; j < __ref.sections.size(); j++)
		{
			//检查点是否在参考图形的边上
			if (isPointOnSection(__ent.sections[i].start, __ref.sections[j], 1e-5))
			{
				ptInfo.type = 3; //在边上，算作交点
				if (ptInfo.nextPts.size() == 2)
				{
					ptInfo.nextPts.clear();
				}
				if (distance(__ent.sections[i].start, __ref.sections[j].start) > 1e-5)
				{
					nextPtName = std::to_string(__ref.id) + "#" + std::to_string(j);
					ptInfo.nextPts.push_back(nextPtName);
					if (ptInfo.nextPts.size() == 2)
					{
						nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == __ent.sections.size() - 1 ? 0 : i + 1));
						ptInfo.nextPts.push_back(nextPtName);
						nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == 0 ? __ent.sections.size() - 1 : i - 1));
						ptInfo.nextPts.push_back(nextPtName);
						__corssPtSet[ptInfo.name] = ptInfo;
						isOnEdge = true;
						break;
					}
				}
				if (distance(__ent.sections[i].start, __ref.sections[j].end) > 1e-5)
				{
					nextPtName = std::to_string(__ref.id) + "#" + std::to_string((j == __ref.sections.size() - 1 ? 0 : j + 1));
					ptInfo.nextPts.push_back(nextPtName);
					if (ptInfo.nextPts.size() == 2)
					{
						nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == __ent.sections.size() - 1 ? 0 : i + 1));
						ptInfo.nextPts.push_back(nextPtName);
						nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == 0 ? __ent.sections.size() - 1 : i - 1));
						ptInfo.nextPts.push_back(nextPtName);
						__corssPtSet[ptInfo.name] = ptInfo;
						isOnEdge = true;
						break;
					}
				}
			}
		}
		if (isOnEdge) continue;
		ptInfo.nextPts.clear();

		//构建参考图形的多边形
		std::vector<INNER::Point> polygon;
		for (const auto& sec : __ref.sections)
		{
			polygon.push_back(sec.start);
		}

		//检查点是否在参考图形内
		if (isPointInPolygon(__ent.sections[i].start, polygon))
		{
			ptInfo.type = 1; //在内部
		}
		else
		{
			ptInfo.type = 0; //在外部
		}
		nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == __ent.sections.size() - 1 ? 0 : i + 1));
		ptInfo.nextPts.push_back(nextPtName);
		nextPtName = std::to_string(__ent.id) + "#" + std::to_string((i == 0 ? __ent.sections.size() - 1 : i - 1));
		ptInfo.nextPts.push_back(nextPtName);
		__ptSet[ptInfo.name] = ptInfo;
	}
}

void unionProcess(const INNER::Entity& __entA, const INNER::Entity& __entB)
{
	//初始化点集
	std::map<std::string, PointInfo> ptSet;// 非交点点集
	std::map<std::string, PointInfo> crossPtSet;// 交点点集
	std::vector<PointInfo> resPtSet;// 最终结果
	fillInPointsType(__entA, __entB, ptSet, crossPtSet);
	fillInPointsType(__entB, __entA, ptSet, crossPtSet);

	//干涉检查
	g_rawData->entities.clear();
	g_rawData->entities.push_back(__entA);
	g_rawData->entities.push_back(__entB);
	g_rawData->entities[0].vecMapBlkData.clear();
	g_rawData->entities[1].vecMapBlkData.clear();

	g_crossPoints.clear();
	fillInBounds(g_rawData);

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

	for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
	{
		m_orgBlockMap[i].clear();
	}

	std::thread trd1(addMapBlkThread1);
	std::thread trd2(addMapBlkThread2);
	std::thread trd3(addMapBlkThread3);
	std::thread trd4(addMapBlkThread4);
	std::thread trd5(addMapBlkThread5);
	trd1.join();
	trd2.join();
	trd3.join();
	trd4.join();
	trd5.join();

	std::thread trd6(ckcrosThread1);
	std::thread trd7(ckcrosThread2);
	std::thread trd8(ckcrosThread3);
	std::thread trd9(ckcrosThread4);
	std::thread trd0(ckcrosThread5);
	trd6.join();
	trd7.join();
	trd8.join();
	trd9.join();
	trd0.join();

	std::vector<PointInfo> crossPtInfos;
	INNER::Point pt1;
	INNER::Point pt2;
	PointInfo crossPtInfo;
	std::string nextPtName;
	uint64_t crossId = 0;
	std::string crossPtName;
	crossPtInfo.type = 2; //交点
	bool found = false;
	uint64_t secondNamePart = 0;
	for (const auto& cross : g_crossPoints)
	{
		pt1 = cross.clossPoint;
		found = false;
		for (const auto& pt : ptSet)
		{
			pt2 = pt.second.point;
			if (distance(pt1, pt2) < 1e-5)
			{
				found = true;
				break;
			}
		}
		uint64_t checkSize = 0;
		if (!found)
		{
			crossPtName = "X" + std::to_string(crossId);
			crossId += 1;
			crossPtInfo.name = crossPtName;
			crossPtInfo.point = pt1;
			crossPtInfo.nextPts.clear();
			nextPtName = std::to_string(cross.secs[0].first) + "#" + std::to_string(cross.secs[0].second);
			if (ptSet.find(nextPtName) == ptSet.end() && crossPtSet.find(nextPtName) == crossPtSet.end()) 
				throw std::runtime_error("point name error");
			crossPtInfo.nextPts.push_back(nextPtName);

			secondNamePart = cross.secs[0].second + 1;
			checkSize = __entA.sections.size();
			if (cross.secs[0].first == 1)
			{
				checkSize = __entB.sections.size();
			}
			if (secondNamePart == checkSize) secondNamePart = 0;
			nextPtName = std::to_string(cross.secs[0].first) + "#" + std::to_string(secondNamePart);
			if (ptSet.find(nextPtName) == ptSet.end() && crossPtSet.find(nextPtName) == crossPtSet.end())
				throw std::runtime_error("point name error");
			crossPtInfo.nextPts.push_back(nextPtName);

			nextPtName = std::to_string(cross.secs[1].first) + "#" + std::to_string(cross.secs[1].second);
			if (ptSet.find(nextPtName) == ptSet.end() && crossPtSet.find(nextPtName) == crossPtSet.end())
				throw std::runtime_error("point name error");
			crossPtInfo.nextPts.push_back(nextPtName);

			secondNamePart = cross.secs[1].second + 1;
			checkSize = __entA.sections.size();
			if (cross.secs[1].first == 1)
			{
				checkSize = __entB.sections.size();
			}
			if (secondNamePart == checkSize) secondNamePart = 0;
			nextPtName = std::to_string(cross.secs[1].first) + "#" + std::to_string(secondNamePart);
			if (ptSet.find(nextPtName) == ptSet.end() && crossPtSet.find(nextPtName) == crossPtSet.end())
				throw std::runtime_error("point name error");
			crossPtInfo.nextPts.push_back(nextPtName);
			crossPtInfos.push_back(crossPtInfo);
		}
	}
	if (!crossPtInfos.empty())
	{
		//比对crossPtInfos里的元素和crossPtSet里的元素的距离，如果距离小于1e-5，则认为是同一个点，不将其放入crossPtSet里，否则放入
		for (const auto& pt : crossPtInfos)
		{
			found = false;
			for (const auto& cpt : crossPtSet)
			{
				if (distance(pt.point, cpt.second.point) < 1e-5)
				{
					found = true;
					break;
				}
			}
			if (!found)
			{
				crossPtSet[pt.name] = pt;
			}
		}
	}

	//首先看两个图形有没有交点
	if (crossPtSet.empty())
	{
		//没有交点，则将两个图形直接放入结果集
		g_rawData->entities.clear();
		g_rawData->entities.push_back(__entA);
		g_rawData->entities.push_back(__entB);
		return;
	}

	PointInfo curPt;
	PointInfo nextPt;
	//先随机选取一个外点作为起点
	//遍历ptSet，找到第一个type为0的点作为起点
	for (const auto& pt : ptSet)
	{
		if (pt.second.type == 0)
		{
			curPt = pt.second;
			resPtSet.push_back(curPt);
			ptSet.erase(pt.first);
			break;
		}
	}

	while (true)
	{
		//如果普通点集为空或者仅有内点，并且交点集也为空，则结束
		bool hasOuterPt = false;
		for (const auto& pt : ptSet)
		{
			if (pt.second.type == 0)
			{
				hasOuterPt = true;
				break;
			}
		}
		if ((ptSet.empty() || !hasOuterPt) && crossPtSet.empty())
		{
			break;
		}
		
		//设置当前点
		curPt = resPtSet.back();
		//检测当前点的nextPts中是否有交点，如果有交点，则优先选取交点作为下一个点
		auto possibleNextPts = curPt.nextPts;
		std::vector<std::string> possibleNextPtsBk;
		Line curLine;
		curLine.start = curPt.point;
		Line checkLine;
		PointInfo curPointInfo;
		for (const auto& nextPtName : possibleNextPts)
		{
			auto iter = ptSet.find(nextPtName);
			if (iter != ptSet.end())
			{
				curLine.end = iter->second.point;
				curPointInfo = iter->second;
			}
			else
			{
				auto iter = crossPtSet.find(nextPtName);
				if (iter != crossPtSet.end())
				{
					curLine.end = iter->second.point;
					curPointInfo = iter->second;
				}
				else
				{
					//在结果集里寻找
					bool found = false;
					for (size_t i = 0; i < resPtSet.size(); i++)
					{
						if (nextPtName == resPtSet[i].name)
						{
							curLine.end = resPtSet[i].point;
							curPointInfo = resPtSet[i];
							found = true;
							break;
						}
					}

					if (!found)
					{
						//在结果集里也没找到，说明出错了，抛异常
						throw std::runtime_error("Next point not found in both point sets.");
						break;
					}
				}
			}
			//检查交点集里的点是否在这条线上，可能有多个交点在同一条线上，选取最近的一个
			double minDist = DBL_MAX;
			std::string minDistPtName = "";
			for (const auto& crossPt : crossPtSet)
			{
				if (isPointOnLine(crossPt.second.point, curLine, 1e-5))
				{
					double dist = distance(curPt.point, crossPt.second.point);
					double distEndToCross = distance(curPointInfo.point, crossPt.second.point);
					if (distEndToCross < 1e-5 || dist < 1e-5) continue; //排除下一个点
					if (dist < minDist)
					{
						minDist = dist;
						minDistPtName = crossPt.second.name;
					}
				}
			}
			if (minDistPtName != "")
			{
				possibleNextPtsBk.push_back(minDistPtName);
			}
			else
			{
				possibleNextPtsBk.push_back(nextPtName);
			}
			//如果possibleNextPtsBk的最后一个元素与集合中任意一个元素相同，则删除最后一个元素，避免重复
			if (possibleNextPtsBk.size() > 1)
			{
				for (size_t i = 0; i < possibleNextPtsBk.size() - 1; i++)
				{
					if (possibleNextPtsBk[i] == possibleNextPtsBk.back())
					{
						possibleNextPtsBk.pop_back();
						break;
					}
				}
			}
		}
		possibleNextPts = possibleNextPtsBk;
		//如果结果集里的点数大于2，并且当前点的下一个点集里有结果集里的第一个点，则结束，完成闭合
		if (resPtSet.size() > 2)
		{
			if (std::find(possibleNextPts.begin(), possibleNextPts.end(), resPtSet[0].name) != possibleNextPts.end())
			{
				//闭合
				resPtSet.push_back(resPtSet[0]);
				break;
			}
		}
		//遍历这些点，首先排除已经在结果集里的点
		for (auto it = possibleNextPts.begin(); it != possibleNextPts.end(); )
		{
			bool inRes = false;
			for (const auto& resPt : resPtSet)
			{
				if (resPt.name == *it)
				{
					inRes = true;
					break;
				}
			}
			if (inRes)
			{
				it = possibleNextPts.erase(it);
			}
			else
			{
				++it;
			}
		}
		//遍历这些点，如果点坐标和结果集里的任意一个点坐标相同，则排除
		for (auto it = possibleNextPts.begin(); it != possibleNextPts.end(); )
		{
			bool sameCoord = false;
			INNER::Point checkPt;
			auto iter = ptSet.find(*it);
			if (iter != ptSet.end())
			{
				checkPt = iter->second.point;
			}
			else
			{
				auto crossIter = crossPtSet.find(*it);
				if (crossIter != crossPtSet.end())
				{
					checkPt = crossIter->second.point;
				}
				else
				{
					//在结果集里寻找
					bool found = false;
					for (size_t i = 0; i < resPtSet.size(); i++)
					{
						if (*it == resPtSet[i].name)
						{
							checkPt = resPtSet[i].point;
							found = true;
							break;
						}
					}
					if (!found)
					{
						//在结果集里也没找到，说明出错了，抛异常
						throw std::runtime_error("Next point not found in both point sets.");
						break;
					}
				}
			}
			for (const auto& resPt : resPtSet)
			{
				if (distance(resPt.point, checkPt) < 1e-5)
				{
					sameCoord = true;
					break;
				}
			}
			if (sameCoord)
			{
				it = possibleNextPts.erase(it);
			}
			else
			{
				++it;
			}
		}

		//然后优先选择外点
		std::vector<PointInfo> candidatePts;
		for (const auto& nextName : possibleNextPts)
		{
			//先从正常的点集中搜索
			auto iter = ptSet.find(nextName);
			if (iter != ptSet.end())
			{
				if (iter->second.type == 0)
				{
					candidatePts.push_back(iter->second);
				}
			}
		}
		//如果没有外点，则选择特殊点（在边上的点）
		if (candidatePts.empty())
		{
			for (const auto& nextName : possibleNextPts)
			{
				//从交点集中选取特殊交点
				auto iter = crossPtSet.find(nextName);
				if (iter != crossPtSet.end())
				{
					if (iter->second.type == 3)
					{
						candidatePts.push_back(iter->second);
					}
				}
			}
		}
		//如果候选集为空，则从交点集中选择点
		if (candidatePts.empty())
		{
			for (const auto& nextName : possibleNextPts)
			{
				//从交点集中搜索
				auto crossIter = crossPtSet.find(nextName);
				if (crossIter != crossPtSet.end())
				{
					candidatePts.push_back(crossIter->second);
				}
			}
		}
		if (!candidatePts.empty())
		{
			//如果有多个候选点
			if (candidatePts.size() > 1)
			{
				//获取当前点和所有候选点连线的中点
				INNER::Point checkMidPt;
				for (size_t i = 0; i < candidatePts.size(); i++)
				{
					checkMidPt.x = (curPt.point.x + candidatePts[i].point.x) / 2.0;
					checkMidPt.y = (curPt.point.y + candidatePts[i].point.y) / 2.0;
					//检查中点是否在任意一个图形外部，如果在外部，则选择该点作为下一个点
					bool inA = false;
					bool inB = false;
					//构建图形A的多边形
					std::vector<INNER::Point> polygonA;
					for (const auto& sec : __entA.sections)
					{
						polygonA.push_back(sec.start);
					}
					if (isPointOnEntity(checkMidPt, __entA, 1e-5) == UINT64_MAX)
					{
						inA = isPointInPolygon(checkMidPt, polygonA);
					}
					//构建图形B的多边形
					std::vector<INNER::Point> polygonB;
					for (const auto& sec : __entB.sections)
					{
						polygonB.push_back(sec.start);
					}
					if (isPointOnEntity(checkMidPt, __entB, 1e-5) == UINT64_MAX)
					{
						inB = isPointInPolygon(checkMidPt, polygonB);
					}
					if (!inA && !inB)
					{
						candidatePts = { candidatePts[i] };
						break;
					}
				}
			}
			auto nextPoint = candidatePts[0];
			resPtSet.push_back(nextPoint);
			//将nextPoint从点集中删除
			auto iter = ptSet.find(nextPoint.name);
			if (iter != ptSet.end())
			{
				ptSet.erase(iter);
			}
			else
			{
				auto crossIter = crossPtSet.find(nextPoint.name);
				if (crossIter != crossPtSet.end())
				{
					crossPtSet.erase(crossIter);
				}
				else
				{
					//不在正常点集里也不在交点集里，说明出错了，抛异常
					throw std::runtime_error("Next point not found in both point sets.");
					break;
				}
			}
		}
		else
		{
			break;
		}
	}
	//将结果点集转换为多边形并存入g_rawData
	INNER::Entity outEnt;
	INNER::Section outSec;
	outEnt.color = 0;
	outEnt.layer = 0;
	outEnt.sections.clear();
	for (size_t i = 0; i < resPtSet.size(); i++)
	{
		//std::cout << resPtSet[i].name << " (" << resPtSet[i].point.x << ", " << resPtSet[i].point.y << ")" << std::endl;
		memset(&outSec, 0, sizeof(INNER::Section));
		outSec.pathType = INNER::PathType::LINE;
		memcpy(&outSec.start, &(resPtSet[i].point), sizeof(INNER::Point));
		memcpy(&outSec.end, &(resPtSet[(i + 1) % resPtSet.size()].point), sizeof(INNER::Point));
		if (outSec.start.x == outSec.end.x && outSec.start.y == outSec.end.y)
		{
			//起点和终点重合，跳过
			continue;
		}
		outEnt.sections.push_back(outSec);
	}
	//std::cout << "Result polygon has " << outEnt.sections.size() << " sections." << std::endl;
	//简化多边形
	simplifyEnt(outEnt);

	g_rawData->entities.clear();
	g_rawData->entities.push_back(outEnt);
}

//区域焊接入口
uint64_t IUnionPolygons(uint64_t entities)
{
	// 初始化GDI+
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	g_entities = *(FileData*)entities;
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

	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	uint64_t id = 0;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.id = id;
		id += 1;
		entity.sections.clear();
		FitLineArc arc;
		INNER::Section lineSec;
		lineSec.pathType = INNER::PathType::LINE;
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			//如果是圆弧，则转成小线段
			if (section.pathType == INNER::PathType::CLOCKWISE_ARC || section.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
			{
				memcpy(&arc.start, &section.start, sizeof(INNER::Point));
				memcpy(&arc.end, &section.end, sizeof(INNER::Point));
				memcpy(&arc.center, &section.center, sizeof(INNER::Point));
				arc.pathType = section.pathType;
				auto arcSecs = cutArcToLines(arc);
				for (const auto& arcSec : arcSecs)
				{
					memcpy(&lineSec.start, &arcSec.start, sizeof(INNER::Point));
					memcpy(&lineSec.end, &arcSec.end, sizeof(INNER::Point));
					entity.sections.push_back(lineSec);
				}
			}
			else
			{
				entity.sections.push_back(section);
			}
		}
		g_rawData->entities.push_back(entity);
	}

	writeData(L"d:\\unionPolys(IN).cam", g_entities.entities);

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

	//合并多边形
	auto tempData = *g_rawData;
	if (tempData.entities.size() > 1)
	{
		for (size_t i = 0; i < tempData.entities.size() - 1; i++)
		{
			for (size_t j = i + 1; j < tempData.entities.size(); j++)
			{
				tempData.entities[i].id = 0;
				tempData.entities[i].iImgFlag = 1;
				tempData.entities[j].id = 1;
				tempData.entities[j].iImgFlag = 2;
				unionProcess(tempData.entities[i], tempData.entities[j]);
				if (g_rawData->entities.size() == 1)
				{
					tempData.entities[i] = g_rawData->entities[0];
					tempData.entities[i].layer = 1;
					tempData.entities.erase(tempData.entities.begin() + j);
					i -= 1;
					break;
				}
			}
			if (tempData.entities.size() < 2)
			{
				break;
			}
		}
	}

	{
		//将 g_rawData 转成 g_data
		g_data->entities.clear();
		FILE_OUTPUT::Section section;
		FILE_OUTPUT::Entity entity;
		for (const auto& ent : tempData.entities)
		{
			entity.color = ent.color;
			entity.layer = ent.layer;
			entity.sections.clear();
			for (const auto& sec : ent.sections)
			{
				memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
				entity.sections.push_back(section);
			}
			g_data->entities.push_back(entity);
		}
	}

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

	writeData(L"d:\\unionPolys(OUT).cam", g_data->entities);
	//std::cout << "Finished" << std::endl;
	return (uint64_t)g_data;
}

//摆正参数
struct StraightenCase
{
	double angle = 0.0;
	double angleToZero = 0.0;
	double totalDelta = 0.0;
};
const double straightenTol = 1;
std::vector<StraightenCase> g_caseCollection;
INNER::Point g_rotatePoint = { 0.0, 0.0 };
std::mutex setCaseLock;
uint64_t g_straightenProgress = 0;
int64_t g_searchRange = 0;
double g_rotateAngleUnit = 0.5;

StraightenCase setCase(double rotateAngle, const INNER::Point &basePoint);
void setCaseThread1()
{
	StraightenCase srtenCase;
	int64_t low = 0;
	int64_t high = g_searchRange;
	for (int64_t i = low; i <= high; i++)
	{
		srtenCase = setCase(i * g_rotateAngleUnit, g_rotatePoint);
		setCaseLock.lock();
		g_caseCollection.push_back(srtenCase);
		g_straightenProgress = ((double)g_caseCollection.size() / (g_searchRange * 2 + 1)) * 100;
		if (g_straightenProgress > 99) g_straightenProgress = 99;
		setCaseLock.unlock();
	}
}
void setCaseThread2()
{
	StraightenCase srtenCase;
	int64_t low = g_searchRange * -1;
	int64_t high = 0;
	for (int64_t i = low; i < high; i++)
	{
		srtenCase = setCase(i * g_rotateAngleUnit, g_rotatePoint);
		setCaseLock.lock();
		g_caseCollection.push_back(srtenCase);
		g_straightenProgress = ((double)g_caseCollection.size() / (g_searchRange * 2 + 1)) * 100;
		if (g_straightenProgress > 99) g_straightenProgress = 99;
		setCaseLock.unlock();
	}
}

StraightenCase setCase(double rotateAngle, const INNER::Point& basePoint)
{
	StraightenCase ret;
	ret.angle = rotateAngle;
	std::vector<INNER::Point> pointsLeft;
	std::vector<INNER::Point> pointsRight;
	INNER::FileData straightenRawData;
	straightenRawData.entities = g_rawData->entities;
	auto& ents = straightenRawData.entities;
	std::deque<INNER::Entity> tempEnts;
	INNER::Entity tempEnt;
	double entLength = 0;
	double unit = 0.0;
	//旋转图形
	for (size_t i = 0; i < ents.size(); i++)
	{
		auto& ent = ents[i];
		tempEnt = shiftRotateEnt(ent, 1.0, 0.0, 0.0, rotateAngle, basePoint);
		tempEnts.push_back(tempEnt);
	}
	ents = tempEnts;

	//建立外接矩形
	fillInBounds(&straightenRawData);

	//找到外接矩形的中点
	INNER::Point center = { (straightenRawData.ptBottomLeft.x + straightenRawData.ptUpperRight.x) * 0.5,
		(straightenRawData.ptBottomLeft.y + straightenRawData.ptUpperRight.y) * 0.5 };
	
	//在外接矩形里划分网格
	std::vector<INNER::Section> rows;
	std::vector<INNER::Section> cols;
	double spacingUnit = 0.1;
	double rowSpacing = (straightenRawData.ptUpperRight.y - straightenRawData.ptBottomLeft.y) * spacingUnit;
	double colSpacing = (straightenRawData.ptUpperRight.x - straightenRawData.ptBottomLeft.x) * spacingUnit;
	INNER::Section sec;
	sec.pathType = INNER::PathType::LINE;
	for (double y = straightenRawData.ptBottomLeft.y + rowSpacing; y < straightenRawData.ptUpperRight.y; y += rowSpacing)
	{
		sec.start = { straightenRawData.ptBottomLeft.x - 10, y };
		sec.end = { straightenRawData.ptUpperRight.x + 10, y };
		rows.push_back(sec);
	}
	for (double x = straightenRawData.ptBottomLeft.x + colSpacing; x < straightenRawData.ptUpperRight.x; x += colSpacing)
	{
		sec.start = { x, straightenRawData.ptBottomLeft.y - 10 };
		sec.end = { x, straightenRawData.ptUpperRight.y + 10 };
		cols.push_back(sec);
	}

	//获取网格里所有横线和纵线与图形的交点
	std::vector<INNER::Point> points;
	std::vector<INNER::Point> interPts;
	for (const auto& row : rows)
	{
		for (const auto& ent : ents)
		{
			if (isCross(row, ent, interPts, 1e-3))
			{
				for (const auto& pt : interPts)
				{
					if (fabs(pt.x - center.x) < 1e-3) continue;
					if (pt.x < center.x)
						pointsLeft.push_back(pt);
					else
						pointsRight.push_back(pt);
				}
			}
		}
	}
	for (const auto& col : cols)
	{
		for (const auto& ent : ents)
		{
			if (isCross(col, ent, interPts, 1e-3))
			{
				for (const auto& pt : interPts)
				{
					if (fabs(pt.x - center.x) < 1e-3) continue;
					if (pt.x < center.x)
						pointsLeft.push_back(pt);
					else
						pointsRight.push_back(pt);
				}
			}
		}
	}
	//对称点
	INNER::Point symPoint;

	//遍历左边的点，找到其对称点
	for (const auto& pt : pointsLeft)
	{
		symPoint.x = center.x + (center.x - pt.x);
		symPoint.y = pt.y;
		//遍历右侧的点，找到与对称点距离最近的点，并将距离累加到ret.totalDelta，并且删除该点，避免重复匹配
		double minDist = DBL_MAX;
		size_t minIndex = SIZE_MAX;
		for (size_t i = 0; i < pointsRight.size(); i++)
		{
			double dist = distance(symPoint, pointsRight[i]);
			if (dist < minDist)
			{
				minDist = dist;
				minIndex = i;
			}
		}
		if (minIndex != SIZE_MAX)
		{
			ret.totalDelta += minDist;
			//pointsRight.erase(pointsRight.begin() + minIndex);
		}
	}
	return ret;
}

//摆正入口
void straightenThread()
{
    // 初始化GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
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

	std::deque<std::deque<FILE_OUTPUT::Section>> ringCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> overCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> coldPoint;
	std::deque<FILE_OUTPUT::Section> ring;
	std::deque<FILE_OUTPUT::Section> overOutLines;
	std::deque<FILE_OUTPUT::Section> cpts;

	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	uint64_t id = 0;
	bool normalLineStart = false;
	for (auto& ent : g_entities.entities)
	{
		normalLineStart = false;
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		entity.id = id;
		id += 1;
		ring.clear();
		overOutLines.clear();
		cpts.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			if (iPathType >= 2000)// 引出线
			{
				continue;
			}
			else if (iPathType >= 1000)// 引入线
			{
				continue;
			}
			else if (iPathType >= 300)// 冷却点
			{
				cpts.push_back(sec);
				continue;
			}
			else if (iPathType >= 200)// 过切
			{
				overOutLines.push_back(sec);
				continue;
			}
			else if (iPathType >= 100)// 环切
			{
				ring.push_back(sec);
				continue;
			}
			normalLineStart = true;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		ringCut.push_back(ring);
		overCut.push_back(overOutLines);
		coldPoint.push_back(cpts);
		g_rawData->entities.push_back(entity);
	}

	writeData(L"d:\\straighten(IN).cam", g_entities.entities);

	//简化节点
	simplifyRawData();

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

	//获取原始图形的外接矩形
	fillInBounds(g_rawData);
	//根据外接矩形获取旋转中心点(外接矩形的中点)
	g_rotatePoint.x = (g_rawData->ptBottomLeft.x + g_rawData->ptUpperRight.x) * 0.5;
	g_rotatePoint.y = (g_rawData->ptBottomLeft.y + g_rawData->ptUpperRight.y) * 0.5;
	
	//将图形按设定角度旋转作为一个case填入g_caseCollection
	{
		g_caseCollection.clear();
		std::thread trd1(setCaseThread1);
		std::thread trd2(setCaseThread2);
		trd1.join();
		trd2.join();
		std::sort(g_caseCollection.begin(), g_caseCollection.end(), [](const StraightenCase& a, const StraightenCase& b) {
			return a.totalDelta > b.totalDelta;
			});
	}

	//获取最佳case
	if (!g_caseCollection.empty())
	{
		double lowestDelta = g_caseCollection.back().totalDelta;
		std::deque<StraightenCase> bestCases;
		for (auto rIter = g_caseCollection.rbegin(); rIter != g_caseCollection.rend(); ++rIter)
		{
			if (fabs(rIter->totalDelta - lowestDelta) < 1e-3)
			{
				rIter->angleToZero = std::fmin(fmod(rIter->angle, 360.0), fabs(fmod(rIter->angle, 360.0) - 360.0));
				bestCases.push_back(*rIter);
			}
			else
			{
				break;
			}
		}
		std::sort(bestCases.begin(), bestCases.end(), [](const StraightenCase& a, const StraightenCase& b) {
			return a.angleToZero < b.angleToZero;
			});
		StraightenCase bestCase = bestCases.front();
		//使用最佳case对图形进行旋转摆正
		std::deque<INNER::Entity> tempEnts;
		INNER::Entity tempEnt;
		auto& ents = g_rawData->entities;
		//旋转图形
		for (size_t i = 0; i < ents.size(); i++)
		{
			auto& ent = ents[i];
			tempEnt = shiftRotateEnt(ent, 1.0, 0.0, 0.0, bestCase.angle, g_rotatePoint);
			tempEnts.push_back(tempEnt);
		}
		ents = tempEnts;
	}

    {
        //将g_rawData->entities的元素按照id从小到大排序
        std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
            return a.id < b.id;
            });

        //将 g_rawData 转成 g_data
        g_data->entities.clear();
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
                entity.sections.push_back(section);
            }
            g_data->entities.push_back(entity);
        }
    }

    //将过切放回g_data
    if (overCut.size() > 0)
    {
        for (size_t i = 0; i < overCut.size(); i++)
        {
            if (overCut[i].size() > 0)
            {
                g_data->entities[i].sections.insert(g_data->entities[i].sections.end(), overCut[i].begin(), overCut[i].end());
            }
        }
    }

    //将环切放回g_data
    putRingCutBack(ringCut);

    //将冷却点放回g_data
    putCoolingPointsBack(coldPoint);

    // 清理GDI+
    GdiplusShutdown(gdiplusToken);

    writeData(L"d:\\straighten(OUT).cam", g_data->entities);

    g_straightenProgress = (uint64_t)g_data;
}
uint64_t straightenProgress()
{
    return g_straightenProgress;
}

//摆正入口
void IStraighten(uint64_t entities, double angle)
{
    g_entities = *(FileData*)entities;
	g_searchRange = angle / g_rotateAngleUnit;
	if (g_searchRange > 180 / g_rotateAngleUnit)
	{
		g_searchRange = 180 / g_rotateAngleUnit;
	}
    g_straightenProgress = 0;
    std::thread trd(straightenThread);
    trd.detach();
}

//裁剪参数
uint64_t g_trimmingProgress = 0;

std::vector<TrimTarget> getTrimTargets(const std::vector<ClossElem>& crossPoints)
{
	std::vector<TrimTarget> ret;

	//从交点集中筛选出所有符合条件的非封闭图形
	for (size_t i = 0; i < crossPoints.size(); i++)
	{
		//首先，裁剪目标必须是有交点的非封闭图形和一个封闭图形
		auto crossPt = crossPoints[i];
		auto firstEnt = g_rawData->entities[crossPt.secs[0].first];
		auto secondEnt = g_rawData->entities[crossPt.secs[1].first];
		uint8_t firstEntClosed = isEntityClosed(firstEnt, 1e-3);
		uint8_t secondEntClosed = isEntityClosed(secondEnt, 1e-3);
		if (firstEntClosed + secondEntClosed == 1)
		{
			//固定让crossPt.secs的第一个元素作为裁剪目标
			if (firstEntClosed == 1)
			{
				std::swap(crossPt.secs[0], crossPt.secs[1]);
				std::swap(firstEnt, secondEnt);
			}

			//先看ret里有没有已经存在同一对图形的裁剪目标
			bool foundSamePair = false;
			for (const auto& trimTarget : ret)
			{
				if (trimTarget.trimEntIdx == crossPt.secs[0].first && trimTarget.keepEntIdx == crossPt.secs[1].first)
				{
					foundSamePair = true;
					break;
				}
			}
			if (foundSamePair) continue;

			TrimTarget trimTarget;
			trimTarget.trimEntIdx = crossPt.secs[0].first;
			trimTarget.keepEntIdx = crossPt.secs[1].first;
			std::pair<uint64_t, INNER::Point> secInfo;
			secInfo.first = crossPt.secs[0].second;
			secInfo.second = crossPt.clossPoint;
			std::vector<std::pair<uint64_t, INNER::Point>> temp;
			temp.push_back(secInfo);
			//从索引i往后找，看看是否有其他交点也属于同一对图形
			for (size_t j = i + 1; j < crossPoints.size(); j++)
			{
				auto otherCrossPt = crossPoints[j];
				if ((otherCrossPt.secs[0].first == trimTarget.trimEntIdx && otherCrossPt.secs[1].first == trimTarget.keepEntIdx) ||
					(otherCrossPt.secs[1].first == trimTarget.trimEntIdx && otherCrossPt.secs[0].first == trimTarget.keepEntIdx))
				{
					std::pair<uint64_t, INNER::Point> otherSecInfo;
					if (otherCrossPt.secs[0].first == trimTarget.trimEntIdx)
					{
						otherSecInfo.first = otherCrossPt.secs[0].second;
					}
					else
					{
						otherSecInfo.first = otherCrossPt.secs[1].second;
					}
					otherSecInfo.second = otherCrossPt.clossPoint;
					temp.push_back(otherSecInfo);
				}
			}
			//先按线段索引从小到大排序temp
			std::sort(temp.begin(), temp.end(), [](const std::pair<uint64_t, INNER::Point>& a, const std::pair<uint64_t, INNER::Point>& b) {
				return a.first < b.first;
				});

			std::vector<std::pair<uint64_t, INNER::Point>> sameIdxTemp;
			while (!temp.empty())
			{
				if (sameIdxTemp.empty())
				{
					sameIdxTemp.push_back(temp.front());
					temp.erase(temp.begin());
				}
				else
				{
					if (temp.front().first == sameIdxTemp.back().first)
					{
						sameIdxTemp.push_back(temp.front());
						temp.erase(temp.begin());
					}
					else
					{
						if (sameIdxTemp.size() > 1)
						{
							//说明有多个交点在同一线段上，根据交点和线段起点位置从小到大排序sameIdxTemp
							std::pair<double, uint64_t> distAndIdx;
							std::vector<std::pair<double, uint64_t>> distSort;
							uint64_t sameIdxTempIdx = 0;
							double dist = 0.0;
							for (const auto& sec : sameIdxTemp)
							{
								dist = distance(sec.second, firstEnt.sections[sec.first].start, firstEnt.sections[sec.first]);
								distAndIdx.first = dist;
								distAndIdx.second = sameIdxTempIdx;
								sameIdxTempIdx += 1;
								distSort.push_back(distAndIdx);
							}
							std::sort(distSort.begin(), distSort.end(), [](const std::pair<double, uint64_t>& a, const std::pair<double, uint64_t>& b) {
								return a.first < b.first;
								});
							for (const auto& distIdx : distSort)
							{
								trimTarget.secIdxs.push_back(sameIdxTemp[distIdx.second]);
							}
							sameIdxTemp.clear();
						}
						else
						{
							trimTarget.secIdxs.push_back(sameIdxTemp.front());
							sameIdxTemp.clear();
						}
					}
				}
			}
			if (!sameIdxTemp.empty())
			{
				if (sameIdxTemp.size() > 1)
				{
					//说明有多个交点在同一线段上，根据交点和线段起点位置从小到大排序sameIdxTemp
					std::pair<double, uint64_t> distAndIdx;
					std::vector<std::pair<double, uint64_t>> distSort;
					uint64_t sameIdxTempIdx = 0;
					double dist = 0.0;
					for (const auto& sec : sameIdxTemp)
					{
						dist = distance(sec.second, firstEnt.sections[sec.first].start, firstEnt.sections[sec.first]);
						distAndIdx.first = dist;
						distAndIdx.second = sameIdxTempIdx;
						sameIdxTempIdx += 1;
						distSort.push_back(distAndIdx);
					}
					std::sort(distSort.begin(), distSort.end(), [](const std::pair<double, uint64_t>& a, const std::pair<double, uint64_t>& b) {
						return a.first < b.first;
						});
					for (const auto& distIdx : distSort)
					{
						trimTarget.secIdxs.push_back(sameIdxTemp[distIdx.second]);
					}
					sameIdxTemp.clear();
				}
				else
				{
					trimTarget.secIdxs.push_back(sameIdxTemp.front());
					sameIdxTemp.clear();
				}
			}
			ret.push_back(trimTarget);
		}
	}
	return ret;
}

//裁剪入口
void trimmingThread()
{
	// 初始化GDI+
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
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

	std::deque<std::deque<FILE_OUTPUT::Section>> ringCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> overCut;
	std::deque<std::deque<FILE_OUTPUT::Section>> coldPoint;
	std::deque<FILE_OUTPUT::Section> ring;
	std::deque<FILE_OUTPUT::Section> overOutLines;
	std::deque<FILE_OUTPUT::Section> cpts;

	//将 g_data 转成 g_rawData
	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	uint64_t id = 0;
	bool normalLineStart = false;
	for (auto& ent : g_entities.entities)
	{
		normalLineStart = false;
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		entity.id = id;
		id += 1;
		ring.clear();
		overOutLines.clear();
		cpts.clear();
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			if (iPathType >= 2000)// 引出线
			{
				continue;
			}
			else if (iPathType >= 1000)// 引入线
			{
				continue;
			}
			else if (iPathType >= 300)// 冷却点
			{
				cpts.push_back(sec);
				continue;
			}
			else if (iPathType >= 200)// 过切
			{
				overOutLines.push_back(sec);
				continue;
			}
			else if (iPathType >= 100)// 环切
			{
				ring.push_back(sec);
				continue;
			}
			normalLineStart = true;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		ringCut.push_back(ring);
		overCut.push_back(overOutLines);
		coldPoint.push_back(cpts);
		g_rawData->entities.push_back(entity);
	}

	writeData(L"d:\\trimming(IN).cam", g_entities.entities);

	//简化节点
	simplifyRawData();

	std::thread trda(smpfyThread1);
	std::thread trdb(smpfyThread2);
	std::thread trdc(smpfyThread3);
	std::thread trdd(smpfyThread4);
	std::thread trde(smpfyThread5);
	trda.join();
	trdb.join();
	trdc.join();
	trdd.join();
	trde.join();

	//先对全图进行干涉检查获得所有的交点
	{
		g_crossPoints.clear();
		fillInBounds(g_rawData);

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

		for (int i = 0; i < BLOCK_MAP_ROW * BLOCK_MAP_COLUMN; ++i)
		{
			m_orgBlockMap[i].clear();
		}

		std::thread trd1(addMapBlkThread1);
		std::thread trd2(addMapBlkThread2);
		std::thread trd3(addMapBlkThread3);
		std::thread trd4(addMapBlkThread4);
		std::thread trd5(addMapBlkThread5);
		trd1.join();
		trd2.join();
		trd3.join();
		trd4.join();
		trd5.join();

		std::thread trd6(ckcrosThread1);
		std::thread trd7(ckcrosThread2);
		std::thread trd8(ckcrosThread3);
		std::thread trd9(ckcrosThread4);
		std::thread trd0(ckcrosThread5);
		trd6.join();
		trd7.join();
		trd8.join();
		trd9.join();
		trd0.join();
	}

	auto trimTargets = getTrimTargets(g_crossPoints);
	std::unordered_set<uint64_t> handledTrimEnts;
	for (const auto& trimTarget : trimTargets)
	{
		if (handledTrimEnts.find(trimTarget.trimEntIdx) != handledTrimEnts.end())
		{
			//该裁剪目标的裁剪图形已经被处理过，跳过
			continue;
		}
		auto& trimEnt = g_rawData->entities[trimTarget.trimEntIdx];
		auto& keepEnt = g_rawData->entities[trimTarget.keepEntIdx];
		//处理起点，先看trimEnt的起点是否在keepEnt上
		bool isOnEnt = isPointOnEntity(trimEnt.sections.front().start, keepEnt, 1e-4) != UINT64_MAX;
		if (!isOnEnt)
		{
			//再看trimEnt的起点是否在keepEnt内部
			bool isInEnt = isPointInEnt(trimEnt.sections.front().start, keepEnt);
			if (!isInEnt)
			{
				//如果不在内部，则需要裁剪，先删除trimTarget第一个元素之前的所有线段
				size_t firstSecIdx = trimTarget.secIdxs.front().first;
				if (firstSecIdx > 0)
				{
					trimEnt.sections.erase(trimEnt.sections.begin(), trimEnt.sections.begin() + firstSecIdx);
				}
				//然后将起点变成trimTarget第一个元素里的点
				trimEnt.sections.front().start = trimTarget.secIdxs.front().second;
				handledTrimEnts.insert(trimTarget.trimEntIdx);
			}
		}

		//处理终点，先看trimEnt的终点是否在keepEnt上
		isOnEnt = isPointOnEntity(trimEnt.sections.back().end, keepEnt, 1e-4) != UINT64_MAX;
		if (!isOnEnt)
		{
			//再看trimEnt的终点是否在keepEnt内部
			bool isInEnt = isPointInEnt(trimEnt.sections.back().end, keepEnt);
			if (!isInEnt)
			{
				//如果不在内部，则需要裁剪，先删除trimTarget最后一个元素之后的所有线段
				size_t lastSecIdx = trimTarget.secIdxs.back().first;
				if (lastSecIdx < trimEnt.sections.size() - 1)
				{
					trimEnt.sections.erase(trimEnt.sections.begin() + lastSecIdx + 1, trimEnt.sections.end());
				}
				//然后将终点变成trimTarget最后一个元素里的点
				trimEnt.sections.back().end = trimTarget.secIdxs.back().second;
				handledTrimEnts.insert(trimTarget.trimEntIdx);
			}
		}
	}

	{
		//将g_rawData->entities的元素按照id从小到大排序
		std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
			return a.id < b.id;
			});

		//将 g_rawData 转成 g_data
		g_data->entities.clear();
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
				entity.sections.push_back(section);
			}
			g_data->entities.push_back(entity);
		}
	}

	//将过切放回g_data
	if (overCut.size() > 0)
	{
		for (size_t i = 0; i < overCut.size(); i++)
		{
			if (overCut[i].size() > 0)
			{
				g_data->entities[i].sections.insert(g_data->entities[i].sections.end(), overCut[i].begin(), overCut[i].end());
			}
		}
	}

	//将环切放回g_data
	putRingCutBack(ringCut);

	//将冷却点放回g_data
	putCoolingPointsBack(coldPoint);

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);

	writeData(L"d:\\trimming(OUT).cam", g_data->entities);

	g_trimmingProgress = (uint64_t)g_data;
}

void ITrimming(uint64_t entities)
{
	g_entities = *(FileData*)entities;
	g_trimmingProgress = 0;
	std::thread trd(trimmingThread);
	trd.detach();
}

uint64_t trimmingProgress()
{
	return g_trimmingProgress;
}

// ==================== 最短路径排序相关类和函数 ====================
class EntSort {
public:
	EntSort() {}
	EntSort(double __x, double __y) : x(__x), y(__y) {}
	EntSort(double __x, double __y, double __endX, double __endY, bool __isClosed)
		: x(__x), y(__y), endX(__endX), endY(__endY), isClosed(__isClosed) {}
	// 增加一个比较操作符，方便查找
	bool operator==(const EntSort& other) const {
		// 使用一个小的容差 epsilon 比较浮点数
		const double EPSILON = 1e-9;
		return std::abs(x - other.x) < EPSILON && std::abs(y - other.y) < EPSILON;
	}
	double x = DBL_MAX;       // 起点X（或闭合曲线的代表点X）
	double y = DBL_MAX;       // 起点Y（或闭合曲线的代表点Y）
	double endX = DBL_MAX;    // 终点X（非闭合曲线用）
	double endY = DBL_MAX;    // 终点Y（非闭合曲线用）
	bool isClosed = true;     // 是否闭合
	bool reversed = false;    // 是否需要反向加工（非闭合曲线：从终点开始加工）
	int id = -1;
};

// --- 基础数学工具 ---

// 平方距离 (用于贪心查找比较，速度快)
inline double distSq(double x1, double y1, double x2, double y2) {
	double dx = x1 - x2;
	double dy = y1 - y2;
	return dx * dx + dy * dy;
}

// 两个EntSort之间的平方距离（简单版本：只比较起点）
inline double distSq(const EntSort& a, const EntSort& b) {
	return distSq(a.x, a.y, b.x, b.y);
}

// 真实欧几里得距离 (用于 2-Opt 计算准确长度)
inline double distReal(const EntSort& a, const EntSort& b) {
	return std::sqrt(distSq(a, b));
}

// 获取EntSort的"出口点"坐标（当前加工完成后的位置）
inline void getExitPoint(const EntSort& e, double& outX, double& outY) {
	if (e.isClosed) {
		// 闭合曲线：加工完成后回到起点
		outX = e.x;
		outY = e.y;
	} else {
		// 非闭合曲线：根据是否反向，决定出口点
		if (e.reversed) {
			outX = e.x;     // 反向加工：从终点开始，回到起点
			outY = e.y;
		} else {
			outX = e.endX;  // 正向加工：从起点开始，到达终点
			outY = e.endY;
		}
	}
}

// 计算从当前位置(fromX, fromY)到目标零件b的最短距离，并标记是否需要反向
// 返回最短平方距离，并更新b.reversed
inline double distSqToEntry(double fromX, double fromY, EntSort& b) {
	if (b.isClosed) {
		// 闭合曲线只有一个入口点
		return distSq(fromX, fromY, b.x, b.y);
	} else {
		// 非闭合曲线：比较到起点和终点的距离
		double distToStart = distSq(fromX, fromY, b.x, b.y);
		double distToEnd = distSq(fromX, fromY, b.endX, b.endY);
		if (distToEnd < distToStart) {
			b.reversed = true;  // 从终点进入更近
			return distToEnd;
		} else {
			b.reversed = false; // 从起点进入更近
			return distToStart;
		}
	}
}

// 计算路径总长度
inline double calculateTotalPathLength(const std::deque<EntSort>& points) {
	double totalDist = 0.0;
	if (points.size() < 2) return 0.0;
	for (size_t i = 1; i < points.size(); ++i) {
		totalDist += distReal(points[i - 1], points[i]);
	}
	return totalDist;
}

// --- 算法核心 ---
/**
 * 2-Opt 优化算法
 * 作用：消除路径中的交叉线，进一步缩短距离
 * 复杂度：O(N^2) * 迭代次数
 */
inline void applyTwoOpt(std::deque<EntSort>& points) {
	int n = points.size();
	if (n < 4) return; // 点太少没必要优化

	bool improved = true;
	int maxIterations = 50; // 防止极端情况死循环，一般几次就收敛了
	int iter = 0;

	while (improved && iter < maxIterations) {
		improved = false;
		iter++;

		// 遍历每一条边 (i, i+1)
		for (int i = 0; i < n - 2; ++i) {
			// 遍历它之后的非相邻边 (j, j+1)
			// j 从 i+2 开始，因为 i+1 是相邻边，交换没有意义
			for (int j = i + 2; j < n - 1; ++j) {

				const EntSort& A = points[i];
				const EntSort& B = points[i + 1];
				const EntSort& C = points[j];
				const EntSort& D = points[j + 1];

				// 计算当前距离 (A->B) + (C->D)
				double dCurrent = distReal(A, B) + distReal(C, D);

				// 计算交换后的距离 (A->C) + (B->D)
				// 注意：交换后，B...C 这一段路径会反转
				double dSwap = distReal(A, C) + distReal(B, D);

				// 如果交换后距离更短，执行交换
				if (dSwap < dCurrent) {
					// C++ STL 的 reverse 可以直接翻转区间
					// 翻转 index 为 [i+1, j] 的这一段
					// begin() + j + 1 是开区间右边界
					std::reverse(points.begin() + i + 1, points.begin() + j + 1);
					improved = true;
				}
			}
		}
	}
}

/**
 * 核心贪心路径生成函数：现在接受一个 EntSort 对象作为起点
 * 支持非闭合曲线：会自动选择从起点或终点进入，以获得最短路径
 */
inline std::deque<EntSort> getGreedyPath(const std::deque<EntSort>& originalPoints, const EntSort& startPoint) {
	if (originalPoints.empty()) return {};

	// 1. 查找起点在原始集合中的索引
	auto itStart = std::find(originalPoints.begin(), originalPoints.end(), startPoint);
	if (itStart == originalPoints.end()) {
		// 如果指定的起点不在集合中，直接返回空或抛出错误
		std::cerr << "Error: Specified start point not found in the set." << std::endl;
		return {};
	}
	size_t startIndex = std::distance(originalPoints.begin(), itStart);

	std::deque<EntSort> sorted;
	sorted.push_back(startPoint);

	// 2. 准备剩余点
	std::vector<EntSort> remaining;
	remaining.reserve(originalPoints.size() - 1);
	for (size_t i = 0; i < originalPoints.size(); ++i) {
		// 使用索引排除起点
		if (i != startIndex) {
			remaining.push_back(originalPoints[i]);
		}
	}

	// 3. 贪心查找（考虑非闭合曲线的双端点）
	while (!remaining.empty()) {
		const EntSort& current = sorted.back();
		int nearestIndex = -1;
		double minDist = DBL_MAX;
		bool shouldReverse = false;

		// 获取当前零件加工完成后的出口点
		double exitX, exitY;
		getExitPoint(current, exitX, exitY);

		for (int i = 0; i < remaining.size(); ++i) {
			EntSort& candidate = remaining[i];
			double d = distSqToEntry(exitX, exitY, candidate);
			if (d < minDist) {
				minDist = d;
				nearestIndex = i;
				shouldReverse = candidate.reversed;
			}
		}

		if (nearestIndex != -1) {
			remaining[nearestIndex].reversed = shouldReverse;
			sorted.push_back(remaining[nearestIndex]);
			remaining[nearestIndex] = remaining.back();
			remaining.pop_back();
		}
	}
	return sorted;
}

/**
 * 最终的主排序函数：强制从指定点开始，然后应用贪心和 2-Opt 优化
 *
 * @param points 要排序的点集合，会被修改为优化后的路径
 * @param startPoint 指定的起始点
 */
inline void sortPointsOptimal(std::deque<EntSort>& points, const EntSort& startPoint) {
	if (points.size() < 2) return;

	// 1. 生成基于指定起点的贪心路径
	std::deque<EntSort> bestPath = getGreedyPath(points, startPoint);

	// 如果起点没找到，bestPath 会是空的，提前退出
	if (bestPath.empty() && !points.empty()) {
		// 确保原始数据不受影响，但函数执行失败
		return;
	}

	// 2. 在该路径上应用 2-Opt 优化 (去交叉)
	// 2-Opt 确保了虽然起点固定，但后续连接的局部最优性
	applyTwoOpt(bestPath);

	// 3. 写回结果
	points = std::move(bestPath);
}
// ==================== 最短路径排序相关类和函数 结束 ====================

// ==================== U形排序相关函数 ====================

// 起始角点枚举
enum class StartCorner : uint8_t {
	LeftBottom = 0,   // 左下角
	RightBottom = 1,  // 右下角
	RightTop = 2,     // 右上角
	LeftTop = 3       // 左上角
};

// 按指定坐标轴分组（用于U排序）
// axis: true=按Y分组(水平U), false=按X分组(垂直U)
inline std::vector<std::vector<EntSort>> groupByAxis(
	std::deque<EntSort>& ents,
	bool groupByY,
	double tolerance)
{
	if (ents.empty()) return {};

	// 复制并按主轴排序
	std::vector<EntSort> sorted(ents.begin(), ents.end());
	if (groupByY) {
		std::sort(sorted.begin(), sorted.end(), [](const EntSort& a, const EntSort& b) {
			return a.y < b.y;
		});
	} else {
		std::sort(sorted.begin(), sorted.end(), [](const EntSort& a, const EntSort& b) {
			return a.x < b.x;
		});
	}

	// 分组
	std::vector<std::vector<EntSort>> groups;
	std::vector<EntSort> currentGroup;
	double lastValue = groupByY ? sorted[0].y : sorted[0].x;

	for (const auto& ent : sorted) {
		double currentValue = groupByY ? ent.y : ent.x;
		if (currentGroup.empty() || std::abs(currentValue - lastValue) <= tolerance) {
			currentGroup.push_back(ent);
		} else {
			groups.push_back(currentGroup);
			currentGroup.clear();
			currentGroup.push_back(ent);
		}
		lastValue = currentValue;
	}
	if (!currentGroup.empty()) {
		groups.push_back(currentGroup);
	}

	return groups;
}

// 计算组的平均坐标值
inline double getGroupAverage(const std::vector<EntSort>& group, bool useY) {
	if (group.empty()) return 0.0;
	double sum = 0.0;
	for (const auto& ent : group) {
		sum += useY ? ent.y : ent.x;
	}
	return sum / group.size();
}

// 设置非闭合曲线的reversed标记，基于当前行进方向
// direction: true=正向(X/Y升序), false=反向(X/Y降序)
// isHorizontal: true=水平方向判断, false=垂直方向判断
inline void setReversedForDirection(std::vector<EntSort>& group, bool direction, bool isHorizontal) {
	for (auto& ent : group) {
		if (!ent.isClosed) {
			double entryCoord, exitCoord;
			if (isHorizontal) {
				entryCoord = ent.x;
				exitCoord = ent.endX;
			} else {
				entryCoord = ent.y;
				exitCoord = ent.endY;
			}

			if (direction) {
				// 正向行进：希望从较小坐标端进入
				ent.reversed = (exitCoord < entryCoord);
			} else {
				// 反向行进：希望从较大坐标端进入
				ent.reversed = (exitCoord > entryCoord);
			}
		}
	}
}

/**
 * 水平U排序（蛇形按行排列）
 * @param ents 要排序的实体集合
 * @param corner 起始角点
 */
inline void sortByHorizontalU(std::deque<EntSort>& ents, StartCorner corner) {
	if (ents.size() < 2) return;

	// 按Y坐标分组成若干"行"
	auto groups = groupByAxis(ents, true, g_uSortGroupTolerance);
	if (groups.empty()) return;

	// 根据起始角点决定行排列顺序
	bool startFromTop = (corner == StartCorner::LeftTop || corner == StartCorner::RightTop);
	bool startFromRight = (corner == StartCorner::RightBottom || corner == StartCorner::RightTop);

	// 按行的平均Y值排序
	std::sort(groups.begin(), groups.end(), [startFromTop](const std::vector<EntSort>& a, const std::vector<EntSort>& b) {
		double avgA = getGroupAverage(a, true);
		double avgB = getGroupAverage(b, true);
		return startFromTop ? (avgA > avgB) : (avgA < avgB);  // 从上开始则降序，从下开始则升序
	});

	// 蛇形排序：交替改变每行内的X排序方向
	bool currentDirectionLeftToRight = !startFromRight;  // 首行方向
	for (auto& group : groups) {
		// 行内按X排序
		std::sort(group.begin(), group.end(), [currentDirectionLeftToRight](const EntSort& a, const EntSort& b) {
			return currentDirectionLeftToRight ? (a.x < b.x) : (a.x > b.x);
		});

		// 设置非闭合曲线的reversed标记
		setReversedForDirection(group, currentDirectionLeftToRight, true);

		// 下一行反向
		currentDirectionLeftToRight = !currentDirectionLeftToRight;
	}

	// 组装结果
	ents.clear();
	for (const auto& group : groups) {
		for (const auto& ent : group) {
			ents.push_back(ent);
		}
	}
}

/**
 * 垂直U排序（蛇形按列排列）
 * @param ents 要排序的实体集合
 * @param corner 起始角点
 */
inline void sortByVerticalU(std::deque<EntSort>& ents, StartCorner corner) {
	if (ents.size() < 2) return;

	// 按X坐标分组成若干"列"
	auto groups = groupByAxis(ents, false, g_uSortGroupTolerance);
	if (groups.empty()) return;

	// 根据起始角点决定列排列顺序
	bool startFromRight = (corner == StartCorner::RightBottom || corner == StartCorner::RightTop);
	bool startFromTop = (corner == StartCorner::LeftTop || corner == StartCorner::RightTop);

	// 按列的平均X值排序
	std::sort(groups.begin(), groups.end(), [startFromRight](const std::vector<EntSort>& a, const std::vector<EntSort>& b) {
		double avgA = getGroupAverage(a, false);
		double avgB = getGroupAverage(b, false);
		return startFromRight ? (avgA > avgB) : (avgA < avgB);  // 从右开始则降序，从左开始则升序
	});

	// 蛇形排序：交替改变每列内的Y排序方向
	bool currentDirectionBottomToTop = !startFromTop;  // 首列方向
	for (auto& group : groups) {
		// 列内按Y排序
		std::sort(group.begin(), group.end(), [currentDirectionBottomToTop](const EntSort& a, const EntSort& b) {
			return currentDirectionBottomToTop ? (a.y < b.y) : (a.y > b.y);
		});

		// 设置非闭合曲线的reversed标记
		setReversedForDirection(group, currentDirectionBottomToTop, false);

		// 下一列反向
		currentDirectionBottomToTop = !currentDirectionBottomToTop;
	}

	// 组装结果
	ents.clear();
	for (const auto& group : groups) {
		for (const auto& ent : group) {
			ents.push_back(ent);
		}
	}
}

// 设置U排序分组容差
void setUSortGroupTolerance(double tolerance) {
	g_uSortGroupTolerance = tolerance;
	if (g_uSortGroupTolerance < 1e-6) {
		g_uSortGroupTolerance = 1e-6;
	}
}

// ==================== U形排序相关函数 结束 ====================

//由内到外排序
std::deque<SortResult> g_sortResultList;
uint64_t sortFromInsideToOutside(uint64_t entities)
{
	// 初始化GDI+
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	g_entities = *(FileData*)entities;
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

	if (g_entities.entities.empty())
	{
		return (uint64_t)g_data;
	}

	int iPathType = 0;
	INNER::Section section;
	INNER::Entity entity;
	int idx = 0;
	for (auto& ent : g_entities.entities)
	{
		ent = circleToArcs(ent);
		entity.color = ent.color;
		entity.layer = ent.layer;
		entity.sections.clear();
		entity.id = idx;
		idx += 1;
		for (const auto& sec : ent.sections)
		{
			memcpy(&section, &sec, sizeof(FILE_OUTPUT::Section));
			iPathType = section.pathType;
			iPathType %= 10;
			section.pathType = (INNER::PathType)iPathType;
			entity.sections.push_back(section);
		}
		g_rawData->entities.push_back(entity);
	}

	writeData(L"d:\\sortInside(IN).cam", g_entities.entities);

	//填充内外膜信息
	fillInHierarchy();

	//将g_entities.entities按照entity.color从大到小排序，color值大的在前面（越内膜，color值越大）
	std::sort(g_rawData->entities.begin(), g_rawData->entities.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
		return a.color > b.color;
	});

	std::deque<INNER::Entity> sortedEnts;
	std::deque<INNER::Entity> sameLayerEnts;
	std::map<uint64_t, bool> entityReversedMap; // 记录每个实体原始ID是否被翻转
	while (!g_rawData->entities.empty())
	{
		//将g_entities.entities的第一个元素放入sameLayerEnts
		sameLayerEnts.push_back(g_rawData->entities.front());
		g_rawData->entities.pop_front();
		//从g_rawData->entities里找出所有与sameLayerEnts里元素layer相同的元素，放入sameLayerEnts，并从g_rawData->entities里删除
		auto layer = sameLayerEnts.front().layer;
		for (auto iter = g_rawData->entities.begin(); iter != g_rawData->entities.end(); )
		{
			if (iter->layer == layer)
			{
				sameLayerEnts.push_back(*iter);
				iter = g_rawData->entities.erase(iter);
			}
			else
			{
				++iter;
			}
		}
		//对sameLayerEnts里的元素按照内外膜关系进行排序
		std::sort(sameLayerEnts.begin(), sameLayerEnts.end(), [](const INNER::Entity& a, const INNER::Entity& b) {
			return a.color > b.color;
			});
		
		//对同层级深度(同color)的零件进行最短路径排序
		std::deque<INNER::Entity> layerSortedEnts;
		while (!sameLayerEnts.empty())
		{
			//取出同color的零件
			std::deque<INNER::Entity> sameColorEnts;
			sameColorEnts.push_back(sameLayerEnts.front());
			sameLayerEnts.pop_front();
			auto currentColor = sameColorEnts.front().color;
			for (auto iter = sameLayerEnts.begin(); iter != sameLayerEnts.end(); )
			{
				if (iter->color == currentColor)
				{
					sameColorEnts.push_back(*iter);
					iter = sameLayerEnts.erase(iter);
				}
				else
				{
					++iter;
				}
			}

			//如果只有一个零件，直接加入结果
			if (sameColorEnts.size() <= 1)
			{
				for (const auto& ent : sameColorEnts)
				{
					entityReversedMap[ent.id] = false; // 单个零件不需要反向
				}
				layerSortedEnts.insert(layerSortedEnts.end(), sameColorEnts.begin(), sameColorEnts.end());
				continue;
			}

			//将同color零件转换为EntSort进行最短路径排序
			std::deque<EntSort> ents;
			std::map<int, size_t> idToIndex; //id到sameColorEnts索引的映射
			for (size_t i = 0; i < sameColorEnts.size(); ++i)
			{
				const auto& ent = sameColorEnts[i];
				EntSort entSort;
				//获取起点
				if (!ent.sections.empty())
				{
					entSort.x = ent.sections.front().start.x;
					entSort.y = ent.sections.front().start.y;
					entSort.endX = ent.sections.back().end.x;
					entSort.endY = ent.sections.back().end.y;
				}
				entSort.isClosed = isEntityClosed(ent);
				entSort.reversed = false;
				entSort.id = (int)i;
				idToIndex[(int)i] = i;
				ents.push_back(entSort);
			}

			//获取上一个加工完成的位置作为起点（如果layerSortedEnts不为空）
			EntSort startPoint;
			startPoint.x = 0.0;
			startPoint.y = 0.0;
			startPoint.isClosed = true;
			if (!layerSortedEnts.empty())
			{
				const auto& lastEnt = layerSortedEnts.back();
				if (!lastEnt.sections.empty())
				{
					//判断上一个零件是否闭合
					if (isEntityClosed(lastEnt))
					{
						startPoint.x = lastEnt.sections.front().start.x;
						startPoint.y = lastEnt.sections.front().start.y;
					}
					else
					{
						//非闭合零件，出口点是终点
						startPoint.x = lastEnt.sections.back().end.x;
						startPoint.y = lastEnt.sections.back().end.y;
					}
				}
			}

			//添加起点并排序
			ents.push_front(startPoint);
			sortPointsOptimal(ents, startPoint);
			ents.pop_front(); //去掉起点

			//按排序结果重新组织sameColorEnts
			for (const auto& entSort : ents)
			{
				auto& entity = sameColorEnts[idToIndex[entSort.id]];
				bool wasReversed = false;
				//如果需要反向加工，翻转sections
				if (entSort.reversed && !entSort.isClosed)
				{
					wasReversed = true;
					std::reverse(entity.sections.begin(), entity.sections.end());
					for (auto& sec : entity.sections)
					{
						std::swap(sec.start, sec.end);
						//圆弧反向时需要交换方向
						if (sec.pathType == INNER::PathType::CLOCKWISE_ARC)
						{
							sec.pathType = INNER::PathType::COUNTER_CLOCKWISE_ARC;
						}
						else if (sec.pathType == INNER::PathType::COUNTER_CLOCKWISE_ARC)
						{
							sec.pathType = INNER::PathType::CLOCKWISE_ARC;
						}
					}
				}
				// 记录该实体原始ID是否被翻转
				entityReversedMap[entity.id] = wasReversed;
				layerSortedEnts.push_back(entity);
			}
		}

		//将排序后的layerSortedEnts里的元素放入sortedEnts
		sortedEnts.insert(sortedEnts.end(), layerSortedEnts.begin(), layerSortedEnts.end());
	}
	//将排序后的sortedEnts赋值给g_rawData->entities
	g_rawData->entities = sortedEnts;

	//将排序结果的id和reversed放入g_sortResultList
	g_sortResultList.clear();
	for (const auto& ent : g_rawData->entities)
	{
		SortResult result;
		result.id = (int)ent.id;
		// 查找该实体是否被翻转
		auto it = entityReversedMap.find(ent.id);
		result.reversed = (it != entityReversedMap.end()) ? it->second : false;
		g_sortResultList.push_back(result);
	}

	// 清理GDI+
	GdiplusShutdown(gdiplusToken);
	
	//writeData(L"d:\\sortInside(OUT).cam", g_data->entities);

	return (uint64_t)&g_sortResultList;
}

std::deque<PartInfo> g_tempSortPoints;

// 2. 写入函数：将 deque 序列化为二进制文件
bool WriteDequeToBinary(const std::string& filename, const std::deque<PartInfo>& parts) {
	std::ofstream out(filename, std::ios::binary);
	if (!out.is_open()) {
		std::cerr << "无法打开文件进行写入: " << filename << std::endl;
		return false;
	}

	// 第一步：写入元素的个数 (size_t)
	// 这一点至关重要，否则读取时不知道要读多少个
	size_t size = parts.size();
	out.write(reinterpret_cast<const char*>(&size), sizeof(size));

	// 第二步：遍历并写入每个 PartInfo
	for (const auto& p : parts) {
		out.write(reinterpret_cast<const char*>(&p), sizeof(PartInfo));
	}

	out.close();
	return true;
}

// 读取函数：从二进制文件反序列化为 deque
bool ReadDequeFromBinary(const std::string& filename, std::deque<PartInfo>& parts) {
	std::ifstream in(filename, std::ios::binary);
	if (!in.is_open()) {
		std::cerr << "无法打开文件进行读取: " << filename << std::endl;
		return false;
	}

	// 第一步：读取元素的个数 (size_t)
	size_t size = 0;
	in.read(reinterpret_cast<char*>(&size), sizeof(size));
	if (!in) {
		std::cerr << "读取元素个数失败" << std::endl;
		return false;
	}

	// 第二步：清空并预留空间
	parts.clear();

	// 第三步：逐个读取 PartInfo
	for (size_t i = 0; i < size; ++i) {
		PartInfo p;
		in.read(reinterpret_cast<char*>(&p), sizeof(PartInfo));
		if (!in) {
			std::cerr << "读取第 " << i << " 个元素失败" << std::endl;
			return false;
		}
		parts.push_back(p);
	}

	in.close();
	return true;
}

// 最短路径排序入口
/*
method 参数编码：
  低2位 = 排序类型：0=最短路径, 1=水平U, 2=垂直U
  高2位 = 起始角点：0=左下, 1=右下, 2=右上, 3=左上

  method 值速查表

  | method | 排序方式 | 起始角点 |
  |--------|----------|----------|
  | 0      | 最短路径 | -        |
  | 1      | 水平U    | 左下     |
  | 5      | 水平U    | 右下     |
  | 9      | 水平U    | 右上     |
  | 13     | 水平U    | 左上     |
  | 2      | 垂直U    | 左下     |
  | 6      | 垂直U    | 右下     |
  | 10     | 垂直U    | 右上     |
  | 14     | 垂直U    | 左上     |

  调用示例

  // 设置分组容差（可选，默认5.0）
  setUSortGroupTolerance(10.0);

  // 水平U排序，从左下角开始
  sortByShortestPath(entities, 1);

  // 垂直U排序，从右上角开始
  sortByShortestPath(entities, 10);
*/
uint64_t sortByShortestPath(uint64_t entities, uint8_t method, double Tolerance)
{
	g_tempSortPoints = *(std::deque<PartInfo>*)entities;

	//将g_tempSortPoints写成二进制文件
	WriteDequeToBinary("d:\\sortShortestPath(IN).bin", g_tempSortPoints);

	std::deque<EntSort> ents;
	int idx = 0;
	for (const auto& part : g_tempSortPoints)
	{
		EntSort entSort;
		entSort.x = part.startPt.x;
		entSort.y = part.startPt.y;
		entSort.endX = part.endPt.x;
		entSort.endY = part.endPt.y;
		entSort.isClosed = part.isClosed;
		entSort.reversed = false;
		entSort.id = idx;
		idx += 1;
		ents.push_back(entSort);
	}

	// 设置分组容差（可选，默认5.0）
	setUSortGroupTolerance(Tolerance);

	// 解析method参数
	// 低2位 = 排序类型：0=最短路径, 1=水平U, 2=垂直U
	// 高2位 = 起始角点：0=左下, 1=右下, 2=右上, 3=左上
	uint8_t sortType = method & 0x03;
	uint8_t cornerVal = (method >> 2) & 0x03;
	StartCorner corner = static_cast<StartCorner>(cornerVal);

	switch (sortType) {
		case 0:  // 最短路径（保持原逻辑）
		{
			EntSort startPoint;
			startPoint.x = 0.0;
			startPoint.y = 0.0;
			startPoint.isClosed = true;
			ents.push_back(startPoint); //临时加入起点
			sortPointsOptimal(ents, startPoint);
			ents.erase(ents.begin()); //去掉起点
			break;
		}
		case 1:  // 水平U排序
			sortByHorizontalU(ents, corner);
			break;
		case 2:  // 垂直U排序
			sortByVerticalU(ents, corner);
			break;
		default:  // 默认使用最短路径
		{
			EntSort startPoint;
			startPoint.x = 0.0;
			startPoint.y = 0.0;
			startPoint.isClosed = true;
			ents.push_back(startPoint);
			sortPointsOptimal(ents, startPoint);
			ents.erase(ents.begin());
			break;
		}
	}

	//将排序结果的id和reversed放入g_sortResultList
	g_sortResultList.clear();
	for (const auto& entSort : ents)
	{
		SortResult result;
		result.id = entSort.id;
		result.reversed = entSort.reversed;
		g_sortResultList.push_back(result);
	}

	return (uint64_t)&g_sortResultList;
}

void curveSmoothingSetting(int smoothMethod, double precision, double minSmoothAngle, double iteration, double dashLength)
{
	g_smoothMethod = smoothMethod;
	g_precision = precision;
	g_minSmoothAngle = minSmoothAngle;
	g_iteration = iteration;
	g_dashLength = dashLength;
	if (g_dashLength < 1e-2)
	{
		g_dashLength = 1e-2;
	}
}

void removeTinySetting(double length)
{
	g_rmvtnyPrecison = length;
}

void mergeCurveSetting(double precision)
{
    g_mrgcrvPrecison = precision;
}

void removeDuplicated(double precision)
{
    g_rmvDupTol = precision;
}

void addLeadSetting(uint64_t leadSetting)
{
    g_leadSettingAddr = leadSetting;
}

void addMicroSetting(uint64_t microSetting)
{
    g_microSetting = *(Micro*)microSetting;
}

//通讯模块
#define CMD_OBJ_SIZE	(2008)
#define BLK_OBJ_SIZE	(20 * 1024 * 1024)
#define LOG_ADDRESS		L"c:\\RDTECH\\maxCam.log"

typedef void(*CmdFuncPtr)(int32_t, const std::vector<std::wstring>&);
CmdFuncPtr g_cmdFunc = nullptr;
char* m_cmdSpace = nullptr;
ObjMgr* m_objmgr = nullptr;
std::mutex logLock;

//====================================== ObjMgr ==============================================
#define UNUSED			0
#define READ			1
#define NEW				2
#define TARGET_MEMO		_M_MemoArray[__memoId - 1]
#define MUTEX_NAME       L"Mutex"
#define SEM_EMPTY_NAME   L"SemEmpty"
#define SEM_FULL_NAME    L"SemFull"

std::map<std::wstring, LockPack> g_lockMap;
bool ObjMgr::enroll(const std::wstring& __memName, const Byte& __memoId, const size_t& __memoAddr, const unsigned& __memoSize, const unsigned& __dataSize)
{
	if (__dataSize > __memoSize || __memoSize == 0 || __dataSize == 0) return false;
	if (_M_DataSize == 0)
	{
		memset(_M_Data, 0, sizeof(_M_Data));
		_M_DataSize = __memName.size();
		for (size_t i = 0; i < _M_DataSize; i++)
		{
			_M_Data[i] = __memName[i];
		}
	}

	TARGET_MEMO = MemoInfo(__memoAddr, __memoSize, __dataSize);
	std::wstring mutexName = MUTEX_NAME;
	mutexName.append(__memName);
	mutexName.append(std::to_wstring(__memoId));

	LockPack pack;
	if (g_lockMap.find(__memName) != g_lockMap.end())
	{
		pack = g_lockMap[__memName];
	}
	pack.hMutex[__memoId - 1] = CreateMutexW(NULL, FALSE, mutexName.c_str());
	g_lockMap[__memName] = pack;
	_M_LockPackSize += 1;

	memset(((Byte*)this) + __memoAddr, UNUSED, __memoSize);
	return true;
}

bool ObjMgr::push(const unsigned& __memoId, void* __dataPtr)
{
	bool ret = true;

	std::wstring memName;
	wchar_t wch = 0;
	for (size_t i = 0; i < _M_DataSize; i++)
	{
		wch = _M_Data[i];
		memName.push_back(wch);
	}

	LockPack pack = g_lockMap[memName];
	// 加锁写入
	WaitForSingleObject(pack.hMutex[__memoId - 1], INFINITE);

	if (TARGET_MEMO._M_CurDataNum >= TARGET_MEMO._M_MaxDataNum)
	{
		ret = false;
		goto EXIT;
	}

	if (TARGET_MEMO._M_PushPtr - TARGET_MEMO._M_MemoAddr + LOCK_BYTE + TARGET_MEMO._M_DataSize > TARGET_MEMO._M_MemoSize)
	{
		TARGET_MEMO._M_PushPtr = TARGET_MEMO._M_MemoAddr;
	}

	if (DERF((Byte*)this + TARGET_MEMO._M_PushPtr) == NEW)
	{
		ret = false;
		goto EXIT;
	}
	memcpy((Byte*)this + TARGET_MEMO._M_PushPtr + LOCK_BYTE, __dataPtr, TARGET_MEMO._M_DataSize);
	TARGET_MEMO._M_CurDataNum += 1;
	DERF((Byte*)this + TARGET_MEMO._M_PushPtr) = NEW;
	TARGET_MEMO._M_PushPtr += (LOCK_BYTE + static_cast<size_t>(TARGET_MEMO._M_DataSize));

EXIT:
	ReleaseMutex(pack.hMutex[__memoId - 1]);
	return ret;
}

bool ObjMgr::take(const unsigned& __memoId, void* __dataPtr)
{
	bool ret = true;

	std::wstring memName;
	wchar_t wch = 0;
	for (size_t i = 0; i < _M_DataSize; i++)
	{
		wch = _M_Data[i];
		memName.push_back(wch);
	}

	LockPack pack = g_lockMap[memName];
	// 加锁读取
	WaitForSingleObject(pack.hMutex[__memoId - 1], INFINITE);

	if (TARGET_MEMO._M_CurDataNum == 0)
	{
		ret = false;
		goto EXIT;
	}

	if (TARGET_MEMO._M_TakePtr - TARGET_MEMO._M_MemoAddr + LOCK_BYTE + TARGET_MEMO._M_DataSize > TARGET_MEMO._M_MemoSize)
	{
		TARGET_MEMO._M_TakePtr = TARGET_MEMO._M_MemoAddr;
	}

	if (DERF((Byte*)this + TARGET_MEMO._M_TakePtr) != NEW)
	{
		ret = false;
		goto EXIT;
	}

	memcpy(__dataPtr, (Byte*)this + TARGET_MEMO._M_TakePtr + LOCK_BYTE, TARGET_MEMO._M_DataSize);
	TARGET_MEMO._M_CurDataNum -= 1;
	DERF((Byte*)this + TARGET_MEMO._M_TakePtr) = READ;
	TARGET_MEMO._M_TakePtr += (LOCK_BYTE + static_cast<size_t>(TARGET_MEMO._M_DataSize));

EXIT:
	ReleaseMutex(pack.hMutex[__memoId - 1]);
	return ret;
}

ObjMgr* setObjMgr(Byte* __mgrAddr)
{
	memset(__mgrAddr, 0, sizeof(ObjMgr));
	return (ObjMgr*)__mgrAddr;
}

ObjMgr* getObjMgr(Byte* __mgrAddr)
{
	ObjMgr* ret = (ObjMgr*)__mgrAddr;
	std::wstring memName;
	wchar_t wch = 0;
	for (size_t i = 0; i < ret->_M_DataSize; i++)
	{
		wch = ret->_M_Data[i];
		memName.push_back(wch);
	}
	if (g_lockMap.find(memName) == g_lockMap.end())
	{
		g_lockMap[memName] = LockPack();
	}
	auto& pack = g_lockMap[memName];
	for (int i = 0; i < ret->_M_LockPackSize; i++)
	{
		std::wstring mutexName = MUTEX_NAME;
		mutexName.append(memName);
		mutexName.append(std::to_wstring(i + 1));
		pack.hMutex[i] = OpenMutexW(SYNCHRONIZE, FALSE, mutexName.c_str());
	}
	return ret;
}
//=================================================================================

void autoSendCmd(int32_t cmd, std::vector<std::wstring> params)
{
	Byte buffer[CMD_OBJ_SIZE];
	memset(buffer, 0, sizeof(buffer));
	uint64_t shift = 0;
	memcpy(buffer + shift, &cmd, sizeof(cmd));
	shift += sizeof(cmd);
	Byte* wstrAddr = nullptr;
	uint64_t wstrLength = 0;
	for (const auto& wstr : params)
	{
		if (shift >= CMD_OBJ_SIZE) break;
		wstrLength = wstr.size() * 2 + 1;
		wstrAddr = new Byte[wstrLength];
		*wstrAddr = wstr.size() * 2;
		for (size_t i = 0; i < wstr.size(); i++)
		{
			memcpy(wstrAddr + 1 + i * 2, &wstr[i], sizeof(wchar_t));
		}
		memcpy(buffer + shift, wstrAddr, wstrLength);
		shift += wstrLength;
		delete[] wstrAddr;
	}
	while (!m_objmgr->push(2, buffer))
	{
		Sleep(10);
	}
}
//获取当前时间
std::string getCurTime()
{
    auto now = std::chrono::system_clock::now();
    //通过不同精度获取相差的毫秒数
    uint64_t dis_millseconds = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()
        - std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count() * 1000;
    time_t tt = std::chrono::system_clock::to_time_t(now);
    auto time_tm = localtime(&tt);
    char strTime[25] = { 0 };
    sprintf(strTime, "%d-%02d-%02d %02d:%02d:%02d:%03d", time_tm->tm_year + 1900,
        time_tm->tm_mon + 1, time_tm->tm_mday, time_tm->tm_hour,
        time_tm->tm_min, time_tm->tm_sec, (int)dis_millseconds);
    return strTime;
}

bool appendText(const std::wstring& outFile, const std::string& text)
{
    FILE* stream = nullptr;
    _wfopen_s(&stream, outFile.c_str(), L"ab"); // append binary
    if (!stream) return false;

    _fseeki64(stream, 0, SEEK_END);
    size_t written = fwrite(text.data(), 1, text.size(), stream);

    fclose(stream);
    return written == text.size();
}

void logMessageIn(int32_t cmd, std::vector<std::wstring> params)
{
    std::string versionStr;
    versionStr = getCurTime();
    versionStr.append(" +08:00 [Information] \"");

	std::wstring param[10];
	for (size_t i = 0; i < params.size(); i++)
	{
		param[i] = params[i];
	}
	std::wstring retStr = L"{\"cmd\":";
	switch (cmd)
	{
	case 2:
		retStr.append(L"\"selectCategory\",\"para\":").append(L"{\"strCategory\":\"").append(param[0]).append(L"\"}");
		break;
	case 3:
		retStr.append(L"\"setLayer\",\"para\":").append(L"{\"strLayer\":\"").append(param[0]).append(L"\"}");
		break;
	case 4:
		retStr.append(L"\"setLayer\",\"para\":").append(L"null");
		break;
	case 5:
		retStr.append(L"\"addPartList\",\"para\":").append(L"null");
		break;
	case 6:
		retStr.append(L"\"addPart4RectCircle\",\"para\":").append(L"null");
		break;
	case 7:
		retStr.append(L"\"addPart4SquareTrapezoid\",\"para\":").append(L"null");
		break;
	case 8:
		retStr.append(L"\"addPartExcel\",\"para\":").append(L"null");
		break;
	case 9:
		retStr.append(L"\"delPart\",\"para\":").append(L"{\"graphNoList\":[\"").append(param[0]).append(L"\"]}");
		break;
	case 10:
		retStr.append(L"\"updatePartInfo\",\"para\":").append(L"{\"strGraphNo\":\"").append(param[0]).append(L"\"}");
		break;
	case 11:
		retStr.append(L"\"updatePartCount\",\"para\":").append(L"{\"graphNoList\":[\"").append(param[0]).append(L"\"]}");
		break;
	case 12:
		retStr.append(L"\"selectPart\",\"para\":").append(L"{\"strGraphNo\":\"").append(param[0]).append(L"\"}");
		break;
	case 13:
		retStr.append(L"\"selectAllPart\",\"para\":").append(L"{\"strIsAll\":\"").append(param[0]).append(L"\"}");
		break;
	case 14:
		retStr.append(L"\"createPrj\",\"para\":").append(L"null");
		break;
	case 15:
		retStr.append(L"\"openPrj\",\"para\":").append(L"null");
		break;
	case 16:
		retStr.append(L"\"openDxf\",\"para\":").append(L"null");
		break;
	case 17:
		retStr.append(L"\"savePrj\",\"para\":").append(L"null");
		break;
	case 18:
		retStr.append(L"\"printReport\",\"para\":").append(L"null");
		break;
	case 19:
		retStr.append(L"\"runNest\",\"para\":").append(L"null");
		break;
	case 20:
		retStr.append(L"\"dragPart\",\"para\":").append(L"{\"strGraphNo\":\"").append(param[0]).append(L"\"}");
		break;
	case 21:
		retStr.append(L"\"arrayCopy\",\"para\":").append(L"null");
		break;
	case 22:
		retStr.append(L"\"dragCopy\",\"para\":").append(L"null");
		break;
	case 23:
		retStr.append(L"\"delNestPart\",\"para\":").append(L"null");
		break;
	case 24:
		retStr.append(L"\"autoCloseTo\",\"para\":").append(L"null");
		break;
	case 25:
		retStr.append(L"\"autoOffset\",\"para\":").append(L"null");
		break;
	case 26:
		retStr.append(L"\"checkOverlap\",\"para\":").append(L"null");
		break;
	case 27:
		retStr.append(L"\"combineOptimize\",\"para\":").append(L"null");
		break;
	case 28:
		retStr.append(L"\"setStartPoint\",\"para\":").append(L"null");
		break;
	case 29:
		retStr.append(L"\"setDirection\",\"para\":").append(L"null");
		break;
	case 30:
		retStr.append(L"\"setLeadLine\",\"para\":").append(L"null");
		break;
	case 31:
		retStr.append(L"\"setSort\",\"para\":").append(L"null");
		break;
	case 32:
		retStr.append(L"\"setAngleProtect\",\"para\":").append(L"null");
		break;
	case 33:
		retStr.append(L"\"setMicroLink\",\"para\":").append(L"null");
		break;
	case 34:
		retStr.append(L"\"openNcFile\",\"para\":").append(L"{\"filePath\":\"").append(param[0]).append(L"\"}");
		break;
	case 35:
		retStr.append(L"\"createNcCode\",\"para\":").append(L"{\"bReset\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"bIsFromStart\":\"").append(param[1]).append(L"\"}");
		break;
	case 36:
		retStr.append(L"\"recoverNc\",\"para\":").append(L"null");
		break;
	case 37:
		retStr.append(L"\"simulationNc\",\"para\":").append(L"null");
		break;
	case 38:
		if (params.empty()) return;
		retStr.append(L"\"setPosition\",\"para\":").append(L"{\"postionX\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"postionY\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"gCode\":\"").append(param[2]).append(L"\"}");
		break;
	case 39:
		retStr.append(L"\"setCuttingPos\",\"para\":").append(L"{\"mode\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"postionX\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"postionY\":\"").append(param[2]).append(L"\"}");
		break;
	case 40:
		retStr.append(L"\"showGraphConfig\",\"para\":").append(L"null");
		break;
	case 41:
		retStr.append(L"\"showNestConfig\",\"para\":").append(L"null");
		break;
	case 42:
		retStr.append(L"\"showTechConfig\",\"para\":").append(L"{\"page\":\"").append(param[0]).append(L"\"}");
		break;
	case 43:
		retStr.append(L"\"showSysConfig\",\"para\":").append(L"null");
		break;
	case 46:
		retStr.append(L"\"wholeSheetView\",\"para\":").append(L"null");
		break;
	case 47:
		retStr.append(L"\"enableShowGrid\",\"para\":").append(L"null");
		break;
	case 48:
		retStr.append(L"\"enableShowPartNo\",\"para\":").append(L"null");
		break;
	case 49:
		retStr.append(L"\"movePartNo\",\"para\":").append(L"null");
		break;
	case 50:
		retStr.append(L"\"enableShowSortNo\",\"para\":").append(L"null");
		break;
	case 51:
		retStr.append(L"\"enableShowDirection\",\"para\":").append(L"null");
		break;
	case 52:
		retStr.append(L"\"enableShowSize\",\"para\":").append(L"null");
		break;
	case 53:
		retStr.append(L"\"enableShowEndPoint\",\"para\":").append(L"null");
		break;
	case 54:
		retStr.append(L"\"enableShowCommonLine\",\"para\":").append(L"null");
		break;
	case 55:
		retStr.append(L"\"enableShowOffset\",\"para\":").append(L"null");
		break;
	case 56:
		retStr.append(L"\"queryPartInfo\",\"para\":").append(L"null");
		break;
	case 57:
		retStr.append(L"\"queryDistanceAngle\",\"para\":").append(L"null");
		break;
	case 58:
		retStr.append(L"\"queryPointLineDistance\",\"para\":").append(L"null");
		break;
	case 59:
		retStr.append(L"\"queryPartSpace\",\"para\":").append(L"null");
		break;
	case 60:
		retStr.append(L"\"querySheetInfo\",\"para\":").append(L"null");
		break;
	case 62:
		retStr.append(L"\"setLayerProperties\",\"para\":").append(L"{\"strLayer\":\"").append(param[0]).append(L"\"}");
		break;
	case 64:
		retStr.append(L"\"isHaveSelect\",\"para\":").append(L"null");
		break;
	case 65:
		retStr.append(L"\"setSheetOffset\",\"para\":").append(L"{\"offsetX\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"offsetY\":\"").append(param[1]).append(L"\"}");
		break;
	case 66:
		retStr.append(L"\"showView\",\"para\":").append(L"{\"index\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"bShow\":\"").append(param[1]).append(L"\"}");
		break;
	case 67:
		retStr.append(L"\"stopTracing\",\"para\":").append(L"null");
		break;
	case 68:
		retStr.append(L"\"setFlyCut\",\"para\":").append(L"null");
		break;
	case 69:
		retStr.append(L"\"arrayNest\",\"para\":").append(L"null");
		break;
	case 70:
		retStr.append(L"\"setStartPointManual\",\"para\":").append(L"null");
		break;
	case 71:
		retStr.append(L"\"setDirectionManual\",\"para\":").append(L"null");
		break;
	case 72:
		retStr.append(L"\"setLeadLineManual\",\"para\":").append(L"null");
		break;
	case 73:
		retStr.append(L"\"setSortManual\",\"para\":").append(L"null");
		break;
	case 74:
		retStr.append(L"\"showLeadLineConfig\",\"para\":").append(L"null");
		break;
	case 75:
		retStr.append(L"\"setLeadLineSa\",\"para\":").append(L"null");
		break;
	case 76:
		retStr.append(L"\"delLeadLine\",\"para\":").append(L"null");
		break;
	case 77:
		retStr.append(L"\"showSortConfig\",\"para\":").append(L"null");
		break;
	case 78:
		retStr.append(L"\"checkContOverlap\",\"para\":").append(L"null");
		break;
	case 79:
		retStr.append(L"\"isTaskrun\",\"para\":").append(L"null");
		break;
	case 80:
		retStr.append(L"\"setBridgeCut\",\"para\":").append(L"null");
		break;
	case 82:
		retStr.append(L"\"drawLine\",\"para\":").append(L"null");
		break;
	case 83:
		retStr.append(L"\"drawPolyLine\",\"para\":").append(L"null");
		break;
	case 84:
		retStr.append(L"\"drawArc\",\"para\":").append(L"null");
		break;
	case 85:
		retStr.append(L"\"drawCircle\",\"para\":").append(L"null");
		break;
	case 86:
		retStr.append(L"\"drawRectangle\",\"para\":").append(L"null");
		break;
	case 87:
		retStr.append(L"\"drawPolygon\",\"para\":").append(L"null");
		break;
	case 88:
		retStr.append(L"\"drawText\",\"para\":").append(L"null");
		break;
	case 89:
		retStr.append(L"\"drawCreatePart\",\"para\":").append(L"null");
		break;
	case 90:
		retStr.append(L"\"setOddRectangle\",\"para\":").append(L"null");
		break;
	case 91:
		retStr.append(L"\"setOddAccuracy\",\"para\":").append(L"null");
		break;
	case 92:
		retStr.append(L"\"saveDxf\",\"para\":").append(L"null");
		break;
	case 93:
		retStr.append(L"\"setNcOrigin\",\"para\":").append(L"{\"mode\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"xPos\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"yPos\":\"").append(param[2]).append(L"\"}");
		break;
	case 94:
		retStr.append(L"\"setAllPartPos\",\"para\":").append(L"{\"mode\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"xPos\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"yPos\":\"").append(param[2]).append(L"\"}");
		break;
	case 95:
		retStr.append(L"\"setPartZoom\",\"para\":").append(L"{\"center\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"scale\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"len\":\"").append(param[2]).append(L"\"}");
		break;
	case 96:
		retStr.append(L"\"setPartAlign\",\"para\":").append(L"{\"type\":\"").append(param[0]).append(L"\"}");
		break;
	case 97:
		retStr.append(L"\"delCompensate\",\"para\":").append(L"null");
		break;
	case 98:
		retStr.append(L"\"delTrace\",\"para\":").append(L"null");
		break;
	case 99:
		retStr.append(L"\"delAngle\",\"para\":").append(L"null");
		break;
	case 100:
		retStr.append(L"\"delMicroconnect\",\"para\":").append(L"null");
		break;
	case 101:
		retStr.append(L"\"delCoolingPoint\",\"para\":").append(L"null");
		break;
	case 102:
		retStr.append(L"\"setCoolingPoint\",\"para\":").append(L"null");
		break;
	case 103:
		retStr.append(L"\"setContType\",\"para\":").append(L"{\"type\":\"").append(param[0]).append(L"\"}");
		break;
	case 104:
		retStr.append(L"\"drawPoint\",\"para\":").append(L"null");
		break;
	case 105:
		retStr.append(L"\"drawRoundRectangle\",\"para\":").append(L"null");
		break;
	case 106:
		retStr.append(L"\"drawEllipse\",\"para\":").append(L"null");
		break;
	case 107:
		retStr.append(L"\"openDxfNoDlg\",\"para\":").append(L"{\"filePath\":\"").append(param[0]).append(L"\"}");
		break;
	case 108:
		retStr.append(L"\"setLayerInfo\",\"para\":").append(L"{\"layerid\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"name\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"colorR\":\"").append(param[2]).append(L"\",");
		retStr.append(L"\"colorG\":\"").append(param[3]).append(L"\",");
		retStr.append(L"\"colorB\":\"").append(param[4]).append(L"\"}");
		break;
	case 109:
		retStr.append(L"\"setCornerLoopManual\",\"para\":").append(L"null");
		break;
	case 110:
		retStr.append(L"\"setCornerFilletManual\",\"para\":").append(L"null");
		break;
	case 111:
		retStr.append(L"\"setCornerProtectManual\",\"para\":").append(L"null");
		break;
	case 112:
		retStr.append(L"\"openPrjNoDlg\",\"para\":").append(L"{\"filePath\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"type\":\"").append(param[1]).append(L"\"}");
		break;
	case 113:
		retStr.append(L"\"getTxtInfo\",\"para\":").append(L"null");
		break;
	case 114:
		retStr.append(L"\"setTxtInfo\",\"para\":").append(L"{\"text\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"font\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"height\":\"").append(param[2]).append(L"\",");
		retStr.append(L"\"width\":\"").append(param[3]).append(L"\",");
		retStr.append(L"\"space\":\"").append(param[4]).append(L"\",");
		retStr.append(L"\"precision\":\"").append(param[5]).append(L"\",");
		retStr.append(L"\"bold\":\"").append(param[6]).append(L"\",");
		retStr.append(L"\"italic\":\"").append(param[7]).append(L"\",");
		retStr.append(L"\"isFit\":\"").append(param[8]).append(L"\",");
		retStr.append(L"\"fitCompress\":\"").append(param[9]).append(L"\"}");
		break;
	case 115:
		retStr.append(L"\"setBufPartNc\",\"para\":").append(L"{\"buf\":\"").append(param[0]).append(L"\"}");
		break;
	case 116:
		retStr.append(L"\"exit\",\"para\":").append(L"null");
		break;
	case 117:
		retStr.append(L"\"setCounterbore\",\"para\":").append(L"{\"enternal\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"num\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"offset\":\"").append(param[2]).append(L"\",");
		retStr.append(L"\"min\":\"").append(param[3]).append(L"\",");
		retStr.append(L"\"max\":\"").append(param[4]).append(L"\"}");
		break;
	case 118:
		retStr.append(L"\"saveAsPrj\",\"para\":").append(L"null");
		break;
	case 119:
		retStr.append(L"\"setDeslagging\",\"para\":").append(L"{\"enable\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"circle\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"radius\":\"").append(param[2]).append(L"\"}");
		break;
	case 120:
		retStr.append(L"\"getCuttingInfo\",\"para\":").append(L"null");
		break;
	case 121:
		retStr.append(L"\"setMicroLinkManual\",\"para\":").append(L"null");
		break;
	case 122:
		retStr.append(L"\"setTrace\",\"para\":").append(L"null");
		break;
	case 123:
		retStr.append(L"\"setNcFilm\",\"para\":").append(L"{\"buf\":\"").append(param[0]).append(L"\"}");
		break;
	case 124:
		retStr.append(L"\"getSoftdog\",\"para\":").append(L"null");
		break;
	case 125:
		retStr.append(L"\"getNestPartSize\",\"para\":").append(L"null");
		break;
	case 126:
		retStr.append(L"\"autoSave\",\"para\":").append(L"null");
		break;
	case 127:
		retStr.append(L"\"setSimSpeed\",\"para\":").append(L"{\"speed\":\"").append(param[0]).append(L"\"}");
		break;
	case 128:
		retStr.append(L"\"stopNcSim\",\"para\":").append(L"null");
		break;
	case 129:
		retStr.append(L"\"getEditFlag\",\"para\":").append(L"null");
		break;
	case 130:
		retStr.append(L"\"setEditFlag\",\"para\":").append(L"null");
		break;
	case 131:
		retStr.append(L"\"setSheetSize\",\"para\":").append(L"{\"width\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"height\":\"").append(param[1]).append(L"\"}");
		break;
	case 132:
		retStr.append(L"\"openFileDlg\",\"para\":").append(L"null");
		break;
	case 133:
		retStr.append(L"\"setNcPic\",\"para\":").append(L"{\"path\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"height\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"wide\":\"").append(param[2]).append(L"\"}");
		break;
	case 134:
		retStr.append(L"\"getAllLayer\",\"para\":").append(L"null");
		break;
	case 135:
		retStr.append(L"\"showCam\",\"para\":").append(L"null");
		break;
	case 983:
		retStr.append(L"\"bUseMicroConnect\",\"para\":").append(L"{\"layerID\":\"").append(param[0]).append(L"\"}");
		break;
	case 984:
		retStr.append(L"\"AutoSetMicroConnect\",\"para\":").append(L"{\"layerID\":\"").append(param[0]).append(L"\"}");
		break;
	case 985:
		retStr.append(L"\"getPartFiles\",\"para\":").append(L"{\"path\":\"").append(param[0]).append(L"\"}");
		break;
	case 986:
		retStr.append(L"\"setFastMicroConnect\",\"para\":").append(L"{\"type\":\"").append(param[0]).append(L"\"}");
		break;
	case 987:
		retStr.append(L"\"setTheme\",\"para\":").append(L"{\"type\":\"").append(param[0]).append(L"\"}");
		break;
	case 988:
		retStr.append(L"\"saveAsNc\",\"para\":").append(L"{\"filePath\":\"").append(param[0]).append(L"\"}");
		break;
	case 989:
		retStr.append(L"\"resumeNc\",\"para\":").append(L"null");
		break;
	case 990:
		retStr.append(L"\"showCutInfo\",\"para\":").append(L"{\"time\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"producePlanCount\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"produceTotalCount\":\"").append(param[2]).append(L"\"}");
		break;
	case 991:
		retStr.append(L"\"freshView\",\"para\":").append(L"null");
		break;
	case 992:
		retStr.append(L"\"startTracing\",\"para\":").append(L"null");
		break;
	case 993:
		retStr.append(L"\"setTracingColor\",\"para\":").append(L"{\"colorR\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"colorG\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"colorB\":\"").append(param[2]).append(L"\"}");
		break;
	case 994:
		retStr.append(L"\"setLaserState\",\"para\":").append(L"{\"laserOn\":\"").append(param[0]).append(L"\"}");
		break;
	case 995:
		retStr.append(L"\"setSimColor\",\"para\":").append(L"{\"colorR\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"colorG\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"colorB\":\"").append(param[2]).append(L"\"}");
		break;
	case 996:
		retStr.append(L"\"pauseNcSim\",\"para\":").append(L"{\"state\":\"").append(param[0]).append(L"\"}");
		break;
	case 997:
		retStr.append(L"\"pauseTracing\",\"para\":").append(L"{\"state\":\"").append(param[0]).append(L"\"}");
		break;
	case 998:
		retStr.append(L"\"setTechOptions\",\"para\":").append(L"{\"layerID\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"isPreHole\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"isCovering\":\"").append(param[2]).append(L"\",");
		retStr.append(L"\"isWorking\":\"").append(param[3]).append(L"\"}");
		break;
	case 999:
		retStr.append(L"\"createDataStream\",\"para\":").append(L"{\"bReset\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"bIsFromStart\":\"").append(param[1]).append(L"\"}");
		break;
	case 1000:
		retStr.append(L"\"setCuttingStream\",\"para\":").append(L"{\"mode\":\"").append(param[0]).append(L"\",");
		retStr.append(L"\"postionX\":\"").append(param[1]).append(L"\",");
		retStr.append(L"\"postionY\":\"").append(param[2]).append(L"\"}");
		break;
	case 1001:
		retStr.append(L"\"stopDataStream\",\"para\":").append(L"null");
		break;
	/*case 2000:
		retStr.append(L"\"startFromBegin\",\"para\":").append(L"null");
		break;*/
	default:
		break;
	}
	retStr.append(L"}");

    std::string retStrA = convert(retStr.c_str());

    LOG_INFO("recv: " + retStrA);
    versionStr.append(retStrA);
    versionStr.append("\"接收成功!\n");
    appendText(LOG_ADDRESS, versionStr);
}

void logMessageOut(int32_t cmd, std::vector<std::wstring> __params)
{
    std::string versionStr;
    versionStr = getCurTime();
    versionStr.append(" +08:00 [Information] ");

	std::wstring params[20];
	for (size_t i = 0; i < __params.size(); i++)
	{
		params[i] = __params[i];
		if (params[i] == L"CVEMPT")
		{
			params[i].clear();
		}
	}
	std::wstring retStr = L"{\"cmd\":";
	bool appendEnd = true;
	switch (cmd)
	{
	case 0:
		retStr.append(L"\"NetWinStartup\",\"para\":").append(L"{\"bFinished\":\"").append(params[0]).append(L"\",");
		retStr.append(L"\"handle\":\"").append(params[1]).append(L"\"}");
		break;
	case 1:
		retStr.append(L"\"openTechDialog\",\"para\":").append(L"null");
		break;
	case 2:
		retStr.append(L"\"LocateType\",\"para\":").append(L"{\"type\":\"").append(params[0]).append(L"\"}");
		break;
	case 37:
		retStr.append(L"\"SimulateFinished\",\"para\":").append(L"{\"status\":\"").append(params[0]).append(L"\"}");
		break;
	case 67:
		retStr.append(L"\"stopTracing\",\"para\":").append(L"{\"status\":\"").append(params[0]).append(L"\"}");
		break;
	case 112:
		retStr.append(L"\"openPrjNoDlg\",\"para\":").append(L"{\"filePath\":\"").append(params[0]).append(L"\"}");
		break;
	case 119:
		retStr.append(L"\"setDeslagging\",\"para\":").append(L"{\"status\":\"").append(params[0]).append(L"\"}");
		break;
	case 120:
		retStr.append(L"\"getCuttingInfo\",\"para\":").append(L"{\"CutLength\":\"").append(params[0]).append(L"\",");
		retStr.append(L"\"fastLength\":\"").append(params[1]).append(L"\",");
		retStr.append(L"\"focus\":\"").append(params[2]).append(L"\",");
		retStr.append(L"\"gas\":\"").append(params[3]).append(L"\",");
		retStr.append(L"\"method\":\"").append(params[4]).append(L"\",");
		retStr.append(L"\"pierceNum\":\"").append(params[5]).append(L"\",");
		retStr.append(L"\"prjName\":\"").append(params[6]).append(L"\",");
		retStr.append(L"\"shtCount\":\"").append(params[7]).append(L"\",");
		retStr.append(L"\"shtMaterial\":\"").append(params[8]).append(L"\",");
		retStr.append(L"\"shtThick\":\"").append(params[9]).append(L"\",");
		retStr.append(L"\"shtlength\":\"").append(params[10]).append(L"\",");
		retStr.append(L"\"shtwidth\":\"").append(params[11]).append(L"\",");
		retStr.append(L"\"workTime\":\"").append(params[12]).append(L"\",");
		retStr.append(L"\"MaxX\":\"").append(params[13]).append(L"\",");
		retStr.append(L"\"MaxY\":\"").append(params[14]).append(L"\",");
		retStr.append(L"\"MinX\":\"").append(params[15]).append(L"\",");
		retStr.append(L"\"MinY\":\"").append(params[16]).append(L"\"}");
		break;
	case 125:
		retStr.append(L"\"getNestPartSize\",\"para\":").append(L"{\"MaxX\":\"").append(params[0]).append(L"\",");
		retStr.append(L"\"MaxY\":\"").append(params[1]).append(L"\",");
		retStr.append(L"\"MinX\":\"").append(params[2]).append(L"\",");
		retStr.append(L"\"MinY\":\"").append(params[3]).append(L"\"}");
		break;
	case 132:
		retStr.append(L"\"setOpenFile\",\"para\":").append(L"{\"strFileName\":\"").append(params[0]).append(L"\"}");
		break;
	case 133:
		retStr.append(L"\"setPicPath\",\"para\":").append(L"{\"strBmpPath\":\"").append(params[0]).append(L"\",");
		retStr.append(L"\"status\":\"").append(params[1]).append(L"\"}");
		break;
	case 134:
		retStr.append(L"\"getAllLayer\",\"para\":").append(L"{\"strLayerId\":\"").append(params[0]).append(L"\"}");
		break;
	case 983:
		retStr.append(L"\"bUseMicroConnect\",\"para\":").append(L"{\"status\":\"").append(params[0]).append(L"\"}");
		break;
	case 985:
		retStr.append(L"\"getPartFiles\",\"para\":").append(L"{\"files\":\"").append(params[0]).append(L"\"}");
		break;
	case 986:
		retStr.append(L"\"setFastMicroConnect\",\"para\":").append(L"{\"type\":\"").append(params[0]).append(L"\"}");
		break;
	case 988:
		retStr.append(L"\"saveAsNc\",\"para\":").append(L"{\"filePath\":\"").append(params[0]).append(L"\",");
		retStr.append(L"\"status\":\"").append(params[1]).append(L"\"}");
		break;
	case 1002:
		retStr.append(L"\"setBreakNcFile\",\"para\":").append(L"{\"strNcFileName\":\"\"}");
		break;
	case -1:
		retStr = L"1</layer><minPoint><x>0</x><y>0</y>";
		appendEnd = false;
		break;
	case -3:
		retStr = L"{\"cmd\":\"streamEnd\",\"para\":null}";
		appendEnd = false;
		break;
	case -4:
		retStr = L"{\"cmd\":\"setNcFile\",\"para\":{\"strNcFileName\":\"C:\\\\RDTECH\\\\entities.xml\"}}";
		appendEnd = false;
		break;
	case -5:
		retStr = L"{\"cmd\":\"setBreakNcFile\",\"para\":{\"strNcFileName\":\"C:\\\\RDTECH\\\\12312.txt\"}}";
		appendEnd = false;
		break;
	case -6:
		retStr.append(L"\"cmdDumped\",\"para\":").append(L"{\"name\":\"").append(params[0]).append(L"\"}");
		break;
	default:
		break;
	}
	if (appendEnd) retStr.append(L"}");

    std::string retStrA = convert(retStr.c_str());
    LOG_INFO("send: " + retStrA);
    versionStr.append(retStrA);
    versionStr.append("发送成功!\n");
    appendText(LOG_ADDRESS, versionStr);
}

void getInfoThread()
{
    //写Log头
    {
        std::string stdStr = ws2s(LOG_ADDRESS);
        std::wstring stdStrW = LOG_ADDRESS;
#ifdef UNICODE
        LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
        LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif
        DeleteFile(cStr);

        std::string versionStr;
        versionStr = getCurTime();
        versionStr.append(" +08:00 [Information] 当前程序集: MaxCam_MaxPhotonics, 版本: 1.0.0.0\n");
        appendText(LOG_ADDRESS, versionStr);
    }
    Byte buffer[CMD_OBJ_SIZE];
    int32_t cmd = 0;
    std::vector<std::wstring> params;
    while (true)
    {
        if (m_objmgr->take(1, buffer))
        {
            params.clear();
            uint64_t shift = 0;
            uint8_t strBufferSize = 0;
            wchar_t wch = 0;
            std::wstring param;
            memcpy(&cmd, buffer + shift, sizeof(cmd));
            shift += sizeof(cmd);

            while (true)
            {
                if (shift >= CMD_OBJ_SIZE) break;
                memcpy(&strBufferSize, buffer + shift, sizeof(strBufferSize));
                if (strBufferSize == 0) break;
                shift += 1;
                param.clear();
                for (size_t i = 0; i < strBufferSize; i += 2)
                {
                    wch = *((wchar_t*)(buffer + shift));
                    shift += 2;
                    param.push_back(wch);
                }
                params.push_back(param);
            }

			//发送successful
			autoSendCmd(-2, params);
			//Log指令
			logLock.lock();
			logMessageIn(cmd, params);
			logLock.unlock();
			//处理指令
			g_cmdFunc(cmd, params);
		}
		Sleep(10);
		m_cmdSpace[3] = 1;
	}
}

const uint64_t cmdSpaceSize = 209715200;
void addFuncPtr(uint64_t ptr)
{
    g_cmdFunc = (CmdFuncPtr)ptr;

    std::string stdStr = ws2s(L"CMDSPACE");
    std::wstring stdStrW = L"CMDSPACE";
#ifdef UNICODE
    LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
    LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif

    //自研2
    HANDLE hCmdFile = OpenFileMapping(
        FILE_MAP_ALL_ACCESS,		// read/write access
        FALSE,						// do not inherit the name
        cStr);		// name of mapping object

    if (hCmdFile == NULL)
    {
        /*SECURITY_DESCRIPTOR  sd;
        ::InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION);
        ::SetSecurityDescriptorDacl(&sd, TRUE, (PACL)NULL, FALSE);
        SECURITY_ATTRIBUTES sa;
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.bInheritHandle = TRUE;
        sa.lpSecurityDescriptor = &sd;*/

        hCmdFile = CreateFileMapping(
            INVALID_HANDLE_VALUE,		// use paging file
            NULL,						// default security
            PAGE_READWRITE,				// read/write access
            0,							// maximum object size (high-order DWORD)
            cmdSpaceSize,					// maximum object size (low-order DWORD)
            cStr);					// name of mapping object

        if (hCmdFile != NULL)
        {
            char* pBuf = (char*)MapViewOfFile(
                hCmdFile,					// handle to map object
                FILE_MAP_ALL_ACCESS,		// read/write permission
                0,
                0,
                cmdSpaceSize);

			if (pBuf == NULL)
			{
				CloseHandle(hCmdFile);
			}
			else
			{
				m_cmdSpace = pBuf;
				memset(m_cmdSpace, 0, cmdSpaceSize);
			}
		}
	}
	else
	{
		char* pBuf = (char*)MapViewOfFile(
			hCmdFile,					// handle to map object
			FILE_MAP_ALL_ACCESS,		// read/write permission
			0,
			0,
			cmdSpaceSize);
		if (pBuf == NULL) CloseHandle(hCmdFile);
		m_cmdSpace = pBuf;
	}
	if (m_cmdSpace)
	{
		if (m_cmdSpace[0] == 1)
		{
			m_objmgr = getObjMgr((Byte*)m_cmdSpace + 8);
		}
		else
		{
			m_cmdSpace[0] = 1;
			m_objmgr = setObjMgr((Byte*)m_cmdSpace + 8);
			m_objmgr->enroll(L"CMDSPACE", 1, sizeof(ObjMgr), 500 * CMD_OBJ_SIZE, CMD_OBJ_SIZE);
			m_objmgr->enroll(L"CMDSPACE", 2, sizeof(ObjMgr) + 500 * CMD_OBJ_SIZE, 500 * CMD_OBJ_SIZE, CMD_OBJ_SIZE);
			//m_objmgr->enroll(3, sizeof(ObjMgr) + 1000 * CMD_OBJ_SIZE, cmdSpaceSize - usedMemo, BLK_OBJ_SIZE);
		}
		std::thread trd(getInfoThread);
		trd.detach();
	}

    std::string stdStr2 = ws2s(L"System");
    std::wstring stdStr2W = L"System";
#ifdef UNICODE
    LPCWSTR cStr2 = (LPCWSTR)stdStr2W.c_str();
#else
    LPCSTR cStr2 = (LPCSTR)stdStr2.c_str();
#endif

    CreateDirectory(cStr2, NULL);
}

void sendCmd(uint64_t ptr)
{
    if (m_cmdSpace)
    {
        //Log
        Byte buffer[CMD_OBJ_SIZE];
        int32_t cmd = 0;
        std::vector<std::wstring> params;
        memcpy(buffer, (Byte*)ptr, CMD_OBJ_SIZE);
        params.clear();
        uint64_t shift = 0;
        uint8_t strBufferSize = 0;
        wchar_t wch = 0;
        std::wstring param;
        memcpy(&cmd, buffer + shift, sizeof(cmd));
        shift += sizeof(cmd);

        while (true)
        {
            if (shift >= CMD_OBJ_SIZE) break;
            memcpy(&strBufferSize, buffer + shift, sizeof(strBufferSize));
            if (strBufferSize == 0) break;
            shift += 1;
            param.clear();
            for (size_t i = 0; i < strBufferSize; i += 2)
            {
                wch = *((wchar_t*)(buffer + shift));
                shift += 2;
                param.push_back(wch);
            }
            params.push_back(param);
        }
        logLock.lock();
        logMessageOut(cmd, params);
        logLock.unlock();
        //

		while (!m_objmgr->push(2, (Byte*)ptr))
		{
			Sleep(10);
        }
	}
}

bool g_creatCutData = false;
#define COPY_MAXDATA(x) memcpy(dataBuffer + shift, &(x), sizeof(x));shift += sizeof(x)
void createDataThread()
{
	std::deque<MAX_PHOTONICS::Entity> maxData;
	MAX_PHOTONICS::Entity maxEnt;
	MAX_PHOTONICS::Section maxSec;
	INNER::Entity inEnt;
	INNER::Section inSec;
	int pathType = 0;
    uint64_t sectionCount = -1;
	for (auto& entity : g_entities.entities)
	{
		try
		{
			entity = circleToArcs(entity);
		}
		catch (const std::exception& e)
		{
			g_sysErrStr = L"CAM数据异常，生成加工数据失败";
			std::thread errTrd(printErrorThread);
			errTrd.detach();
			g_curState = 0;
			break;
		}
		maxEnt.activated = 1;
		maxEnt.close = false;
		if (entity.sections.size() > 1)
		{
			if (distance(entity.sections[0].start, entity.sections.back().end) < 1e-5)
			{
				maxEnt.close = true;
			}
		}
		maxEnt.layer = entity.layer;
		inEnt.sections.clear();
		maxEnt.sections.clear();
		for (auto& section : entity.sections)
		{
			sectionCount += 1;
			maxSec.lineNum = sectionCount;
			maxSec.start.x = section.start.x;
			maxSec.start.y = section.start.y;
			maxSec.start.z = section.controls[0].x;
			maxSec.end.x = section.end.x;
			maxSec.end.y = section.end.y;
			maxSec.center.x = section.center.x;
			maxSec.center.y = section.center.y;
			pathType = section.pathType;
			maxSec.techType = MAX_PHOTONICS::TechType::NONE;
			if (pathType >= 2000)
			{
				maxSec.techType = MAX_PHOTONICS::TechType::LEAD_OUT;
			}
			else if (pathType >= 1000)
			{
				maxSec.techType = MAX_PHOTONICS::TechType::LEAD_IN;
			}
			else if (pathType >= 10 && pathType < 100)
			{
				maxSec.techType = MAX_PHOTONICS::TechType::MICRO;
			}
			pathType %= 10;
			section.pathType = (FILE_OUTPUT::PathType)pathType;
			memcpy(&inSec, &section, sizeof(section));
			inEnt.sections.push_back(inSec);
			if (section.pathType == FILE_OUTPUT::LINE) maxSec.pathType = MAX_PHOTONICS::PathType::LINE;
			else if (section.pathType == FILE_OUTPUT::CLOCKWISE_ARC) maxSec.pathType = MAX_PHOTONICS::PathType::CLOCKWISE_ARC;
			else if (section.pathType == FILE_OUTPUT::COUNTER_CLOCKWISE_ARC) maxSec.pathType = MAX_PHOTONICS::PathType::COUNTER_CLOCKWISE_ARC;
			maxEnt.sections.push_back(maxSec);
		}
		fillInBounds(inEnt);
		maxEnt.maxPoint.x = inEnt.ptUpperRight.x;
		maxEnt.maxPoint.y = inEnt.ptUpperRight.y;
		maxEnt.minPoint.x = inEnt.ptBottomLeft.x;
		maxEnt.minPoint.y = inEnt.ptBottomLeft.y;
		maxData.push_back(maxEnt);
		sectionCount += 1;
	}

    uint64_t totalSize = sizeof(uint64_t);
    for (const auto& entity : maxData)
    {
        totalSize += (2 * sizeof(bool) + sizeof(unsigned) + 2 * sizeof(MAX_PHOTONICS::Point));
        totalSize += sizeof(uint64_t);
        totalSize += entity.sections.size() * sizeof(MAX_PHOTONICS::Section);
    }
    Byte* dataBuffer = new Byte[totalSize];
    uint64_t entSize = maxData.size();
    uint64_t secSize = 0;
    uint64_t shift = 0;

    memcpy(dataBuffer + shift, &entSize, sizeof(entSize));
    shift += sizeof(entSize);
    for (const auto& entity : maxData)
    {
        COPY_MAXDATA(entity.activated);
        COPY_MAXDATA(entity.close);
        COPY_MAXDATA(entity.layer);
        COPY_MAXDATA(entity.maxPoint);
        COPY_MAXDATA(entity.minPoint);
        secSize = entity.sections.size();
        COPY_MAXDATA(secSize);
        for (const auto& section : entity.sections)
        {
            COPY_MAXDATA(section);
        }
    }

    memcpy(m_cmdSpace + 8 + sizeof(ObjMgr) + 1000 * CMD_OBJ_SIZE, dataBuffer, totalSize);

    //写日志
    std::string stdStr = ws2s(L"d:\\outEnts.data");
    std::wstring stdStrW = L"d:\\outEnts.data";
#ifdef UNICODE
    LPCWSTR cStr = (LPCWSTR)stdStrW.c_str();
#else
    LPCSTR cStr = (LPCSTR)stdStr.c_str();
#endif

    DeleteFile(cStr);

    Buffer logBuffer(totalSize);
    memcpy(logBuffer.addr, dataBuffer, totalSize);

    writeBinaryFile(L"d:\\outEnts.data", logBuffer);

    logBuffer.destroy();
    //
    delete[] dataBuffer;
    m_cmdSpace[2] = 1;

    //发送xml
    std::vector<std::wstring> params;
    autoSendCmd(-1, params);
    logLock.lock();
    logMessageOut(-1, params);
    logLock.unlock();

    //发送setNcFile
    int32_t cmd = 0;
    if (g_creatCutData) cmd = -5;
    else cmd = -4;
    autoSendCmd(cmd, params);
    logLock.lock();
    logMessageOut(cmd, params);
    logLock.unlock();

    if (cmd == -5)
    {
        std::wstring par = L"C:\\Maxphotonics\\LaserCut\\NestWin\\System\\AutoSaveProject.nsln";
        params.push_back(par);
        par = L"1";
        params.push_back(par);
        autoSendCmd(988, params);
        logLock.lock();
        logMessageOut(988, params);
        logLock.unlock();
        params.clear();
    }

    //发送streamEnd
    autoSendCmd(-3, params);
    logLock.lock();
    logMessageOut(-3, params);
    logLock.unlock();

    g_createDataProgress = 101;
}

void createData(uint64_t entities, bool isCut)
{
    g_creatCutData = isCut;
    uint64_t waitCount = 300;
    while (m_cmdSpace[2] == 1)
    {
        Sleep(10);
        waitCount -= 1;
        if (waitCount == 0)
        {
            g_sysErrStr = L"上位机无响应，数据传输异常";
            std::thread errTrd(printErrorThread);
            errTrd.detach();
            return;
        }
    }
    g_entities = *(FileData*)entities;
    g_createDataProgress = 0;
    std::thread trd(createDataThread);
    trd.detach();
}

uint64_t createDataProgress()
{
    return g_createDataProgress;
}
