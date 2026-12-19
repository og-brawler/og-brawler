#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/HitTargets-rationale.md

#include <vector>

#include "OGSimulation/BodyId.h"
#include "OGBrawler/SimulatableBrawler.h"

namespace brawlerAttack
{

template <typename HandleT>
class HitTargets
{
public:
    using SortedBrawlers = std::vector<HandleT>;

    explicit HitTargets(const std::vector<HandleT>& sorted) : m_sorted(sorted) {}
    HitTargets(std::vector<HandleT>&&) = delete;
    HitTargets(const HitTargets&) = delete;
    HitTargets& operator=(const HitTargets&) = delete;

    const HandleT* findByRootBody(BodyId rootBodyId) const
    {
        for (const HandleT& character : m_sorted)
        {
            if (character.template constant<simulatableBrawler::CharacterBindings>().capsuleBodyId == rootBodyId)
                return &character;
        }
        return nullptr;
    }

private:
    const SortedBrawlers& m_sorted;
};

} // namespace brawlerAttack
