#include <iostream>
#include <clipper2/clipper.core.h>
#include <clipper2/clipper.h>
#include <iomanip>
#include <data_unit.h>
#include <local_nest_alg.h>

#include <nfp_alg.h>
#include <global_math.h>
#include <chrono>

// 添加点列表一定要逆时针，因为CGAL内部 is_simple_2存在bug，不能正确处理逆时针，并判断为简单多边形
int main()
{
    std::vector<DataUnit> data;

    DataUnit temp1(1, { {0,0},{50,0},{50,50},{0,50} });
    temp1.setIsSheet(true);
    temp1.setPartNumber(1);

    DataUnit temp2(2, { {0,0},{25,0},{25,25},{0,25} });
    temp2.setPartNumber(4);

    data.push_back(temp1);
    data.push_back(temp2);
   /* data.push_back(temp3);*/

    ConfigPara config;
    config.setSpacing(0);
    LocalNestAlg local_nest_alg(data, config);
    auto start = std::chrono::high_resolution_clock::now();
    std::cout <<"local_nest_alg start" << std::endl;
    local_nest_alg.start();
    auto end = std::chrono::high_resolution_clock::now();
    GlobalMath::printfResultData(local_nest_alg.getResultData()[0]);
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()/1000.0;
    std::cout << "local_nest_alg duration: " << duration << " s" << std::endl;
}

