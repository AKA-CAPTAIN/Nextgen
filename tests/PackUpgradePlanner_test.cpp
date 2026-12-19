#include <QTest>

#include <modplatform/PackUpgradePlanner.h>

class PackUpgradePlannerTest : public QObject {
    Q_OBJECT
   private slots:
    void planClassifiesEveryMod()
    {
        const QVector<PackModEntry> mods = {
            { "sodium", "Sodium", "0.5", "sodium-0.5.jar" },
            { "lithium", "Lithium", "0.12", "lithium-0.12.jar" },
            { "oldmod", "OldMod", "1.0", "oldmod-1.0.jar" },
        };
        const PackTarget target{ "1.21.11", "fabric" };
        const ModVersionResolver resolver = [](const PackModEntry& mod, const PackTarget&, PackResolvedVersion& resolved) -> bool {
            if (mod.modId == "sodium") {
                resolved.version = "0.5";
                resolved.file = mod.file;
                return true;
            }
            if (mod.modId == "lithium") {
                resolved.version = "0.13";
                resolved.file = "lithium-0.13.jar";
                resolved.downloadUrl = "https://example.invalid/lithium-0.13.jar";
                resolved.hash = "abc";
                resolved.hashType = "sha1";
                return true;
            }
            return false;  // oldmod has no build for this target
        };

        const auto plan = PackUpgradePlanner::buildPlan(mods, target, resolver);
        QCOMPARE(plan.size(), 3);
        QCOMPARE(plan[0].action, PackPlanItem::Action::Keep);
        QCOMPARE(plan[1].action, PackPlanItem::Action::Change);
        QCOMPARE(plan[1].newVersion, QString("0.13"));
        QCOMPARE(plan[1].newFile, QString("lithium-0.13.jar"));
        QCOMPARE(plan[1].downloadUrl, QString("https://example.invalid/lithium-0.13.jar"));
        QCOMPARE(plan[1].hash, QString("abc"));
        QCOMPARE(plan[2].action, PackPlanItem::Action::Missing);
    }

    void sameHashIsKeptEvenWhenVersionStringsDiffer()
    {
        const QVector<PackModEntry> mods = { { "sodium", "Sodium", "mc1.21-0.6.0", "sodium.jar", "deadbeef" } };
        const ModVersionResolver resolver = [](const PackModEntry&, const PackTarget&, PackResolvedVersion& resolved) -> bool {
            resolved.version = "0.6.0";
            resolved.hash = "deadbeef";
            return true;
        };
        const auto plan = PackUpgradePlanner::buildPlan(mods, { "1.21", "fabric" }, resolver);
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan[0].action, PackPlanItem::Action::Keep);
    }

    void resolverSeesTheTarget()
    {
        PackTarget seen;
        const ModVersionResolver resolver = [&seen](const PackModEntry&, const PackTarget& target,
                                                    PackResolvedVersion& resolved) -> bool {
            seen = target;
            resolved.version = "1.0";
            return true;
        };
        const PackTarget target{ "26.2", "neoforge" };
        (void)PackUpgradePlanner::buildPlan({ { "a", "A", "0", "a.jar" } }, target, resolver);
        QCOMPARE(seen.minecraft, QString("26.2"));
        QCOMPARE(seen.loader, QString("neoforge"));
    }

    void emptyInputGivesEmptyPlan()
    {
        const auto plan = PackUpgradePlanner::buildPlan({}, { "1.21", "fabric" }, {});
        QVERIFY(plan.isEmpty());
    }

    void missingResolverMarksEverythingMissing()
    {
        const auto plan = PackUpgradePlanner::buildPlan({ { "a", "A", "0", "a.jar" } }, { "1.21", "fabric" }, {});
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan[0].action, PackPlanItem::Action::Missing);
    }

    void summarizeCounts()
    {
        QVector<PackPlanItem> plan(3);
        plan[0].action = PackPlanItem::Action::Keep;
        plan[1].action = PackPlanItem::Action::Change;
        plan[2].action = PackPlanItem::Action::Missing;
        const auto counts = PackUpgradePlanner::summarize(plan);
        QCOMPARE(counts["keep"], 1);
        QCOMPARE(counts["change"], 1);
        QCOMPARE(counts["missing"], 1);
        QCOMPARE(counts.value("disable", 0), 0);
    }
};

QTEST_GUILESS_MAIN(PackUpgradePlannerTest)

#include "PackUpgradePlanner_test.moc"
