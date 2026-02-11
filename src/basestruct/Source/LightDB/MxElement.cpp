#include "LightDB/MxElement.h"

#include <string>

MxElement::MxElement()
{
}

MxElement::MxElement(std::weak_ptr<MxDatabase> pDb) : m_pDb(pDb)
{
}

MxElement::~MxElement()
{
}

MxElementId MxElement::getId()
{
    return m_id;
}

void MxElement::setId(const MxElementId& id)
{
    m_id = id;
}

void MxElement::setDatabase(std::weak_ptr<MxDatabase> pDb)
{
    m_pDb = pDb;
}

std::weak_ptr<MxDatabase> MxElement::getDatabase()
{
    return m_pDb;
}

MxElementId MxElement::getCategoryId() const
{
    return MxElementId(-1);
}

std::int64_t conv_element_id_to_i64(MxElementId& id, bool& ok)
{
    ok = true;

    return id.asInteger64();
}