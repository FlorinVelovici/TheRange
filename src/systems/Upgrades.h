#pragma once
#include <QRandomGenerator>
#include <array>
#include <vector>

// Upgrades you choose during a run (1 of 3, at kill milestones), like
// Vampire Survivors: each one changes how you play for the rest of the run.
enum class Upgrade { QuickHands, Swift, ThickSkin, SteadyCombo, ChainMaster, Forgiving, Absorber, Piercing };
constexpr int kUpgradeCount = int(Upgrade::Piercing) + 1;

struct UpgradeInfo
{
    const char *name;
    const char *text;
    int maxStacks;
};

class Upgrades
{
public:
    static UpgradeInfo info(Upgrade u);
    // Kills (in the whole run) for the nth upgrade, n from 0: 15, 37, 67, 105 ...
    static int killsFor(int n) { return 15 + 22 * n + 4 * n * (n - 1); }

    int stacks(Upgrade u) const { return m_stacks[int(u)]; }
    int taken() const;
    void take(Upgrade u);
    void reset() { m_stacks = {}; }
    // Up to n different upgrades that can still be taken.
    std::vector<Upgrade> offer(QRandomGenerator &rng, int n = 3) const;

    // What they do.
    double cooldownFactor() const { return 1.0 / (1.0 + 0.25 * stacks(Upgrade::QuickHands)); }
    double speedFactor() const { return 1.0 + 0.12 * stacks(Upgrade::Swift); }
    int extraHealth() const { return stacks(Upgrade::ThickSkin); }
    double comboWindowBonus() const { return 1.5 * stacks(Upgrade::SteadyCombo); }   // seconds
    double chainFactor() const { return 1.0 + 0.5 * stacks(Upgrade::ChainMaster); }
    bool forgiving() const { return stacks(Upgrade::Forgiving) > 0; }
    int absorbFactor() const { return 1 + stacks(Upgrade::Absorber); }
    int pierce() const { return stacks(Upgrade::Piercing); }

private:
    std::array<int, kUpgradeCount> m_stacks{};
};
