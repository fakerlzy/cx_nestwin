#include "LightDB/MxElementTable.h"

#include "LightDB/MxElement.h"
#include "LightDB/MxElementRec.h"
#include "LightDB/MxElemIdManager.h"

#include <iostream>

MxElementTable::MxElementTable() :m_pElemIdManager(new MxElemIdManager)
{
}
MxElementTable::~MxElementTable()
{
    //std::cout << "~MxElementTable" << std::endl;
}

void MxElementTable::addElement(std::shared_ptr<MxElement> pElement, std::weak_ptr<MxDatabase> pDoc)
{
    if (!pElement || !pDoc.lock())
    {
        return;
    }

    MxElementId id = MxElementId(m_pElemIdManager->next());
    MxElementRec* pElemRec = &addToElemRecs(id);
    addToHashTable(pElemRec);
    pElemRec->setElement(pElement);
    pElement->setId(id);
    pElement->setDatabase(pDoc);
    id.setDatabase(pDoc);
}

void MxElementTable::addElement(std::shared_ptr<MxElement> pElement, std::weak_ptr<MxDatabase> pDoc, MxElementId id)
{
    if (!pElement || !pDoc.lock())
    {
        return;
    }

    if (m_elemHashTable.find(id.asInteger64()) != m_elemHashTable.end())
    {
        return;
    }
    MxElementRec* pElemRec = &addToElemRecs(id);
    addToHashTable(pElemRec);
    pElemRec->setElement(pElement);
    pElement->setId(id);
    pElement->setDatabase(pDoc);
    id.setDatabase(pDoc);
}

void MxElementTable::deleteElement(const MxElementId& id)
{
    std::weak_ptr<MxElement> pElement = getElement(id);
    if (pElement.expired()) return;
    m_elemSet.erase(MxElementRec(id));
    deleteFromHashTable(id);
}

std::weak_ptr<MxElement> MxElementTable::getElement(const MxElementId& id) const
{
    std::shared_ptr<MxElement> ret;
    const MxElementRec* pElemRec = getElemRec(id);
    if (pElemRec)
    {
        return pElemRec->getElement();
    }
    return ret;
}

const MxElementRec* MxElementTable::getElemRec(const MxElementId& id) const
{
    const MxElementRec* pElemRec = findInHashTable(id);
    if (pElemRec)
    {
        return pElemRec;
    }
    std::set<MxElementRec>::const_iterator it = m_elemSet.find(MxElementRec(id));
    if (it != m_elemSet.end())
    {
        addToHashTable(&*it);
        return &*it;
    }
    else
    {
        return nullptr;
    }
}

MxElementRec& MxElementTable::addToElemRecs(const MxElementId& id)
{
    return const_cast<MxElementRec&>(*(m_elemSet.insert(MxElementRec(id)).first));
}

const MxElementRec* MxElementTable::findInHashTable(const MxElementId& id) const
{
    auto findRec = m_elemHashTable.find(id.asInteger64());
    if (findRec != m_elemHashTable.end())
    {
        return findRec->second;
    }
    return nullptr;
}

void  MxElementTable::addToHashTable(const MxElementRec* pElem) const
{
    MxElementId id = pElem->getId();

    auto ret = m_elemHashTable.emplace(id.asInteger64(), pElem);
    if (!ret.second)
    {
        //error
    }
}

void  MxElementTable::deleteFromHashTable(const MxElementId& id) const
{
    m_elemHashTable.erase(id.asInteger64());
}

void  MxElementTable::deleteFromElemSet(const MxElementId& id)
{
    m_elemSet.erase(MxElementRec(id));
}

std::vector<std::weak_ptr<MxElement>> MxElementTable::getElementsByCategory(const MxElementId& categoryId)
{
    std::vector<std::weak_ptr<MxElement>> elemIds;
    for (std::set<MxElementRec>::const_iterator it = m_elemSet.begin(); it != m_elemSet.end(); it++)
    {
        if (it->getCategoryId() == categoryId)
        {
            elemIds.push_back(it->getElement());
        }
    }

    return elemIds;
}

std::vector<MxElementId> MxElementTable::getElementIdsByCategory(const MxElementId& categoryId)
{
    std::vector<MxElementId> elemIds;
    for (std::set<MxElementRec>::const_iterator it = m_elemSet.begin(); it != m_elemSet.end(); it++)
    {
        if (it->getCategoryId() == categoryId)
        {
            elemIds.push_back(it->getId());
        }
    }
    return elemIds;
}