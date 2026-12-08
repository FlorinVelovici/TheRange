#include "systems/Upgrades.h"
#include <algorithm>

UpgradeInfo Upgrades::info(Upgrade u)
{
    switch (u) {
    case Upgrade::QuickHands:  return {"Quick hands", "fire 25% faster", 2};
    case Upgrade::Swift:       return {"Swift", "move 12% faster", 2};
    case Upgrade::ThickSkin:   return {"Thick skin", "+1 life, and heal 1", 2};
    case Upgrade::SteadyCombo: return {"Steady combo", "+1.5 s before the combo runs out", 2};
    case Upgrade::ChainMaster: return {"Chain master", "colour chains score 50% more", 2};
    case Upgrade::Forgiving:   return {"Forgiving", "a wrong-colour shot no longer breaks the combo", 1};
    case Upgrade::Absorber:    return {"Absorber", "absorbed orbs charge the nuke twice as much", 1};
    case Upgrade::Piercing:    return {"Piercing", "every shot goes through one more enemy", 2};
    }
    return {"", "", 0};
}

int Upgrades::taken() const
{
    int n = 0;
    for (int s : m_stacks)
        n += s;
    return n;
}

void Upgrades::take(Upgrade u)
{
    m_stacks[int(u)] = std::min(m_stacks[int(u)] + 1, info(u).maxStacks);
}

std::vector<Upgrade> Upgrades::offer(QRandomGenerator &rng, int n) const
{
    std::vector<Upgrade> open;
    for (int i = 0; i < kUpgradeCount; ++i)
        if (m_stacks[i] < info(Upgrade(i)).maxStacks)
            open.push_back(Upgrade(i));
    for (int i = int(open.size()) - 1; i > 0; --i)   // shuffle with our own seeded generator
        std::swap(open[i], open[rng.bounded(i + 1)]);
    if (int(open.size()) > n)
        open.resize(n);
    return open;
}
