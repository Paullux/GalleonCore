// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "KdeMonitorDevice.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusAbstractAdaptor>
#include <QtTest>

using namespace galleond;

namespace {

// The service of Plasma as measured on a real machine (Plasma 6.6.7): the root has DisplaysDBusNames, a display has Brightness, MaxBrightness, Label and
// SetBrightness(iu). Here it is on the session bus under a name of the test's own.
class FakeDisplay : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.ScreenBrightness.Display")
    Q_PROPERTY(int Brightness READ brightness)
    Q_PROPERTY(int MaxBrightness READ maxBrightness)
    Q_PROPERTY(QString Label READ label)

public:
    FakeDisplay(int value, int maximum, QString label) : m_value(value), m_maximum(maximum), m_label(std::move(label)) {}
    [[nodiscard]] int brightness() const { return m_value; }
    [[nodiscard]] int maxBrightness() const { return m_maximum; }
    [[nodiscard]] QString label() const { return m_label; }
    int lastFlags = -1;
public Q_SLOTS:
    void SetBrightness(int value, uint flags)
    {
        m_value = value;
        lastFlags = static_cast<int>(flags);
    }

private:
    int m_value;
    int m_maximum;
    QString m_label;
};

class FakeRoot : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.ScreenBrightness")
    Q_PROPERTY(QStringList DisplaysDBusNames READ names)

public:
    explicit FakeRoot(QStringList names) : m_names(std::move(names)) {}
    [[nodiscard]] QStringList names() const { return m_names; }

private:
    QStringList m_names;
};

constexpr auto kService = "org.galleoncore.test.ScreenBrightness";
constexpr auto kExport = QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties;

} // namespace

class TestKdeMonitorDevice : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cleanup()
    {
        QDBusConnection::sessionBus().unregisterService(QLatin1String(kService));
    }

    void a_display_name_is_letters_digits_and_underscores_only()
    {
        QVERIFY(isDisplayName(QStringLiteral("display0")));
        QVERIFY(isDisplayName(QStringLiteral("edp_1")));
        QVERIFY(!isDisplayName(QString()));
        QVERIFY(!isDisplayName(QStringLiteral("display0/../../x")));
        QVERIFY(!isDisplayName(QStringLiteral("a b")));
        QVERIFY(!isDisplayName(QString(65, QLatin1Char('a'))));
    }

    void the_display_whose_label_holds_the_model_is_the_main_screen()
    {
        const QList<KdeDisplay> displays{{QStringLiteral("display0"), QStringLiteral("Dell U2720Q")}, {QStringLiteral("display1"), QStringLiteral("LG Electronics LG HDR WQHD")}};
        const auto chosen = chooseKdeDisplay(displays, {QStringLiteral("GSM"), QStringLiteral("lg  hdr wqhd"), false});
        QCOMPARE(chosen.value_or(QString()), QStringLiteral("display1"));
    }

    void two_displays_that_match_are_not_told_apart()
    {
        const QList<KdeDisplay> displays{{QStringLiteral("display0"), QStringLiteral("ACME Panel")}, {QStringLiteral("display1"), QStringLiteral("ACME Panel")}};
        QVERIFY(!chooseKdeDisplay(displays, {QString(), QStringLiteral("Panel"), false}).has_value());
    }

    void no_match_on_a_computer_with_several_screens_chooses_nothing()
    {
        const QList<KdeDisplay> displays{{QStringLiteral("display0"), QStringLiteral("Dell U2720Q")}};
        QVERIFY(!chooseKdeDisplay(displays, {QString(), QStringLiteral("Other"), false}).has_value());
    }

    void the_only_display_of_the_only_screen_is_the_main_screen()
    {
        const QList<KdeDisplay> displays{{QStringLiteral("display0"), QStringLiteral("Something else")}};
        QCOMPARE(chooseKdeDisplay(displays, {QString(), QString(), true}).value_or(QString()), QStringLiteral("display0"));
    }

    void the_level_is_read_and_written_through_the_service()
    {
        FakeRoot root({QStringLiteral("display0")});
        FakeDisplay display(10000, 10000, QStringLiteral("LG Electronics LG HDR WQHD"));
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService(QLatin1String(kService)));
        QVERIFY(bus.registerObject(QStringLiteral("/org/kde/ScreenBrightness"), &root, kExport));
        QVERIFY(bus.registerObject(QStringLiteral("/org/kde/ScreenBrightness/display0"), &display, kExport));

        KdeMonitorDevice device({QStringLiteral("GSM"), QStringLiteral("LG HDR WQHD"), true}, QLatin1String(kService));
        // The calls block on the bus, which the test's own event loop must serve: run them from another thread, as the link does.
        std::optional<int> read;
        bool written = false;
        QThread *worker = QThread::create([&] {
            read = device.readPercent();
            written = device.writePercent(60);
        });
        worker->start();
        while (!worker->isFinished())
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        worker->wait();
        delete worker;

        QCOMPARE(read.value_or(-1), 100);
        QVERIFY(written);
        QCOMPARE(display.brightness(), 6000);
        QCOMPARE(display.lastFlags, 0);
        QVERIFY(device.lastProblem().isEmpty());
    }

    void a_value_outside_its_range_is_not_a_level()
    {
        FakeRoot root({QStringLiteral("display0")});
        FakeDisplay display(20000, 10000, QStringLiteral("LG HDR WQHD"));
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService(QLatin1String(kService)));
        QVERIFY(bus.registerObject(QStringLiteral("/org/kde/ScreenBrightness"), &root, kExport));
        QVERIFY(bus.registerObject(QStringLiteral("/org/kde/ScreenBrightness/display0"), &display, kExport));

        KdeMonitorDevice device({QString(), QStringLiteral("LG HDR WQHD"), true}, QLatin1String(kService));
        std::optional<int> read = 5;
        QThread *worker = QThread::create([&] { read = device.readPercent(); });
        worker->start();
        while (!worker->isFinished())
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        worker->wait();
        delete worker;
        QVERIFY(!read.has_value());
        QVERIFY(!device.lastProblem().isEmpty());
    }

    void a_missing_service_gives_no_level_and_a_reason()
    {
        KdeMonitorDevice device({QString(), QStringLiteral("LG HDR WQHD"), true}, QStringLiteral("org.galleoncore.test.NoSuchService"));
        std::optional<int> read = 5;
        bool written = true;
        QThread *worker = QThread::create([&] {
            read = device.readPercent();
            written = device.writePercent(50);
        });
        worker->start();
        while (!worker->isFinished())
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        worker->wait();
        delete worker;
        QVERIFY(!read.has_value());
        QVERIFY(!written);
        QVERIFY(!device.lastProblem().isEmpty());
    }
};

QTEST_MAIN(TestKdeMonitorDevice)
#include "test_kdemonitordevice.moc"
