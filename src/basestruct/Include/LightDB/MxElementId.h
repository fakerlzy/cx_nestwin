#ifndef _MX_ELEMENT_ID_H
#define _MX_ELEMENT_ID_H

#include "BaseStruct_global.h"

#include <memory>
#include <functional>

class MxDatabase;
class MxElement;

class BASESTRUCT_EXPORT MxElementId final
{
public:
    explicit MxElementId() noexcept = default;

    explicit constexpr MxElementId(std::int64_t id) noexcept : m_id(id) {};

    ~MxElementId() {};

    MxElementId(const MxElementId& id) : m_id(id.m_id) {}

    constexpr MxElementId(const MxElementId&& other) { m_id = other.m_id; }

    MxElementId operator=(const MxElementId&& other)
    {
        m_id = other.m_id;
        return *this;
    }

    MxElementId& operator=(const MxElementId& other) noexcept
    {
        m_id = other.m_id;
        return *this;
    }

    bool operator==(const MxElementId& elemId) const noexcept { return m_id == elemId.m_id; }

    constexpr bool operator!=(const MxElementId& elemId) const noexcept { return m_id != elemId.m_id; }

    constexpr bool operator<(const MxElementId& elemId) const noexcept { return m_id < elemId.m_id; }

    constexpr bool operator>(const MxElementId& elemId) const noexcept { return m_id > elemId.m_id; }

    constexpr bool operator<=(const MxElementId& elemId) const noexcept { return !(m_id > elemId.m_id); }

    constexpr bool operator>=(const MxElementId& elemId) const noexcept { return !(m_id < elemId.m_id); }

    constexpr MxElementId& operator++() noexcept
    {
        ++m_id;
        return *this;
    }

    constexpr std::int64_t asInteger64() const noexcept { return m_id; }

    std::weak_ptr<MxDatabase> getDatabase();
    std::weak_ptr<MxElement> openElement();

private:
    void setDatabase(std::weak_ptr<MxDatabase> pWDb);
    std::int64_t m_id = -1;
    std::weak_ptr<MxDatabase> m_wDb;

    friend struct std::hash<MxElementId>;
    friend class MxElementTable;
};

namespace std
{
    template <>
    struct BASESTRUCT_EXPORT hash<MxElementId>
    {
    public:
        size_t operator()(const MxElementId& id) const;
    };
} // namespace std

#endif
