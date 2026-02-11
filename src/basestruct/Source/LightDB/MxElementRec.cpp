#include "LightDB/MxElementRec.h"
#include <iostream>

MxElementRec::MxElementRec(MxElementId id) :m_id(id)
{
}

MxElementRec::MxElementRec(const MxElementRec& elemRec)
    : m_id(elemRec.m_id)
    , m_pElement(elemRec.m_pElement)
{
}

MxElementRec::~MxElementRec()
{
    //std::cout << "~MxElementRec: id:" << m_id.asInteger64() << std::endl;
}

MxElementId MxElementRec::getCategoryId() const
{
    return m_pElement->getCategoryId();
}

MxElementId MxElementRec::getId() const
{
    return m_id;
}

void MxElementRec::setId(MxElementId id)
{
    m_id = id;
}

std::weak_ptr<MxElement> MxElementRec::getElement() const
{
    return m_pElement;
}

void MxElementRec::setElement(std::shared_ptr<MxElement> pElement)
{
    if (pElement != m_pElement)
    {
        m_pElement = pElement;
    }
}