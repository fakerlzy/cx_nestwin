#include "LightDB/MxElementId.h"

#include "LightDB/MxElement.h"
#include "LightDB/MxDatabase.h"

namespace std
{
    size_t hash<MxElementId>::operator()(const MxElementId& id) const
    {
        return std::hash<std::int64_t>()(id.asInteger64());
    }
}

std::weak_ptr<MxDatabase> MxElementId::getDatabase()
{
    return m_wDb;
}

void MxElementId::setDatabase(std::weak_ptr<MxDatabase> pWDb)
{
    m_wDb = pWDb;
}

std::weak_ptr<MxElement> MxElementId::openElement()
{
    std::shared_ptr<MxElement> pElem;
    std::shared_ptr<MxDatabase> pDb = m_wDb.lock();
    if (pDb)
    {
        return pDb->getElement(*this);
    }
    return pElem;
}