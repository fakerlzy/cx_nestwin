#include "local_nest_alg.h"
#include"global_math.h"
#include"nfp_alg.h"
#include <rect_math.h>
#include <basic_placement_rules.h>
LocalNestAlg::LocalNestAlg()
{
}

LocalNestAlg::LocalNestAlg(std::vector<DataUnit> data, ConfigPara m_configData):sourceData(data)
{
	setSourceData(data);
	setConfigData(m_configData);
}

LocalNestAlg::~LocalNestAlg()
{
}

void LocalNestAlg::setConfigData(ConfigPara data)
{
	configData = data;
}

ConfigPara LocalNestAlg::getConfigData()
{
	return configData;
}

void LocalNestAlg::setSourceData(std::vector<DataUnit> data)
{

	sourceData = data;
}

std::vector<DataUnit>  LocalNestAlg::getSourceData()
{
	return sourceData;
}

void LocalNestAlg::setResultData(std::vector<ResultUnit> data)
{
	for (int i = 0; i < data.size(); i++)
	{
		resultData.push_back(data[i]);
	}
}

std::vector<ResultUnit> LocalNestAlg::getResultData()
{
	return resultData;
}
void LocalNestAlg::setPartsData(std::vector<DataUnit> data)
{
	partsData = data;
}
std::vector<DataUnit> LocalNestAlg::getPartsData()
{
	return partsData;
}
/**
 * @brief 基于面积设置零件排样的优先级
 *
 */
void LocalNestAlg::setPriorityPartsOnArea()
{
	
	std::sort(sourceData.begin(), sourceData.end(), [](const DataUnit& a, const DataUnit& b)
		{ return a.getArea() > b.getArea(); });
	

}

std::vector<DataUnit> LocalNestAlg::subProcessByPath(Clipper2Lib::Path64& m_path)
{
	//以板材类型构造排样结果种类,排样过程中保证坐标系稳定，即可保证嵌套功能正常
		ResultUnit curResultUnit;
		curResultUnit.setOutline(m_path);
		auto sheetOutline = curResultUnit.getOutline();
		double sheetArea = GlobalMath::polygonArea(sheetOutline);
		//获取零件类
		for (DataUnit& curPart : partsData)
		{

			//获取零件类的未排样数量
			int partNum = curPart.getUnusedNumber();
			
			for (int k = 0; k < partNum; k++)
			{
				//获取零件类的缓冲数据（旋转、翻转）,通过NFP确定不同缓冲数据下的矢量数据
				Clipper2Lib::Paths64 partOutlines = curPart.getRotatedOutlines();
				//计算每一个零件当前状态的结果，比较选择合适位置
				std::vector<ApprRectMath> decisionContainer;
				for (int i = 0; i < partOutlines.size(); i++)
				{
					Clipper2Lib::Path64 partOutline = partOutlines[i];
					//计算零件在当前板材内可放置位置
					auto InnerNfp = NfpAlg::getInnerNfp(sheetOutline, partOutline);
					auto nfp = constructCurNfp(curResultUnit, partOutline);
					auto UnionNfp = GlobalMath::booleanUnion(nfp);
					Clipper2Lib::PolyTree64 finalNfp;

					NfpAlg::booleanDifference(InnerNfp, UnionNfp, curResultUnit.getOutline(), finalNfp);
					//转成点集合
					auto finalNfp_Parths = NfpAlg::polytreeToPoints(finalNfp);
					//finalNfp==0的时候说明板材该种零件当前角度已经放不下
					if (finalNfp_Parths.size() == 0) { continue; }

					auto curNest = constructCurNest(curResultUnit);

					auto position = calAppropriateDisplacementData(finalNfp_Parths, sheetOutline, partOutline, curNest);
					//构建当前状态

					ApprRectMath re = selectionBias(curNest, position, sheetOutline, partOutline, configData);
					//映射相应角度并插入容器当中
					std::vector<int64_t> vectorInfo = DataUnit::getVectorInfoByConfig(i, configData.getRotationAngle());

					re.addDataTo_rVector(vectorInfo);

					decisionContainer.push_back(re);
				}
				if (decisionContainer.size() == 0) { continue; }
				ApprRectMath resultSolution = ApprRectMath::getBestSolution(decisionContainer);

				curPart.addOneVector(resultSolution.get_rVector());
				curPart.addUnusedNumber(-1);

				curResultUnit.updateParts(curPart);


			}

		}
		curResultUnit.calUseRate();
		
	return	curResultUnit.getParts();

}


Clipper2Lib::Paths64 LocalNestAlg::constructCurNfp(ResultUnit result, Clipper2Lib::Path64& part)
{
	if (result.getParts().size() == 0) { return {}; }
	size_t startindex = 0;
	Clipper2Lib::Path64 nfp = {};
	Clipper2Lib::Paths64 nfps = {};

	//对一类零件进行操作
	for (int i = 0; i < result.getParts().size(); i++)
	{
		auto& curParts = result.getParts()[i];
		//对结果类已排样数据进行操作
		for (int j = 0; j < curParts.getrVectors().size(); j++) {
			nfp = NfpAlg::getOuterNfp(curParts.getOutline(), part);	
			nfps.push_back(GlobalMath::translate(nfp, curParts.getrVectors()[j][0], curParts.getrVectors()[j][1]));	
			GlobalMath::printPaths(nfps);
		}
	}
	
	return nfps;
}
/**
 * @brief 构建当前排样状态
 * @param result
 * @return
 */
Clipper2Lib::Paths64 LocalNestAlg::constructCurNest(ResultUnit result)
{
	Clipper2Lib::Paths64 re;
	auto parts = result.getParts();
	for (int i = 0; i < result.getParts().size(); i++)
	{
		auto partVectors = parts[i].getrVectors();
		auto partOutline = parts[i].getOutline();

		for (int j = 0; j < parts[i].getrVectors().size(); j++)
		{
			auto temp = GlobalMath::rotate(partOutline, partVectors[j][2]);
			temp = GlobalMath::translate(temp, partVectors[j][0], partVectors[j][1]);
			re.push_back(temp);
		}


	}
	return re;
}

void LocalNestAlg::start()
{	
	//设置排样过程中的零件优先级
	setPriorityPartsOnArea();
	for (DataUnit part : sourceData) {
		if (!part.getIsSheet())
		{
			//设置零件间距
			part.OffsetDataUnint(configData.getSpacing());
			//缓冲所有零件类型旋转数据
			part.rotateDataUnint(configData.getRotationAngle());
			partsData.push_back(part);
		}
		else
		{
			//待加入板材保护距离
			sheetsData.push_back(part);
		}
	}
	int times = 0;
	//以板材类型构造排样结果种类,排样过程中保证坐标系稳定，即可保证嵌套功能正常
	for (DataUnit sheet:sheetsData)
	{
		ResultUnit curResultUnit;
		curResultUnit.setAmount(0);
		curResultUnit.setSheet(sheet);

		curResultUnit.setOutline(sheet.getOutline());
		auto sheetOutline = curResultUnit.getOutline();
		double sheetArea = GlobalMath::polygonArea(sheetOutline);
		
		//获取零件类
		for (DataUnit& curPart : partsData)
		{

			//获取零件类内部的未排样数量
			int partNum = curPart.getPartNumber();
			curPart.setUnusedNumber(partNum);
			for (int k = 0; k < partNum; k++)
			{
				//获取零件类的缓冲数据（旋转、翻转）,通过NFP确定不同缓冲数据下的矢量数据
				Clipper2Lib::Paths64 partOutlines = curPart.getRotatedOutlines();
				//计算每一个零件当前状态的结果，比较选择合适位置
				std::vector<ApprRectMath> decisionContainer;
				for (int i = 0; i < partOutlines.size(); i++)
				{
					Clipper2Lib::Path64 partOutline = partOutlines[i];
					//计算零件在当前板材内可放置位置
					auto InnerNfp = NfpAlg::getInnerNfp(sheetOutline, partOutline);
					auto nfp = constructCurNfp(curResultUnit, partOutline);

					auto UnionNfp = GlobalMath::booleanUnion(nfp);
					Clipper2Lib::PolyTree64 finalNfp;

					NfpAlg::booleanDifference(InnerNfp, UnionNfp, curResultUnit.getOutline(), finalNfp);
					//转成点集合
					auto finalNfp_Parths = NfpAlg::polytreeToPoints(finalNfp);
					//finalNfp==0的时候说明板材该种零件当前角度已经放不下
					if (finalNfp_Parths.size() == 0) { continue; }

					auto curNest = constructCurNest(curResultUnit);
					
					auto position = calAppropriateDisplacementData(finalNfp_Parths, sheetOutline, partOutline, curNest);
					//构建当前状态

					ApprRectMath re = selectionBias(curNest, position, sheetOutline, partOutline, configData);
					//映射相应角度并插入容器当中
					std::vector<int64_t> vectorInfo= DataUnit::getVectorInfoByConfig(i, configData.getRotationAngle());

					re.addDataTo_rVector(vectorInfo);

					decisionContainer.push_back(re);
				}
				if (decisionContainer.size() == 0) { continue; }
				ApprRectMath resultSolution= ApprRectMath::getBestSolution(decisionContainer);
				
				curPart.addOneVector(resultSolution.get_rVector());
				curPart.addUnusedNumber(-1);

				curResultUnit.updateParts(curPart);

				
			}
			
		}
		curResultUnit.calUseRate();
		//更新单个排样结果进入容器
		resultData.push_back(curResultUnit);		
	}

	//嵌套的相应操作
	for (ResultUnit& result : resultData)
	{
		auto & parts= result.getParts();
		for (DataUnit& part : parts) 
		{
			if (part.getHoles().size() == 0) { continue; };
			//获取零件内的所有孔洞，应用同一组矢量基准数据
			auto paths = part.getHoles();
			//对该类零件（含有孔洞）进行排样
			for (int i = 0; i < part.getrVectors().size(); i++)
			{
                for (Clipper2Lib::Path64 path : paths)
				{
					auto data= subProcessByPath(path);
					part.addChildren(data);	
				}
			}
		}
    }

}

/**
 * @brief 计算出当前零件合适的位移数据          
 *
 * @param finalNfp 当前阶段最后的NFP数据
 * @param sheet 板材
 * @param part 待放置零件
 * @return std::vector<std::vector<double>>
 */
std::vector<Clipper2Lib::Point64> LocalNestAlg::calAppropriateDisplacementData(Clipper2Lib::Path64 finalNfp, Clipper2Lib::Path64& sheet, Clipper2Lib::Path64& part , Clipper2Lib::Paths64 cur)
{
	
	std::vector<Clipper2Lib::Point64> positions;
	
	for (Clipper2Lib::Point64 point: finalNfp)
	{
		//平移以任何图形内或者边行的点都可以作为参考点，故选择part[0]即可
		Clipper2Lib::Point64 shiftvector;
		shiftvector.x = point.x - part[0].x;
		shiftvector.y = point.y - part[0].y;

		//NFP不等于绝对正确要加碰撞体积检测
		bool resultCollision =GlobalMath::isCollision(cur, GlobalMath::translate(part, shiftvector.x, shiftvector.y));
		if (resultCollision) {
			positions.push_back(shiftvector);
		}	
		
	}
	return positions;
}
/**
 * @brief               依据规则选择零件放置位置
 *
 * @param nestCondition 当前排样的状态 可以用来单步调试显示
 * @param positions     零件可以选择的位置
 * @param sheet         板材
 * @param part          零件
 * @param mConfig       相关排样参数设置
 */
ApprRectMath LocalNestAlg::selectionBias(Clipper2Lib::Paths64& nestCondition, std::vector<Clipper2Lib::Point64> positions, Clipper2Lib::Path64& sheet, Clipper2Lib::Path64& part, ConfigPara mConfig)
{
	//构造最大面积、最大点用于左底运算的基准坐标
	 int64_t oldArea = std::numeric_limits<int64_t>::max();
	//设置为最大点
	Clipper2Lib::Point64 oldPoint(oldArea, oldArea);

	ApprRectMath re;

	//中间流程基于rect准则，以rect的参数作为每一次排样的优劣鉴别参数
	if (mConfig.getBasicNestRules() == BasicNestRules::rect)
	{
	    //获取当前的rect信息
		RectMath nestedRect = RectMath::getPolygonRect(nestCondition);
		RectMath partRect= RectMath::getPolygonRect(part);
		RectMath curRect;
		//遍历测试所有位置
	
		for (int i = 0; i < positions.size(); i++)
		{
			if (nestCondition.size() > 0)
			{
				//获取part基于当前位置的空间信息
				auto data1= partRect.translateRect(positions[i].x, positions[i].y);
				//获取已排样零件的空间信息
				auto data2= nestedRect.getSpatialData();
				//合成空间信息
				for (int j = 0; j < data1.size(); j++)
				{
					data2.push_back(data1[j]);
				}
				curRect = RectMath::getPolygonRect(data2);
				
			}
			else
			{ 
				curRect = partRect;
			}
			
			auto curArea= curRect.getArea();
			
			if (BasicPlacementRules::isLeftBottom(curArea, oldArea, positions[i], oldPoint)) 
			{
				oldArea = curArea;
				re.setRectMath(curRect);
				re.set_dVector(positions[i]);
			}
		}

	}

	return re;

}
