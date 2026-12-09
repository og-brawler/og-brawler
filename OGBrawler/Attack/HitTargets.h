#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/HitTargets-rationale.md

#include <utility>
#include <vector>

#include "OGSimulation/BodyId.h"
#include "OGBrawler/SimulatableBrawler.h"

namespace brawlerAttack
{

class HitTargets
{
public:
    using SortedBrawlers = std::vector<std::pair<unsigned int, SimulatableBrawler*>>;

    explicit HitTargets(const SortedBrawlers& sorted) : m_sorted(sorted) {}
    HitTargets(SortedBrawlers&&) = delete;
    HitTargets(const HitTargets&) = delete;
    HitTargets& operator=(const HitTargets&) = delete;

    const SimulatableBrawler* findByRootBody(BodyId rootBodyId) const
    {
        for (const auto& [id, brawler] : m_sorted)
        {
            if (brawler->getCharacterBindings().capsuleBodyId == rootBodyId)
                return brawler;
        }
        return nullptr;
    }

private:
    const SortedBrawlers& m_sorted;
};

} // namespace brawlerAttack
