#ifndef ELEM_ID_MANAGER_H
#define ELEM_ID_MANAGER_H

#include "MxElementId.h"

class MxElementTable;

class MxElemIdManager final
{
private:
    MxElementId m_last;
    explicit MxElemIdManager(int64_t start = -1) : m_last(start) {};
    explicit MxElemIdManager(const MxElemIdManager& elemManager) : m_last(elemManager.last()) {};

public:
    friend class MxElementTable;

    MxElementId last() const { return m_last; }

    MxElementId next()
    {
        ++m_last;
        return m_last;
    }
};

#endif