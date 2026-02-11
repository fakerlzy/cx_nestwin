#include "global_math.h"

GlobalMath::GlobalMath()
{
}

GlobalMath::~GlobalMath()
{
}

Clipper2Lib::Path64 GlobalMath::simplifyPolygon(Clipper2Lib::Path64 data, double epsilon)
{
    return SimplifyPath(data, epsilon);
}

double GlobalMath::polygonArea(Clipper2Lib::Path64 points)
{
    double area = Clipper2Lib::Area(points);
    if (area >= 0) {
        return area;
    }
    else {
        return -area;
    }
}

bool GlobalMath::pointInPolygon(Clipper2Lib::Point64 point, Clipper2Lib::Path64 polygon)
{
    Clipper2Lib::PointInPolygonResult result = Clipper2Lib::PointInPolygon(point, polygon);
    return result != Clipper2Lib::PointInPolygonResult::IsOutside;
}

Clipper2Lib::Path64 GlobalMath::rotate(Clipper2Lib::Path64 data, double angle)
{
    if (angle == 0) { return data; }

    Clipper2Lib::Path64 ret;
    double radian = angle * 3.141592653589793 / 180.0;

    auto bounds = getPolygonBounds(data);

    int64_t centerX = bounds[0] + bounds[2] / 2.0;
    int64_t centerY = bounds[1] + bounds[3] / 2.0;

    for (size_t i = 0; i < data.size(); i++)
    {
        int64_t x = data[i].x;
        int64_t y = data[i].y;
        int64_t translatedX = x - centerX;
        int64_t translatedY = y - centerY;
        int64_t rotatedX = translatedX * cos(radian) - translatedY * sin(radian);
        int64_t rotatedY = translatedX * sin(radian) + translatedY * cos(radian);
        ret.push_back({ rotatedX + centerX, rotatedY + centerY });
    }
    return ret;
}

Clipper2Lib::Path64 GlobalMath::translate(Clipper2Lib::Path64 data, int64_t dx, int64_t dy)
{
    Clipper2Lib::Path64 re;
    for (size_t i = 0; i < data.size(); i++)
    {
        re.push_back({ data[i].x + dx,  data[i].y + dy });
    }
    return re;
}

std::vector<int64_t> GlobalMath::getPolygonBounds(Clipper2Lib::Path64 poly)
{
    std::vector<int64_t> ret;
    if (poly.size() < 3)
    {
        ret = {  };
        return  ret;
    }

    int64_t xMin = poly[0].x;
    int64_t xMax = poly[0].x;
    int64_t yMin = poly[0].y;
    int64_t yMax = poly[0].y;

    for (size_t i = 1; i < poly.size(); i++)
    {
        if (poly[i].x > xMax)
        {
            xMax = poly[i].x;
        }
        else if (poly[i].x < xMin)
        {
            xMin = poly[i].x;
        }

        if (poly[i].y > yMax)
        {
            yMax = poly[i].y;
        }
        else if (poly[i].y < yMin)
        {
            yMin = poly[i].y;
        }
    }
    return ret = { {xMin}, {yMin},{ xMax - xMin}, {yMax - yMin} };
}

Clipper2Lib::Path64 GlobalMath::polygonOffset(Clipper2Lib::Path64 data, int dFactor)
{
    if (dFactor == 0)return data;
    Clipper2Lib::Paths64 subject;
    subject.push_back(data);
    Clipper2Lib::Paths64 solution;
    Clipper2Lib::ClipperOffset offsetter;
    offsetter.AddPaths(subject, Clipper2Lib::JoinType::Square, Clipper2Lib::EndType::Polygon);
    offsetter.Execute(dFactor, solution);
    return solution[0];
}

bool GlobalMath::polygonInPolygon(const Clipper2Lib::Path64& A, const Clipper2Lib::Path64& B)
{
    if (A.size() < 1 || B.size() < 3)
    {
        return false;
    }

    Clipper2Lib::Paths64 paA, paB, result;

    paA.push_back(A);
    paB.push_back(B);
    GlobalMath::shrinkPolygon(paA[0], 10000.0);
    GlobalMath::shrinkPolygon(paB[0], 10000.0);
    Clipper2Lib::Clipper64 clipper;
    clipper.AddSubject(paB);
    clipper.AddClip(paA);

    if (!clipper.Execute(Clipper2Lib::ClipType::Intersection, Clipper2Lib::FillRule::NonZero, result))
    {
        return false;
    }

    if (result.empty())
    {
        return false;
    }
    else
    {
        if (result[0].size() != paA[0].size())
        {
            return false;
        }
        if (result.size() > 1)
        {
            return false;
        }

        auto visitor = [](const Clipper2Lib::Point64& p1, const Clipper2Lib::Point64& p2)
            { return p1.x < p2.x || (std::fabs(p1.x - p2.x) < 1e-9 && p1.y < p2.y); };

        std::sort(result[0].begin(), result[0].end(), visitor);
        std::sort(paA[0].begin(), paA[0].end(), visitor);

        if (result[0] != paA[0])
        {
            return false;
        }
    }

    //孔洞问题后续统一处理
    return true;
}

/**
 * @brief 根据比例系数缩放图形
 * @param A
 * @param scalingFactor 缩放系数（区分于增量缩放）
 */
void GlobalMath::shrinkPolygon(Clipper2Lib::Path64& A, double scalingFactor)
{
    for (size_t i = 0; i < A.size(); i++)
    {
        A[i].x = std::lround(A[i].x / scalingFactor);
        A[i].y = std::lround(A[i].y / scalingFactor);
    }
}

Clipper2Lib::Paths64 GlobalMath::booleanUnion(Clipper2Lib::Paths64& data)
{
    
    Clipper2Lib::Clipper64* clipper = new Clipper2Lib::Clipper64();
    Clipper2Lib::PolyTree64 combinedNfp;
    bool error = false;
    if (data.size() == 0)
    {
        error = true;
    }
    Clipper2Lib::Paths64 clipperNfps;
    for (size_t j = 0; j < data.size(); j++)
    {
        Clipper2Lib::Path64 clipperNfp = data[j];
        clipperNfps.push_back(clipperNfp);
    }
    clipper->AddSubject(clipperNfps);
    if (error || !clipper->Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, combinedNfp))
    {
        return {};
    }

    Clipper2Lib::Paths64 result = Clipper2Lib::PolyTreeToPaths64(combinedNfp);
    delete clipper;
    return result;
}
/**
 * @brief matlab打印函数，支持打印单个Path64
 * @param path
 * @param isClose
 */
void GlobalMath::printPath(const Clipper2Lib::Path64& path, bool isClose)
{
    // 初始化 x 和 y 的最小值为该类型能表示的最大值，最大值为该类型能表示的最小值
    int64_t xMin = 0;
    int64_t xMax = 0;
    int64_t yMin = 0;
    int64_t yMax = 0;
    std::cout << "data0 = [";
    for (size_t i = 0; i < path.size(); ++i) {
        std::cout << path[i].x << "," << path[i].y << ";";
        // 更新 x 的最小值和最大值
        if (path[i].x < xMin) {
            xMin = path[i].x;
        }
        if (path[i].x > xMax) {
            xMax = path[i].x;
        }
        // 更新 y 的最小值和最大值
        if (path[i].y < yMin) {
            yMin = path[i].y;
        }
        if (path[i].y > yMax) {
            yMax = path[i].y;
        }
        if (i == path.size() - 1 && isClose) {
            std::cout << path[0].x << "," << path[0].y << ";";
            // 对第一个点（即闭合多边形时回到的起始点）再做一次比较
            if (path[0].x < xMin) {
                xMin = path[0].x;
            }
            if (path[0].x > xMax) {
                xMax = path[0].x;
            }
            if (path[0].y < yMin) {
                yMin = path[0].y;
            }
            if (path[0].y > yMax) {
                yMax = path[0].y;
            }
        }
    }
    std::cout << "];" << std::endl;
    std::cout << "figure;" << std::endl;
    std::cout << "hold on;" << std::endl;
    if (isClose) { std::cout << "patch(data0(:,1), data0(:,2), 'g');" << std::endl; }
    else { std::cout << "plot(data0(:,1), data0(:,2), 'g');" << std::endl; }
    std::cout << "hold off;" << std::endl;
    std::cout << "title('Multiple Polyline Segments');" << std::endl;
    std::cout << "xlabel('X');" << std::endl;
    std::cout << "ylabel('Y');" << std::endl;
    std::cout << "grid on;" << std::endl;
    std::cout << "axis equal;" << std::endl << std::endl;

    //std::cout << "xlim([" << 6 * xMin << "," << 6 * xMax << "]);" << std::endl;
    //std::cout << "ylim([" << 6 * yMin << "," << 6 * yMax << "]);" << std::endl << std::endl << std::endl;
    
}

void GlobalMath::printPaths(const Clipper2Lib::Paths64& paths, bool isClose)
{
    size_t dataCount = 0; // 初始化全局的 data 索引计数器
    std::cout << std::endl;
    for (Clipper2Lib::Path64 path : paths)
    {

        std::cout << "data" << dataCount++ << " = [";
        // 打印板材的外轮廓
        for (int i = 0; i < path.size(); i++)
        {

            std::cout << path[i].x << "," << path[i].y << ";"; // 获取板材外轮廓

            if (i == path.size() - 1) {
                std::cout << path[0].x << "," << path[0].y << ";"; // 闭合外轮廓
            }
            
        }
        std::cout << "];" << std::endl;
       
    }
    std::cout << "figure;" << std::endl;
    std::cout << "hold on;" << std::endl;

    std::cout << "plot(data0(:,1), data0(:,2), 'w');" << std::endl;

    std::vector<std::string> colorData = { "'b'" ,"'g'" ,"'m'" ,"'y'" ,"'c'" ,"'k'" };

    // 打印每个零件的旋转数据
    for (size_t k = 0; k < dataCount; k++)
    {

        std::string data = colorData[std::fmod(k, 6)];
        std::cout << "plot(data" << k << "(:,1),data" << k << "(:,2)," << data << "); " << std::endl;
    }

    std::cout << "hold off;" << std::endl;
    std::cout << "title('Multiple Polyline Segments');" << std::endl;
    std::cout << "xlabel('X');" << std::endl;
    std::cout << "ylabel('Y');" << std::endl;
    std::cout << "grid on;" << std::endl;
    std::cout << "axis equal;" << std::endl << std::endl;
     
}

bool GlobalMath::isCollision(const Clipper2Lib::Paths64& poly1, const Clipper2Lib::Path64& poly2)
{
    if (poly1.empty()) { return true; }
    // 创建一个 Clipper64 对象，用于执行布尔运算
    std::unique_ptr<Clipper2Lib::Clipper64> clipper = std::make_unique<Clipper2Lib::Clipper64>();
    // 用于存储布尔交集运算后的结果，以多叉树的形式表示
    Clipper2Lib::PolyTree64 intersectionResult;
    // 错误标志，用于标记是否出现错误情况
    bool error = false;

    // 检查输入的多边形集合是否为空，如果 data1 为空则标记为错误
    if (poly1.size() == 0) {
        error = true;
    }

    // 将第一个多边形集合添加到 Clipper64 对象中作为主体多边形
    clipper->AddSubject(poly1);
    // 将第二个多边形（data2）添加到 Clipper64 对象中作为裁剪多边形
    clipper->AddClip({ poly2 });

    // 执行布尔交集运算
    // 如果出现错误（输入为空）或者布尔交集运算执行失败，则返回空的多边形集合
    if (error || !clipper->Execute(Clipper2Lib::ClipType::Intersection, Clipper2Lib::FillRule::NonZero, intersectionResult)) {
        return {};
    }

    // 将多叉树形式的结果转换为普通的多边形路径集合
    Clipper2Lib::Paths64 result = Clipper2Lib::PolyTreeToPaths64(intersectionResult);

 
    // 返回布尔交集运算后的多边形路径集合
    return result.empty();

    
}



void GlobalMath::printfResultDataByIndex(std::vector<ResultUnit> re, int64_t index)
{
    if (re.size() < index) { std::cout << "invalid parameter"; return; }

    printfResultData(re[index]);
    return;

}

void GlobalMath::printfResultData(ResultUnit re)
{
    size_t dataCount = 1; // 初始化全局的 data 索引计数器

    std::cout << std::endl << std::endl << "data0=[";

    // 打印板材的外轮廓
    for (size_t j = 0; j < re.getOutline().size(); j++)
    {
        std::cout << re.getOutline()[j].x << "," << re.getOutline()[j].y << ";"; // 获取板材外轮廓

        if (j == re.getOutline().size() - 1) {
            std::cout << re.getOutline()[0].x << "," << re.getOutline()[0].y << ";"; // 闭合外轮廓
        }
    }
    std::cout << "];" << std::endl;

    std::vector<DataUnit>& parts = re.getParts();
    for (DataUnit part : parts)
    {
        auto partVectors = part.getrVectors();
        for (std::vector<int64_t> partVector : partVectors)
        {
            //绘制零件
            auto data = GlobalMath::rotate(part.getSource(), partVector[2]);
            data= GlobalMath::translate(data, partVector[0], partVector[1]);
           std::cout << "data" << dataCount << "=[";
           for (size_t i = 0; i < data.size(); i++)
           {
               std::cout << data[i].x <<"," << data[i].y << ";";
               if (i == data.size() - 1) { std::cout << data[0].x << "," << data[0].y << ";"; }
           }
           std::cout << "];" << std::endl;
           dataCount++; // 增加数据编号，保证下次数据编号递增

           //绘制零件内部孔洞
           auto allHoles = part.getHoles();
           for (Clipper2Lib::Path64 p : allHoles)
           {
               auto pdata = GlobalMath::rotate(p, partVector[2]);
               pdata = GlobalMath::translate(pdata, partVector[0], partVector[1]);

               std::cout << "data" << dataCount << "=[";

               for (size_t i = 0; i < pdata.size(); i++)
               {
                   std::cout << pdata[i].x << "," << pdata[i].y << ";";
                   if (i == pdata.size() - 1) { std::cout << pdata[0].x << "," << pdata[0].y << ";"; }
               }
               std::cout << "];" << std::endl;
               dataCount++; // 增加数据编号，保证下次数据编号递增
           }
       

           //绘制嵌套零件
           std::vector<DataUnit>& c_parts = part.getChildrenRef();

          
           for (DataUnit c_part : c_parts)
           {
               //获取单类嵌套零件的矢量列表
               auto c_partVectors = c_part.getrVectors();
               for (std::vector<int64_t> c_partVector : c_partVectors)
               {
                   //自身基于孔洞坐标系的矢量操作
                   auto c_data = GlobalMath::rotate(c_part.getSource(), c_partVector[2]);
                   c_data = GlobalMath::translate(c_data, c_partVector[0], c_partVector[1]);
                 
                   //自身基于孔洞坐标系的矢量操作
                   c_data = GlobalMath::rotate(c_data, partVector[2]);
                   c_data = GlobalMath::translate(c_data, partVector[0], partVector[1]);


                   std::cout << "data" << dataCount << "=[";

                   for (size_t i = 0; i < c_data.size(); i++)
                   {
                       std::cout << c_data[i].x << "," << c_data[i].y << ";";
                       if (i == c_data.size() - 1) { std::cout << c_data[0].x << "," << c_data[0].y << ";"; }
                   }
                   std::cout << "];" << std::endl;
                   dataCount++; // 增加数据编号，保证下次数据编号递增

               }
           }
        }
        

    }

    std::cout << "figure;" << std::endl;
    std::cout << "hold on;" << std::endl;

    std::cout << "patch(data0(:,1),data0(:,2),'w');" << std::endl;

    std::vector<std::string> colorData = { "'b'" ,"'g'" ,"'m'" ,"'b'" ,"'c'" ,"'k'" };

    // 打印每个零件的旋转数据
    for (size_t k = 1; k < dataCount; k++)
    {

        std::string data = colorData[std::fmod(k, 6)];
        std::cout << "patch(data" << k << "(:,1),data" << k << "(:,2)," << data << "); " << std::endl;
    }
    std::cout << "hold off;" << std::endl;
    std::cout << "title('Multiple Polyline Segments');" << std::endl;
    std::cout << "xlabel('X');" << std::endl;
    std::cout << "ylabel('Y');" << std::endl;
    std::cout << "grid on;" << std::endl;
    std::cout << "axis equal;" << std::endl;

}

