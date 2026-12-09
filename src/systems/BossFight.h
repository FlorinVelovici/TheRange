#pragma once
#include "core/Difficulty.h"

// The flow around the boss, as pure logic: normal waves until enough kills,
// a warning, the fight itself, then the end. Also keeps the nuke charge,
// which only fills with kills made during the fight.
class BossFight
{
public:
    enum class Stage { Waves, Warning, Fight, Won, Lost, Endless };

    explicit BossFight(const DifficultySettings &mode) : m_mode(mode) {}

    // Returns true in the frame the boss has to be spawned.
    bool update(double dt, int totalKills);

    Stage stage() const { return m_stage; }
    bool spawnsWaves() const { return m_stage == Stage::Waves || m_stage == Stage::Endless; }
    double warningLeft() const { return m_warning; }

    // Minions killed by the right character during the fight.
    void addKills(int n);
    void addAbsorbs(int n);         // orbs of your colour: kAbsorbsPerKill of them count as a kill
    bool useNuke();                 // false if none is ready
    void grantNuke();               // power-up: one more (or a full bar if full)
    int nukes() const { return m_nukes; }
    double charge() const;          // 0..1 towards the next nuke
    void setHeadStart(double charge01) { m_headStart = charge01; }   // of the 2nd nuke when the fight starts

    void win() { m_stage = Stage::Won; }
    // After a victory: waves that keep getting harder, until you fall.
    void startEndless() { if (m_stage == Stage::Won) m_stage = Stage::Endless; }
    void lose() { m_stage = Stage::Lost; }

private:
    DifficultySettings m_mode;
    Stage m_stage = Stage::Waves;
    double m_warning = 0;
    int m_nukes = 0;
    int m_kills = 0;   // towards the next nuke
    int m_absorbs = 0;
    double m_headStart = 0;
};
