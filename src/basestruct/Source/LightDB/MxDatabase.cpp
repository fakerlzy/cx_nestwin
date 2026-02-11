#include "LightDB/MxDatabase.h"
#include "LightDB/MxElement.h"
#include "LightDB/MxElementRec.h"

#include <iostream>
#include <string>

std::shared_ptr<MxDatabase> MxDatabase::create()
{
    std::shared_ptr<MxDatabase> pDb = std::make_shared<MxDatabase>();
    return pDb;
}

MxDatabase::MxDatabase() : m_pElemTable(new MxElementTable)
{
}

MxDatabase::~MxDatabase()
{
    //std::cout << "~MxDatabase" << std::endl;
}

std::weak_ptr<MxElement> MxDatabase::getElement(MxElementId id)
{
    return m_pElemTable->getElement(id);
}

std::weak_ptr<MxElementTable> MxDatabase::getElementTable()
{
    return m_pElemTable;
}

std::shared_ptr<MxElement> MxDatabase::addElement_impl(std::shared_ptr<MxElement> pElement)
{
    if (!m_pElemTable || !pElement)
    {
        return pElement;
    }

    m_pElemTable->addElement(pElement, shared_from_this());
    return pElement;
}

std::shared_ptr<MxElement> MxDatabase::addElement_impl(std::shared_ptr<MxElement> pElement, MxElementId id)
{
    if (!m_pElemTable || !pElement)
    {
        return pElement;
    }

    m_pElemTable->addElement(pElement, shared_from_this(), id);
    return pElement;
}

std::vector<MxElementId> MxDatabase::getElementIdsByCategory(const int categoryId)
{
    MxElementId category = MxElementId(categoryId);
    return m_pElemTable->getElementIdsByCategory(category);
}

std::vector<std::weak_ptr<MxElement>> MxDatabase::getElementsByCategory(const int categoryId)
{
    MxElementId category = MxElementId(categoryId);
    return m_pElemTable->getElementsByCategory(category);
}