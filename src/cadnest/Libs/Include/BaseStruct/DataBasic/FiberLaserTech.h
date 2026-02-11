#ifndef FIBERLASERTECH_H
#define FIBERLASERTECH_H

#include "ElementBase.h"

class BASESTRUCT_EXPORT FiberLaserTech
{
public:
    FiberLaserTech();
    ~FiberLaserTech();

    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);

    //环切参数
     //bit3.是否启用环切 0-不启用 1-启用  bit2.环切线是否开光 0-不开 1-开
     //bit0与bit1两个位结合取值范围0~3分别表示，环切设置：0.自动  1.外部环切  2.内部环切  3.内外都环切
    unsigned char m_cBitRingFunc = 0;
    float m_fMinSideLen = 3;//单位mm
    float m_fLeadLen = 8;//外引长度 mm
    float m_fMaxAngle = 120;//最大夹角 单位°

    //引线参数
    //bit15.是否启用引线功能0-不启用 1-启用
    //bit14与bit13组合取值范围0~3分别表示，引入线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
    //bit12. 是否启用在引入线起点添加小圆孔 0.不启用 1.启用
    //bit11与bit10组合取值范围0~3分别表示：引出线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
    //bit9. 因出线是否关光 0.不关光 1.关光
    //引线设置内容
    //bit8. 是否启用自动选择合适的引入位置0.不启用 1.启用
    //bit7. 0表示优先从顶点引入 1.优先从长边引入
    //bit6. 按照图形总长设定统一的位置(0~1) 0.不启用 1.启用
    //bit5. 不改变引线位置，只改变类型
    //引线选项
    //bit4. 1.仅作用于封闭图形 0.不启用该功能
    //bit3. 1.仅作用于外模图形 0.不启用该功能
    //bit2. 1.引线干涉检查 0.不启用该功能
    //bit1. 1.仅作用于内模图形 0.不启用该功能
    //bit0. 1.自动区分内外模
    unsigned short m_sBitLeadLineFunc = 0;
    float m_fImportLeadAngle = 90;//引入线角度，单位° 取值0~180°
    float m_fImportLeadLen = 8;//引入线长度，单位mm
    float m_fImportLeadRadius = 1;//引入线圆弧半径，单位mm
    float m_fImportHoleRadius = 0.5;
    float m_fExportLeadAngle = 90;//引入线角度，单位°
    float m_fExportLeadLen = 8;//引入线长度，单位mm
    float m_fExportLeadRadius = 1;//引入线圆弧半径，单位mm
    float m_fLeadPosRate;//按照图形总长设定统一位置，取值范围0~1

    //阳切 阴切参数
    //bit0. 1.启用阴切阳切设置 0.取消阴切阳切设置
    //bit1. 1.阳切  0.阴切， 只有bit0值为1时才生效
    //当启用阴切阳切设置时，图形不管是内模外模，按照此参数为准去生成引线的引入方向
    unsigned char m_cLeaderLineDir = 0;

    //自动微连参数
    //bit15. 是否启用微连功能 0-不启用 1-启用
    //bit14. 按数量微连  0-不启用 1-启用
    //bit13. 按间隔距离微连 0-不启用 1-启用
    //bit12. 对所有图形生效 0-不启用 1-启用
    //bit11. 对所选图形生效 0-不启用 1-启用
    //bit10. 自动修改起点至微连处 0-不启用 1-启用
    //bit9.  微连处添加引线
    //bit8.  拐角不微连 0-不启用 1-启用
    //bit7.  应用范围：零件内轮廓小
    //bit6.  应用范围：零件内轮廓中
    //bit5.  应用范围：零件内轮廓大
    //bit4.  应用范围：零件外框小
    //bit3.  应用范围：零件外框中
    //bit2.  应用范围：零件外框小
    unsigned short m_sBitMircoConnectFunc = 0;//
    int m_nMircoConnNum = 5;//微连数量
    float m_fMircoConnSize = 2;//单位mm
    float m_fAvoidLength = 5;//单位mm
    float m_fMaxAvoidAngle = 30;//单位度
    float m_fSmallSizeMaxWidth = 30;//小轮廓下的最大宽度
    float m_fSmallSizeMaxHeight = 30;//小轮廓下的最大高度
    float m_fLargeSizeMinWidth = DATA_UNIT;//大轮廓下的最小宽度
    float m_fLargeSizeMinHeight = DATA_UNIT;//大轮廓下的最小高度

    //接口操作
    //bit0. 启用封口
    //bit1. 启用缺口
    //bit2. 启用过切
    //bit3. 启用多圈
    unsigned char m_cHandleJunction = 0;
    unsigned char m_cMultiTurn = 2;//多圈
    float m_fGapLen = 5;//缺口长度 单位mm
    float m_fOvercutLen = 5;//过切长度 单位mm

    //补偿功能
    //bit7. 是否启用补偿功能 0-不启用 1-启用
    //bit6. 拐角处理：0-直角 1-圆角
    //bit5. 内模内缩、外模外扩
    //bit4. 全部内缩
    //bit3. 全部外扩
    //bit2. 外模内缩、内模外扩
    //bit1. 对不封闭图形进行补偿
    //bit0. 同时保留原曲线和补偿
    unsigned char m_cCompensateFunc = 0;
    float m_fOutSizeOffset = (float)0.1;//外补宽度 单位mm
    float m_fInSizeOffset = (float)0.1;//内补宽度 单位mm

    static unsigned int m_nWriteVersion; //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
    static unsigned int m_nReadVersion; //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
};

#endif // FIBERLASERTECH_H
