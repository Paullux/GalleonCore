// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FakeTransport.h"
#include <ScreensaverController.h>
#include <galleon/StreamDeck.h>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

class TestWindowsWake : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void wakeDoesNotWaitForAConsoleDecoderToTerminate()
    {
        const QTemporaryDir dir;
        QFile clip(dir.filePath(QStringLiteral("clip.mp4")));
        QVERIFY(clip.open(QIODevice::WriteOnly));
        QVERIFY(clip.write("fake decoder input") > 0);
        clip.close();
        auto transport = std::make_unique<FakeTransport>();
        const auto *observed = transport.get();
        galleon::StreamDeck deck(std::move(transport));
        QVERIFY(deck.open());
        galleond::ScreensaverController saver(&deck, nullptr);
        saver.setFfmpegProgram(QStringLiteral(GALLEON_TEST_DECODER));
        galleond::ScreensaverConfig config;
        config.hasGeometry = true;
        config.screenWidthMm = 90;
        config.screenHeightMm = 48;
        config.keyWidthMm = 18;
        config.keyHeightMm = 18;
        config.gapXMm = 4;
        config.gapYMm = 4;
        config.screenToKeysMm = 10;
        config.videos = QStringList{clip.fileName()};
        saver.setConfig(config, dir.path());
        saver.setIdleTimeoutMs(50);
        // Starting the decoder and drawing the first picture takes seconds on a loaded machine under the sanitizers (6.6 s were measured once on a
        // development PC, with the limit at 5 s): the wait is long, and costs nothing when it is not needed. The wake below keeps its own, tight limit.
        constexpr int StartupTimeoutMs = 20000;
        QTRY_VERIFY_WITH_TIMEOUT(saver.isActive(), StartupTimeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(!observed->writes.empty(), StartupTimeoutMs);
        saver.setIdleTimeoutMs(60000);
        QElapsedTimer elapsed;
        elapsed.start();
        saver.notifyActivity();
        QTRY_VERIFY_WITH_TIMEOUT(!saver.isActive(), 1000);
        QVERIFY2(elapsed.elapsed() < 500, "Wake waited for FFmpeg termination");
        QTRY_VERIFY_WITH_TIMEOUT(saver.findChildren<QProcess *>().isEmpty(), 5000);
    }
};
QTEST_GUILESS_MAIN(TestWindowsWake)
#include "test_windowswake.moc"
