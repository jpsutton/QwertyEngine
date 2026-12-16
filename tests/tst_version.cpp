// SPDX-License-Identifier: GPL-3.0-or-later
#include "qwertyengine/version.h"

#include <QRegularExpression>
#include <QTest>

class TestVersion : public QObject
{
    Q_OBJECT

private slots:
    void isSemver()
    {
        const QRegularExpression semver(QStringLiteral("^\\d+\\.\\d+\\.\\d+$"));
        QVERIFY(semver.match(QLatin1StringView(qe::kVersion)).hasMatch());
    }

    void versionStringNamesTheEngine()
    {
        QCOMPARE(qe::versionString(),
                 QStringLiteral("QwertyEngine ") + QLatin1StringView(qe::kVersion));
    }
};

QTEST_GUILESS_MAIN(TestVersion)
#include "tst_version.moc"
