// nextgen-check - inspect a Prism/Nextgen instance folder for problems.
// usage: nextgen-check <instance-folder>

#include <QCoreApplication>
#include <QTextStream>

#include "health/InstanceHealth.h"

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    const auto args = app.arguments();
    if (args.size() < 2) {
        out << "usage: nextgen-check <instance-folder>\n";
        return 2;
    }

    const auto findings = InstanceHealth::checkInstance(args[1]);
    if (findings.isEmpty()) {
        out << "all clear\n";
        return 0;
    }

    int critical = 0;
    for (const auto& finding : findings) {
        const char* level = "INFO";
        if (finding.level == HealthFinding::Level::Critical) {
            level = "CRIT";
            ++critical;
        } else if (finding.level == HealthFinding::Level::Warning) {
            level = "WARN";
        }
        out << "[" << level << "] " << finding.title << " - " << finding.detail << "\n";
    }
    return critical > 0 ? 1 : 0;
}
