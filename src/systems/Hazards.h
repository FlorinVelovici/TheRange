#pragma once
#include <QPointF>
#include <QRandomGenerator>
#include <vector>
#include "core/Types.h"

// The level mechanics that are not enemies, as pure logic: the Game applies
// them to the player and draws them.

// Gusts that push the player sideways. Calm, then arrows (the warning, with
// the direction), then a gust that rises and falls.
class Wind
{
public:
    enum class Phase { Calm, Warning, Gust };

    explicit Wind(quint32 seed, double strength);

    void update(double dt);
    double push() const;               // px/s, + is to the right
    int direction() const { return m_dir; }   // of the coming or blowing gust
    Phase phase() const { return m_phase; }
    double warningLeft() const { return m_phase == Phase::Warning ? m_left : 0; }

private:
    QRandomGenerator m_rng;
    double m_strength;
    Phase m_phase = Phase::Calm;
    double m_left;
    double m_gustTime = 0;
    int m_dir = 1;
};

// Each character's gun heats up while it fires and cools while it doesn't.
// At full heat it locks until it has cooled down to kHeatRelease: switching
// to another character keeps you shooting.
class Heat
{
public:
    void update(double dt, ShipType current, bool firing);
    double level(ShipType s) const { return m_heat[int(s)]; }   // 0..1
    bool overheated(ShipType s) const { return m_locked[int(s)]; }
    bool overheatedThisFrame() const { return m_justLocked; }

private:
    double m_heat[3] = {0, 0, 0};
    bool m_locked[3] = {false, false, false};
    bool m_justLocked = false;
};

// Coloured rocks that fall on marked spots: the Game drops each one from the
// top and marks where it lands.
class MeteorRain
{
public:
    struct Strike { double x; ShipType color; };

    explicit MeteorRain(quint32 seed, double pace = 1.0);

    std::vector<Strike> update(double dt);

private:
    QRandomGenerator m_rng;
    double m_pace;
    double m_timer = 2.0;
};

// Darkness: an enemy shows its colour only within the player's light, or
// once it is low enough (Balance::kRevealY).
bool inLight(QPointF enemy, QPointF player, double radius);
