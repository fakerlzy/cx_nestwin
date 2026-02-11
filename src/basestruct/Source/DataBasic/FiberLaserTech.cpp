#include "DataBasic/FiberLaserTech.h"
#include "DataBasic/global.h"
//光纤激光加工工艺

unsigned int FiberLaserTech::m_nWriteVersion = DATA_VERSION;
unsigned int FiberLaserTech::m_nReadVersion = DATA_VERSION;

FiberLaserTech::FiberLaserTech()
{
}

FiberLaserTech::~FiberLaserTech()
{
}

void FiberLaserTech::WriteDataFile(QDataStream& dFile)
{
    unsigned int nVersion = m_nWriteVersion;

    dFile << nVersion;
    if (m_nWriteVersion >= 1) {
        //环切参数
        dFile << m_cBitRingFunc;
        dFile << m_fMinSideLen;
        dFile << m_fMaxAngle;

        //引线参数
        dFile << m_sBitLeadLineFunc;
        dFile << m_fImportLeadAngle;
        dFile << m_fImportLeadLen;
        dFile << m_fImportLeadRadius;
        dFile << m_fImportHoleRadius;
        dFile << m_fExportLeadAngle;
        dFile << m_fExportLeadLen;
        dFile << m_fExportLeadRadius;
        dFile << m_fLeadPosRate;
        dFile << m_cLeaderLineDir;

        //自动微连参数
        dFile << m_sBitMircoConnectFunc;
        dFile << m_nMircoConnNum;
        dFile << m_fMircoConnSize;
        dFile << m_fAvoidLength;
        dFile << m_fMaxAvoidAngle;
        dFile << m_fSmallSizeMaxWidth;
        dFile << m_fSmallSizeMaxHeight;
        dFile << m_fLargeSizeMinWidth;
        dFile << m_fLargeSizeMinHeight;

        //接口操作
        dFile << m_cHandleJunction;
        dFile << m_cMultiTurn;
        dFile << m_fGapLen;
        dFile << m_fOvercutLen;

        //补偿功能
        dFile << m_cCompensateFunc;
        dFile << m_fOutSizeOffset;
        dFile << m_fInSizeOffset;
    }
}

void FiberLaserTech::ReadDataFile(QDataStream& dFile)
{
    unsigned int nVersion = 0;
    dFile >> nVersion;
    m_nReadVersion = nVersion;

    if (m_nReadVersion >= 1) {
        //环切参数
        dFile >> m_cBitRingFunc;
        dFile >> m_fMinSideLen;
        dFile >> m_fMaxAngle;

        //引线参数
        dFile >> m_sBitLeadLineFunc;
        dFile >> m_fImportLeadAngle;
        dFile >> m_fImportLeadLen;
        dFile >> m_fImportLeadRadius;
        dFile >> m_fImportHoleRadius;
        dFile >> m_fExportLeadAngle;
        dFile >> m_fExportLeadLen;
        dFile >> m_fExportLeadRadius;
        dFile >> m_fLeadPosRate;
        dFile >> m_cLeaderLineDir;

        //自动微连参数
        dFile >> m_sBitMircoConnectFunc;
        dFile >> m_nMircoConnNum;
        dFile >> m_fMircoConnSize;
        dFile >> m_fAvoidLength;
        dFile >> m_fMaxAvoidAngle;
        dFile >> m_fSmallSizeMaxWidth;
        dFile >> m_fSmallSizeMaxHeight;
        dFile >> m_fLargeSizeMinWidth;
        dFile >> m_fLargeSizeMinHeight;

        //接口操作
        dFile >> m_cHandleJunction;
        dFile >> m_cMultiTurn;
        dFile >> m_fGapLen;
        dFile >> m_fOvercutLen;

        //补偿功能
        dFile >> m_cCompensateFunc;
        dFile >> m_fOutSizeOffset;
        dFile >> m_fInSizeOffset;
    }
}