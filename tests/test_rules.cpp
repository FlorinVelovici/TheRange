#include <QtTest>
#include "systems/Rules.h"

class TestRules : public QObject
{
    Q_OBJECT
private slots:
    void eachCharacterDestroysExactlyOneKind()
    {
        const EnemyKind kinds[] = {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big};
        const ShipType ships[] = {ShipType::Speeder, ShipType::Bomber, ShipType::Destroyer};
        for (ShipType s : ships) {
            int count = 0;
            for (EnemyKind k : kinds)
                count += canDamage(s, k);
            QCOMPARE(count, 1);
        }
    }

    void theOriginalDesign()
    {
        QVERIFY(canDamage(ShipType::Speeder, EnemyKind::Small));
        QVERIFY(canDamage(ShipType::Bomber, EnemyKind::Medium));
        QVERIFY(canDamage(ShipType::Destroyer, EnemyKind::Big));
        QVERIFY(!canDamage(ShipType::Speeder, EnemyKind::Big));
        QVERIFY(!canDamage(ShipType::Destroyer, EnemyKind::Small));
    }

    void bossIgnoresNormalShots()
    {
        QVERIFY(!canDamage(ShipType::Speeder, EnemyKind::Boss));
        QVERIFY(!canDamage(ShipType::Bomber, EnemyKind::Boss));
        QVERIFY(!canDamage(ShipType::Destroyer, EnemyKind::Boss));
    }

    void counterMatchesRule()
    {
        for (EnemyKind k : {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big})
            QVERIFY(canDamage(counterOf(k), k));
    }
};

QTEST_GUILESS_MAIN(TestRules)
#include "test_rules.moc"
