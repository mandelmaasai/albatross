#include "docx.h"
#include "zip.h"

#include <QClipboard>
#include <QCursor>
#include <QScreen>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QDesktopServices>
#include "accounts.h"
#include "courier.h"
#include "created.h"
#include "document.h"
#include "fakes.h"
#include "foldermodel.h"
#include "headings.h"
#include "fonts.h"
#include "mailbox.h"
#include "mime.h"
#include "escapekey.h"
#include "firefoxlook.h"
#include "otherwindows.h"
#include "../src/qrcode.h"
#include "../system/totp.h"
#include "greetd.h"
#include "machine.h"
#include "profiles.h"
#include "roundicons.h"
#include "gamepad.h"
#include "screens.h"
#include "sound.h"
#include "spelling.h"
#include "spreadsheet.h"
#include "terminal.h"
#include "typing.h"

#include <QBuffer>
#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScopeGuard>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMimeData>
#include <QProcess>
#include <QRegularExpression>
#include <QPainter>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickTextDocument>
#include <QQuickWindow>
#include <QSemaphore>
#include <QTemporaryDir>
#include <QThread>
#include <QTcpServer>
#include <QStorageInfo>
#include <QTcpSocket>
#include <QTest>
#include <QAbstractTextDocumentLayout>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextList>
#include <QtQml/qqmlextensionplugin.h>

#include <cstring>
#include <unistd.h>

Q_IMPORT_QML_PLUGIN(AlbatrossPlugin)

// Drives the interface, mostly with the keyboard. The home folder is a temporary
// one. The tests run in order and build on each other.
class ShellTest : public QObject
{
    Q_OBJECT

public slots:
    void openUrl(const QUrl &url) { m_urls << url.toString(); }

private slots:
    void initTestCase()
    {
        useInterfaceFont();
        QVERIFY(m_home.isValid());
        m_root = QFileInfo(m_home.path()).canonicalFilePath();
        qputenv("HOME", m_root.toLocal8Bit());
        // The interface must not start the real WhatsApp helper on its own.
        qputenv("ALBATROSS_COURIER", "none");
        // Nor send what is typed in the search box to DuckDuckGo.
        qputenv("ALBATROSS_SUGGEST_URL", "none");
        // Nor turn this computer off.
        qputenv("ALBATROSS_POWER", "pretend");
        // Nor ask what is playing on it.
        qputenv("ALBATROSS_PWDUMP", "none");
        // Nor start the browser that may be on it.
        qputenv("ALBATROSS_BROWSER", "none");
        // Nor use the apps that are registered for real.
        Accounts::setRegisteredForTest({});
        // The same shell in the terminal wherever the tests run, and the
        // profiles of the stand-in.
        qputenv("SHELL", "/bin/sh");
        qunsetenv("ALBATROSS_SYSTEM");
        // The network and the battery are read from files of the tests' own,
        // where to begin with there is a wireless network and no battery.
        writeSystemFile("proc/net/route",
                        "Iface\tDestination\tGateway\tFlags\nwlan0\t00000000\t0101A8C0\t0003\n");
        writeSystemFile("proc/net/wireless", " wlan0: 0000   60.  -50.  -256\n");
        writeSystemFile("sys/class/net/wlan0/wireless/status", "");
        qputenv("ALBATROSS_SYSTEM_ROOT", (m_home.path() + "/system").toLocal8Bit());
        qputenv("ALBATROSS_VOLUME_FILE", (m_home.path() + "/volume").toLocal8Bit());
        qputenv("ALBATROSS_SWITCH_FILE", (m_home.path() + "/switch").toLocal8Bit());
        // Something on the "disk" that must never be seen, and the empty document
        // area that Albatross makes for itself. The tests then work inside it.
        writeFile("secret.txt", "outside");
        QVERIFY(QDir(m_root).mkpath("Albatross"));
        QVERIFY(QFile::link(m_root, m_root + "/Albatross/way-out"));
        m_outside = m_root;
        m_root += "/Albatross";
        QVERIFY(QDir(m_root).mkpath("Documents/Reports"));
        QVERIFY(QDir(m_root).mkpath("Pictures"));
        writeFile("notes.txt", "notes");
        // Where earlyoom tells what it ended: one from before the start, which is not told.
        QVERIFY(QDir().mkpath(m_outside + "/ended"));
        {
            QFile before(m_outside + "/ended/1-1");
            QVERIFY(before.open(QIODevice::WriteOnly));
            before.write(QByteArray::number(::getuid()) + " Web Content\n");
        }
        qputenv("ALBATROSS_ENDED", (m_outside + "/ended").toLocal8Bit());
        // Spell check with a small dictionary of the tests' own, "zz_TEST".
        qputenv("ALBATROSS_DICTIONARIES", ALBATROSS_SOURCE "/shell/tests/dictionaries");

        // Welcome to Albatross has been seen: it has a test of its own.
        QVERIFY(QDir().mkpath(m_home.path() + "/.config/albatross"));
        {
            QFile kept(m_home.path() + "/.config/albatross/settings.ini");
            QVERIFY(kept.open(QIODevice::WriteOnly));
            kept.write("[General]\nwelcomed=true\n");
        }

        QDesktopServices::setUrlHandler("https", this, "openUrl");
        m_engine.loadFromModule("Albatross", "Main");
        QVERIFY(!m_engine.rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine.rootObjects().first());
        QVERIFY(m_window);
        m_main = m_window;
        m_window->setProperty("embeddedBrowser", false);
        if (QGuiApplication::platformName() != "offscreen") {
            // On a real screen the mouse pointer would move the highlight, so
            // keep the window small and in the corner farthest from it.
            const QRect screen = m_window->screen()->availableGeometry();
            const QPoint pointer = QCursor::pos(m_window->screen());
            m_window->setGeometry(pointer.x() < screen.center().x() ? screen.right() - 640 : screen.left(),
                                  pointer.y() < screen.center().y() ? screen.bottom() - 360 : screen.top() + 40,
                                  640, 360);
        }
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        // New mail is looked for only when the tests ask.
        find("mailWatch")->setProperty("first", 1000000000);
        find("mailWatch")->setProperty("every", 1000000000);
        // Inks and Cells greet with their picture only in the test of it.
        singleton("Prefs")->setProperty("quietWelcomes", R"(["files","emails","inks","cells","ondeck","squid"])");
    }

    void cleanupTestCase() { QDesktopServices::unsetUrlHandler("https"); }

    // A test that failed half way may have left things open or switched, which the next
    // ones would trip over: they start from the home screen whatever happened.
    void cleanup()
    {
        if (!QTest::currentTestFailed())
            return;
        m_window = m_main;
        m_engine.singletonInstance<QObject *>("Albatross", "Theme")->setProperty("hold", 800);
        if (auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows"))
            others->setAppWindows(false);
        if (visible("switcher"))
            QMetaObject::invokeMethod(m_window, "closeSwitcher");
        if (visible("powerMenu"))
            QMetaObject::invokeMethod(m_window, "closePowerMenu");
        const QStringList open = m_window->property("openApps").toStringList();
        for (const QVariant &session : m_window->property("sessions").toList())
            QMetaObject::invokeMethod(m_window, "closeApp",
                                      Q_ARG(QVariant, session.toMap().value("group")));
        QMetaObject::invokeMethod(m_window, "goHome");
        m_window->requestActivate();
        QTest::qWait(300);
        qWarning() << "Cleaned up after a failure; were open:" << open;
    }

    // --- Home screen ---

    void theNameOfTheProcessorIsMadeShort()
    {
        QCOMPARE(Machine::tidy("Intel(R) Core(TM) i5-4200U CPU @ 1.60GHz"), "Intel Core i5-4200U");
        QCOMPARE(Machine::tidy("AMD Ryzen 5 3500U with Radeon Vega Mobile Gfx"),
                 "AMD Ryzen 5 3500U with Radeon Vega Mobile Gfx");
        QCOMPARE(Machine::tidy("AMD A6-9225 RADEON R4, 5 COMPUTE CORES 2C+3G"),
                 "AMD A6-9225 RADEON R4, 5 COMPUTE CORES 2C+3G");
        QCOMPARE(Machine::tidy("Intel(R) Pentium(R) CPU N3540 @ 2.16GHz"), "Intel Pentium N3540");
        QCOMPARE(Machine::tidy("AMD Athlon 64 X2 Dual Core Processor 5000+"),
                 "AMD Athlon 64 X2 Dual Core 5000+");
        QCOMPARE(Machine::tidy(""), "");
    }

    // From the USB stick, This computer tells the size of the computer's own disk:
    // not the stick, not what is removable, not disks made in memory.
    void theOwnDiskIsFoundBesideTheStick()
    {
        QTemporaryDir blocks;
        const auto disk = [&](const QString &name, qint64 sectors, bool removable = false) {
            QDir(blocks.path()).mkpath(name);
            QFile size(blocks.path() + "/" + name + "/size");
            QVERIFY(size.open(QIODevice::WriteOnly));
            size.write(QByteArray::number(sectors));
            QFile gone(blocks.path() + "/" + name + "/removable");
            QVERIFY(gone.open(QIODevice::WriteOnly));
            gone.write(removable ? "1\n" : "0\n");
        };
        QCOMPARE(Machine::ownDisk(blocks.path(), "sdb1"), 0);
        disk("loop0", 4000000000);
        disk("zram0", 4000000000);
        disk("sdb", 3000000000);
        QDir(blocks.path()).mkpath("sdb/sdb1");
        disk("sdc", 2000000000, true);
        disk("nvme0n1", 500118192);
        QCOMPARE(Machine::ownDisk(blocks.path(), "sdb1"), 500118192LL * 512);
        // A stick written whole, with no parts.
        QCOMPARE(Machine::ownDisk(blocks.path(), "sdb"), 500118192LL * 512);
        disk("sda", 1000215216);
        QCOMPARE(Machine::ownDisk(blocks.path(), "sdb1"), 1000215216LL * 512);
    }

    void theMarkIsInAWinterNightHalfCircle()
    {
        QVERIFY(find("logo")->property("source").toUrl().toString().endsWith("bird.svg"));
        // In the half circle, to the right of the mark.
        const QPoint inside = centreOf("logo") + QPoint(45, 0);
        QTRY_COMPARE(m_window->grabWindow().pixelColor(inside), QColor("#06283b"));
        // It stands on the lower edge: only its upper half is seen.
        auto *hub = m_window->findChild<QQuickItem *>("hub");
        QVERIFY(hub);
        QCOMPARE(hub->mapToScene(QPointF(0, hub->height() / 2)).y(), qreal(m_window->height()));
    }

    // The home screen is drawn on 1280×720 and stretched. What is on it must be
    // made finer by as much as it is stretched, or it is blurred.
    void thePicturesOfTheHomeScreenAreMadeFinerWhenItIsEnlarged()
    {
        auto *pixels = m_engine.singletonInstance<QObject *>("Albatross", "Pixels");
        QVERIFY(pixels);
        QQuickItem *logo = m_window->findChild<QQuickItem *>("logo");
        QVERIFY(logo);
        const QSize before = m_window->size();

        m_window->resize(2560, 1440);
        QTRY_COMPARE(pixels->property("stage").toDouble(), 2.0);
        QTRY_COMPARE(logo->property("sourceSize").toSize().width(), 2 * qCeil(logo->width()));
        settle(300);
        screenshot("enlarged");

        m_window->resize(1920, 1080);
        QTRY_COMPARE(pixels->property("stage").toDouble(), 1.5);

        m_window->resize(before);
        QTRY_COMPARE(pixels->property("stage").toDouble(), 1.0);
        QTRY_COMPARE(logo->property("sourceSize").toSize().width(), qCeil(logo->width()));
    }

    // What was saved while the mail app was called Robin Email follows it.
    void savedNamesOfTheMailAppAreMoved()
    {
        auto *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        QVERIFY(prefs);
        const QVariant groups = prefs->property("groups");
        prefs->setProperty("groups", R"([{"name":"Talk","members":["Robin Email","Squid"]}])");
        prefs->setProperty("iconPlaces", R"({"Robin Email":[10,20]})");
        QVERIFY(QMetaObject::invokeMethod(m_window, "moveSavedNames"));
        QVERIFY(!prefs->property("groups").toString().contains("Robin"));
        QVERIFY(prefs->property("groups").toString().contains("\"Emails\""));
        QVERIFY(prefs->property("iconPlaces").toString().contains("\"Emails\""));
        // So does what was saved while Files and folders was called Diggy, but not a
        // group whose own name only begins so.
        prefs->setProperty("groups", R"([{"name":"Diggy things","members":["Diggy","Squid"]}])");
        prefs->setProperty("iconPlaces", R"({"Diggy":[10,20]})");
        QVERIFY(QMetaObject::invokeMethod(m_window, "moveSavedNames"));
        QCOMPARE(prefs->property("groups").toString(),
                 QString(R"([{"name":"Diggy things","members":["Files and folders","Squid"]}])"));
        QCOMPARE(prefs->property("iconPlaces").toString(), QString(R"({"Files and folders":[10,20]})"));
        prefs->setProperty("groups", groups);
        prefs->setProperty("iconPlaces", "{}");
    }

    void arrowsMoveAlongTheRing()
    {
        // The first name is measured with the font it is written in: at half
        // the size the letters would lie on top of each other.
        QCOMPARE(find("appName")->property("text").toString(), "Web");
        QFont written;
        written.setPixelSize(find("appName")->property("pixelSize").toInt());
        QVERIFY(qAbs(find("appName")->property("lineLength").toReal()
                     - QFontMetricsF(written).horizontalAdvance("Web")) < 1);
        screenshot("home");
        press(Qt::Key_Right);
        QCOMPARE(currentIndex(), 1);
        press(Qt::Key_Left);
        press(Qt::Key_Left);
        QCOMPARE(currentIndex(), 8); // Apps is not there yet.
        press(Qt::Key_Right);
        QCOMPARE(currentIndex(), 0);
    }

    void clockShowsTheTimeAndTheDate()
    {
        QVERIFY(!visible("dateLabel"));
        goTo("app-Tick Tock");
        QVERIFY(visible("dateLabel"));
        QVERIFY(text("timeLabel").contains(':'));
        screenshot("clock");
        goTo("app-Web");
    }

    void holdingEscapeCloses()
    {
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Web");
        QCOMPARE(m_urls, QStringList{"https://duckduckgo.com/"});
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(500);
        QCOMPARE(opened(), "Web");
        screenshot("closing");
        QTRY_COMPARE_WITH_TIMEOUT(opened(), "", 1500);
        QTest::keyRelease(m_window, Qt::Key_Escape);
    }

    void lettingGoOfEscapeKeepsTheAppOpen()
    {
        press(Qt::Key_Return);
        press(Qt::Key_Escape); // Pressed and released at once.
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(500);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QTest::qWait(1500);
        QCOMPARE(opened(), "Web");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void theAlbatrossButtonIsHeldWithTheMouseToo()
    {
        press(Qt::Key_Return);
        const QPoint button = centreOf("placeholderHome");
        QTest::mouseMove(m_window, button - QPoint(2, 2));
        QTest::mouseMove(m_window, button);
        QTest::qWait(200);
        QCOMPARE(find("placeholderHome")->property("sweep").toReal(), 360.0); // Pointing.

        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, button);
        QTest::qWait(1500);
        QCOMPARE(opened(), "Web"); // A short click is not enough.

        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, button);
        QTRY_COMPARE_WITH_TIMEOUT(opened(), "", 2000);
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, button);
    }

    void clickingDiggyOpensTheFiles()
    {
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, centreOf("app-Files and folders"));
        QTRY_COMPARE(focused(), "folderTree");
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
        // Back to Web, where the next test counts from.
        while (currentIndex() != 0)
            press(Qt::Key_Tab);
    }

    // --- Diggy ---

    void diggyOpensWithTheTreeFocused()
    {
        goTo("app-Files and folders");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
    }

    void createsAFolderInHome()
    {
        createFolder("Projects");
        QTRY_VERIFY(QDir(m_root + "/Projects").exists());
        QTRY_COMPARE(focused(), "folderTree");
    }

    void createsAFolderInTheChosenFolder()
    {
        // Home has Documents, Pictures and Projects. Move up to Documents.
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        createFolder("Invoices");
        QTRY_VERIFY(QDir(m_root + "/Documents/Invoices").exists());
        settle(500);
        screenshot("files");
    }

    void refusesBadNames()
    {
        press(Qt::Key_Left); // Up to Documents.
        press(Qt::Key_Left); // Collapse Documents.
        press(Qt::Key_Left); // The top of the computer, where notes.txt is.
        for (const char *name : {"notes.txt", "a/b", ".hidden", "  "}) {
            openDialog();
            type(name);
            press(Qt::Key_Return);
            QCOMPARE(focused(), "nameInput");
            QVERIFY2(!text("errorText").isEmpty(), name);
            press(Qt::Key_Escape);
            QCOMPARE(opened(), "Files and folders");
        }
        QVERIFY(!QDir(m_root + "/a").exists());
        QVERIFY(!QDir(m_root + "/.hidden").exists());
    }

    void nothingOutsideTheDocumentAreaCanBeReached()
    {
        press(Qt::Key_Return); // From the tree to the list.
        QObject *view = find("files");
        QVERIFY(view);
        for (const QString &path : {m_outside, QString("/"), m_root + "/..", m_root + "/way-out"}) {
            QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, path)));
            QVERIFY2(view->property("currentPath").toString().startsWith(m_root), qPrintable(path));
        }
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root)));
        press(Qt::Key_Backspace); // Up, from the top.
        QCOMPARE(view->property("currentPath").toString(), m_root);
        press(Qt::Key_Left); // Back to the tree.
        QCOMPARE(focused(), "folderTree");
    }

    // --- Inks ---

    void createsADocumentFromFiles()
    {
        toCreate();
        press(Qt::Key_Return);
        QCOMPARE(focused(), "folderItem");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "documentItem");
        screenshot("menu");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(QFile::exists(m_root + "/Untitled document.docx"));
        QVERIFY(!doc()->property("modified").toBool());
    }

    void boldAppliesToWhatIsTypedNext()
    {
        type("hello ");
        press(Qt::Key_B, Qt::ControlModifier);
        type("world");
        QCOMPARE(doc()->property("words").toInt(), 2);
        QCOMPARE(doc()->property("characters").toInt(), 11);
        QVERIFY(!isBold("hello"));
        QVERIFY(isBold("world"));
        // Typed text has Writer's own size, not one saved into the empty file.
        const QTextCharFormat typed = formatOf("hello");
        if (typed.hasProperty(QTextFormat::FontPointSize))
            QCOMPARE(typed.fontPointSize(), 14);
    }

    void formattingASelectionKeepsTheRest()
    {
        press(Qt::Key_A, Qt::ControlModifier);
        press(Qt::Key_I, Qt::ControlModifier);
        QVERIFY(formatOf("hello").fontItalic());
        QVERIFY(formatOf("world").fontItalic());
        QVERIFY(!isBold("hello"));
        QVERIFY(isBold("world"));
    }

    // There is no save button: text is written by itself, and a new name is given
    // in the window that the pencil opens.
    void savesByItselfAndRenames()
    {
        QVERIFY(!find("saveButton"));
        QTRY_VERIFY_WITH_TIMEOUT(savedText("Untitled document.docx").contains("world"), 3000);
        QTRY_VERIFY(!doc()->property("modified").toBool());

        // The name is bold, with a pencil after it.
        QVERIFY(find("documentName")->property("font").value<QFont>().bold());
        QVERIFY(find("renameDocument"));
        QVERIFY(!find("renameSheet")->property("visible").toBool());
        // Where it is, to read in the pencil's window: there is no breadcrumb in the bar.
        clickItem("renameDocument");
        QVERIFY(visible("renameSheet"));
        QCOMPARE(text("documentPlace"), "In Computer");
        press(Qt::Key_Escape);
        QVERIFY(!visible("renameSheet"));

        setName("Letter");
        QVERIFY(!visible("renameSheet"));
        QCOMPARE(text("documentName"), "Letter");
        QVERIFY(QFile::exists(m_root + "/Letter.docx"));
        QVERIFY(!QFile::exists(m_root + "/Untitled document.docx"));

        writeFile("Taken.docx", "other");
        setName("Taken");
        QVERIFY(visible("renameSheet")); // Stays open, with the reason.
        QVERIFY(text("renameProblem").contains("already"));
        QCOMPARE(readFile("Taken.docx"), "other");
        QCOMPARE(text("documentName"), "Letter");
        press(Qt::Key_Escape);
        QVERIFY(!visible("renameSheet"));
        QCOMPARE(focused(), "editorText");
    }

    void listsLinksAndPictures()
    {
        moveToEnd();
        writer("toggleList", false);
        QVERIFY(textDocument()->lastBlock().textList());
        writer("toggleList", false);
        QVERIFY(!textDocument()->lastBlock().textList());
        writer("toggleList", true);
        QCOMPARE(textDocument()->lastBlock().textList()->format().style(), QTextListFormat::ListDecimal);

        press(Qt::Key_Return);
        QString error;
        QVERIFY(QMetaObject::invokeMethod(doc(), "insertLink", Q_RETURN_ARG(QString, error),
                                          Q_ARG(int, cursorPosition()), Q_ARG(int, cursorPosition()),
                                          Q_ARG(QString, "example.com")));
        QCOMPARE(error, "");
        QCOMPARE(formatOf("example.com").anchorHref(), "https://example.com");
        QVERIFY(QMetaObject::invokeMethod(doc(), "insertLink", Q_RETURN_ARG(QString, error),
                                          Q_ARG(int, 0), Q_ARG(int, 0),
                                          Q_ARG(QString, "javascript:alert(1)")));
        QVERIFY(!error.isEmpty());

        QImage image(900, 450, QImage::Format_RGB32);
        image.fill(Qt::darkGreen);
        QVERIFY(image.save(m_root + "/Pictures/green.png"));
        QVERIFY(QMetaObject::invokeMethod(doc(), "insertImage", Q_RETURN_ARG(QString, error),
                                          Q_ARG(int, cursorPosition()),
                                          Q_ARG(QString, m_root + "/Pictures/green.png")));
        QCOMPARE(error, "");
        press(Qt::Key_S, Qt::ControlModifier); // Still saves at once.
        QVERIFY(textDocument()->toPlainText().startsWith("hello world"));
        QVERIFY(savedHtml("Letter.docx").contains("data:image/"));
        settle(300);
        screenshot("writer");
    }

    void leavingSavesWithoutAsking()
    {
        moveToEnd();
        type(" lastwords");
        closeWithEscape(); // Sooner than the automatic save.
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QVERIFY(savedText("Letter.docx").contains("lastwords"));
    }

    void inksStartsWithAnEmptyPage()
    {
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
        const QStringList before = QDir(m_root).entryList(QDir::Files);
        openFan();
        QCOMPARE(opened(), ""); // Only the small icons so far.
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(opened(), "Inks");
        QCOMPARE(doc()->property("words").toInt(), 0);
        closeWithEscape(); // Nothing written: no question, and no file left behind.
        QCOMPARE(opened(), "");
        QCOMPARE(QDir(m_root).entryList(QDir::Files), before);

        goTo("app-Inks");
        press(Qt::Key_Return);
        press(Qt::Key_Return); // "New" is highlighted first.
        QTRY_COMPARE(focused(), "editorText");
        type("first words");
        QTRY_VERIFY_WITH_TIMEOUT(savedText("Untitled document.docx").contains("first words"), 3000);
        screenshot("inks");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void inksShowsTheLatestDocuments()
    {
        for (int i = 1; i <= 5; ++i) {
            QTest::qWait(30);
            writeFile(QString("Note %1.html").arg(i),
                      "<html><head><meta name=\"generator\" content=\"Albatross\" /></head>"
                      "<body><p>note</p></body></html>");
        }
        QTest::qWait(30);
        writeFile("foreign.html", "<html><body>not ours</body></html>");
        // A document of ours outside the area, reachable only through the link.
        QFile::copy(m_root + "/Note 1.html", m_outside + "/Hidden.html");

        const QPoint before = centreOf("app-Cells");
        openFan();
        screenshot("fan");
        QVERIFY(centreOf("app-Cells") != before); // The others have made room.
        QCOMPARE(find("fan-0")->property("modelData").toMap().value("name").toString(), "Note 5");
        QCOMPARE(find("fan-3")->property("modelData").toMap().value("name").toString(), "Note 2");
        QVERIFY(!find("fan-4"));

        press(Qt::Key_Escape); // A short press is enough for this.
        QTest::qWait(400);
        QCOMPARE(centreOf("app-Cells"), before);
        QVERIFY(!visible("fan-new"));

        openFan();
        clickApp("app-Inks"); // Clicking Inks again closes them.
        QTest::qWait(400);
        QVERIFY(!visible("fan-new"));

        openFan();
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(find("documentName")->property("text").toString(), "Note 5");
        closeWithEscape(); // Unchanged, so it goes straight home.
        QCOMPARE(opened(), "");
    }

    void nothingIsFetchedFromTheNetwork()
    {
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        writeFile("web.html", "<html><head><title>x</title></head><body>page</body></html>");
        bool mine = true;
        QObject *files = find("files");
        QVERIFY(files);
        writeFile("Remote.html", "<html><head><meta name=\"generator\" content=\"Albatross\" /></head>"
                                 "<body><p>remote <img src=\"http://example.invalid/a.png\" /></p></body></html>");
        QVERIFY(QMetaObject::invokeMethod(files, "openDocument", Q_ARG(QVariant, m_root + "/Remote.html"),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(textDocument()->toPlainText().contains("remote"));
        QVERIFY(!textDocument()->toHtml().contains("example.invalid"));

        // Only off screen, so that running the tests never touches the real clipboard.
        if (QGuiApplication::platformName() == "offscreen") {
            auto *mime = new QMimeData;
            mime->setHtml("<b>pasted</b><img src=\"https://example.invalid/b.png\">");
            QGuiApplication::clipboard()->setMimeData(mime);
            press(Qt::Key_V, Qt::ControlModifier);
            QVERIFY(textDocument()->toPlainText().contains("pasted"));
            QVERIFY(!textDocument()->toHtml().contains("example.invalid"));
        }

        QVERIFY(QMetaObject::invokeMethod(doc(), "isDocument", Q_RETURN_ARG(bool, mine),
                                          Q_ARG(QString, m_root + "/web.html")));
        QVERIFY(!mine); // Other people's HTML files are never opened and rewritten.
    }

    // --- Moving, renaming and deleting ---

    void marksRenamesAndDeletes()
    {
        closeWithEscape(); // Leave the document.
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        // A folder of its own, so that every row is on screen.
        QVERIFY(QDir(m_root).mkpath("Desk/Inner"));
        writeFile("Desk/Taken.html", "other");
        writeFile("Desk/Old name.html", "<html><head><meta name=\"generator\" content=\"Albatross\" /></head>"
                                   "<body><p>kept</p></body></html>");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "show", Q_ARG(QVariant, m_root + "/Desk")));
        QVERIFY(!visible("moveButton"));

        QTRY_VERIFY(find("row-Old name.html"));
        QTest::qWait(300);
        QVERIFY(!visible("openButton"));
        clickItem("row-Old name.html"); // Chosen, not opened.
        QVERIFY(!m_window->findChild<QObject *>("writer"));
        QTRY_VERIFY(visible("openButton"));
        QVERIFY(visible("renameButton"));
        QVERIFY(visible("moveButton"));
        QVERIFY(visible("deleteButton"));
        screenshot("chosen");
        clickItem("renameButton");
        QTRY_COMPARE(focused(), "nameInput");
        QCOMPARE(text("nameInput"), "Old name"); // Without the ending.
        type("Taken");
        press(Qt::Key_Return);
        QVERIFY(text("errorText").contains("already"));
        QCOMPARE(readFile("Desk/Taken.html"), "other");
        find("nameInput")->setProperty("text", "New name");
        press(Qt::Key_Return);
        QTRY_VERIFY(QFile::exists(m_root + "/Desk/New name.html"));
        QVERIFY(!QFile::exists(m_root + "/Desk/Old name.html"));

        QTRY_VERIFY(find("row-New name.html"));
        QTest::qWait(300);
        clickItem("row-New name.html");
        clickItem("deleteButton");
        QTRY_COMPARE(focused(), "keepFilesButton");
        press(Qt::Key_Escape);
        QVERIFY(QFile::exists(m_root + "/Desk/New name.html"));
        clickItem("deleteButton");
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_VERIFY(!QFile::exists(m_root + "/Desk/New name.html"));
        QVERIFY(readFile(".trash/New name.html").contains("kept")); // Not lost.
        QVERIFY(!visible("deleteButton"));
    }

    void movesThroughTheMenuAndByDragging()
    {
        writeFile("Desk/Move me.html", "a");
        writeFile("Desk/Drag me.html", "b");
        QTRY_VERIFY(find("row-Move me.html"));
        QTest::qWait(300);
        clickItem("row-Move me.html");
        clickItem("moveButton");
        QTRY_COMPARE(focused(), "target-Computer");
        screenshot("move");
        clickItem("target-Pictures");
        QTRY_VERIFY(QFile::exists(m_root + "/Pictures/Move me.html"));
        QVERIFY(!QFile::exists(m_root + "/Desk/Move me.html"));

        // With the keyboard only: Enter goes to Open, the arrows along the buttons.
        writeFile("Desk/Keys.html", "<html><head><meta name=\"generator\" content=\"Albatross\" /></head>"
                                    "<body><p>k</p></body></html>");
        QTRY_VERIFY(find("row-Keys.html"));
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(find("fileList"), "forceActiveFocus"));
        find("fileList")->setProperty("currentIndex", 0); // The list stays where it was.
        while (find("fileList")->property("currentItem").value<QObject *>()->objectName() != "row-Keys.html")
            press(Qt::Key_Down);
        press(Qt::Key_Return);
        QCOMPARE(focused(), "openButton");
        screenshot("open-button");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "deckButton");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "row-Keys.html");
        // Right from the list goes to the preview: the pencil, Move and Remove.
        press(Qt::Key_Right);
        QCOMPARE(focused(), "renameButton");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "moveButton");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "deleteButton");
        press(Qt::Key_Left);
        press(Qt::Key_Left);
        QCOMPARE(focused(), "row-Keys.html");
        press(Qt::Key_F2);
        QTRY_COMPARE(focused(), "nameInput");
        press(Qt::Key_Escape);

        // With Ctrl held, a click marks more files.
        clickItem("row-Keys.html");
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::ControlModifier, centreOf("row-Taken.html"));
        QTest::qWait(200);
        QCOMPARE(find("files")->property("marked").toStringList().size(), 2);
        QVERIFY(!visible("openButton"));
        QVERIFY(!visible("renameButton"));
        QVERIFY(visible("moveButton"));
        screenshot("marked");
        press(Qt::Key_Escape); // Leaves nothing marked.
        QVERIFY(!visible("moveButton"));

        // A short Esc leaves nothing chosen.
        clickItem("row-Keys.html");
        QVERIFY(visible("openButton"));
        press(Qt::Key_Escape);
        QVERIFY(!visible("openButton"));
        QCOMPARE(opened(), "Files and folders");

        // Open opens it.
        clickItem("row-Keys.html");
        clickItem("openButton");
        QTRY_COMPARE(focused(), "editorText");
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));

        // Onto a folder's button above the files, and onto a folder in the tree.
        QTRY_VERIFY(find("row-Drag me.html"));
        QTest::qWait(300);
        drag("row-Drag me.html", centreOf("folder-Inner"));
        QTRY_VERIFY(QFile::exists(m_root + "/Desk/Inner/Drag me.html"));

        writeFile("Desk/To the tree.html", "c");
        QTRY_VERIFY(find("row-To the tree.html"));
        QTest::qWait(300);
        QQuickItem *tree = qobject_cast<QQuickItem *>(find("folderTree"));
        QQuickItem *node = findText(tree, "Pictures");
        QVERIFY(node);
        drag("row-To the tree.html",
             node->mapToScene(QPointF(node->width() / 2, node->height() / 2)).toPoint());
        QTRY_VERIFY(QFile::exists(m_root + "/Pictures/To the tree.html"));
    }

    // Several are chosen with the circles, Select several, Shift or Ctrl+A, and removed
    // together. The list stays where it was scrolled.
    void severalAreChosenAndTheListStaysWhereItIs()
    {
        QVERIFY(QDir(m_root).mkpath("Many/Sub"));
        for (int i = 10; i < 60; ++i)
            writeFile(QStringLiteral("Many/File %1.txt").arg(i), "x");
        QObject *view = find("files");
        QObject *fileList = find("fileList");
        const auto marked = [view] { return view->property("marked").toStringList().size(); };
        const auto offset = [fileList] {
            return fileList->property("contentY").toReal() - fileList->property("originY").toReal();
        };
        const auto current = [fileList] {
            QObject *item = fileList->property("currentItem").value<QObject *>();
            return item ? item->objectName() : QString();
        };
        const auto remove = [this] {
            clickItem("deleteButton");
            QTRY_COMPARE(focused(), "keepFilesButton");
            press(Qt::Key_Tab);
            press(Qt::Key_Return);
        };
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root + "/Many")));
        QTRY_COMPARE(fileList->property("count").toInt(), 50);
        QTRY_VERIFY(find("folder-Sub"));
        QTest::qWait(300);

        // Far down, one is removed: the same place, and on the next file.
        fileList->setProperty("keptAtTop", false);
        fileList->setProperty("contentY", fileList->property("originY").toReal() + 1000);
        QTest::qWait(300);
        const qreal before = offset();
        QVERIFY(before > 900);
        clickItem("row-File 32.txt");
        remove();
        QTRY_COMPARE(fileList->property("count").toInt(), 49);
        QTest::qWait(300);
        QCOMPARE(offset(), before);
        QCOMPARE(current(), "row-File 33.txt");
        QCOMPARE(focused(), "row-File 33.txt");

        // Another program adds a file: nothing moves.
        writeFile("Many/File 99.txt", "x");
        QTRY_COMPARE(fileList->property("count").toInt(), 50);
        QTest::qWait(300);
        QCOMPARE(offset(), before);
        QCOMPARE(current(), "row-File 33.txt");

        // The circles, and then any part of the row.
        QTest::mouseClick(m_window, Qt::LeftButton, {}, centreOf("check-File 30.txt"));
        QTest::qWait(200);
        QCOMPARE(marked(), 1);
        clickItem("row-File 31.txt");
        QCOMPARE(marked(), 2);
        screenshot("several-chosen");
        remove();
        QTRY_COMPARE(fileList->property("count").toInt(), 48);
        QTest::qWait(300);
        QCOMPARE(offset(), before);
        QCOMPARE(marked(), 0);
        QVERIFY(QFile::exists(m_root + "/.trash/File 30.txt"));
        QVERIFY(QFile::exists(m_root + "/.trash/File 31.txt"));

        // Shift and a click, and Shift and the arrows.
        clickItem("row-File 33.txt");
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::ShiftModifier, centreOf("row-File 36.txt"));
        QTest::qWait(200);
        QCOMPARE(marked(), 4);
        press(Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(marked(), 5);
        press(Qt::Key_Escape);
        QCOMPARE(marked(), 0);

        // With only Enter and the arrows, as with a gamepad.
        QVERIFY(QMetaObject::invokeMethod(find("selectButton"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QVERIFY(view->property("selecting").toBool());
        QVERIFY2(focused().startsWith("row-"), qPrintable(focused()));
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QCOMPARE(marked(), 2);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "moveButton");

        // All of them, with the folder; and none.
        clickItem("markAllButton");
        QCOMPARE(marked(), 49);
        clickItem("markAllButton");
        QCOMPARE(marked(), 0);
        QVERIFY(view->property("selecting").toBool());
        clickItem("selectButton");
        QVERIFY(!view->property("selecting").toBool());

        // At the very end the list follows its end, and the last is chosen.
        fileList->setProperty("contentY", fileList->property("originY").toReal()
                              + fileList->property("contentHeight").toReal()
                              - fileList->property("height").toReal());
        QTest::qWait(300);
        clickItem("row-File 99.txt");
        remove();
        QTRY_COMPARE(fileList->property("count").toInt(), 47);
        QTest::qWait(300);
        QCOMPARE(current(), "row-File 59.txt");
        QVERIFY(offset() > before);

        // The folder is marked with its circle, and moved with a file.
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root + "/Many")));
        QTest::qWait(300);
        QCOMPARE(offset(), 0);
        const QPoint corner = qobject_cast<QQuickItem *>(find("folder-Sub"))
                                      ->mapToScene(QPointF(20, 20)).toPoint();
        QTest::mouseClick(m_window, Qt::LeftButton, {}, corner);
        QTest::qWait(200);
        QCOMPARE(marked(), 1);
        screenshot("folder-chosen");
        clickItem("row-File 10.txt");
        QCOMPARE(marked(), 2);
        clickItem("moveButton");
        QTRY_VERIFY(visible("movePicker"));
        clickItem("target-Pictures");
        QTRY_VERIFY(QFile::exists(m_root + "/Pictures/File 10.txt"));
        QVERIFY(QDir(m_root + "/Pictures/Sub").exists());

        QVERIFY(QDir(m_root + "/Pictures/Sub").removeRecursively());
        QVERIFY(QFile::remove(m_root + "/Pictures/File 10.txt"));
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root)));
        QVERIFY(QDir(m_root + "/Many").removeRecursively());
        QVERIFY(QDir(m_root + "/.trash").removeRecursively());
    }

    void movingAndDeletingStayInsideAndOverwriteNothing()
    {
        QObject *view = find("files");
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root)));
        auto call = [&](const char *method, const QString &first, const QString &second = QString()) {
            QObject *model = view->property("folderModel").value<QObject *>();
            QString result;
            if (second.isNull())
                QMetaObject::invokeMethod(model, method, Q_RETURN_ARG(QString, result), Q_ARG(QString, first));
            else
                QMetaObject::invokeMethod(model, method, Q_RETURN_ARG(QString, result), Q_ARG(QString, first),
                                          Q_ARG(QString, second));
            return result;
        };
        writeFile("twin.txt", "top");
        writeFile("Projects/twin.txt", "below");
        QVERIFY(!call("move", m_root + "/twin.txt", m_root + "/Projects").isEmpty());
        QCOMPARE(readFile("Projects/twin.txt"), "below");
        QVERIFY(!call("move", m_root + "/twin.txt", m_outside).isEmpty());
        QVERIFY(!call("move", m_root + "/Documents", m_root + "/Documents/Invoices").isEmpty());
        QVERIFY(!call("move", m_outside + "/secret.txt", m_root).isEmpty());
        QVERIFY(!call("rename", m_root + "/twin.txt", "../out").isEmpty());
        QVERIFY(!call("rename", m_root + "/twin.txt", ".hidden").isEmpty());
        for (const QString &path : {m_root, m_outside + "/secret.txt", m_root + "/way-out", m_root + "/.trash"})
            QVERIFY2(!call("trash", path).isEmpty(), qPrintable(path));
        QVERIFY(QFile::exists(m_outside + "/secret.txt"));
        QVERIFY(QFile::exists(m_root + "/twin.txt"));
    }

    // --- Breadcrumb and drives ---

    void theBreadcrumbLeadsBack()
    {
        QObject *view = find("files");
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root + "/Desk/Inner")));
        QTRY_VERIFY(find("crumb-Inner"));
        QTest::qWait(300); // The steps are placed a moment later.
        clickItem("crumb-Desk");
        QCOMPARE(view->property("currentPath").toString(), m_root + "/Desk");
        QVERIFY(QMetaObject::invokeMethod(find("breadcrumb"), "forceActiveFocus"));
        press(Qt::Key_Left);
        press(Qt::Key_Return);
        QCOMPARE(view->property("currentPath").toString(), m_root);
    }

    // Folders whose names say what is in them get a picture, in any of the languages
    // of "New" and Swedish; they are large buttons above the files, or rows among them.
    void foldersHavePicturesByTheirNames()
    {
        const QString kinds = m_root + "/Kinds";
        const QStringList names{"Semesterbilder 2024", "Bilar", "Juli 2026", "Julbilder", "Party",
                                "Smart", QString::fromUtf8("我的照片"), QString::fromUtf8("Música"),
                                QString::fromUtf8("الصور"), "Things to do"};
        for (const QString &name : names)
            QVERIFY(QDir().mkpath(kinds + "/" + name));
        writeFile("Kinds/Small.txt", "s");
        writeFile("Kinds/Large.txt", QByteArray(4000, 'l'));
        QObject *view = find("files");
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, kinds)));
        QTRY_VERIFY(find("folder-Bilar"));
        QTest::qWait(300);
        const QList<QPair<QString, QString>> expected{
                {"Semesterbilder 2024", "travel"}, {"Bilar", "cars"}, {"Juli 2026", ""},
                {"Julbilder", "christmas"}, {"Party", "birthday"}, {"Smart", ""},
                {QString::fromUtf8("我的照片"), "pictures"}, {QString::fromUtf8("Música"), "music"},
                {QString::fromUtf8("الصور"), "pictures"}, {"Things to do", "tasks"}};
        for (const auto &[name, emblem] : expected)
            QVERIFY2(find("folder-" + name)->property("emblem").toString() == emblem, qPrintable(name));
        // Shown from the top, with the first row of folders, although they came in after
        // the files.
        QObject *fileList = find("fileList");
        const auto atTop = [fileList] {
            return fileList->property("contentY").toReal() <= fileList->property("originY").toReal() + 0.5;
        };
        QTRY_VERIFY(atTop());
        settle(300);
        screenshot("folder-pictures");

        // From the first file Up goes to the folders, and Down from their last row back.
        QVERIFY(QMetaObject::invokeMethod(find("fileList"), "forceActiveFocus"));
        QTRY_VERIFY(focused().startsWith("row-"));
        press(Qt::Key_Up);
        QVERIFY2(focused().startsWith("folder-"), qPrintable(focused()));
        for (int i = 0; i < 10 && focused().startsWith("folder-"); ++i)
            press(Qt::Key_Down);
        QVERIFY2(focused().startsWith("row-"), qPrintable(focused()));
        press(Qt::Key_Up);
        press(Qt::Key_Return); // Opens the folder.
        QTRY_VERIFY(view->property("currentPath").toString().startsWith(kinds + "/"));
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, kinds)));
        QTRY_VERIFY(find("folder-Bilar"));
        QTRY_VERIFY(atTop());

        // As rows, with the files.
        clickItem("rowsButton");
        QTRY_VERIFY(find("row-Bilar"));
        QVERIFY(!find("folder-Bilar"));
        QVERIFY(!singleton("Prefs")->property("folderTiles").toBool());
        clickItem("tilesButton");
        QTRY_VERIFY(find("folder-Bilar"));

        // The largest first.
        clickItem("orderButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "orderMenu"));
        clickItem("menu-largest");
        QCOMPARE(singleton("Prefs")->property("fileOrder").toString(), "largest");
        QTRY_COMPARE(find("fileList")->property("currentItem").value<QObject *>()->objectName(),
                     "row-Large.txt");
        QCOMPARE(text("orderButton").left(7), "Largest");
        singleton("Prefs")->setProperty("fileOrder", "name");
        QTRY_COMPARE(find("fileList")->property("currentItem").value<QObject *>()->objectName(),
                     "row-Large.txt"); // Name: Large before Small.
        QTRY_VERIFY(find("row-Small.txt"));
    }

    // The search is under the gear, as in Inks, and with Ctrl+F. It takes the place of
    // the drives and the folders, and shows what it found where it is.
    void diggySearchesTheNamesOnTheComputer()
    {
        QObject *view = find("files");
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        QCOMPARE(focused(), "menu-search");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "diggySearchInput");
        QVERIFY(!visible("folderTree"));
        QVERIFY(visible("diggySearchNote"));
        type("julbild");
        QTRY_VERIFY(find("found-Julbilder"));
        settle(300);
        screenshot("diggy-search");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "found-Julbilder");
        press(Qt::Key_Return);
        QTRY_COMPARE(view->property("currentPath").toString(), m_root + "/Kinds/Julbilder");
        // A file is chosen in its folder.
        QVERIFY(QMetaObject::invokeMethod(find("diggySearchInput"), "selectAll"));
        QVERIFY(QMetaObject::invokeMethod(find("diggySearchInput"), "forceActiveFocus"));
        type("large");
        QTRY_VERIFY(find("found-Large.txt"));
        clickItem("found-Large.txt");
        QTRY_COMPARE(view->property("selected").toString(), m_root + "/Kinds/Large.txt");
        QCOMPARE(view->property("currentPath").toString(), m_root + "/Kinds");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("diggySearchInput"));
        QCOMPARE(focused(), "folderTree");
        QVERIFY(visible("folderTree"));
        press(Qt::Key_F, Qt::ControlModifier);
        QTRY_COMPARE(focused(), "diggySearchInput");
        clickItem("diggySearchClose");
        QTRY_VERIFY(visible("folderTree"));
    }

    // On Deck to the left shows the files to work with; a picture is shown large.
    void diggyShowsWhatIsOnDeckAndPicturesLarge()
    {
        QObject *view = find("files");
        const QString shots = m_root + "/Kinds/Shots";
        QVERIFY(QDir().mkpath(shots));
        for (const char *name : {"a.png", "b.png", "c.png"}) {
            QImage picture(80, 60, QImage::Format_RGB32);
            picture.fill(Qt::darkCyan);
            QVERIFY(picture.save(shots + "/" + name));
        }
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, shots)));
        QTRY_VERIFY(find("row-a.png"));
        QTest::qWait(300);
        clickItem("row-b.png");
        QTRY_VERIFY(visible("enlargeButton"));
        clickItem("enlargeButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "pictureWindow"));
        QCOMPARE(focused(), "pictureClose");
        QTRY_COMPARE(find("enlargedPicture")->property("status").toInt(), 1); // Ready.
        settle(300);
        screenshot("picture-window");
        press(Qt::Key_Right);
        QCOMPARE(view->property("selected").toString(), shots + "/c.png");
        QVERIFY(!find("pictureNext")->property("enabled").toBool());
        press(Qt::Key_Left);
        press(Qt::Key_Left);
        QCOMPARE(view->property("selected").toString(), shots + "/a.png");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "pictureWindow"));
        QCOMPARE(focused(), "enlargeButton");
        QCOMPARE(opened(), "Files and folders");

        // On deck, from the button above the files.
        clickItem("deckButton");
        QTRY_VERIFY(visible("place-ondeck-count"));
        clickItem("place-ondeck");
        QTRY_VERIFY(visible("deckList"));
        QVERIFY(!visible("fileList"));
        QTRY_VERIFY(find("decked-a.png"));
        settle(300);
        screenshot("diggy-on-deck");
        QVERIFY(QMetaObject::invokeMethod(find("deckList"), "forceActiveFocus"));
        press(Qt::Key_Return); // To the picture, chosen in its folder.
        QTRY_COMPARE(view->property("selected").toString(), shots + "/a.png");
        QVERIFY(visible("fileList"));
        clickItem("place-ondeck");
        QTRY_VERIFY(find("decked-a.png"));
        clickItem("deckOff");
        QTRY_VERIFY(!find("decked-a.png"));
        QVERIFY(!visible("place-ondeck-count"));
        clickItem("place-harddrive");
        QTRY_COMPARE(view->property("currentPath").toString(), m_root);
        QVERIFY(QMetaObject::invokeMethod(find("folderTree"), "forceActiveFocus"));
    }

    void cloudDrivesAreAddedAndShown()
    {
        QVERIFY(!find("place-onedrive"));
        QVERIFY(!find("addDrive"));
        // The gear in the corner adds them, in the app.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        QCOMPARE(focused(), "menu-search");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "menu-add");
        press(Qt::Key_Return);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "addAccount-onedrive");
        QVERIFY(visibleItem(m_window->contentItem(), "accountsNote"));
        screenshot("add-drive");
        press(Qt::Key_Return);
        QVERIFY(settingsContain("onedrive=true"));
        QCOMPARE(text("noticeCardTitle"), "OneDrive");
        QCOMPARE(text("noticeCardText"), "Added to Files and folders.");
        QVERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(opened(), "Files and folders");
        QObject *view = find("files");
        // Shown at once.
        QCOMPARE(view->property("drive").toString(), "onedrive");
        clickItem("place-harddrive");
        QCOMPARE(view->property("drive").toString(), "");

        QTRY_VERIFY(find("place-onedrive"));
        QTest::qWait(200);
        // The drives with the keyboard: to the left, below Create.
        QVERIFY(QMetaObject::invokeMethod(visibleItem(m_window->contentItem(), "cornerSettings"),
                                          "forceActiveFocus"));
        QCOMPARE(focused(), "cornerSettings");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "switchButton");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "homeButton");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "switchButton");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "cornerSettings");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "createButton");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "place-harddrive");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "place-onedrive");
        press(Qt::Key_Return);
        QCOMPARE(view->property("drive").toString(), "onedrive");
        QVERIFY(!find("createButton")->property("enabled").toBool()); // Not signed in yet.
        press(Qt::Key_Up);
        QCOMPARE(focused(), "place-harddrive");
        press(Qt::Key_Up); // Create cannot be pressed here.
        QCOMPARE(focused(), "place-harddrive");
        press(Qt::Key_Down);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "field-client"); // Signing in, not the hidden tree.
        // The web page is there for who would rather have it.
        clickItem("useWeb");
        QVERIFY(settingsContain("onedriveWeb=true"));
        clickItem("ownView");
        QVERIFY(settingsContain("onedriveWeb=false"));
        clickItem("place-harddrive");
        clickItem("place-onedrive");
        QCOMPARE(view->property("drive").toString(), "onedrive");
        QVERIFY(!visible("fileList"));
        QVERIFY(!find("createButton")->property("enabled").toBool());
        screenshot("drive");
        clickItem("place-harddrive");
        QCOMPARE(view->property("drive").toString(), "");
        QVERIFY(visible("fileList"));
        closeWithEscape();

        // Taken away under the gear too, and no longer in Settings.
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "menu-manage");
        press(Qt::Key_Return);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "accountAction-onedrive");
        screenshot("manage-drives");
        press(Qt::Key_Return);
        QVERIFY(settingsContain("onedrive=false"));
        QCOMPARE(text("noticeCardText"), "Removed from Files and folders.");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsEmpty"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "cornerSettings");
        QTRY_VERIFY(!find("place-onedrive"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-About");
        QVERIFY(!find("toggle-onedrive"));
        closeWithEscape();
    }

    // --- Cells ---

    void cellsCalculatesAndSaves()
    {
        clickApp("app-Cells");
        QTest::qWait(300);
        QVERIFY(visible("fan-new"));
        screenshot("fan-cells");
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "cellGrid");
        QCOMPARE(opened(), "Cells");

        for (const char *entry : {"12", "3,5", "=A1+A2", "=SUM(A1:A3)*2", "apples"}) {
            type(entry);
            press(Qt::Key_Return);
        }
        QCOMPARE(shown(2, 0), "15.5");
        QCOMPARE(shown(3, 0), "62");
        QTRY_COMPARE_WITH_TIMEOUT(savedCell("Untitled spreadsheet.xlsx", 4, 0), "apples", 3000);
        QCOMPARE(savedCell("Untitled spreadsheet.xlsx", 1, 0), "3.5");
        QCOMPARE(savedCell("Untitled spreadsheet.xlsx", 3, 0), "=SUM(A1:A3)*2");

        press(Qt::Key_Z, Qt::ControlModifier); // Undo the last cell.
        QCOMPARE(shown(4, 0), "");
        press(Qt::Key_Up);                     // From A6, below the last entry,
        press(Qt::Key_Up);                     // to A4.
        press(Qt::Key_Return);                 // Typing in what is there,
        type("+1");
        press(Qt::Key_Escape);                 // and taking it back.
        QCOMPARE(shown(3, 0), "62");
        QCOMPARE(opened(), "Cells");
        press(Qt::Key_Right);
        type("7");
        press(Qt::Key_Tab);
        QCOMPARE(shown(3, 1), "7");
        settle(200);
        screenshot("cells");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QCOMPARE(savedCell("Untitled spreadsheet.xlsx", 3, 1), "7");

        clickApp("app-Cells"); // It is now among the recent ones.
        QTest::qWait(300);
        clickApp("fan-0");
        QTRY_COMPARE(focused(), "cellGrid");
        QCOMPARE(shown(3, 0), "62");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void formulasTellWhatIsWrong()
    {
        QScopedPointer<QObject> sheet(newSpreadsheet());
        QVERIFY(sheet);
        const QList<std::pair<QString, QString>> formulas{
            {"=2+3*4", "14"}, {"=(2+3)*4", "20"}, {"=-3+1", "-2"}, {"=1/0", "#DIV/0"},
            {"=A1", "#CYCLE"}, {"=2+", "#ERROR"}, {"=HELLO(1)", "#NAME"}, {"=B2+1", "1"},
            {"=MAX(1;7;3)", "7"}, {"=AVERAGE(2,4)", "3"}, {"=COUNT(C1:C9)", "0"},
            {"=SUM(A2:ZZ99999)", "0"}, {"=\"a\"&\"b\"&1", "ab1"}, {"=2>1", "TRUE"},
            {"=IF(1>2,\"yes\",\"no\")", "no"}, {"=IF(B9=0,0,1/B9)", "0"},
            {"=IFERROR(1/0,\"none\")", "none"}, {"=AND(1,2>1)", "TRUE"}, {"=OR(0,FALSE)", "FALSE"},
            {"=ROUND(2.567,2)", "2.57"}, {"=LEFT(\"Albatross\",3)", "Alb"}, {"=RIGHT(\"Albatross\",4)", "ross"},
            {"=LEN(\"bird\")", "4"}, {"=TRIM(\"  a   b \")", "a b"}, {"=CONCAT(\"a\",2)", "a2"},
            {"=COUNTA(\"x\",1)", "2"}, {"=\"x\"+1", "#VALUE"}};
        for (const auto &[formula, result] : formulas) {
            call(sheet.data(), 0, 0, formula);
            QVERIFY2(shownIn(sheet.data(), 0, 0) == result,
                     qPrintable(formula + " gave " + shownIn(sheet.data(), 0, 0)));
        }
        call(sheet.data(), 0, 0, "=B1");
        call(sheet.data(), 0, 1, "=A1");
        QCOMPARE(shownIn(sheet.data(), 0, 1), "#CYCLE");
    }

    // SUMIF, COUNTIF and VLOOKUP look things up in a small table.
    void formulasLookThingsUp()
    {
        QScopedPointer<QObject> sheet(newSpreadsheet());
        const QList<std::pair<QString, QString>> rows{{"apple", "3"}, {"pear", "5"}, {"apricot", "7"}};
        for (int row = 0; row < rows.size(); ++row) {
            call(sheet.data(), row, 0, rows[row].first);
            call(sheet.data(), row, 1, rows[row].second);
        }
        const QList<std::pair<QString, QString>> formulas{
            {"=SUMIF(B1:B3,\">3\")", "12"}, {"=SUMIF(A1:A3,\"ap*\",B1:B3)", "10"},
            {"=COUNTIF(A1:A3,\"pear\")", "1"}, {"=COUNTIF(B1:B3,\"<>5\")", "2"},
            {"=VLOOKUP(\"PEAR\",A1:B3,2,FALSE)", "5"}, {"=VLOOKUP(\"plum\",A1:B3,2,FALSE)", "#N/A"},
            {"=VLOOKUP(\"pear\",A1:B3,3,FALSE)", "#REF"}, {"=MAX(B1:B3)-MIN(B1:B3)", "4"},
            {"=CONCAT(A1:B1)", "apple3"}};
        for (const auto &[formula, result] : formulas) {
            call(sheet.data(), 0, 3, formula);
            QVERIFY2(shownIn(sheet.data(), 0, 3) == result,
                     qPrintable(formula + " gave " + shownIn(sheet.data(), 0, 3)));
        }
    }

    // The fx button, used by tapping and then with the keyboard only.
    void functionsAreChosenAndCellsMarked()
    {
        clickApp("app-Cells");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "cellGrid");
        for (const char *entry : {"4", "5", "6"}) {
            type(entry);
            press(Qt::Key_Return);
        }

        // A function of cells goes straight to marking them. Just below numbers,
        // they are marked already, and OK puts the function in.
        clickItem("functionsButton");
        QVERIFY(visible("functionWindow"));
        QCOMPARE(focused(), "fn-SUM");
        screenshot("functions");
        press(Qt::Key_Return);
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        QCOMPARE(find("pickDone")->property("text").toString(), "OK");
        QCOMPARE(focused(), "cellGrid");
        press(Qt::Key_Return);
        QCOMPARE(shown(3, 0), "15");
        QCOMPARE(focused(), "cellGrid");

        // Elsewhere the cells are marked by dragging, or by tapping the first and the last.
        clickItem("cell-C1");
        clickItem("functionsButton");
        clickItem("fn-AVERAGE");
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(text("pickedRange"), "Drag over the cells, then press OK");
        QVERIFY(!find("pickDone")->property("enabled").toBool());
        clickItem("cell-A1");
        clickItem("cell-A3");
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        screenshot("picking");
        clickItem("pickDone");
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(shown(0, 2), "5");

        // Dragged over with the mouse.
        clickItem("cell-F1");
        clickItem("functionsButton");
        clickItem("fn-MIN");
        dragBetween(centreOf("cell-A1"), centreOf("cell-A3"));
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        clickItem("pickDone");
        QCOMPARE(shown(0, 5), "4");

        clickItem("cell-D1");
        clickItem("functionsButton");
        clickItem("fn-IF");
        clickItem("pick-testLeft");
        clickItem("cell-A1");
        clickItem("pickDone");
        clickItem("choose-testOp->");
        clickItem("field-testRight");
        type("3");
        clickItem("field-then");
        type("big");
        clickItem("field-otherwise");
        type("small");
        QCOMPARE(text("formulaPreview"), "=IF(A1>3,\"big\",\"small\")");
        screenshot("function-if");
        clickItem("fnInsert");
        QCOMPARE(shown(0, 3), "big");

        // Keyboard only: Shift+F3, and Enter to mark the first and the last.
        clickItem("cell-E1");
        press(Qt::Key_F3, Qt::ShiftModifier);
        QCOMPARE(focused(), "fn-SUM");
        press(Qt::Key_Right);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "fn-MAX");
        press(Qt::Key_Return);
        QVERIFY(!visible("functionWindow"));
        press(Qt::Key_Escape); // Gives up the marking, not the spreadsheet.
        QVERIFY(visible("functionWindow"));
        QCOMPARE(opened(), "Cells");
        // The window has the function's field, and Select… to mark again.
        clickItem("pick-cells");
        for (int i = 0; i < 4; ++i)
            press(Qt::Key_Left);
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        press(Qt::Key_Return);
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(shown(0, 4), "6");

        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Files from other programs keep their separator, and what cannot be read
    // or shown in full is left alone.
    void otherPeoplesCsvIsNotSpoiled()
    {
        const QByteArray original = "\xEF\xBB\xBFname;price\r\n\"Nuts; salted\";12,50\r\n";
        writeFile("shop.csv", original);
        writeFile("latin.csv", "caf\xE9;1\n");
        writeFile("wide.csv", QByteArray(300, ',') + "x\n");
        QScopedPointer<QObject> sheet(newSpreadsheet());
        auto load = [&](const QString &path) {
            QString error;
            QMetaObject::invokeMethod(sheet.data(), "load", Q_RETURN_ARG(QString, error), Q_ARG(QString, path));
            return error;
        };
        QVERIFY(!load(m_root + "/latin.csv").isEmpty());
        QVERIFY(!load(m_root + "/wide.csv").isEmpty());
        QVERIFY(!load(m_outside + "/secret.txt").isEmpty());
        QCOMPARE(load(m_root + "/shop.csv"), "");
        QCOMPARE(shownIn(sheet.data(), 1, 0), "Nuts; salted");
        call(sheet.data(), 2, 1, "=B2*2");
        QCOMPARE(shownIn(sheet.data(), 2, 1), "25");
        QString error;
        QVERIFY(QMetaObject::invokeMethod(sheet.data(), "save", Q_RETURN_ARG(QString, error),
                                          Q_ARG(QString, "shop")));
        QCOMPARE(error, "");
        QFile file(m_root + "/shop.csv");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), original + ";=B2*2\r\n");
    }

    void cellsFormatTextAndKeepIt()
    {
        newSheetFromHome();
        // The files underneath cannot be reached through the spreadsheet.
        QVERIFY(!find("fileList")->property("enabled").toBool());
        type("Price");
        press(Qt::Key_Return);
        clickItem("cell-A1");
        clickItem("cellBold");
        clickItem("cellCenter");
        press(Qt::Key_I, Qt::ControlModifier);
        QVERIFY(cellHas("cell-A1", "bold").toBool());
        QVERIFY(cellHas("cell-A1", "italic").toBool());
        QCOMPARE(cellHas("cell-A1", "alignment").toInt(), int(Qt::AlignHCenter));

        QVERIFY(QMetaObject::invokeMethod(find("cellSize"), "forceActiveFocus"));
        press(Qt::Key_Down); // Opens the list,
        press(Qt::Key_Down); // goes from 12 to 14,
        press(Qt::Key_Return);
        QCOMPARE(cellHas("cell-A1", "pointSize").toInt(), 14);
        QCOMPARE(focused(), "cellGrid");
        press(Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(cellHas("cell-A1", "pointSize").toInt(), 12);
        press(Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(cellHas("cell-A1", "pointSize").toInt(), 14);

        // The letters and the cell get a colour from a grid, also with the keys; the
        // button says what it is for when the keys are on it.
        QVERIFY(QMetaObject::invokeMethod(find("cellTextColor"), "forceActiveFocus"));
        QVERIFY(visible("cellTextColorTip"));
        press(Qt::Key_Return);
        QVERIFY(visible("cellTextColorList"));
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        QCOMPARE(cellHas("cell-A1", "textColor").toString(), "#c23b3b");
        QCOMPARE(focused(), "cellGrid");
        clickItem("cellFill");
        clickItem("cellFill-Yellow");
        QCOMPARE(cellHas("cell-A1", "fillColor").toString(), "#fff1b8");
        QCOMPARE(cellHas("cell-B1", "fillColor").toString(), "");

        setName("Format");
        screenshot("cells-format");
        closeWithEscape();
        QCOMPARE(opened(), "");

        clickApp("app-Cells");
        QTest::qWait(300);
        clickApp("fan-0");
        QTRY_COMPARE(focused(), "cellGrid");
        QCOMPARE(text("documentName"), "Format");
        QVERIFY(cellHas("cell-A1", "bold").toBool());
        QVERIFY(cellHas("cell-A1", "italic").toBool());
        QVERIFY(!cellHas("cell-A1", "underline").toBool());
        QCOMPARE(cellHas("cell-A1", "alignment").toInt(), int(Qt::AlignHCenter));
        QCOMPARE(cellHas("cell-A1", "pointSize").toInt(), 14);
        QCOMPARE(cellHas("cell-A1", "textColor").toString(), "#c23b3b");
        QCOMPARE(cellHas("cell-A1", "fillColor").toString(), "#fff1b8");
    }

    // CSV cannot keep formatting, so that is asked about first.
    void cellsChangeBetweenXlsxAndCsv()
    {
        // The warning is in the window, before anything is saved.
        clickItem("renameDocument");
        QVERIFY(visible("renameSheet"));
        QVERIFY(!visible("renameWarning"));
        chooseKind(Qt::Key_Down);
        QVERIFY(visible("renameWarning"));
        QVERIFY(text("renameWarning").contains("formatting"));
        screenshot("csv-warning");
        QVERIFY(QFile::exists(m_root + "/Format.xlsx"));
        press(Qt::Key_Escape);
        QVERIFY(!visible("renameSheet"));
        QVERIFY(QFile::exists(m_root + "/Format.xlsx"));
        QVERIFY(!QFile::exists(m_root + "/Format.csv"));

        clickItem("renameDocument");
        chooseKind(Qt::Key_Down);
        clickItem("renameOk");
        QVERIFY(!visible("renameSheet"));
        QVERIFY(QFile::exists(m_root + "/Format.csv"));
        QVERIFY(!QFile::exists(m_root + "/Format.xlsx"));
        QVERIFY(QFile::exists(m_root + "/.trash/Format.xlsx")); // Not lost.
        QCOMPARE(readFile("Format.csv"), "Price\n");
        QFile csv(m_root + "/Format.csv");
        QVERIFY(csv.open(QIODevice::ReadOnly));
        QVERIFY(csv.readAll().startsWith("\xEF\xBB\xBF")); // So that Excel reads å.
        QVERIFY(!cellHas("cell-A1", "bold").toBool());
        QVERIFY(!find("cellBold")->property("enabled").toBool());
        QVERIFY(text("cellHint").startsWith("CSV"));

        clickItem("renameDocument");
        QCOMPARE(find("renameKind")->property("value").toString(), "CSV");
        chooseKind(Qt::Key_Up);
        QVERIFY(!visible("renameWarning"));
        clickItem("renameOk");
        QVERIFY(QFile::exists(m_root + "/Format.xlsx"));
        QVERIFY(!QFile::exists(m_root + "/Format.csv"));
        QVERIFY(find("cellBold")->property("enabled").toBool());
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // A document can be kept as plain text. That removes what only DOCX can hold,
    // and the buttons for it, but On Deck still finds it.
    void inksChangesBetweenDocxAndTxt()
    {
        QObject *deck = singleton("Deck");
        const QVariant keptItems = deck->property("items");

        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        type("plain words");
        // Other tests have left documents behind, so this one may be numbered.
        const QString docx = doc()->property("path").toString();
        const QString base = QFileInfo(docx).completeBaseName();
        const QString txt = m_root + '/' + base + ".txt";
        QTRY_VERIFY_WITH_TIMEOUT(savedText(base + ".docx").contains("plain words"), 3000);
        QCOMPARE(doc()->property("kind").toString(), "docx");
        QVERIFY(visible("addTable"));
        QVERIFY(visible("addPicture"));
        QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, QVariant(QVariantList{
                QVariantMap{{"id", "f"}, {"kind", "file"}, {"title", base}, {"path", docx}}}))));

        clickItem("renameDocument");
        QCOMPARE(find("renameKind")->property("value").toString(), "DOCX");
        QVERIFY(!visible("renameWarning"));
        chooseKind(Qt::Key_Down);
        QCOMPARE(find("renameKind")->property("value").toString(), "TXT");
        QVERIFY(visible("renameWarning")); // Before Save.
        QVERIFY(text("renameWarning").contains("formatting"));
        screenshot("txt-warning");
        QVERIFY(QFile::exists(docx));
        clickItem("renameOk");
        QVERIFY(!visible("renameSheet"));

        QVERIFY(!QFile::exists(docx));
        QCOMPARE(readFile(base + ".txt"), "plain words");
        QVERIFY(QFile::exists(m_root + "/.trash/" + base + ".docx"));
        QCOMPARE(doc()->property("kind").toString(), "txt");
        QVERIFY(!visible("addTable"));
        QVERIFY(!visible("addPicture"));
        QVERIFY(!visible("styleChoice"));
        QVERIFY(visible("addToDeck"));
        QVERIFY(!visible("contents")); // No titles in plain text.
        QVERIFY(!visible("page-1")); // And no pages.
        QVERIFY(!text("documentInfo").contains("page"));
        screenshot("txt-document");
        QCOMPARE(deck->property("items").toList().first().toMap().value("path").toString(), txt);

        // More text is written as plain text.
        type(" more");
        QTRY_VERIFY_WITH_TIMEOUT(readFile(base + ".txt") == "plain words more", 3000);
        closeWithEscape();
        QCOMPARE(opened(), "");

        // It opens again in Inks, and can go back to DOCX.
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-0");
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(text("documentName"), base);
        QCOMPARE(doc()->property("kind").toString(), "txt");
        clickItem("renameDocument");
        chooseKind(Qt::Key_Up);
        QVERIFY(!visible("renameWarning"));
        clickItem("renameOk");
        QVERIFY(QFile::exists(docx));
        QVERIFY(!QFile::exists(txt));
        QVERIFY(visible("addTable"));
        QVERIFY(visible("contents"));
        QTRY_VERIFY_WITH_TIMEOUT(savedText(base + ".docx").contains("plain words more"), 3000);
        closeWithEscape();
        QCOMPARE(opened(), "");

        QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, keptItems)));
        QFile::remove(docx);
        QFile::remove(m_root + "/.trash/" + base + ".docx");
    }

    void theFunctionWindowClosesAtOnce()
    {
        newSheetFromHome();
        clickItem("functionsButton");
        QVERIFY(visible("functionClose"));
        screenshot("function-close");
        clickItem("functionClose");
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(focused(), "cellGrid");

        // Tab stays in the window.
        clickItem("functionsButton");
        for (int i = 0; i < 30; ++i) {
            press(Qt::Key_Tab);
            QVERIFY(focused() != "cellGrid" && focused() != "cellsHomeButton");
        }
        press(Qt::Key_Escape);
        QVERIFY(!visible("functionWindow"));

        // Also from a field, and holding Esc closes no more than the window.
        clickItem("functionsButton");
        clickItem("fn-ROUND");
        clickItem("field-value");
        QTest::keyPress(m_window, Qt::Key_Escape);
        QVERIFY(!visible("functionWindow"));
        QTest::qWait(1600);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QCOMPARE(opened(), "Cells");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void docxKeepsWhatInksCanMake()
    {
        QTextDocument made;
        made.setDefaultFont(QFont("Arial", 14));
        QImage image(40, 20, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(m_root + "/Pictures/red.png"));
        QFile picture(m_root + "/Pictures/red.png");
        QVERIFY(picture.open(QIODevice::ReadOnly));
        const QString data = "data:image/png;base64," + picture.readAll().toBase64();
        made.setHtml("<p align=\"center\"><b>Bold</b> <i>italic</i> <u>under</u> "
                     "<span style=\"font-family:'Courier New'; font-size:24pt\">big å</span></p>"
                     "<ul><li>one</li><li>two</li></ul><ol><li>first</li></ol>"
                     "<p><a href=\"https://example.com\">site</a></p>"
                     "<p><img src=\"" + data + "\" /></p><p align=\"right\">end</p>");

        const QByteArray bytes = Docx::write(made);
        QVERIFY(Docx::madeByAlbatross(bytes));
        QTextDocument read;
        read.setDefaultFont(made.defaultFont());
        QVERIFY(Docx::read(bytes, &read));
        QCOMPARE(read.toPlainText(), made.toPlainText());

        auto format = [&read](const QString &part) {
            QTextCursor cursor = read.find(part);
            cursor.setPosition(cursor.selectionStart() + 1);
            return cursor.charFormat();
        };
        QVERIFY(format("Bold").fontWeight() >= QFont::Bold);
        QVERIFY(format("italic").fontItalic());
        QVERIFY(format("under").fontUnderline());
        QCOMPARE(format("big").fontFamilies().toStringList().value(0), "Courier New");
        QCOMPARE(format("big").fontPointSize(), 24);
        QCOMPARE(format("site").anchorHref(), "https://example.com");
        QCOMPARE(read.find("Bold").blockFormat().alignment(), Qt::AlignHCenter);
        QCOMPARE(read.find("end").blockFormat().alignment(), Qt::AlignRight);
        QVERIFY(read.find("two").currentList());
        QCOMPARE(read.find("two").currentList(), read.find("one").currentList());
        QCOMPARE(read.find("one").currentList()->format().style(), QTextListFormat::ListDisc);
        QCOMPARE(read.find("first").currentList()->format().style(), QTextListFormat::ListDecimal);
        QVERIFY(read.toHtml().contains(data));
    }

    // A file from another program is read, but never written over.
    void otherPeoplesDocxIsNotSpoiled()
    {
        const QByteArray original = Zip::write({
            {"word/document.xml",
             "<w:document xmlns:w=\"w\" xmlns:r=\"r\"><w:body>"
             "<w:p><w:pPr><w:pStyle w:val=\"Title\"/></w:pPr><w:r><w:t>Heading</w:t></w:r></w:p>"
             "<w:tbl><w:tr><w:tc><w:p><w:r><w:t>in a table</w:t></w:r></w:p></w:tc></w:tr></w:tbl>"
             "<w:p><w:del><w:r><w:delText>removed</w:delText></w:r></w:del>"
             "<w:hyperlink r:id=\"bad\"><w:r><w:t>click</w:t></w:r></w:hyperlink>"
             "<w:r><w:drawing><blip r:embed=\"far\"/></w:drawing></w:r></w:p>"
             "</w:body></w:document>"},
            {"word/styles.xml",
             "<w:styles xmlns:w=\"w\"><w:style w:type=\"paragraph\" w:styleId=\"Title\">"
             "<w:rPr><w:b/><w:sz w:val=\"56\"/></w:rPr></w:style></w:styles>"},
            {"word/_rels/document.xml.rels",
             "<Relationships><Relationship Id=\"s\" Type=\"a/styles\" Target=\"styles.xml\"/>"
             "<Relationship Id=\"bad\" Type=\"a/hyperlink\" Target=\"file:///etc/passwd\" "
             "TargetMode=\"External\"/>"
             "<Relationship Id=\"far\" Type=\"a/image\" Target=\"http://example.invalid/a.png\" "
             "TargetMode=\"External\"/></Relationships>"}});
        writeFile("From Word.docx", original);
        writeFile("broken.docx", "PK\x03\x04 not really");

        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/From Word.docx"),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        const QString shownText = textDocument()->toPlainText();
        QVERIFY(shownText.contains("Heading") && shownText.contains("in a table"));
        QVERIFY(!shownText.contains("removed"));
        QVERIFY(isBold("Heading"));
        QCOMPARE(formatOf("Heading").fontPointSize(), 28);
        QVERIFY(formatOf("click").anchorHref().isEmpty());
        QVERIFY(!textDocument()->toHtml().contains("example.invalid"));
        QCOMPARE(text("documentName"), "From Word copy");
        QVERIFY(text("documentInfo").contains("copy"));
        QVERIFY(!QFile::exists(m_root + "/From Word copy.docx")); // Not before a change.

        type("new ");
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QVERIFY(savedText("From Word copy.docx").contains("new"));
        QFile file(m_root + "/From Word.docx");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), original);

        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/broken.docx"),
                                          Q_ARG(QVariant, false)));
        QTRY_VERIFY(text("saveStatus").contains("cannot open"));
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QCOMPARE(readFile("broken.docx"), "PK\x03\x04 not really");
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
    }

    // The ? at the far right of each app: help for the app, with About last.
    void helpIsAtTheRightOfEachApp()
    {
        clickApp("app-Files and folders");
        QTRY_COMPARE(opened(), "Files and folders");
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        QCOMPARE(focused(), "menu-tour");
        // Only what the app has: Getting started is in Squid and Emails.
        QVERIFY(!visibleItem(m_window->contentItem(), "menu-start"));
        screenshot("help-menu");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "menu-guide");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "menu-shortcuts");
        // Over the line.
        press(Qt::Key_Down);
        QCOMPARE(focused(), "menu-about");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("aboutSheet"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("aboutSheet"));
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Down);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        press(Qt::Key_Escape);
        QVERIFY(!visibleItem(m_window->contentItem(), "helpMenu"));
        QCOMPARE(focused(), "helpButton");
        // Down opens it as well, and Up from the first goes back to the ?.
        press(Qt::Key_Down);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        QCOMPARE(focused(), "menu-tour");
        press(Qt::Key_Up);
        QVERIFY(!visibleItem(m_window->contentItem(), "helpMenu"));
        QCOMPARE(focused(), "helpButton");
        // A press beside the list puts it away.
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("dropMenuBeside");
        QVERIFY(!visibleItem(m_window->contentItem(), "helpMenu"));
        backHome();

        for (const char *app : {"app-On Deck", "app-Squid", "app-Emails"}) {
            clickApp(app);
            QTRY_VERIFY2(visibleItem(m_window->contentItem(), "helpButton"), app);
            backHome();
        }

        // Squid and Emails have their About: Squid its picture, Emails the moving one.
        for (const char *app : {"Squid", "Emails"}) {
            clickApp((QByteArray("app-") + app).constData());
            QTRY_COMPARE(opened(), app);
            clickVisible("helpButton");
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
            auto *aboutRow = visibleItem(m_window->contentItem(), "menu-about");
            QVERIFY(aboutRow);
            QCOMPARE(aboutRow->property("later").toBool(), false);
            clickVisible("menu-about");
            QTRY_VERIFY(isShown("aboutSheet"));
            QCOMPARE(isShown("aboutBanner"), QString(app) == "Emails");
            QCOMPARE(isShown("aboutPicture"), QString(app) == "Squid");
            QVERIFY(shownText("aboutText").startsWith(QString("All your ")
                                                      + (QString(app) == "Squid" ? "chats" : "email")));
            settle(1600);
            screenshot((QByteArray("about-") + app).constData());
            press(Qt::Key_Escape);
            QTRY_VERIFY(!isShown("aboutSheet"));
            QCOMPARE(focused(), "helpButton");
            backHome();
        }

        // In Inks, right of the gear, and the last of the bar for the keyboard.
        writeFile("Help.txt", "Some words.");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Help.txt"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(QMetaObject::invokeMethod(find("documentGear"), "forceActiveFocus"));
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "documentGear");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "helpButton");
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
    }

    // Take a tour in On Deck: one thing lit at a time, with a card, and nothing changed.
    void onDeckHasATour()
    {
        clickApp("app-On Deck");
        QTRY_COMPARE(opened(), "On Deck");
        const auto deckFile = [this] {
            return singleton("Deck")->property("store").value<QObject *>()->property("items").toString();
        };
        const QString before = deckFile();
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        QCOMPARE(focused(), "menu-tour");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("deckTour"));
        QCOMPARE(focused(), "tourNext");
        QCOMPARE(shownText("tourCount"), "1 of 8");
        QCOMPARE(shownText("tourTitle"), "On Deck");
        QVERIFY(!isShown("tourHole")); // Nothing lit: the card in the middle.
        QVERIFY(!isShown("tourBack"));

        // Enter walks through it; each step lights its own thing.
        const QStringList titles{"On Deck", "New tasks and categories", "Your tasks",
                                 "Group by category", "Active and Complete", "From your other apps",
                                 "Starred and flagged email", "Help"};
        for (int i = 0; i < titles.size(); ++i) {
            QCOMPARE(shownText("tourTitle"), titles[i]);
            QCOMPARE(shownText("tourCount"), QString("%1 of 8").arg(i + 1));
            QCOMPARE(focused(), "tourNext");
            settle(300);
            screenshot(qPrintable(QString("tour-ondeck-%1").arg(i + 1)));
            if (i == 1) {
                // The hole is round "+ New", and the card is below it.
                auto *hole = visibleItem(m_window->contentItem(), "tourHole");
                QVERIFY(hole);
                const QPointF newAt = centreOf("deckNew");
                const QPointF cardAt = centreOf("tourCard");
                QVERIFY(cardAt.y() > newAt.y());
                // Pressing beside the card does nothing to the app.
                QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, newAt.toPoint());
                QVERIFY(!isShown("newSheet"));
                QCOMPARE(shownText("tourTitle"), titles[i]);
            }
            if (i == 2)
                QVERIFY(isShown("tourSample"));
            if (i < titles.size() - 1)
                press(Qt::Key_Return);
        }
        QCOMPARE(shownText("tourNext"), "Done");
        QVERIFY(!isShown("tourEnd"));

        // Back, with the keys and with a press.
        press(Qt::Key_Left);
        QCOMPARE(focused(), "tourBack");
        press(Qt::Key_Return);
        QCOMPARE(shownText("tourTitle"), titles[6]);
        QCOMPARE(focused(), "tourBack");
        clickVisible("tourBack");
        QCOMPARE(shownText("tourTitle"), titles[5]);
        clickVisible("tourNext");
        QCOMPARE(shownText("tourTitle"), titles[6]);

        // Esc ends it, back on the ?.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("deckTour"));
        QCOMPARE(focused(), "helpButton");
        QCOMPARE(opened(), "On Deck");

        // Again from the start; End tour, and Done at the end, end it too.
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-tour");
        QTRY_VERIFY(isShown("deckTour"));
        QCOMPARE(shownText("tourCount"), "1 of 8");
        clickVisible("tourEnd");
        QTRY_VERIFY(!isShown("deckTour"));
        QCOMPARE(focused(), "helpButton");
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-tour");
        QTRY_VERIFY(isShown("deckTour"));
        for (int i = 0; i < 7; ++i)
            clickVisible("tourNext");
        QCOMPARE(shownText("tourTitle"), "Help");
        clickVisible("tourNext");
        QTRY_VERIFY(!isShown("deckTour"));
        QCOMPARE(focused(), "helpButton");

        // Nothing on deck was changed.
        QCOMPARE(deckFile(), before);
        backHome();
    }

    // Take a tour in Inks: titles, the table of contents, search and spelling with
    // a link to the languages, pictures and tables, and plain text.
    void inksHasATour()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(!isShown("writerWelcome"));
        documentTour();
        QTRY_VERIFY(isShown("writerTour"));
        QCOMPARE(focused(), "tourNext");

        const QStringList titles{"Inks", "Titles and text", "Table of contents",
                                 "Search and spelling", "Pictures and tables", "Plain text", "Help"};
        for (int i = 0; i < titles.size(); ++i) {
            QCOMPARE(shownText("tourTitle"), titles[i]);
            QCOMPARE(shownText("tourCount"), QString("%1 of 7").arg(i + 1));
            QCOMPARE(isShown("tourHole"), i > 0); // All but the first light their thing.
            QCOMPARE(isShown("tourLink"), i == 3);
            settle(300);
            screenshot(qPrintable(QString("tour-inks-%1").arg(i + 1)));
            if (i == 4) {
                // The picture and the table buttons, lit together.
                auto *hole = visibleItem(m_window->contentItem(), "tourHole");
                QVERIFY(hole);
                const auto lit = [hole] {
                    return QRectF(hole->property("holeX").toReal(), hole->property("holeY").toReal(),
                                  hole->property("holeWidth").toReal(),
                                  hole->property("holeHeight").toReal());
                };
                QTRY_VERIFY(lit().contains(hole->mapFromScene(centreOf("addPicture")))
                            && lit().contains(hole->mapFromScene(centreOf("addTable"))));
                QVERIFY(isShown("tourSample"));
            }
            if (i < titles.size() - 1)
                press(Qt::Key_Return);
        }
        clickVisible("tourNext");
        QTRY_VERIFY(!isShown("writerTour"));
        QCOMPARE(focused(), "helpButton");

        // The link: Up from the buttons, and it opens Regional settings.
        documentTour();
        QTRY_VERIFY(isShown("writerTour"));
        for (int i = 0; i < 3; ++i)
            press(Qt::Key_Return);
        QCOMPARE(shownText("tourTitle"), "Search and spelling");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "tourLink");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "tourNext");
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QTRY_VERIFY(!isShown("writerTour"));
        QTRY_COMPARE(opened(), "Settings");
        QTRY_COMPARE(find("settings")->property("topic").toString(), "Regional settings");
        // The document is still open; closed here, with Settings.
        QVERIFY(m_window->findChild<QObject *>("writer"));
        for (const QVariant &session : m_window->property("sessions").toList())
            QVERIFY(QMetaObject::invokeMethod(m_window, "closeApp",
                                              Q_ARG(QVariant, session.toMap().value("group"))));
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        backHome();
    }

    // Take a tour in Cells, as in Inks.
    void cellsHasATour()
    {
        writeFile("Tour.csv", "Rent,650\nFood,320\n");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Tour.csv"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "cellGrid");
        documentTour();
        QTRY_VERIFY(isShown("cellsTour"));
        const QStringList titles{"Cells", "Cells and formulas", "Functions", "Formatting",
                                 "Search and spelling", "Kind of file", "Help"};
        for (int i = 0; i < titles.size(); ++i) {
            QCOMPARE(shownText("tourTitle"), titles[i]);
            QCOMPARE(shownText("tourCount"), QString("%1 of 7").arg(i + 1));
            QCOMPARE(isShown("tourHole"), i > 0);
            QCOMPARE(isShown("tourSample"), i == 2 || i == 4);
            settle(300);
            screenshot(qPrintable(QString("tour-cells-%1").arg(i + 1)));
            press(Qt::Key_Return);
        }
        QTRY_VERIFY(!isShown("cellsTour"));
        QCOMPARE(focused(), "helpButton");
        QCOMPARE(readFile("Tour.csv"), QString("Rent,650\nFood,320\n")); // Nothing changed.
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("cells"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
    }

    // The picture that Inks and Cells greet with: each time the app is started (not for
    // a second document while it is open), until "Don't show this again" is ticked;
    // Take a tour begins the tour. About under the ? shows it without its buttons.
    void inksAndCellsGreetWithAPicture()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("quietWelcomes", R"(["files","emails"])");
        writeFile("Greeting.txt", "Hello.");
        writeFile("Second.txt", "Again.");
        writeFile("Greeting.csv", "a,1\n");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        const auto open = [this](const char *name) {
            QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                              Q_ARG(QVariant, m_root + "/" + name), Q_ARG(QVariant, false)));
        };

        open("Greeting.txt");
        QTRY_VERIFY(isShown("writerWelcome"));
        QCOMPARE(focused(), "welcomeTour");
        QTRY_COMPARE(ofShown("welcomePicture", "status").toInt(), 1); // Image.Ready
        settle(400);
        screenshot("welcome-inks");
        // Up and Down go between the three; Skip leaves it, and the text has the keys.
        press(Qt::Key_Down);
        QCOMPARE(focused(), "welcomeSkip");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "welcomeNever");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "welcomeSkip");
        press(Qt::Key_Return);
        QTRY_VERIFY(!isShown("writerWelcome"));
        QCOMPARE(focused(), "editorText");
        QCOMPARE(prefs->property("quietWelcomes").toString(), R"(["files","emails"])");
        QVERIFY(!isShown("writerTour"));
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        // Started again, it greets again; Esc skips.
        open("Greeting.txt");
        QTRY_VERIFY(isShown("writerWelcome"));
        QCOMPARE(focused(), "welcomeTour");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("writerWelcome"));
        QCOMPARE(focused(), "editorText");
        QVERIFY(m_window->findChild<QObject *>("writer"));
        // Not for a second document while Inks is open.
        open("Second.txt");
        QTRY_COMPARE(m_window->findChildren<QObject *>("writer").size(), 2);
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(!isShown("writerWelcome"));

        // About Inks: the picture without its buttons, and a few words.
        documentAbout();
        QTRY_VERIFY(isShown("aboutSheet"));
        QVERIFY(isShown("aboutPicture"));
        QVERIFY(shownText("aboutText").startsWith("A word processor"));
        QTRY_COMPARE(visibleItem(m_window->contentItem(), "aboutPicture")->property("status").toInt(), 1);
        settle(400);
        screenshot("about-inks");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("aboutSheet"));
        QCOMPARE(focused(), "helpButton");
        for (const QVariant &session : m_window->property("sessions").toList())
            QVERIFY(QMetaObject::invokeMethod(m_window, "closeApp",
                                              Q_ARG(QVariant, session.toMap().value("group"))));
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        backHome();
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");

        // Cells: ticked, and Take a tour.
        open("Greeting.csv");
        QTRY_VERIFY(isShown("cellsWelcome"));
        QCOMPARE(focused(), "welcomeTour");
        clickVisible("welcomeNever");
        QCOMPARE(find("cellsWelcome")->property("never").toBool(), true);
        QCOMPARE(focused(), "welcomeNever");
        settle(300);
        screenshot("welcome-cells");
        clickVisible("welcomeTour");
        QTRY_VERIFY(!isShown("cellsWelcome"));
        QTRY_VERIFY(isShown("cellsTour"));
        QCOMPARE(shownText("tourTitle"), "Cells");
        QCOMPARE(prefs->property("quietWelcomes").toString(), R"(["files","emails","cells"])");
        // Esc ends the tour, back in the cells.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("cellsTour"));
        QCOMPARE(focused(), "cellGrid");
        documentAbout();
        QTRY_VERIFY(isShown("aboutSheet"));
        QVERIFY(shownText("aboutText").startsWith("A spreadsheet"));
        settle(400);
        screenshot("about-cells");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("aboutSheet"));
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("cells"));
        // Ticked, it does not greet again.
        open("Greeting.csv");
        QTRY_COMPARE(focused(), "cellGrid");
        QVERIFY(!isShown("cellsWelcome"));
        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("cells"));
        closeWithEscape(); // Leave Files.
        prefs->setProperty("quietWelcomes", R"(["files","emails","inks","cells","ondeck","squid"])");
    }

    // On Deck greets in the same way, with the buttons where its picture has them, and
    // has its About.
    void onDeckGreetsWithAPicture()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("quietWelcomes", R"(["files","emails","inks","cells"])");
        clickApp("app-On Deck");
        QTRY_COMPARE(opened(), "On Deck");
        QTRY_VERIFY(isShown("deckWelcome"));
        QCOMPARE(focused(), "welcomeTour");
        QTRY_COMPARE(ofShown("welcomePicture", "status").toInt(), 1); // Image.Ready
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "welcomeNever");
        press(Qt::Key_Return);
        QCOMPARE(find("deckWelcome")->property("never").toBool(), true);
        settle(400);
        screenshot("welcome-ondeck");
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        QCOMPARE(focused(), "welcomeTour");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("deckTour"));
        QCOMPARE(shownText("tourTitle"), "On Deck");
        QVERIFY(prefs->property("quietWelcomes").toString().contains("ondeck"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("deckTour"));

        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-about");
        QTRY_VERIFY(isShown("aboutSheet"));
        QVERIFY(shownText("aboutText").startsWith("Everything you want"));
        QTRY_COMPARE(visibleItem(m_window->contentItem(), "aboutPicture")->property("status").toInt(), 1);
        settle(400);
        screenshot("about-ondeck");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("aboutSheet"));
        QCOMPARE(focused(), "helpButton");
        backHome();
        prefs->setProperty("quietWelcomes", R"(["files","emails","inks","cells","ondeck","squid"])");
    }

    // Squid greets with its picture each time it is started, until that is turned off,
    // and has a tour: adding chats, and writing with emojis and pictures.
    void squidGreetsAndHasATour()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("quietWelcomes", R"(["files","emails","inks","cells","ondeck"])");
        clickApp("app-Squid");
        QTRY_COMPARE(opened(), "Squid");
        QTRY_VERIFY(isShown("squidWelcome"));
        QCOMPARE(focused(), "welcomeTour");
        QTRY_COMPARE(visibleItem(m_window->contentItem(), "welcomePicture")->property("status").toInt(), 1);
        settle(400);
        screenshot("welcome-squid");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("squidTour"));
        const QStringList titles{"Squid", "Add a chat", "Your chats", "Write", "Emojis and pictures",
                                 "Help"};
        for (int i = 0; i < titles.size(); ++i) {
            QCOMPARE(shownText("tourTitle"), titles[i]);
            QCOMPARE(shownText("tourCount"), QString("%1 of 6").arg(i + 1));
            QCOMPARE(isShown("tourSample"), i != 2 && i != 5);
            QCOMPARE(isShown("tourHole"), i == 1 || i == 2 || i == 5);
            settle(i == 0 ? 1200 : 300);
            screenshot(qPrintable(QString("tour-squid-%1").arg(i + 1)));
            press(Qt::Key_Return);
        }
        QTRY_VERIFY(!isShown("squidTour"));
        QVERIFY(!isShown("squidWelcome"));
        QCOMPARE(prefs->property("quietWelcomes").toString(), R"(["files","emails","inks","cells","ondeck"])");

        // About: the picture, without the moving one.
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-about");
        QTRY_VERIFY(isShown("aboutSheet"));
        QVERIFY(isShown("aboutPicture"));
        QVERIFY(!isShown("aboutBanner"));
        QTRY_COMPARE(visibleItem(m_window->contentItem(), "aboutPicture")->property("status").toInt(), 1);
        settle(400);
        screenshot("about-squid");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("aboutSheet"));

        // Left and started again, it greets again; ticked, it does not.
        closeWithEscape();
        QTRY_COMPARE(opened(), "");
        clickApp("app-Squid");
        QTRY_COMPARE(opened(), "Squid");
        QTRY_VERIFY(isShown("squidWelcome"));
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "welcomeNever");
        press(Qt::Key_Return);
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("squidWelcome"));
        QVERIFY(prefs->property("quietWelcomes").toString().contains("squid"));
        closeWithEscape();
        QTRY_COMPARE(opened(), "");
        clickApp("app-Squid");
        QTRY_COMPARE(opened(), "Squid");
        QTest::qWait(300);
        QVERIFY(!isShown("squidWelcome"));
        backHome();
    }

    // Files and folders and Emails greet with a picture drawn by Albatross, and have a tour.
    void filesAndEmailsGreetAndHaveATour()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("quietWelcomes", "[]");
        const struct { const char *app, *welcome, *tour; int steps; } apps[] = {
            {"Files and folders", "filesWelcome", "filesTour", 8},
            {"Emails", "emailsWelcome", "emailsTour", 7}};
        for (const auto &one : apps) {
            clickApp((QByteArray("app-") + one.app).constData());
            QTRY_COMPARE(opened(), one.app);
            QTRY_VERIFY(isShown(one.welcome));
            QCOMPARE(focused(), "welcomeTour");
            QCOMPARE(shownText("welcomeName"), one.app);
            QTRY_COMPARE(visibleItem(m_window->contentItem(), "welcomePicture")->property("status").toInt(), 1);
            settle(400);
            screenshot((QByteArray("welcome-") + one.welcome).constData());
            press(Qt::Key_Return);
            QTRY_VERIFY(isShown(one.tour));
            for (int i = 0; i < one.steps; ++i) {
                QCOMPARE(shownText("tourCount"), QString("%1 of %2").arg(i + 1).arg(one.steps));
                settle(300);
                screenshot(qPrintable(QString("%1-%2").arg(one.tour).arg(i + 1)));
                press(Qt::Key_Return);
            }
            QTRY_VERIFY(!isShown(one.tour));
            closeWithEscape();
            QTRY_COMPARE(opened(), "");
        }
        prefs->setProperty("quietWelcomes", R"(["files","emails","inks","cells","ondeck","squid"])");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QTest::qWait(200);
        QVERIFY(!isShown("filesWelcome"));
        backHome();
    }

    // The user guide opens on the app's chapter, and the keyboard shortcuts show the
    // buttons of a controller only while one is connected, with its own signs.
    void theGuideAndTheShortcutsAreInEachApp()
    {
        clickApp("app-On Deck");
        QTRY_COMPARE(opened(), "On Deck");
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-guide");
        QTRY_VERIFY(isShown("guideSheet"));
        QVERIFY(focused().startsWith("guide-"));
        QCOMPARE(shownText("guideTitle"), "On Deck");
        settle(300);
        screenshot("guide");
        press(Qt::Key_Up);
        QCOMPARE(shownText("guideTitle"), "Squid");
        for (int i = 0; i < 6; ++i)
            press(Qt::Key_Up);
        QCOMPARE(shownText("guideTitle"), "Home screen");
        settle(900);
        screenshot("guide-home");
        press(Qt::Key_Down);
        QCOMPARE(shownText("guideTitle"), "Getting around");
        settle(1400);
        screenshot("guide-around");
        for (int i = 0; i < 8; ++i)
            press(Qt::Key_Down);
        settle(1400);
        screenshot("guide-settings");
        press(Qt::Key_Down);
        settle(1400);
        screenshot("guide-access");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "guideText");
        press(Qt::Key_Left);
        QVERIFY(focused().startsWith("guide-"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("guideSheet"));
        QTRY_COMPARE(focused(), "helpButton");

        auto *pad = m_engine.singletonInstance<Gamepad *>("Albatross", "Gamepad");
        QVERIFY(pad);
        pad->pretend({});
        press(Qt::Key_Down);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-shortcuts");
        QTRY_VERIFY(isShown("shortcutsSheet"));
        QVERIFY(isShown("shortcuts-On Deck"));
        QVERIFY(isShown("shortcuts-Everywhere"));
        QVERIFY(!isShown("shortcuts-Game controller"));
        settle(300);
        screenshot("shortcuts");
        pad->pretend({QVariantMap{{"name", "Pad"}, {"kind", "playstation"}}});
        QTRY_VERIFY(isShown("shortcuts-Game controller"));
        QVERIFY(isShown("shortcutKey", "✕"));
        QVERIFY(!isShown("shortcutKey", "A"));
        pad->pretend({});
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("shortcutsSheet"));
        QTRY_COMPARE(focused(), "helpButton");
        backHome();

        // In Settings too, reached with Up from the first topic.
        const QVariant settings = QVariantMap{{"name", "Settings"}, {"view", "settings"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, settings)));
        QTRY_COMPARE(focused(), "topicList");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "menu-tour");
        QVERIFY(!visibleItem(m_window->contentItem(), "menu-about"));
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("settingsTour"));
        for (int i = 0; i < 6; ++i) {
            settle(300);
            screenshot(qPrintable(QString("settingsTour-%1").arg(i + 1)));
            press(Qt::Key_Return);
        }
        QTRY_VERIFY(!isShown("settingsTour"));
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        QCOMPARE(find("settings")->property("topic").toString(), "About");
        // What's new in a version offered is under Details by it, in Updates; with
        // nothing offered, Esc goes back to Check for updates.
        QVERIFY(!find("openNews") && !find("openGuide") && !find("openFirstSteps"));
        const QVariantList news{QVariantMap{
            {"version", "9.9"},
            {"items", QVariantList{QVariantMap{{"title", "Something new"},
                                               {"icon", "images/help.svg"},
                                               {"text", "What it is."}}}}}};
        QVERIFY(QMetaObject::invokeMethod(find("updateSettings"), "newsAsked",
                                          Q_ARG(QVariant, QVariant(news))));
        QTRY_VERIFY(isShown("whatsNew"));
        settle(300);
        screenshot("whats-new");
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "checkUpdates");
        backHome();
    }

    // Getting started ticks itself when a step has been done.
    void gettingStartedTicksItself()
    {
        QObject *prefs = singleton("Prefs");
        clickApp("app-Emails");
        QTRY_COMPARE(opened(), "Emails");
        clickVisible("helpButton");
        QTRY_COMPARE(focused(), "menu-start");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("gettingStarted"));
        QCOMPARE(focused(), "started-add");
        QCOMPARE(shownText("startedCount"), "0 of 5 done");
        settle(300);
        screenshot("getting-started");
        QVERIFY(QMetaObject::invokeMethod(prefs, "finishStep", Q_ARG(QVariant, "emails/read")));
        QTRY_COMPARE(shownText("startedCount"), "1 of 5 done");
        prefs->setProperty("signature", "Ada");
        QTRY_COMPARE(shownText("startedCount"), "2 of 5 done");
        prefs->setProperty("signature", "");
        press(Qt::Key_Return);
        QTRY_VERIFY(!isShown("gettingStarted"));
        QTRY_VERIFY(isShown("addMailSheet"));
        prefs->setProperty("startedSteps", "[]");
        backHome();
    }

    // Welcome to Albatross, step by step: what is set is left out, choosing a network goes
    // there and back, and Skip leaves it for good.
    void welcomeToAlbatrossLeadsThroughTheFirstChoices()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("welcomed", false);
        QVERIFY(QMetaObject::invokeMethod(m_window, "greet"));
        QTRY_VERIFY(isShown("firstSteps"));
        QCOMPARE(focused(), "firstNext");
        QCOMPARE(shownText("firstTitle"), "Welcome to Albatross");
        // It lies over the home screen, which gets no keys.
        press(Qt::Key_Space);
        QVERIFY(isShown("firstSteps"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("firstSteps"));
        QVERIFY(prefs->property("welcomed").toBool());
        QCOMPARE(opened(), "");

        // All of it, with what is set already too.
        QVERIFY(QMetaObject::invokeMethod(find("welcome"), "begin", Q_ARG(QVariant, true)));
        QTRY_VERIFY(isShown("firstSteps"));
        QCOMPARE(opened(), "");
        QCOMPARE(shownText("firstCount"), "1 of 6");
        settle(300);
        screenshot("first-1");
        press(Qt::Key_Return);
        QCOMPARE(shownText("firstTitle"), "Network");
        press(Qt::Key_Return);
        QCOMPARE(shownText("firstTitle"), "Language and time");
        screenshot("first-3");
        clickVisible("firstOpen");
        QTRY_COMPARE(opened(), "Settings");
        QVERIFY(!isShown("firstSteps"));
        QCOMPARE(find("settings")->property("topic").toString(), "Regional settings");
        backHome();
        QTRY_VERIFY(isShown("firstSteps"));
        QCOMPARE(shownText("firstTitle"), "Accessibility");
        settle(300);
        screenshot("first-4");
        press(Qt::Key_Return);
        QCOMPARE(shownText("firstTitle"), "Background");
        const QString before = prefs->property("wallpaper").toString();
        settle(600);
        screenshot("first-5");
        clickVisible("first-misty");
        QCOMPARE(prefs->property("wallpaper").toString(), "misty");
        prefs->setProperty("wallpaper", before);
        clickVisible("firstNext");
        QCOMPARE(shownText("firstTitle"), "Your home screen");
        QVERIFY(!isShown("firstSkip"));
        screenshot("first-6");
        press(Qt::Key_Return);
        QTRY_VERIFY(!isShown("firstSteps"));
    }

    // What's new comes once after an update, and not when there is nothing to tell.
    void whatIsNewComesOnceAfterAnUpdate()
    {
        QObject *prefs = singleton("Prefs");
        const QString version = QCoreApplication::applicationVersion();
        prefs->setProperty("seenVersion", "0.8.4.3");
        QCoreApplication::setApplicationVersion("99.0");
        QVERIFY(QMetaObject::invokeMethod(m_window, "greet"));
        QTRY_VERIFY(isShown("whatsNew"));
        QCOMPARE(prefs->property("seenVersion").toString(), "99.0");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("whatsNew"));
        QVERIFY(QMetaObject::invokeMethod(m_window, "greet"));
        QTest::qWait(200);
        QVERIFY(!isShown("whatsNew"));
        prefs->setProperty("seenVersion", "98.0");
        QVERIFY(QMetaObject::invokeMethod(m_window, "greet"));
        QTest::qWait(200);
        QVERIFY(!isShown("whatsNew"));
        QCoreApplication::setApplicationVersion(version);
        prefs->setProperty("seenVersion", "");
    }

    // Accessibility in Settings: contrast, transparency and motion work at once, and the
    // colours can be read (WCAG 2.2 AA), with High contrast better still.
    void accessibilityChangesTheLookAtOnce()
    {
        QObject *prefs = singleton("Prefs");
        QObject *theme = singleton("Theme");
        const auto light = [](const QColor &colour) {
            const auto part = [](double v) {
                return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * part(colour.redF()) + 0.7152 * part(colour.greenF()) + 0.0722 * part(colour.blueF());
        };
        const auto contrast = [&](const char *a, const char *b) {
            const double x = light(theme->property(a).value<QColor>());
            const double y = light(theme->property(b).value<QColor>());
            return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
        };
        // 4.5 for writing, and 3 for the ring that shows where one is.
        const struct { const char *on, *under; double least; } pairs[] = {
            {"text", "page", 4.5}, {"label", "page", 4.5}, {"muted", "page", 4.5}, {"muted", "panel", 4.5},
            {"muted", "hover", 4.5}, {"muted", "accentSoft", 4.5}, {"text", "mint", 4.5}, {"muted", "paper", 4.5},
            {"accent", "panel", 4.5}, {"accent", "page", 4.5}, {"accent", "accentSoft", 4.5},
            {"danger", "panel", 4.5}, {"danger", "dangerSoft", 4.5}, {"caution", "panel", 4.5},
            {"caution", "page", 4.5}, {"onDark", "bar", 4.5}, {"onDark", "action", 4.5}, {"onDark", "danger", 4.5},
            {"onDark", "night", 4.5}, {"onDark", "controlPage", 4.5}, {"focus", "panel", 3}, {"focus", "page", 3},
            {"focus", "accentSoft", 3}, {"focusOnDark", "bar", 3}, {"button", "panel", 3}};
        for (const bool high : {false, true}) {
            prefs->setProperty("highContrast", high);
            for (const auto &pair : pairs) {
                const double found = contrast(pair.on, pair.under);
                const double least = high && pair.least > 4 ? 7 : pair.least;
                if (found < least)
                    qWarning("%s on %s: %.2f, should be %.1f%s", pair.on, pair.under, found, least,
                             high ? " with High contrast" : "");
                QVERIFY(found >= (high ? 4.5 : pair.least));
            }
        }
        QVERIFY(theme->property("solid").toBool()); // High contrast takes this too.
        // The edges of boxes are seen then.
        QVERIFY(contrast("line", "panel") >= 3);
        prefs->setProperty("highContrast", false);
        QVERIFY(!theme->property("solid").toBool());

        const QVariant settings = QVariantMap{{"name", "Settings"}, {"view", "settings"}, {"topic", "Accessibility"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, settings)));
        QTRY_VERIFY(isShown("accessibilityBlock"));
        settle(900);
        screenshot("accessibility");
        clickVisible("toggle-reduceMotion");
        QVERIFY(prefs->property("reduceMotion").toBool());
        QVERIFY(theme->property("still").toBool());
        clickVisible("toggle-reduceTransparency");
        QVERIFY(theme->property("solid").toBool());
        clickVisible("toggle-highContrast");
        settle(300);
        screenshot("accessibility-high");
        // Windows still come and go.
        backHome();
        settle(300);
        screenshot("home-high");
        clickApp("app-Files and folders");
        QTRY_COMPARE(opened(), "Files and folders");
        screenshot("files-high");
        clickVisible("helpButton");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "helpMenu"));
        clickVisible("menu-about");
        QTRY_VERIFY(isShown("aboutSheet"));
        press(Qt::Key_Escape);
        backHome();
        for (const char *key : {"highContrast", "reduceTransparency", "reduceMotion"})
            prefs->setProperty(key, false);
    }

    // The guides are of frosted glass, which can be read with something dark behind, and
    // Reduce transparency makes them solid at once, also one that is open.
    void guidesAreOfFrostedGlass()
    {
        QObject *prefs = singleton("Prefs");
        QObject *theme = singleton("Theme");
        const auto light = [](double red, double green, double blue) {
            const auto part = [](double v) {
                return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * part(red) + 0.7152 * part(green) + 0.0722 * part(blue);
        };
        const QColor glass = theme->property("frosted").value<QColor>();
        const QColor behind = theme->property("night").value<QColor>();
        QVERIFY(glass.alphaF() < 1);
        const auto seen = [&](double over, double under) { return over * glass.alphaF() + under * (1 - glass.alphaF()); };
        const double ground = light(seen(glass.redF(), behind.redF()), seen(glass.greenF(), behind.greenF()),
                                    seen(glass.blueF(), behind.blueF()));
        for (const char *key : {"text", "label", "accent"}) {
            const QColor ink = theme->property(key).value<QColor>();
            QVERIFY2((ground + 0.05) / (light(ink.redF(), ink.greenF(), ink.blueF()) + 0.05) >= 4.5, key);
        }

        const auto glassIn = [this](const char *name) {
            QQuickItem *loader = visibleItem(m_window->contentItem(), name);
            return loader && loader->property("active").toBool();
        };
        QVERIFY(QMetaObject::invokeMethod(find("welcome"), "begin", Q_ARG(QVariant, true)));
        QTRY_VERIFY(glassIn("firstGlass"));
        // As high as its words, also when a longer step was shown before.
        const auto height = [this] { return find("firstSteps")->property("height").toReal(); };
        const double first = height();
        find("welcome")->setProperty("at", 5);
        QTRY_VERIFY(height() != first);
        find("welcome")->setProperty("at", 0);
        QTRY_COMPARE(height(), first);
        prefs->setProperty("reduceTransparency", true);
        QVERIFY(!glassIn("firstGlass"));
        QCOMPARE(theme->property("frosted").value<QColor>().alphaF(), 1.0);
        settle(300);
        screenshot("first-solid");
        prefs->setProperty("reduceTransparency", false);
        QVERIFY(glassIn("firstGlass"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("firstSteps"));

        // Opened while it is on: nothing is pictured.
        prefs->setProperty("reduceTransparency", true);
        QVERIFY(QMetaObject::invokeMethod(find("welcome"), "begin", Q_ARG(QVariant, true)));
        QTRY_VERIFY(isShown("firstSteps"));
        settle(300);
        QVERIFY(!glassIn("firstGlass"));
        QVERIFY(!find("welcome")->property("waiting").toBool());
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("firstSteps"));
        prefs->setProperty("reduceTransparency", false);
    }

    // Text size is the scale of the screens, in the steps that leave room for the apps.
    void textSizeIsTheScaleOfTheScreens()
    {
        Screens screens;
        const auto asked = [&] {
            QStringList found;
            const QList<Screens::Want> wants = screens.plan();
            for (const Screens::Want &want : wants)
                found << QStringLiteral("%1 %2,%3 %4").arg(want.name).arg(want.x).arg(want.y)
                                 .arg(want.scale, 0, 'f', 2);
            return found;
        };
        const Screens::Head big{"eDP-1", "", "", true, 0, 0, 1, 1920, 1080};
        Screens::Head small{"eDP-1", "", "", true, 0, 0, 1, 1366, 768};
        screens.setHeads({big});
        QCOMPARE(screens.zooms(), (QVariantList{100, 115, 130, 150}));
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.00"});
        screens.setZoom(1.3);
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.30"});
        // Done by the window manager, it is not taken for the screen's own scale; nor is
        // it when Albatross starts again and finds it so.
        Screens::Head scaled = big;
        scaled.scale = 1.3;
        screens.setHeads({scaled});
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.30"});
        screens.setZoom(1);
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.00"});
        Screens again;
        again.setZoom(1.3);
        again.setHeads({scaled});
        QCOMPARE(again.plan().first().scale, 1.3);
        // An old laptop has room for less.
        screens.setHeads({small});
        QCOMPARE(screens.zooms(), (QVariantList{100, 115, 130}));
        screens.setZoom(1.5);
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.30"});
        // Beside another screen, each has the size that fits it, side by side.
        const Screens::Head monitor{"HDMI-A-1", "Dell", "", true, 1920, 0, 1, 1920, 1200};
        screens.setHeads({big, monitor});
        screens.setMode("extend");
        QCOMPARE(asked(), (QStringList{"eDP-1 0,40 1.50", "HDMI-A-1 1280,0 1.50"}));

        // In Settings, kept in Prefs.
        QObject *prefs = singleton("Prefs");
        auto *shown = m_engine.singletonInstance<Screens *>("Albatross", "Screens");
        shown->setHeads({big});
        const QVariant settings = QVariantMap{{"name", "Settings"}, {"view", "settings"}, {"topic", "Accessibility"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, settings)));
        QTRY_VERIFY(isShown("textSize-130"));
        settle(900);
        screenshot("text-size");
        clickVisible("textSize-130");
        QCOMPARE(prefs->property("textSize").toInt(), 130);
        QCOMPARE(shown->applied().first().scale, 1.3);
        clickVisible("textSize-100");
        QCOMPARE(shown->zoom(), 1.0);
        shown->setHeads({});
        backHome();
    }

    // Search in Inks: under the gear, or Ctrl+F, in the left column, with every
    // match counted and stepped through.
    void inksSearchesUnderTheGear()
    {
        writeFile("Fruit.txt", "apple pie and apple juice.\nApple!");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Fruit.txt"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");

        clickItem("documentGear");
        QTRY_VERIFY(visible("documentMenu"));
        QCOMPARE(focused(), "documentMenu-search");
        clickItem("documentMenu-search");
        QVERIFY(!visible("documentMenu"));
        QTRY_VERIFY(visible("searchPanel"));
        QCOMPARE(focused(), "searchField");
        type("apple");
        QTRY_COMPARE(text("searchCount"), "1 of 3");
        screenshot("inks-search");
        press(Qt::Key_Return);
        QCOMPARE(text("searchCount"), "2 of 3");
        press(Qt::Key_Return, Qt::ShiftModifier);
        QCOMPARE(text("searchCount"), "1 of 3");
        clickItem("searchPrevious");
        QCOMPARE(text("searchCount"), "3 of 3");
        clickItem("searchNext");
        QCOMPARE(text("searchCount"), "1 of 3");
        // Changed, the count follows.
        find("searchField")->setProperty("text", "juice");
        QTRY_COMPARE(text("searchCount"), "1 of 1");
        find("searchField")->setProperty("text", "pear");
        QTRY_COMPARE(text("searchCount"), "Not found");

        // A short press on Esc closes it, and the document is still open.
        QVERIFY(QMetaObject::invokeMethod(find("searchField"), "forceActiveFocus"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("searchPanel"));
        QCOMPARE(focused(), "editorText");
        QVERIFY(m_window->findChild<QObject *>("writer"));
        // Ctrl+F opens it again; Close closes it.
        press(Qt::Key_F, Qt::ControlModifier);
        QTRY_VERIFY(visible("searchPanel"));
        QCOMPARE(focused(), "searchField");
        clickItem("searchClose");
        QVERIFY(!visible("searchPanel"));
        QCOMPARE(readFile("Fruit.txt"), "apple pie and apple juice.\nApple!");

        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
    }

    // Spell check in Inks: misspelt words get a wavy line, and Spelling under the gear
    // goes through them one at a time. The right button on one opens it there.
    void inksChecksTheSpelling()
    {
        QObject *spelling = singleton("Spelling");
        if (!spelling->property("available").toBool())
            QSKIP("Built without Hunspell.");
        QObject *prefs = singleton("Prefs");
        const QString before = prefs->property("spellLanguages").toString();
        prefs->setProperty("spellLanguages", "");
        prefs->setProperty("spellLanguages", "zz_TEST");
        QTRY_VERIFY(spelling->property("active").toBool());
        QVERIFY(spelling->property("installed").toStringList().contains("zz_TEST"));
        // The dictionary is read only when something is checked.
        QCOMPARE(qobject_cast<Spelling *>(spelling)->loaded(), 0);

        writeFile("Spelt.txt", "Helo world, Moleant is writen here.");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Spelt.txt"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        // A red wavy line under each misspelt word, drawn over the text.
        QTRY_VERIFY(visible("spellMark-0"));
        QCOMPARE(qobject_cast<Spelling *>(spelling)->loaded(), 1);
        QTRY_VERIFY(visible("spellMark-12")); // Moleant
        QVERIFY(qobject_cast<QQuickItem *>(find("spellMark-0"))->width() > 10);

        clickItem("documentGear");
        QTRY_VERIFY(visible("documentMenu"));
        clickItem("documentMenu-spelling");
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "Helo");
        QTRY_COMPARE(focused(), "suggestion-Hello");
        screenshot("inks-spelling");
        press(Qt::Key_Return);
        // The next one, which is one's own word.
        QTRY_COMPARE(text("spellingWord"), "Moleant");
        QTRY_VERIFY(!find("spellMark-0"));
        clickItem("spellingAdd");
        QTRY_COMPARE(text("spellingWord"), "writen");
        QTRY_VERIFY(!find("spellMark-13"));

        // A short press on Esc closes it; the right button on the word opens it again.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("spellingPanel"));
        QCOMPARE(focused(), "editorText");
        auto *editor = qobject_cast<QQuickItem *>(find("editorText"));
        const int at = QString("Hello world, Moleant is writen here.").indexOf("writen") + 2;
        QRectF place;
        QVERIFY(QMetaObject::invokeMethod(editor, "positionToRectangle", Q_RETURN_ARG(QRectF, place),
                                          Q_ARG(int, at)));
        QTest::mouseClick(editor->window(), Qt::RightButton, {},
                          editor->mapToScene(place.center()).toPoint());
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "writen");
        // Not so soon after that it would be a double click.
        QTest::qWait(800);
        clickItem("suggestion-written");
        QTRY_COMPARE(text("spellingWord"), "No misspelt words.");
        clickItem("spellingClose");
        QVERIFY(!visible("spellingPanel"));

        // The word being written is marked only once the cursor has left it.
        QTRY_COMPARE(focused(), "editorText");
        press(Qt::Key_End);
        type(" wrold");
        const QByteArray wrold = "spellMark-" + QByteArray::number(QString("Hello world, Moleant is written here. ").size());
        QTest::qWait(400);
        QVERIFY(!visible(wrold));
        press(Qt::Key_Left);
        QTest::qWait(400);
        QVERIFY(!visible(wrold)); // Still in it.
        press(Qt::Key_End);
        type(" ");
        QTRY_VERIFY(visible(wrold));
        for (int i = 0; i < 7; ++i)
            press(Qt::Key_Backspace);

        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QTRY_COMPARE(readFile("Spelt.txt"), "Hello world, Moleant is written here.");
        closeWithEscape(); // Leave Files.

        // One's own words are kept for the profile.
        bool known = false;
        QVERIFY(QMetaObject::invokeMethod(spelling, "correct", Q_RETURN_ARG(bool, known),
                                          Q_ARG(QString, "Moleant")));
        QVERIFY(known);
        prefs->setProperty("spellLanguages", before);
    }

    // Search in Cells: a column comes out at the left, and Next chooses the next
    // cell that shows the text.
    void cellsSearchesWhatTheCellsShow()
    {
        writeFile("Fruit.csv", "apple,1\npear,2\nApple pie,=1+2\n");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Fruit.csv"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "cellGrid");
        QVERIFY(!visible("searchPanel"));

        press(Qt::Key_F, Qt::ControlModifier);
        QTRY_VERIFY(visible("searchPanel"));
        QCOMPARE(focused(), "searchField");
        type("apple");
        QTRY_COMPARE(text("searchCount"), "1 of 2");
        QCOMPARE(text("cellName"), "A1");
        screenshot("cells-search");
        press(Qt::Key_Return);
        QCOMPARE(text("searchCount"), "2 of 2");
        QCOMPARE(text("cellName"), "A3");
        // What a formula shows is found, not the formula.
        find("searchField")->setProperty("text", "3");
        QTRY_COMPARE(text("searchCount"), "1 of 1");
        QCOMPARE(text("cellName"), "B3");

        QVERIFY(QMetaObject::invokeMethod(find("searchField"), "forceActiveFocus"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("searchPanel"));
        QCOMPARE(focused(), "cellGrid");
        QVERIFY(m_window->findChild<QObject *>("cells"));

        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("cells"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
    }

    // Spell check in Cells: a wavy line under misspelt words in cells of text, not in
    // numbers or formulas, and Spelling under the gear, as in Inks.
    void cellsChecksTheSpelling()
    {
        QObject *spelling = singleton("Spelling");
        if (!spelling->property("available").toBool())
            QSKIP("Built without Hunspell.");
        QObject *prefs = singleton("Prefs");
        const QString before = prefs->property("spellLanguages").toString();
        prefs->setProperty("spellLanguages", "zz_TEST");
        QTRY_VERIFY(spelling->property("active").toBool());

        writeFile("Spelt.csv", "Helo here,12\nthe letterr,\"=\"\"wrold\"\"\"\n");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument",
                                          Q_ARG(QVariant, m_root + "/Spelt.csv"), Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "cellGrid");
        QTRY_VERIFY(visible("spellCell-A1-0"));
        QVERIFY(visible("spellCell-A2-4"));
        QVERIFY(!find("spellCell-A1-5"));
        QVERIFY(!find("spellCell-B2-2")); // A formula.
        screenshot("cells-spelling");

        clickItem("documentGear");
        QTRY_VERIFY(visible("documentMenu"));
        clickItem("documentMenu-spelling");
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "Helo");
        QTRY_COMPARE(focused(), "suggestion-Hello");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("spellingWord"), "letterr");
        QCOMPARE(text("cellName"), "A2");
        QTRY_VERIFY(!find("spellCell-A1-0"));
        clickItem("suggestion-letter");
        QTRY_COMPARE(text("spellingWord"), "No misspelt words.");
        // A short press on Esc closes it.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("spellingPanel"));
        QTRY_COMPARE(focused(), "cellGrid");

        // A word being written in a cell is marked once the cursor has left it.
        QCOMPARE(text("cellName"), "A2");
        press(Qt::Key_Down);
        type("wrold");
        QTRY_COMPARE(focused(), "cellEditor");
        QTest::qWait(400);
        QVERIFY(!visible("spellLine-0"));
        type(" ");
        QTRY_VERIFY(visible("spellLine-0"));
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("spellCell-A3-0"));

        // The right button on it opens Spelling there.
        auto *cell = qobject_cast<QQuickItem *>(find("cell-A3"));
        QVERIFY(cell);
        QTest::mouseClick(cell->window(), Qt::RightButton, {},
                          cell->mapToScene(QPointF(cell->width() / 2, cell->height() / 2)).toPoint());
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "wrold");
        // Not so soon after that it would be a double click.
        QTest::qWait(800);
        clickItem("spellingIgnore");
        QTRY_COMPARE(text("spellingWord"), "No misspelt words.");
        clickItem("spellingClose");
        QTRY_VERIFY(!visible("spellingPanel"));

        closeWithEscape();
        QTRY_VERIFY(!m_window->findChild<QObject *>("cells"));
        QTRY_VERIFY(readFile("Spelt.csv").contains("the letter,"));
        QVERIFY(readFile("Spelt.csv").startsWith("Hello here,12"));
        closeWithEscape(); // Leave Files.
        prefs->setProperty("spellLanguages", before);
    }

    void otherPeoplesXlsxIsNotSpoiled()
    {
        const QByteArray original = Zip::write({
            {"xl/workbook.xml",
             "<workbook xmlns:r=\"r\"><sheets><sheet name=\"A\" r:id=\"one\"/>"
             "<sheet name=\"B\" r:id=\"two\"/></sheets></workbook>"},
            {"xl/_rels/workbook.xml.rels",
             "<Relationships><Relationship Id=\"one\" Type=\"a/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
             "<Relationship Id=\"t\" Type=\"a/sharedStrings\" Target=\"sharedStrings.xml\"/>"
             "<Relationship Id=\"s\" Type=\"a/styles\" Target=\"styles.xml\"/></Relationships>"},
            {"xl/sharedStrings.xml",
             "<sst><si><t>name</t></si><si><r><t>Å</t></r><r><t>sa</t></r></si><si><t>=1+1</t></si></sst>"},
            {"xl/styles.xml",
             "<styleSheet><fonts><font><sz val=\"11\"/><name val=\"Calibri\"/></font>"
             "<font><b/><sz val=\"11\"/><name val=\"Calibri\"/></font></fonts>"
             "<cellXfs><xf fontId=\"0\" numFmtId=\"0\"/><xf fontId=\"1\" numFmtId=\"0\"/>"
             "<xf fontId=\"0\" numFmtId=\"14\"/></cellXfs></styleSheet>"},
            {"xl/worksheets/sheet1.xml",
             "<worksheet><sheetData>"
             "<row r=\"1\"><c r=\"A1\" t=\"s\" s=\"1\"><v>0</v></c><c r=\"B1\" t=\"s\"><v>1</v></c>"
             "<c r=\"C1\" t=\"s\"><v>2</v></c></row>"
             "<row r=\"2\"><c r=\"A2\"><v>2</v></c><c r=\"B2\"><f t=\"shared\" si=\"0\" ref=\"B2:B3\">A2*$A$2</f></c>"
             "<c r=\"C2\" s=\"2\"><v>45000</v></c></row>"
             "<row r=\"3\"><c r=\"A3\"><v>0.1000000000000000056</v></c><c r=\"B3\"><f t=\"shared\" si=\"0\"/></c></row>"
             "</sheetData></worksheet>"}});
        writeFile("From Excel.xlsx", original);

        QScopedPointer<QObject> sheet(newSpreadsheet());
        QString error;
        QVERIFY(QMetaObject::invokeMethod(sheet.data(), "load", Q_RETURN_ARG(QString, error),
                                          Q_ARG(QString, m_root + "/From Excel.xlsx")));
        QCOMPARE(error, "");
        QCOMPARE(shownIn(sheet.data(), 0, 0), "name");
        QCOMPARE(shownIn(sheet.data(), 0, 1), "Åsa");
        QCOMPARE(shownIn(sheet.data(), 0, 2), "=1+1"); // Text stays text.
        QCOMPARE(shownIn(sheet.data(), 1, 1), "4");
        QCOMPARE(shownIn(sheet.data(), 2, 1), "0.2");
        QCOMPARE(shownIn(sheet.data(), 1, 2), "2023-03-15");
        QVERIFY(sheet->property("notice").toString().contains("first sheet"));
        QCOMPARE(sheet->property("name").toString(), "From Excel copy");

        call(sheet.data(), 3, 0, "more");
        QVERIFY(QMetaObject::invokeMethod(sheet.data(), "save", Q_RETURN_ARG(QString, error),
                                          Q_ARG(QString, "From Excel copy")));
        QCOMPARE(error, "");
        QCOMPARE(savedCell("From Excel copy.xlsx", 0, 2), "'=1+1");
        QCOMPARE(savedCell("From Excel copy.xlsx", 2, 1), "=A3*$A$2");
        QFile file(m_root + "/From Excel.xlsx");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), original);
    }

    // --- Downloads, dates and apps from Flathub ---

    void downloadsAndDocumentsGoToDiggy()
    {
        QVERIFY(QDir(m_outside).mkpath(".config"));
        const QString path = m_outside + "/.config/user-dirs.dirs";
        QFile before(path);
        QVERIFY(before.open(QIODevice::WriteOnly));
        before.write("XDG_MUSIC_DIR=\"$HOME/Music\"\nXDG_DOWNLOAD_DIR=\"$HOME/Downloads\"\n");
        before.close();

        FolderModel::pointAppsHere();
        FolderModel::pointAppsHere(); // At every start.

        QFile after(path);
        QVERIFY(after.open(QIODevice::ReadOnly));
        QCOMPARE(after.readAll(), QByteArray("XDG_MUSIC_DIR=\"$HOME/Music\"\n"
                                             "XDG_DOWNLOAD_DIR=\"$HOME/Albatross\"\n"
                                             "XDG_DOCUMENTS_DIR=\"$HOME/Albatross\"\n"));
    }

    void savingKeepsTheCreationDate()
    {
        // Saving replaces the file, which would else make it new.
        const QDateTime then = QDateTime::fromMSecsSinceEpoch(1600000000000);
        const QString letter = m_root + "/Dated.docx";
        const QString sums = m_root + "/Dated.xlsx";
        QVERIFY(Document::writeEmpty(letter));
        QVERIFY(Spreadsheet::writeEmpty(sums));
        Created::keep(letter, then);
        Created::keep(sums, then);
        QCOMPARE(Created::of(letter), then); // The disk keeps it.
        QVERIFY(Document::writeEmpty(letter));
        QVERIFY(Spreadsheet::writeEmpty(sums));
        QCOMPARE(Created::of(letter), then);
        QCOMPARE(Created::of(sums), then);

        // Diggy shows it in a column of its own.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "show", Q_ARG(QVariant, m_root)));
        QTRY_VERIFY(find("created-Dated.docx"));
        QCOMPARE(text("created-Dated.docx"), "2020-09-13");
        QCOMPARE(text("createdHeading"), "Creation date");
        screenshot("files-dates");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(letter));
        QVERIFY(QFile::remove(sums));
    }

    void flathubAddsAppsAndRunsThem()
    {
        // A stand-in for flatpak, which writes down what it is asked.
        const QString script = m_home.path() + "/flatpak";
        const QString log = m_home.path() + "/flatpak.log";
        QFile file(script);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n"
                   "here=$(dirname \"$0\")\n"
                   "echo \"$@\" >> \"$here/flatpak.log\"\n"
                   "case $1 in\n"
                   "list) [ -f \"$here/has\" ] && printf 'org.example.Paint\\tPaint\\t2.0\\t5 MB\\n' ;;\n"
                   "search) printf 'org.example.Paint\\tPaint\\tDraw pictures\\n' ;;\n"
                   "install) touch \"$here/has\" ;;\n"
                   "uninstall) rm -f \"$here/has\" ;;\n"
                   "esac\n"
                   "exit 0\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_FLATPAK", script.toLocal8Bit());
        const auto asked = [&log] {
            QFile file(log);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        QVERIFY(!find("app-Apps"));
        clickApp("app-Settings");
        clickItem("topic-Apps");
        screenshot("settings-app-stores");
        clickItem("store-flathub");
        QTRY_VERIFY(visible("storeSheet"));
        settle(250);
        screenshot("store-flathub");
        QCOMPARE(text("storeMain"), "Set up");
        QVERIFY(text("storeExplanation").contains("No account needed."));
        QCOMPARE(text("storeCollector"), "Flathub collects the following:");
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QVERIFY(settingsContain("flathub=true"));
        QCOMPARE(text("storeState-flathub"), "On");
        QCOMPARE(focused(), "store-flathub");
        // Said in the corner.
        QCOMPARE(text("noticeCardTitle"), "Flathub");
        QCOMPARE(text("noticeCardText"), "Added to Apps.");
        closeWithEscape();
        QTRY_VERIFY(find("app-Apps"));
        // Not opened yet: Apps sends out the word "new", in twenty languages.
        QTRY_VERIFY(find("new-Apps-0"));
        QStringList words;
        for (int i = 0; i < 70 && words.size() < 20; ++i) {
            for (int k = 0; k < 3; ++k) {
                const QString word = text(QByteArray("new-Apps-" + QByteArray::number(k)).constData());
                if (!words.contains(word))
                    words.append(word);
            }
            QTest::qWait(100);
        }
        QVERIFY2(words.size() >= 6, qPrintable(words.join(", ")));
        QVERIFY(words.contains("New"));
        screenshot("home-with-apps");

        // Apps opens the stores that are on, in small icons around it.
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Flathub"));
        QVERIFY(!find("member-Debian packages"));
        QTRY_VERIFY(find("new-Flathub-0"));
        settle(300);
        screenshot("home-apps-stores");
        clickApp("member-Flathub");
        QCOMPARE(opened(), "Flathub");
        // Opened once, it is no longer new.
        QTRY_VERIFY(!find("new-Flathub-0"));
        QVERIFY(!find("new-Apps-0"));
        QTRY_COMPARE(focused(), "storeSearch");
        // Nothing is contacted by looking.
        QTRY_VERIFY(asked().contains("list --user"));
        QVERIFY(!asked().contains("remote-add"));

        type("paint");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("act-org.example.Paint"));
        QCOMPARE(text("act-org.example.Paint"), "Install");
        settle(200);
        screenshot("apps-search");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "act-org.example.Paint");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("act-org.example.Paint"), "Installed");
        QCOMPARE(focused(), "act-org.example.Paint");

        // Shut in first, then installed.
        const QString installing = asked();
        const int shut = installing.indexOf("override --user --nofilesystem=host:reset "
                                            "--filesystem=~/Albatross");
        QVERIFY(shut >= 0);
        QVERIFY(installing.indexOf("install --user --noninteractive flathub org.example.Paint") > shut);

        // It is not opened from here. It has an icon of its own on the home
        // screen, and opens in a window of its own.
        closeWithEscape();
        QCOMPARE(opened(), "");
        QTRY_VERIFY(find("app-Paint"));
        QTRY_VERIFY(find("new-Paint-0"));
        settle(300);
        screenshot("home-with-installed-app");
        QFile::remove(log);
        clickApp("app-Paint");
        QTRY_VERIFY(asked().contains("run --user org.example.Paint"));
        QTRY_VERIFY(!find("new-Paint-0"));
        QCOMPARE(singleton("Prefs")->property("newApps").toString(), "[]");
        QVERIFY(asked().indexOf("override --user") < asked().indexOf("run --user"));
        QCOMPARE(opened(), ""); // No view of Albatross's own.
        // Pressing again at once does not start a second one.
        clickApp("app-Paint");
        QCOMPARE(asked().count("run --user org.example.Paint"), 1);
        // Once its window is there, pressing it brings that window forward, and it
        // is not started again.
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QSignalSpy raised(others, &OtherWindows::activateAsked);
        others->update(60, "org.example.Paint", "Paint", false);
        clickApp("app-Paint");
        QTRY_COMPARE(raised.size(), 1);
        QCOMPARE(raised.first().first().toULongLong(), 60u);
        QCOMPARE(asked().count("run --user org.example.Paint"), 1);
        others->remove(60);

        // Removing is done under Settings, Apps, where the gear of a store goes,
        // and asks first.
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Flathub"));
        clickApp("member-Flathub");
        QTRY_COMPARE(focused(), "storeSearch");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "cornerSettings");
        press(Qt::Key_Return);
        QTRY_COMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "Apps");
        QTRY_VERIFY(find("act-org.example.Paint"));
        QCOMPARE(text("act-org.example.Paint"), "Remove");
        QVERIFY(QMetaObject::invokeMethod(find("act-org.example.Paint"), "forceActiveFocus"));
        settle(300);
        screenshot("settings-installed-apps");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("removeAppSheet"));
        QCOMPARE(focused(), "keepApp");
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        QTRY_VERIFY(asked().contains("uninstall --user --noninteractive --unused"));
        QTRY_VERIFY(!find("act-org.example.Paint"));
        QTRY_VERIFY(visible("installedNone"));
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QTRY_VERIFY(!find("app-Paint"));

        // Turned off, the icon is gone.
        clickApp("app-Settings");
        clickItem("topic-Apps");
        clickItem("store-flathub");
        QTRY_COMPARE(text("storeMain"), "Turn off");
        QTest::qWait(250);
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QCOMPARE(text("noticeCardText"), "Removed from Apps.");
        closeWithEscape();
        QTRY_VERIFY(!find("app-Apps"));
        QVERIFY(settingsContain("flathub=false"));
        qunsetenv("ALBATROSS_FLATPAK");
    }

    // Cloud games is a switch under Settings, Apps. On, it is under Apps on the home
    // screen, and opens Microsoft's page in a Firefox of its own: a profile of its
    // own, and a window name of its own, by which it is told from the browser.
    // Microsoft's name is only in what it does, and About says that it is theirs.
    void cloudGamesOpenInAFirefoxOfItsOwn()
    {
        QObject *prefs = singleton("Prefs");
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        const QString home = QDir::homePath();
        const QString profile = home + "/.local/share/albatross/cloud-games";
        QDir(profile).removeRecursively();
        // A stand-in for Firefox, which writes down what it was asked.
        const QString here = m_home.path() + "/cloud";
        QVERIFY(QDir().mkpath(here));
        QFile browser(here + "/browser");
        QVERIFY(browser.open(QIODevice::WriteOnly));
        browser.write("#!/bin/sh\necho \"$@\" >> \"$(dirname \"$0\")/browser.log\"\n");
        browser.close();
        browser.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        qputenv("ALBATROSS_BROWSER", browser.fileName().toLocal8Bit());
        const auto asked = [&here] {
            QFile file(here + "/browser.log");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        // The ordinary browser has fetched the video codec already.
        const QString ordinary = home + "/.mozilla/firefox/abc.default-esr";
        QVERIFY(QDir().mkpath(ordinary + "/gmp-gmpopenh264/2.3.2"));
        const auto put = [](const QString &path, const QByteArray &content) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
        };
        QVERIFY(put(ordinary + "/gmp-gmpopenh264/2.3.2/libgmpopenh264.so", "codec"));
        QVERIFY(put(ordinary + "/prefs.js",
                    "user_pref(\"browser.startup.page\", 3);\n"
                    "user_pref(\"media.gmp-gmpopenh264.version\", \"2.3.2\");\n"
                    "user_pref(\"media.gmp-gmpopenh264.abi\", \"x86_64-gcc3\");\n"));

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        QVERIFY(!find("app-Apps"));
        clickApp("app-Settings");
        clickItem("topic-Apps");
        clickItem("store-xcloud");
        QTRY_VERIFY(visible("storeSheet"));
        settle(250);
        screenshot("store-xcloud");
        QVERIFY(text("storeExplanation").startsWith("A shortcut to Xbox Cloud Gaming."));
        QVERIFY(text("storeExplanation").contains("not affiliated with, endorsed by, or sponsored by"));
        QCOMPARE(text("storeCollector"), "Microsoft collects the following:");
        QVERIFY(visible("storePrivacy"));
        QCOMPARE(text("storeMain"), "Set up");
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QVERIFY(prefs->property("xcloud").toBool());
        QVERIFY(text("trademarks").contains("not made by or connected with Microsoft"));
        closeWithEscape();
        QTRY_VERIFY(find("app-Apps"));
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Cloud games"));
        settle(300);
        screenshot("home-apps-xcloud");
        clickApp("member-Cloud games");
        QTRY_VERIFY(asked().contains("xbox.com"));
        QCOMPARE(asked(), "--name albatross-cloud-games --profile " + profile
                                  + " https://www.xbox.com/play\n");
        QCOMPARE(opened(), "");
        // Its profile is made ready: the bars hidden, Microsoft's page at each start,
        // and the codec of the ordinary browser, with the lines that tell which it is.
        QFile chrome(profile + "/chrome/userChrome.css");
        QVERIFY(chrome.open(QIODevice::ReadOnly));
        QVERIFY(chrome.readAll().contains("#navigator-toolbox"));
        QFile user(profile + "/user.js");
        QVERIFY(user.open(QIODevice::ReadOnly));
        const QByteArray written = user.readAll();
        QVERIFY(written.contains("\"browser.startup.page\", 1"));
        // Microsoft's question about cookies is answered with Reject all, by a rule
        // that Firefox reads as JSON.
        QVERIFY(written.contains("\"cookiebanners.service.mode\", 1"));
        const QByteArray start = "\"cookiebanners.listService.testRules\", \"";
        const qsizetype from = written.indexOf(start) + start.size();
        QVERIFY(from > start.size());
        QByteArray rules = written.mid(from, written.indexOf("\");", from) - from);
        rules.replace("\\\"", "\"");
        QJsonParseError problem;
        const QJsonArray parsed = QJsonDocument::fromJson(rules, &problem).array();
        QCOMPARE(problem.error, QJsonParseError::NoError);
        const QJsonObject rule = parsed.first().toObject();
        QCOMPARE(rule.value("domains").toArray().first().toString(), "xbox.com");
        QCOMPARE(rule.value("click").toObject().value("optOut").toString(),
                 "#wcpConsentBannerCtrl button + button");
        QFile codec(profile + "/gmp-gmpopenh264/2.3.2/libgmpopenh264.so");
        QVERIFY(codec.open(QIODevice::ReadOnly));
        QCOMPARE(codec.readAll(), QByteArray("codec"));
        QFile copied(profile + "/prefs.js");
        QVERIFY(copied.open(QIODevice::ReadOnly));
        QCOMPARE(copied.readAll(), QByteArray("user_pref(\"media.gmp-gmpopenh264.version\", \"2.3.2\");\n"
                                              "user_pref(\"media.gmp-gmpopenh264.abi\", \"x86_64-gcc3\");\n"));
        // Ready at once: nothing to wait for.
        QVERIFY(!singleton("Notices")->property("shown").toMap().value("text").toString()
                         .contains("Getting ready"));

        // Its window is Cloud games, not the browser, in the list of open apps too.
        QSignalSpy closing(others, &OtherWindows::closeAsked);
        QSignalSpy bringing(others, &OtherWindows::activateAsked);
        others->update(1, "albatross", "Albatross", false);
        others->update(7, "albatross-cloud-games", "Xbox Cloud Gaming (Beta) on Xbox.com", true);
        QVariant called;
        QVERIFY(QMetaObject::invokeMethod(m_window, "appCalled", Q_RETURN_ARG(QVariant, called),
                                          Q_ARG(QVariant, QString("albatross-cloud-games"))));
        QCOMPARE(called.toString(), "Cloud games");
        QVariant entries;
        QVERIFY(QMetaObject::invokeMethod(m_window, "openEntries", Q_RETURN_ARG(QVariant, entries)));
        const QVariantMap games = entries.toList().value(1).toMap();
        QCOMPARE(games.value("name").toString(), "Cloud games");
        QCOMPARE(games.value("picture").toString(), "images/apps/cloud-gaming.svg");
        // The browser is not it: Web does not bring it forward.
        QVERIFY(!others->activateBrowser());
        QCOMPARE(bringing.count(), 0);
        // Pressed again, it is brought forward, and not started again.
        QVERIFY(QMetaObject::invokeMethod(m_window, "openCloudGames"));
        QCOMPARE(bringing.count(), 1);
        QCOMPARE(bringing.at(0).at(0).toULongLong(), 7ULL);
        QCOMPARE(asked().count("--profile"), 1);

        // Turn off in Settings also signs out: it is closed, and then its profile is gone.
        others->update(1, "albatross", "Albatross", true);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        clickApp("app-Settings");
        clickItem("topic-Apps");
        clickItem("store-xcloud");
        QTRY_COMPARE(text("storeMain"), "Turn off");
        QVERIFY(!find("storeSignOut"));
        QTest::qWait(250);
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QVERIFY(!prefs->property("xcloud").toBool());
        QTRY_COMPARE(closing.count(), 1);
        QCOMPARE(closing.at(0).at(0).toULongLong(), 7ULL);
        QVERIFY(QFileInfo::exists(profile));
        others->remove(7);
        QTRY_VERIFY_WITH_TIMEOUT(!QFileInfo::exists(profile), 6000);
        QVERIFY(!singleton("CloudGames")->property("signedIn").toBool());
        QCOMPARE(text("storeState-xcloud"), "Off");
        closeWithEscape();

        // Without the codec anywhere, it says to wait the first time.
        QDir(ordinary).removeRecursively();
        QFile::remove(here + "/browser.log");
        dismissNotices();
        QVERIFY(QMetaObject::invokeMethod(m_window, "openCloudGames"));
        QTRY_VERIFY(asked().contains("xbox.com"));
        QTRY_VERIFY(singleton("Notices")->property("shown").toMap().value("text").toString()
                            .startsWith("Getting ready to play."));
        QVERIFY(!QFileInfo::exists(profile + "/gmp-gmpopenh264"));

        dismissNotices();
        QVERIFY(QMetaObject::invokeMethod(singleton("CloudGames"), "forget"));
        QVERIFY(!QFileInfo::exists(profile));
        qputenv("ALBATROSS_BROWSER", "none");
        prefs->setProperty("xcloud", false);
        QTRY_VERIFY(!find("app-Apps"));
    }

    void steamIsAddedFromSettings()
    {
        // A stand-in for flatpak, which writes down what it is asked.
        const QString here = m_home.path() + "/steam";
        QVERIFY(QDir().mkpath(here));
        QFile file(here + "/flatpak");
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n"
                   "here=$(dirname \"$0\")\n"
                   "echo \"$@\" >> \"$here/flatpak.log\"\n"
                   "case $1 in\n"
                   "list) [ -f \"$here/has\" ] && "
                   "printf 'com.valvesoftware.Steam\\tSteam\\t1.0\\t54 MB\\n' ;;\n"
                   "install) touch \"$here/has\" ;;\n"
                   "uninstall) rm -f \"$here/has\" ;;\n"
                   "esac\n"
                   "exit 0\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_FLATPAK", file.fileName().toLocal8Bit());
        const auto asked = [&here] {
            QFile log(here + "/flatpak.log");
            return log.open(QIODevice::ReadOnly) ? QString::fromUtf8(log.readAll()) : QString();
        };
        const auto toSteam = [this] {
            QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
            QTest::qWait(300);
            clickApp("app-Settings");
            clickItem("topic-Apps");
        };

        // Steam is only made for x86: on another processor its box is grey, and
        // pressing it does nothing.
        qputenv("ALBATROSS_ARCH", "arm64");
        toSteam();
        QVERIFY(find("store-flathub"));
        QTRY_COMPARE(text("storeState-steam"), "Not on this computer");
        clickItem("store-steam");
        QTest::qWait(250);
        QVERIFY(!visible("storeSheet"));

        qputenv("ALBATROSS_ARCH", "x86_64");
        toSteam();
        QTRY_COMPARE(text("storeState-steam"), "Not installed");
        // The boxes go two and two with the arrows.
        QVERIFY(QMetaObject::invokeMethod(find("store-flathub"), "forceActiveFocus"));
        press(Qt::Key_Down);
        QCOMPARE(focused(), "store-steam");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "store-xcloud");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "store-steam");

        // First what Steam is, then how much room it needs, and nothing is
        // contacted before Install.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("storeSheet"));
        QCOMPARE(focused(), "storeCancel");
        QVERIFY(text("storeExplanation").startsWith("A shop for games from Valve."));
        QCOMPARE(text("storeCollector"), "Valve collects the following:");
        QCOMPARE(text("storeMain"), "Next");
        screenshot("steam-about");
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "store-steam");
        press(Qt::Key_Return);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "storeMain");
        press(Qt::Key_Return);
        QCOMPARE(text("storeMain"), "Install");
        QVERIFY(text("storeExplanation").contains("about 3 GB on the computer"));
        QVERIFY(!visible("storePrivacy"));
        QCOMPARE(focused(), "storeCancel");
        screenshot("steam-install");
        // Back to what it is, and out.
        press(Qt::Key_Escape);
        QCOMPARE(text("storeMain"), "Next");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("storeSheet"));
        QVERIFY(!asked().contains("remote-add"));
        QVERIFY(!asked().contains("install"));

        press(Qt::Key_Return);
        press(Qt::Key_Right);
        press(Qt::Key_Return); // Next
        press(Qt::Key_Right);
        QCOMPARE(focused(), "storeMain");
        press(Qt::Key_Return); // Install
        QTRY_VERIFY(!visible("storeSheet"));
        QCOMPARE(focused(), "store-steam");
        QTRY_COMPARE(text("storeState-steam"), "Installed");
        QVERIFY(asked().contains("install --user --noninteractive flathub com.valvesoftware.Steam"));
        screenshot("steam-added");

        // It is under Apps, also with Flathub's store turned off, and not in the
        // ring by itself.
        closeWithEscape();
        QTRY_VERIFY(find("app-Apps"));
        QVERIFY(!find("app-Steam"));
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Steam"));
        QVERIFY(!find("member-Flathub"));
        settle(300);
        screenshot("home-apps-steam");

        // Started, it takes a while: its small icon and Apps go round, and the bird
        // says so, until its window is there.
        clickApp("member-Steam");
        QTRY_VERIFY(asked().contains("run --user com.valvesoftware.Steam"));
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        QTRY_VERIFY(find("progress-Apps"));
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Steam"));
        QTRY_VERIFY(find("progress-Steam"));
        QVariant label;
        const QVariantMap steamApp{{"name", "Steam"}, {"job", "flatpak:com.valvesoftware.Steam"}};
        const QVariant appsIcon = QVariantMap{{"name", "Apps"}, {"stores", QVariantList{steamApp}}};
        QVERIFY(QMetaObject::invokeMethod(singleton("Jobs"), "label", Q_RETURN_ARG(QVariant, label),
                                          Q_ARG(QVariant, appsIcon)));
        QCOMPARE(label.toString(), "Starting Steam…");
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        others->update(31, "steam", "Steam", false);
        QTRY_VERIFY(!find("progress-Steam"));
        others->remove(31);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);

        // Removing asks once more, and leaves the games.
        toSteam();
        clickItem("store-steam");
        QTRY_VERIFY(visible("storeSheet"));
        QCOMPARE(text("storeMain"), "Remove");
        QTest::qWait(250);
        clickItem("storeMain");
        QCOMPARE(text("storeMain"), "Remove");
        QVERIFY(text("storeExplanation").startsWith("Games you have downloaded stay"));
        screenshot("steam-remove");
        clickItem("storeMain");
        QTRY_VERIFY(asked().contains("uninstall --user --noninteractive --unused"));
        QTRY_COMPARE(text("storeState-steam"), "Not installed");
        // The games are left where they are.
        QVERIFY(!asked().contains("--delete-data"));
        closeWithEscape();
        QTRY_VERIFY(!find("app-Apps"));
        QVERIFY(!find("app-Steam"));
        qunsetenv("ALBATROSS_ARCH");
        qunsetenv("ALBATROSS_FLATPAK");
    }

    // Google Play: Android is installed by an owner with their password, its apps
    // come in the ring, and it runs only while one of them is open.
    void androidIsAddedFromSettings()
    {
        const QString here = m_home.path() + "/android";
        QVERIFY(QDir().mkpath(here));
        const auto program = [&here](const QString &name, const QByteArray &body) {
            QFile file(here + "/" + name);
            if (!file.open(QIODevice::WriteOnly))
                return QByteArray();
            file.write("#!/bin/sh\nhere=$(dirname \"$0\")\n" + body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return file.fileName().toLocal8Bit();
        };
        const auto touch = [&here](const char *name) {
            QFile file(here + "/" + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        const auto asked = [&here](const char *name) {
            QFile log(here + "/" + name);
            return log.open(QIODevice::ReadOnly) ? QString::fromUtf8(log.readAll()) : QString();
        };
        // The program that works as administrator.
        qputenv("ALBATROSS_ANDROID", program("android",
                "echo \"$1\" >> \"$here/android.log\"\n"
                "case $1 in\n"
                "install) read -r password\n"
                "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                "    echo begun; echo 'dlstatus:1:50:x'\n"
                "    while [ ! -f \"$here/go\" ]; do sleep 0.05; done\n"
                "    echo 'progress 60'; touch \"$here/ready\"; echo installed ;;\n"
                "remove) read -r password; echo begun; rm -f \"$here/ready\"; echo removed ;;\n"
                "device-id) [ -f \"$here/has-id\" ] || exit 2; echo 3456789012345678901 ;;\n"
                "clear) echo cleared ;;\n"
                "quiet) echo quiet ;;\n"
                "esac\nexit 0\n"));
        // Waydroid: Android runs until it is stopped.
        qputenv("ALBATROSS_WAYDROID", program("waydroid",
                "echo \"$@\" >> \"$here/waydroid.log\"\n"
                "case \"$1 $2\" in\n"
                "'app launch' | 'session start')\n"
                "    echo 'Android with user 0 is ready'\n"
                "    while [ ! -f \"$here/stopped\" ]; do sleep 0.05; done\n"
                "    rm -f \"$here/stopped\" ;;\n"
                "'session stop') touch \"$here/stopped\" ;;\n"
                "esac\nexit 0\n"));
        qputenv("ALBATROSS_ANDROID_READY", QString(here + "/ready").toLocal8Bit());
        qputenv("ALBATROSS_ARCH", "x86_64");
        QObject *android = singleton("Android");
        QObject *prefs = singleton("Prefs");
        QVERIFY(QMetaObject::invokeMethod(android, "refresh"));
        QVERIFY(!android->property("ready").toBool());
        // Only on x86: on ARM it is shown, greyed, as Steam is.
        qputenv("ALBATROSS_ARCH", "aarch64");
        QVERIFY(!android->property("runs").toBool());
        qputenv("ALBATROSS_ARCH", "x86_64");
        QVERIFY(android->property("runs").toBool());
        const auto toSettings = [this] {
            QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
            QTest::qWait(300);
            clickApp("app-Settings");
            clickItem("topic-Apps");
        };

        // What it is and what Google collects, then how much room it needs, and the
        // owner's password last, in a step of its own.
        toSettings();
        QTRY_COMPARE(text("storeState-android"), "Not installed");
        clickItem("store-android");
        QTRY_VERIFY(visible("storeSheet"));
        QVERIFY(text("storeExplanation").startsWith("Android apps and games from Google Play"));
        QCOMPARE(text("storeCollector"), "Google collects the following:");
        QCOMPARE(text("storeMain"), "Next");
        screenshot("android-about");
        QTest::qWait(250);
        clickItem("storeMain");
        QVERIFY(text("storeExplanation").contains("about 4 GB on the computer"));
        QVERIFY(!visible("storePrivacy"));
        QCOMPARE(text("storeMain"), "Next");
        clickItem("storeMain");
        QTRY_COMPARE(focused(), "androidPassword");
        // It is Google Play that is installed; that it is Android is not said.
        QVERIFY(text("storeExplanation").startsWith("Google Play is installed"));
        QCOMPARE(text("storeMain"), "Install");
        screenshot("android-password");
        // Esc goes back a step.
        press(Qt::Key_Escape);
        QCOMPARE(text("storeMain"), "Next");
        QVERIFY(text("storeExplanation").contains("about 4 GB"));
        clickItem("storeMain");
        find("androidPassword")->setProperty("text", "wrong");
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QTRY_COMPARE(android->property("problem").toString(), "Wrong password.");
        QTRY_COMPARE(android->property("working").toString(), "");
        QVERIFY(!android->property("ready").toBool());

        // Installing says how far it has come, and then how to go on.
        dismissNotices();
        clickItem("store-android");
        QTRY_VERIFY(visible("storeSheet"));
        QTest::qWait(250);
        clickItem("storeMain");
        clickItem("storeMain");
        QTRY_COMPARE(focused(), "androidPassword");
        find("androidPassword")->setProperty("text", "secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("storeSheet"));
        QTRY_COMPARE(android->property("percent").toInt(), 3);
        QTRY_COMPARE(text("storeState-android"), "Downloading… 3%");
        touch("go");
        QTRY_VERIFY(android->property("ready").toBool());
        QTRY_COMPARE(text("noticeCardText"), "Google Play is ready.");
        QVERIFY(prefs->property("android").toBool());
        QTRY_COMPARE(text("storeState-android"), "On");
        closeWithEscape();

        // Google Play is under Apps, and the apps Android has are in the ring: not
        // those it hides, and not Google Play itself.
        const QString apps = QDir::homePath() + "/.local/share/applications";
        QVERIFY(QDir().mkpath(apps));
        const auto desktop = [&apps](const QString &id, const QByteArray &lines) {
            QFile file(apps + "/waydroid." + id + ".desktop");
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("[Desktop Entry]\nType=Application\n" + lines
                       + "Exec=waydroid app launch " + id.toUtf8() + "\n");
        };
        desktop("com.example.notes", "Name=Notes\n");
        desktop("com.android.vending", "Name=Google Play Store\n");
        desktop("com.android.settings", "Name=Settings\nNoDisplay=true\n");
        QVERIFY(QMetaObject::invokeMethod(android, "refresh"));
        QTRY_COMPARE(android->property("apps").toList().size(), 2);
        QTRY_VERIFY(find("app-Notes"));
        QVERIFY(!find("app-Google Play Store"));
        QVERIFY(find("app-Apps"));
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Google Play"));
        settle(300);
        screenshot("home-apps-android");

        // Pressed the first time, Google Play asks to be registered with Google, in
        // three steps. First Android starts to make its number, while a circle goes
        // round; the number shown, it can be copied and Google's page opened.
        clickApp("member-Google Play");
        QTRY_VERIFY(visible("registerSheet"));
        QCOMPARE(text("registerStep"), "Step 1 of 3");
        QTRY_VERIFY(visible("registerWaiting"));
        QVERIFY(!visible("registerMain"));
        QTRY_COMPARE(focused(), "registerLater");
        QTRY_VERIFY(asked("waydroid.log").contains("session start"));
        settle(300);
        screenshot("android-register-waiting");
        touch("has-id");
        QTRY_COMPARE_WITH_TIMEOUT(text("registerStep"), "Step 2 of 3", 10000);
        QCOMPARE(text("androidDeviceId"), "3456789012345678901");
        QVERIFY(!asked("waydroid.log").contains("app launch com.android.vending"));
        QCOMPARE(text("openGooglePage"), "Open Google's page");
        QCOMPARE(text("registerMain"), "Next");
        QTRY_COMPARE(focused(), "openGooglePage");
        settle(300);
        screenshot("android-register");
        clickItem("copyDeviceId");
        QCOMPARE(QGuiApplication::clipboard()->text(), "3456789012345678901");
        QCOMPARE(text("copyDeviceId"), "Copied");
        // Later asks again the next time, from the number on.
        clickItem("registerLater");
        QTRY_VERIFY(!visible("registerSheet"));
        QCOMPARE(prefs->property("androidRegistered").toString(), "");
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Google Play"));
        clickApp("member-Google Play");
        QTRY_VERIFY(visible("registerSheet"));
        QCOMPARE(text("registerStep"), "Step 2 of 3");
        QTRY_COMPARE(focused(), "openGooglePage");
        press(Qt::Key_Right);
        QTRY_COMPARE(focused(), "registerMain");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("registerStep"), "Step 3 of 3");
        QCOMPARE(text("registerMain"), "Done");
        QCOMPARE(text("registerLater"), "Back");
        QTRY_COMPARE(focused(), "registerMain");
        settle(300);
        screenshot("android-register-done");
        // Done: Android starts afresh, and Google Play opens in it.
        QVERIFY(android->property("active").toBool());
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("registerSheet"));
        QCOMPARE(prefs->property("androidRegistered").toString(), "3456789012345678901");
        QTRY_VERIFY(asked("waydroid.log").contains("session stop"));
        QTRY_VERIFY(asked("waydroid.log").contains("app launch com.android.vending"));
        QTRY_VERIFY(android->property("active").toBool());
        QVERIFY(QMetaObject::invokeMethod(android, "stop"));
        QTRY_VERIFY(!android->property("active").toBool());
        // Registered, it opens at once.
        QVERIFY(QFile::remove(here + "/waydroid.log"));
        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Google Play"));
        clickApp("member-Google Play");
        QTRY_VERIFY(asked("waydroid.log").contains("app launch com.android.vending"));
        QVERIFY(!visible("registerSheet"));
        QVERIFY(QMetaObject::invokeMethod(android, "stop"));
        QTRY_VERIFY(!android->property("active").toBool());
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);

        // Another app opened, Android starts with it; it stops when the app has closed.
        // Google's Assistant is turned off each time, and Android's own desktop is not
        // one of the open windows.
        QVERIFY(QFile::remove(here + "/android.log"));
        clickApp("app-Notes");
        QTRY_VERIFY(asked("waydroid.log").contains("app launch com.example.notes"));
        QTRY_VERIFY(android->property("active").toBool());
        QTRY_VERIFY(asked("android.log").contains("quiet"));
        find("androidRest")->setProperty("interval", 200);
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        others->update(40, "Waydroid", "Waydroid", true);
        QVERIFY(others->property("list").toList().isEmpty());
        // Chromium adds its folder to the name when it is not the usual one.
        others->update(42, "chatgpt (/home/ada/.config/Codex)", "ChatGPT", false);
        QCOMPARE(others->property("list").toList().first().toMap().value("appId").toString(),
                 "chatgpt");
        others->remove(42);
        QVERIFY(others->property("list").toList().isEmpty());
        others->update(41, "waydroid.com.example.notes", "Notes", true);
        QCOMPARE(others->property("list").toList().size(), 1);
        QTest::qWait(400);
        QVERIFY(android->property("active").toBool());
        others->remove(41);
        QTRY_VERIFY(!android->property("active").toBool());
        QVERIFY(asked("waydroid.log").contains("session stop"));
        QTRY_VERIFY(asked("android.log").contains("rest"));

        // In Settings it says so; registering is done from Google Play itself.
        toSettings();
        clickItem("store-android");
        QTRY_VERIFY(visible("storeSheet"));
        QVERIFY(text("storeExplanation").contains("Google Play is registered with Google."));
        QVERIFY(!visible("storeMain"));
        QCOMPARE(text("storeSecond"), "Turn off");
        QTest::qWait(250);

        // A profile that is not an owner can remove its own Android: its apps and
        // Google account. Google Play stays on the computer.
        find("storeSheet")->setProperty("owner", false);
        clickItem("store-android");
        QTRY_VERIFY(visible("storeSheet"));
        QTest::qWait(250);
        clickItem("storeSecond");
        QVERIFY(text("storeExplanation").contains("Remove takes away your apps from Google Play"));
        QCOMPARE(text("storeSecond"), "Remove");
        clickItem("storeSecond");
        QCOMPARE(text("storeMain"), "Remove");
        QVERIFY(text("storeExplanation").contains("stays on this computer for the others"));
        settle(300);
        screenshot("android-clear");
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
        QTRY_VERIFY(asked("android.log").contains("clear"));
        QTRY_COMPARE(text("noticeCardText"), "Your apps and Google account in it are removed.");
        QVERIFY(!prefs->property("android").toBool());
        QCOMPARE(prefs->property("androidRegistered").toString(), "");
        QVERIFY(android->property("ready").toBool());
        dismissNotices();
        find("storeSheet")->setProperty("owner", true);
        prefs->setProperty("android", true);

        // Turn off hides it for this profile; an owner can also remove it, with
        // the password.
        clickItem("store-android");
        QTRY_VERIFY(visible("storeSheet"));
        QTest::qWait(250);
        clickItem("storeSecond");
        QCOMPARE(text("storeMain"), "Turn off");
        QCOMPARE(text("storeSecond"), "Remove");
        QVERIFY(text("storeExplanation").contains("Remove takes Google Play off this computer"));
        clickItem("storeSecond");
        QTRY_COMPARE(focused(), "androidPassword");
        QCOMPARE(text("storeMain"), "Remove");
        find("androidPassword")->setProperty("text", "secret");
        clickItem("storeMain");
        QTRY_VERIFY(!android->property("ready").toBool());
        QTRY_COMPARE(text("storeState-android"), "Not installed");
        QTRY_COMPARE(text("noticeCardText"), "Google Play is removed.");
        QCOMPARE(prefs->property("androidRegistered").toString(), "");
        closeWithEscape();
        QTRY_VERIFY(!find("app-Notes"));

        dismissNotices();
        QDir(apps).removeRecursively();
        prefs->setProperty("android", false);
        qunsetenv("ALBATROSS_ANDROID");
        qunsetenv("ALBATROSS_WAYDROID");
        qunsetenv("ALBATROSS_ANDROID_READY");
        qunsetenv("ALBATROSS_ARCH");
        QVERIFY(QMetaObject::invokeMethod(android, "refresh"));
    }

    // While an app is added it has an icon with a circle that fills, and it is
    // told when it is ready, or did not work.
    void installingIsShownOnTheHomeScreen()
    {
        const QString here = m_home.path() + "/jobs";
        QVERIFY(QDir().mkpath(here));
        const auto program = [&here](const QString &name, const QByteArray &body) {
            QFile file(here + "/" + name);
            if (!file.open(QIODevice::WriteOnly))
                return QByteArray();
            file.write("#!/bin/sh\nhere=$(dirname \"$0\")\n" + body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return file.fileName().toLocal8Bit();
        };
        const auto touch = [&here](const char *name) {
            QFile file(here + "/" + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        // Waits until the test lets it go on.
        const QByteArray wait = "wait_for() { i=0; while [ ! -f \"$here/$1\" ] && [ $i -lt 400 ]; "
                                "do sleep 0.05; i=$((i + 1)); done; rm -f \"$here/$1\"; }\n";
        qputenv("ALBATROSS_FLATPAK", program("flatpak",
                "[ \"$1\" = list ] && [ -f \"$here/has\" ] && "
                "printf 'org.example.Game\\tGame\\t1.0\\t5 MB\\n'\nexit 0\n"));
        qputenv("ALBATROSS_FLATPAK_INSTALL", program("installer", wait +
                "echo 'progress 30'\nwait_for go\n"
                "[ -f \"$here/break\" ] && { echo 'No room.' >&2; exit 1; }\n"
                "touch \"$here/has\"\n"));
        QObject *flathub = singleton("Flathub");
        QObject *jobs = singleton("Jobs");
        const auto install = [flathub] {
            QVERIFY(QMetaObject::invokeMethod(flathub, "install",
                                              Q_ARG(QString, "org.example.Game")));
        };

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "dismiss"));

        // An icon at once, with a circle as far as it has come.
        install();
        QTRY_VERIFY(find("app-Game"));
        QTRY_COMPARE(flathub->property("percent").toInt(), 30);
        QTRY_COMPARE(find("progress-Game")->property("percent").toInt(), 30);
        QTest::qWait(300);
        // Pressing it opens nothing; by the bird it says how far it has come.
        clickApp("app-Game");
        QCOMPARE(opened(), "");
        QCOMPARE(text("appName"), "Adding Game · 30%");
        screenshot("installing");

        // Shutting down asks first.
        QVERIFY(QMetaObject::invokeMethod(m_window, "powerChosen",
                                          Q_ARG(QVariant, QVariant(QStringLiteral("shutdown")))));
        QTRY_COMPARE(focused(), "waitForJob");
        QVERIFY(text("busyExplanation").startsWith("Adding Game is not finished."));
        screenshot("shutdown-while-installing");
        press(Qt::Key_Return);
        QVERIFY(!visible("busySheet"));

        touch("go");
        QTRY_COMPARE(text("noticeCardText"), "Game is ready.");
        QVERIFY(visible("noticeCard"));
        QTRY_VERIFY(find("app-Game") && !find("progress-Game"));
        QCOMPARE(flathub->property("percent").toInt(), -1);
        screenshot("installed");

        // What the app has left in the home folder: the cache goes with it, the settings stay.
        const QString left = QDir::homePath() + "/.var/app/org.example.Game";
        QVERIFY(QDir().mkpath(left + "/cache/thumbs"));
        QVERIFY(QDir().mkpath(left + "/config"));
        QFile saved(left + "/cache/thumbs/one");
        QVERIFY(saved.open(QIODevice::WriteOnly));
        saved.write("x");
        saved.close();
        QFile settings(left + "/config/settings");
        QVERIFY(settings.open(QIODevice::WriteOnly));
        settings.write("y");
        settings.close();
        QVERIFY(QMetaObject::invokeMethod(flathub, "remove", Q_ARG(QString, "org.example.Game")));
        QFile::remove(here + "/has");
        QTRY_COMPARE(text("noticeCardText"), "Game is removed.");
        QTRY_VERIFY(!find("app-Game"));
        QVERIFY(!QDir(left + "/cache").exists());
        QVERIFY(QFile::exists(left + "/config/settings"));

        // What did not work stays, until it is tried again or taken away.
        touch("break");
        install();
        QTRY_VERIFY(find("app-Game"));
        touch("go");
        QTRY_COMPARE(text("noticeCardText"), "Game could not be added.");
        QTRY_VERIFY(find("progress-Game") && find("progress-Game")->property("failed").toBool());
        settle(300);
        screenshot("install-failed");
        clickApp("app-Game");
        QTRY_COMPARE(focused(), "retryFailed");
        screenshot("install-failed-sheet");
        QFile::remove(here + "/break");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("progress-Game") && !find("progress-Game")->property("failed").toBool());
        touch("break");
        touch("go");
        QTRY_VERIFY(find("progress-Game") && find("progress-Game")->property("failed").toBool());
        QTest::qWait(300);
        clickApp("app-Game");
        QTRY_COMPARE(focused(), "retryFailed");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "removeFailed");
        press(Qt::Key_Return);
        QTRY_VERIFY(!find("app-Game"));
        QFile::remove(here + "/break");

        // A started app has a circle that goes round until a window shows. It
        // brings a picture of its own, and is new until it is opened.
        const QString icons = QDir::homePath() + "/.local/share/flatpak/exports/share/icons/hicolor/scalable/apps";
        QVERIFY(QDir().mkpath(icons));
        QFile picture(icons + "/org.example.Game.svg");
        QVERIFY(picture.open(QIODevice::WriteOnly));
        picture.write("<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'>"
                      "<rect width='8' height='8' fill='#397b70'/></svg>");
        picture.close();
        touch("go");
        install();
        QTRY_VERIFY(find("app-Game") && !find("progress-Game"));
        QTRY_VERIFY(find("new-Game-0"));
        QTest::qWait(300);
        clickApp("app-Game");
        QTRY_VERIFY(!find("new-Game-0"));
        QTRY_VERIFY(find("progress-Game"));
        QCOMPARE(find("progress-Game")->property("percent").toInt(), -1);
        QCOMPARE(text("appName"), "Starting Game…");
        screenshot("starting");
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        others->update(901, "game", "Game", true);
        QTRY_VERIFY(!find("progress-Game"));
        // In the list of open apps it has its own picture, as in the ring.
        QVariant entries;
        QVERIFY(QMetaObject::invokeMethod(m_window, "openEntries", Q_RETURN_ARG(QVariant, entries)));
        QString shown;
        for (const QVariant &entry : entries.toList()) {
            if (entry.toMap().value("name") == "Game")
                shown = entry.toMap().value("picture").toString();
        }
        QVERIFY2(shown.startsWith("image://round/"), qPrintable(shown));
        others->remove(901);
        QFile::remove(picture.fileName());
        QTRY_VERIFY(!others->inFront());

        QFile::remove(here + "/has");
        QVERIFY(QMetaObject::invokeMethod(flathub, "refresh"));
        QTRY_VERIFY(!find("app-Game"));
        dismissNotices();

        // Debian's: shown once the password is accepted, with what apt says.
        qputenv("ALBATROSS_PACKAGES", program("packages", wait +
                "case $1 in\n"
                "list) [ -f \"$here/has-deb\" ] && printf 'sketch\\t2.0\\t\\n' ;;\n"
                "install) read -r password; read -r name\n"
                "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                "    echo begun; echo 'dlstatus:1:100:x'; echo 'pmstatus:sketch:50.5:x'\n"
                "    wait_for go; touch \"$here/has-deb\"; echo 'installed sketch' ;;\n"
                "esac\nexit 0\n"));
        QObject *packages = singleton("Packages");
        const auto add = [packages](const char *password) {
            QVERIFY(QMetaObject::invokeMethod(packages, "install", Q_ARG(QString, "sketch"),
                                              Q_ARG(QString, password)));
        };
        add("wrong");
        QTRY_COMPARE(packages->property("problem").toString(), "Wrong password.");
        QTRY_COMPARE(packages->property("working").toString(), "");
        QVERIFY(!find("app-sketch"));
        QTRY_VERIFY(!visible("noticeCard"));
        add("secret");
        QTRY_VERIFY(find("app-sketch"));
        QTRY_COMPARE(packages->property("percent").toInt(), 75);
        touch("go");
        QTRY_COMPARE(text("noticeCardText"), "sketch is ready.");
        QCOMPARE(packages->property("problem").toString(), "");

        QFile::remove(here + "/has-deb");
        QVERIFY(QMetaObject::invokeMethod(packages, "refresh"));
        QTRY_VERIFY(packages->property("installed").toList().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "dismiss"));
        qunsetenv("ALBATROSS_PACKAGES");
        qunsetenv("ALBATROSS_FLATPAK_INSTALL");
        qunsetenv("ALBATROSS_FLATPAK");
    }

    // An app chosen while another is being added waits for its turn, and can be taken out
    // of the queue before it begins.
    void aSecondAppIsQueued()
    {
        const QString here = m_home.path() + "/queue";
        QVERIFY(QDir().mkpath(here));
        const auto program = [&here](const QString &name, const QByteArray &body) {
            QFile file(here + "/" + name);
            if (!file.open(QIODevice::WriteOnly))
                return QByteArray();
            file.write("#!/bin/sh\nhere=$(dirname \"$0\")\n" + body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return file.fileName().toLocal8Bit();
        };
        const auto touch = [&here](const QString &name) {
            QFile file(here + "/" + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        const auto read = [&here](const char *name) {
            QFile file(here + "/" + name);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        // Waits until the test lets it go on.
        const QByteArray wait = "wait_for() { i=0; while [ ! -f \"$here/$1\" ] && [ $i -lt 400 ]; "
                                "do sleep 0.05; i=$((i + 1)); done; rm -f \"$here/$1\"; }\n";
        qputenv("ALBATROSS_FLATPAK", program("flatpak",
                "case $1 in\n"
                "list) for app in Game Paint; do [ -f \"$here/has-$app\" ] && "
                "printf 'org.example.%s\\t%s\\t1.0\\t5 MB\\n' \"$app\" \"$app\"; done ;;\n"
                "search) printf 'org.example.Game\\tGame\\tPlay\\norg.example.Paint\\tPaint\\tDraw\\n' ;;\n"
                "esac\nexit 0\n"));
        qputenv("ALBATROSS_FLATPAK_INSTALL", program("installer", wait +
                "name=${1##*.}\necho \"$1\" >> \"$here/order\"\nwait_for \"go-$name\"\n"
                "touch \"$here/has-$name\"\n"));
        QObject *flathub = singleton("Flathub");
        const auto queued = [flathub] { return flathub->property("queued").toList().size(); };

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        const QVariant store = QVariantMap{{"name", "Flathub"}, {"view", "apps"}, {"store", "flathub"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, store)));
        QTRY_COMPARE(focused(), "storeSearch");
        type("a");
        press(Qt::Key_Return);
        // Both, not only what an earlier search left.
        QTRY_VERIFY(find("act-org.example.Game") && find("act-org.example.Paint"));

        // The second is queued while the first is being added.
        clickItem("act-org.example.Game");
        QTRY_COMPARE(text("act-org.example.Game"), "Installing…");
        clickItem("act-org.example.Paint");
        QTRY_COMPARE(queued(), 1);
        QMetaObject::invokeMethod(find("storeSearch"), "forceActiveFocus");
        QTest::mouseMove(m_window, QPoint(5, m_window->height() - 5));
        QTRY_COMPARE(text("act-org.example.Paint"), "Queued");
        QVERIFY(!find("act-org.example.Paint")->property("danger").toBool());
        // With the keyboard on it, it offers to be taken out of the queue.
        QMetaObject::invokeMethod(find("act-org.example.Paint"), "forceActiveFocus");
        QTRY_COMPARE(text("act-org.example.Paint"), "Cancel");
        QVERIFY(find("act-org.example.Paint")->property("danger").toBool());
        settle(200);
        screenshot("store-queued");
        press(Qt::Key_Return);
        QTRY_COMPARE(queued(), 0);
        QCOMPARE(text("act-org.example.Paint"), "Install");
        press(Qt::Key_Return);
        QTRY_COMPARE(queued(), 1);

        // On the home screen it waits, faint and without a circle.
        closeWithEscape();
        QTRY_VERIFY(find("app-Paint"));
        QTest::qWait(300);
        clickApp("app-Paint");
        QCOMPARE(opened(), "");
        QCOMPARE(text("appName"), "Queued: Paint");
        QVERIFY(!find("progress-Paint"));
        QVERIFY(find("progress-Game"));
        screenshot("home-queued");

        // Its turn comes by itself when the one before is ready.
        touch("go-Game");
        QTRY_COMPARE(text("noticeCardText"), "Game is ready.");
        QTRY_COMPARE(flathub->property("working").toString(), "org.example.Paint");
        QCOMPARE(queued(), 0);
        QTRY_VERIFY(find("progress-Paint"));
        touch("go-Paint");
        QTRY_COMPARE(text("noticeCardText"), "Paint is ready.");
        QCOMPARE(read("order"), "org.example.Game\norg.example.Paint\n");
        for (const char *name : {"has-Game", "has-Paint", "order"})
            QFile::remove(here + "/" + name);
        QVERIFY(QMetaObject::invokeMethod(flathub, "refresh"));
        QTRY_VERIFY(!find("app-Paint") && !find("app-Game"));
        dismissNotices();

        // Debian's queue is installed with the password already given.
        qputenv("ALBATROSS_PACKAGES", program("packages", wait +
                "case $1 in\n"
                "list) for name in sketch inkdrop; do [ -f \"$here/has-$name\" ] && "
                "printf '%s\\t2.0\\t\\n' \"$name\"; done ;;\n"
                "install) read -r password; read -r name\n"
                "    [ -f \"$here/slow\" ] && wait_for check\n"
                "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                "    echo begun; echo \"$name\" >> \"$here/order\"\n"
                "    wait_for \"go-$name\"; touch \"$here/has-$name\" ;;\n"
                "esac\nexit 0\n"));
        QObject *packages = singleton("Packages");
        const auto debianQueued = [packages] { return packages->property("queued").toList().size(); };
        QVERIFY(QMetaObject::invokeMethod(packages, "install", Q_ARG(QString, "sketch"),
                                          Q_ARG(QString, "secret")));
        QTRY_VERIFY(packages->property("begun").toBool());
        QVERIFY(QMetaObject::invokeMethod(packages, "enqueue", Q_ARG(QString, "inkdrop")));
        QCOMPARE(debianQueued(), 1);
        QTRY_VERIFY(find("app-inkdrop"));
        touch("go-sketch");
        QTRY_COMPARE(text("noticeCardText"), "sketch is ready.");
        QTRY_COMPARE(packages->property("working").toString(), "inkdrop");
        QCOMPARE(debianQueued(), 0);
        touch("go-inkdrop");
        QTRY_COMPARE(text("noticeCardText"), "inkdrop is ready.");
        QCOMPARE(read("order"), "sketch\ninkdrop\n");
        dismissNotices();

        // A wrong password would not do for the queue either: it is given up, and told.
        touch("slow");
        QVERIFY(QMetaObject::invokeMethod(packages, "install", Q_ARG(QString, "notes"),
                                          Q_ARG(QString, "wrong")));
        QVERIFY(QMetaObject::invokeMethod(packages, "enqueue", Q_ARG(QString, "pad")));
        QCOMPARE(debianQueued(), 1);
        QFile::remove(here + "/slow");
        touch("check");
        QTRY_COMPARE(text("noticeCardText"), "pad could not be added.");
        QCOMPARE(debianQueued(), 0);
        QCOMPARE(packages->property("problem").toString(), "Wrong password.");
        QCOMPARE(read("order"), "sketch\ninkdrop\n");
        QVERIFY(QMetaObject::invokeMethod(singleton("Jobs"), "forget", Q_ARG(QVariant, "debian:pad")));

        for (const char *name : {"has-sketch", "has-inkdrop", "order"})
            QFile::remove(here + "/" + name);
        QVERIFY(QMetaObject::invokeMethod(packages, "refresh"));
        QTRY_VERIFY(packages->property("installed").toList().isEmpty());
        dismissNotices();
        qunsetenv("ALBATROSS_PACKAGES");
        qunsetenv("ALBATROSS_FLATPAK_INSTALL");
        qunsetenv("ALBATROSS_FLATPAK");
    }

    // Icons that others have made are of every shape, and are made round.
    void theIconsOfOtherAppsAreMadeRound()
    {
        QImage square(64, 64, QImage::Format_ARGB32);
        square.fill(Qt::red);
        QImage made = RoundIcons::rounded(square, 64);
        QCOMPARE(made.pixelColor(2, 2).alpha(), 0); // Nothing outside the circle.
        QCOMPARE(made.pixelColor(32, 2), QColor(Qt::red));

        // A narrow one is put whole on a light disc.
        QImage narrow(64, 64, QImage::Format_ARGB32);
        narrow.fill(Qt::transparent);
        QPainter painter(&narrow);
        painter.fillRect(24, 0, 16, 64, Qt::red);
        painter.end();
        made = RoundIcons::rounded(narrow, 64);
        QCOMPARE(made.pixelColor(2, 2).alpha(), 0);
        QCOMPARE(made.pixelColor(32, 32), QColor(Qt::red));
        QCOMPARE(made.pixelColor(10, 32), QColor(0xf0, 0xec, 0xe6));
        QCOMPARE(made.pixelColor(32, 2), QColor(0xf0, 0xec, 0xe6));
    }

    // To the right in Diggy is the chosen file: a picture is shown, and of every
    // file what there is to tell. A file that Albatross cannot open itself is
    // handed to an app chosen with "Open with…", which is remembered.
    void theChosenFileIsPreviewedAndCanBeOpenedInAnotherApp()
    {
        const QString look = m_root + "/Look";
        QVERIFY(QDir().mkpath(look));
        QImage picture(40, 30, QImage::Format_RGB32);
        picture.fill(Qt::darkGreen);
        QVERIFY(picture.save(look + "/photo.png"));
        writeFile("Look/a.drawio", QByteArray(2500, 'x'));
        writeFile("Look/b.drawio", "b");
        writeFile("Look/c.xyz", "c");
        writeFile("Look/d.pdf", "d");
        writeFile("Look/not a picture.png", "words");

        // Stand-ins for flatpak, Debian's apps and the browser, which write down
        // what they were asked.
        const QString here = m_home.path() + "/openers";
        QVERIFY(QDir().mkpath(here));
        const auto program = [&here](const QString &name, const QByteArray &body) {
            QFile file(here + "/" + name);
            if (!file.open(QIODevice::WriteOnly))
                return QString();
            file.write("#!/bin/sh\nhere=$(dirname \"$0\")\n" + body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return file.fileName();
        };
        const auto asked = [&here](const QString &log) {
            QFile file(here + "/" + log);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        // Web in the ring starts Firefox without a page, so that it opens with the
        // tabs it had, and not one more.
        {
            qputenv("ALBATROSS_BROWSER",
                    program("browser", "echo \"start $@\" >> \"$here/browser.log\"\n").toLocal8Bit());
            m_urls.clear();
            QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
            QTest::qWait(300);
            clickApp("app-Web");
            QTRY_COMPARE(asked("browser.log"), QString("start \n"));
            QVERIFY(m_urls.isEmpty());
            QFile::remove(here + "/browser.log");
            QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
            QTest::qWait(300);
        }
        const QString flatpak = program("flatpak",
                "echo \"$@\" >> \"$here/flatpak.log\"\n"
                "[ \"$1\" = list ] && [ ! -f \"$here/gone\" ] && "
                "printf 'org.example.Draw\\tDraw\\t1.0\\t5 MB\\n'\nexit 0\n");
        // A square picture, as drawio's: it has to come out round.
        QImage orange(128, 128, QImage::Format_ARGB32);
        orange.fill(QColor(0xf0, 0x87, 0x05));
        QVERIFY(orange.save(here + "/paint.png"));
        const QString editor = program("editor", "echo \"$@\" >> \"$here/editor.log\"\n");
        program("editor.desktop", "");
        QFile desktop(here + "/editor.desktop");
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        desktop.write("[Desktop Entry]\nType=Application\nName=Plain Editor\n"
                      "Exec=" + editor.toUtf8() + " --new %F\nIcon=" + here.toUtf8()
                      + "/paint.png\n");
        desktop.close();
        const QString packages = program("packages",
                "[ \"$1\" = list ] && [ ! -f \"$here/gone\" ] && "
                "printf 'editor\\t1.0\\t900\\tDebian\\teditor:%s\\n' \"$here/editor.desktop\"\nexit 0\n");
        qputenv("ALBATROSS_FLATPAK", flatpak.toLocal8Bit());
        qputenv("ALBATROSS_PACKAGES", packages.toLocal8Bit());
        qputenv("ALBATROSS_BROWSER",
                program("browser", "echo \"$@\" >> \"$here/browser.log\"\n").toLocal8Bit());
        QVERIFY(QMetaObject::invokeMethod(singleton("Flathub"), "refresh"));
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "refresh"));
        QTRY_COMPARE(singleton("Flathub")->property("installed").toList().size(), 1);
        QTRY_COMPARE(singleton("Packages")->property("installed").toList().size(), 1);

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Files and folders");
        QObject *view = find("files");
        QVERIFY(view);
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, look)));
        QTRY_VERIFY(find("row-photo.png"));
        QTest::qWait(300);
        QVERIFY(visible("previewHint"));

        // A picture is shown, with its size. It too can be opened in another app.
        clickItem("row-photo.png");
        QTRY_VERIFY(visible("previewPicture"));
        QCOMPARE(text("preview-Kind"), "Picture");
        QCOMPARE(text("preview-Width × height"), "40 × 30");
        QVERIFY(visible("openWithButton"));
        QVERIFY(!visible("openButton"));
        settle(300);
        screenshot("preview-picture");
        // What only calls itself a picture is not shown as one.
        clickItem("row-not a picture.png");
        QVERIFY(!visible("previewPicture"));

        // Of other files, what there is to tell.
        clickItem("row-a.drawio");
        QVERIFY(!visible("previewPicture"));
        QCOMPARE(text("preview-Kind"), "DRAWIO file");
        QCOMPARE(text("preview-Size"), "3 KB");
        QVERIFY(text("previewNote").contains("Open with"));
        screenshot("preview-file");

        // The keyboard: Enter on the file goes to "Open with…", and Enter in the
        // list of apps opens it there.
        QVERIFY(QMetaObject::invokeMethod(find("fileList"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QCOMPARE(focused(), "openWithButton");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "openWith-Web");
        QVERIFY(find("openWith-Web"));
        QVERIFY(find("openWith-Draw"));
        QVERIFY(find("openWith-Plain Editor"));
        settle(300);
        screenshot("open-with");
        press(Qt::Key_Escape); // Closes the list, not Diggy.
        QCOMPARE(opened(), "Files and folders");
        QVERIFY(!visible("openList"));
        clickItem("openWithButton");
        QTRY_COMPARE(focused(), "openWith-Web");
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_VERIFY(asked("flatpak.log").contains("run --user org.example.Draw " + look + "/a.drawio"));
        QVERIFY(asked("flatpak.log").indexOf("override --user") < asked("flatpak.log").indexOf("run --user"));
        QVERIFY(settingsContain("openWith="));

        // Remembered for the ending: the next such file has Open.
        clickItem("row-b.drawio");
        QVERIFY(visible("openButton"));
        QVERIFY(visible("openWithButton"));
        QCOMPARE(text("previewNote"), "Opens in Draw.");
        screenshot("preview-remembered");
        clickItem("openButton");
        QTRY_VERIFY(asked("flatpak.log").contains("run --user org.example.Draw " + look + "/b.drawio"));
        // But not for other endings.
        clickItem("row-c.xyz");
        QVERIFY(!visible("openButton"));

        // An app from Debian gets the file where its command says.
        clickItem("openWithButton");
        QTRY_VERIFY(find("openWith-Plain Editor"));
        QTest::qWait(300);
        clickItem("openWith-Plain Editor");
        QTRY_COMPARE(asked("editor.log"), "--new " + look + "/c.xyz\n");

        // And the browser the file.
        clickItem("row-d.pdf");
        QCOMPARE(text("preview-Kind"), "PDF");
        clickItem("openWithButton");
        QTRY_VERIFY(find("openWith-Web"));
        QTest::qWait(300);
        clickItem("openWith-Web");
        QTRY_COMPARE(asked("browser.log"), look + "/d.pdf\n");

        // Nothing outside the document area is handed over or told about.
        bool started = true;
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "openFile", Q_RETURN_ARG(bool, started),
                                          Q_ARG(QString, "editor"), Q_ARG(QString, m_outside + "/secret.txt")));
        QVERIFY(!started);
        QVariantMap told;
        QObject *model = view->property("folderModel").value<QObject *>();
        QVERIFY(QMetaObject::invokeMethod(model, "details", Q_RETURN_ARG(QVariantMap, told),
                                          Q_ARG(QString, m_outside + "/secret.txt")));
        QVERIFY(told.isEmpty());

        // The pencil after the name renames, and the file stays chosen.
        clickItem("renameButton");
        QTRY_COMPARE(focused(), "nameInput");
        type("e");
        press(Qt::Key_Return);
        QTRY_VERIFY(QFile::exists(look + "/e"));
        QTRY_COMPARE(text("previewName"), "e");
        QTRY_VERIFY(find("row-e"));
        QTest::qWait(300);

        // Without the apps, what was remembered gives no Open.
        QFile gone(here + "/gone");
        QVERIFY(gone.open(QIODevice::WriteOnly));
        gone.close();
        QVERIFY(QMetaObject::invokeMethod(singleton("Flathub"), "refresh"));
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "refresh"));
        QTRY_VERIFY(singleton("Flathub")->property("installed").toList().isEmpty());
        QTRY_VERIFY(singleton("Packages")->property("installed").toList().isEmpty());
        clickItem("row-a.drawio");
        QVERIFY(!visible("openButton"));

        singleton("Prefs")->setProperty("openWith", "{}");
        qunsetenv("ALBATROSS_FLATPAK");
        qunsetenv("ALBATROSS_PACKAGES");
        qputenv("ALBATROSS_BROWSER", "none");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QDir(look).removeRecursively());
    }

    // The script that does it as administrator checks before it does anything.
    // A program from Flathub that wants to open or save a file gets Albatross's
    // window for it, in the document area and nowhere else.
    void programsOpenAndSaveFilesInAlbatrossDialog()
    {
        QObject *chooser = singleton("FileChooser");
        QSignalSpy finished(chooser, SIGNAL(finished(int,int,QStringList)));
        // A folder of its own, so that what is looked for is in view of the list.
        const QString here = m_root + "/Portal test";
        QVERIFY(QDir(m_root).mkpath("Portal test/Sub"));
        const auto write = [&here](const QString &name) {
            QFile file(here + '/' + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("x");
        };
        write("draw.drawio");
        write("notes.txt");
        write("Sub/inner.drawio");
        const auto ask = [chooser](const QVariantMap &request) {
            int id = 0;
            QMetaObject::invokeMethod(chooser, "ask", Q_RETURN_ARG(int, id),
                                      Q_ARG(QVariantMap, request));
            return id;
        };
        const auto uri = [&here](const QString &name) {
            return QUrl::fromLocalFile(here + '/' + name).toString(QUrl::FullyEncoded);
        };
        const QVariantList filters{
            QVariantMap{{"name", "Diagrams"}, {"patterns", QStringList{"*.drawio"}}},
            QVariantMap{{"name", "All files"}, {"patterns", QStringList{"*"}}}};

        // A folder outside the document area is not shown. The window starts at
        // the top of the area instead.
        ask({{"kind", "open"}, {"folder", "/etc"}});
        QTRY_VERIFY(visible("portalSheet"));
        QCOMPARE(find("portalSheet")->property("folder").toString(), m_root);
        press(Qt::Key_Escape);
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(finished.last().at(1).toInt(), 1);
        QTRY_VERIFY(!visible("portalSheet"));

        // Opening: only what the filter lets through, and a folder to go into.
        const int open = ask({{"kind", "open"}, {"appId", "com.example.Draw"}, {"title", "Open diagram"},
                              {"filters", filters}, {"filter", 0}, {"folder", here}});
        QTRY_VERIFY(visible("portalSheet"));
        QTRY_VERIFY(visible("portalRow-draw.drawio"));
        QVERIFY(!find("portalRow-notes.txt"));
        QVERIFY(find("portalRow-Sub"));
        QCOMPARE(text("portalOk"), "Open");
        settle(300);
        screenshot("portal-open");
        QVERIFY(QMetaObject::invokeMethod(find("portalType"), "pick", Q_ARG(QVariant, 1)));
        QTRY_VERIFY(visible("portalRow-notes.txt"));
        QVERIFY(QMetaObject::invokeMethod(find("portalType"), "pick", Q_ARG(QVariant, 0)));
        QTRY_VERIFY(!find("portalRow-notes.txt"));
        QTest::qWait(600);
        clickItem("portalRow-Sub");
        QTRY_VERIFY(visible("portalRow-inner.drawio"));
        QTest::qWait(600);
        clickItem("crumb-Portal test");
        QTRY_VERIFY(visible("portalRow-draw.drawio"));
        QTest::qWait(600);
        clickItem("portalOk"); // Nothing is chosen yet.
        QVERIFY(visible("portalSheet"));
        QVERIFY(text("portalProblem").contains("Choose"));
        QCOMPARE(finished.count(), 1);
        QTest::qWait(600);
        clickItem("portalRow-draw.drawio");
        QTest::qWait(600);
        clickItem("portalOk");
        QCOMPARE(finished.count(), 2);
        QCOMPARE(finished.last().at(0).toInt(), open);
        QCOMPARE(finished.last().at(1).toInt(), 0);
        QCOMPARE(finished.last().at(2).toStringList(), QStringList{uri("draw.drawio")});
        QTRY_VERIFY(!visible("portalSheet"));

        // Saving: the name is asked for, and writing over a file is warned about.
        ask({{"kind", "save"}, {"appId", "com.example.Draw"}, {"name", "draw.drawio"}, {"folder", here}});
        QTRY_VERIFY(visible("portalName"));
        QCOMPARE(find("portalNameInput")->property("text").toString(), "draw.drawio");
        QCOMPARE(text("portalOk"), "Save");
        // A second click soon after the first is a double click, which a button ignores.
        QTest::qWait(600);
        clickItem("portalOk");
        QCOMPARE(finished.count(), 2);
        QVERIFY(text("portalProblem").contains("there already"));
        QCOMPARE(text("portalOk"), "Write over it");
        settle(300);
        screenshot("portal-save");
        QTest::qWait(600);
        clickItem("portalOk");
        QCOMPARE(finished.count(), 3);
        QCOMPARE(finished.last().at(2).toStringList(), QStringList{uri("draw.drawio")});
        QTRY_VERIFY(!visible("portalSheet"));

        // A new name goes straight through, also in a folder.
        ask({{"kind", "save"}, {"name", "Picture.drawio"}, {"folder", here + "/Sub"}});
        QTRY_VERIFY(visible("portalName"));
        QTest::qWait(600);
        clickItem("portalOk");
        QCOMPARE(finished.count(), 4);
        QCOMPARE(finished.last().at(2).toStringList(), QStringList{uri("Sub/Picture.drawio")});
        QTRY_VERIFY(!visible("portalSheet"));

        // Esc says no, and a program that is asked twice is answered one by one.
        const int first = ask({{"kind", "open"}, {"folder", here}});
        const int second = ask({{"kind", "open"}, {"folder", here}});
        QTRY_VERIFY(visible("portalSheet"));
        press(Qt::Key_Escape);
        QTRY_COMPARE(finished.count(), 5);
        QCOMPARE(finished.last().at(0).toInt(), first);
        QCOMPARE(finished.last().at(1).toInt(), 1);
        QTRY_VERIFY(visible("portalSheet"));
        press(Qt::Key_Escape);
        QTRY_COMPARE(finished.count(), 6);
        QCOMPARE(finished.last().at(0).toInt(), second);
        QTRY_VERIFY(!visible("portalSheet"));

        // Nothing outside the document area is ever handed out.
        const int outside = ask({{"kind", "open"}, {"folder", here}});
        QTRY_VERIFY(visible("portalSheet"));
        QVERIFY(QMetaObject::invokeMethod(chooser, "answer", Q_ARG(int, outside),
                                          Q_ARG(QStringList, QStringList{"/etc/passwd"})));
        QCOMPARE(finished.last().at(1).toInt(), 1);
        QVERIFY(finished.last().at(2).toStringList().isEmpty());
        QTRY_VERIFY(visible("portalSheet")); // The window waits for its own answer.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("portalSheet"));
        QDir(here).removeRecursively();
    }

    // "Show in folder" in the downloads of Firefox shows the file in Diggy,
    // chosen in its folder. Only a file on this computer that is there.
    void showInFolderOpensDiggyWithTheFileChosen()
    {
        const QString here = m_root + "/Show test";
        QVERIFY(QDir(m_root).mkpath("Show test"));
        const QString path = here + "/Spotify Setup.exe";
        {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("x");
        }
        QObject *shower = singleton("ShowInFolder");
        QSignalSpy asked(shower, SIGNAL(asked(QString)));
        const QString gone = QUrl::fromLocalFile(here + "/gone.exe").toString();
        const QString found = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
        QVERIFY(QMetaObject::invokeMethod(
                shower, "show",
                Q_ARG(QStringList, QStringList({"https://example.com/a.exe", gone, found}))));
        QCOMPARE(asked.count(), 1);
        QCOMPARE(asked.last().at(0).toString(), path);
        QTRY_COMPARE(opened(), "Files and folders");
        QTRY_COMPARE(find("files")->property("currentPath").toString(), here);
        QCOMPARE(find("files")->property("selected").toString(), path);

        // A folder is opened.
        backHome();
        QVERIFY(QMetaObject::invokeMethod(
                shower, "show", Q_ARG(QStringList, QStringList{QUrl::fromLocalFile(m_root).toString()})));
        QTRY_COMPARE(find("files")->property("currentPath").toString(), m_root);
        backHome();
        QDir(here).removeRecursively();
    }

    // The same on the session bus, as the portal asks. It needs a bus and
    // gdbus, so it is only run where there are both: on Linux with dbus-run-session,
    // on the Mac with a dbus-daemon of one's own that listens on a socket, and
    // DBUS_SESSION_BUS_ADDRESS set.
    void theBusAsksTheDialogAndGetsTheAnswer()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("There is no session bus.");
        const QString gdbus = QStandardPaths::findExecutable("gdbus");
        if (gdbus.isEmpty())
            QSKIP("gdbus is missing.");
        QTRY_VERIFY(QDBusConnection::sessionBus().interface()->isServiceRegistered(
                "org.freedesktop.impl.portal.desktop.albatross"));
        const QString here = m_root + "/Bus test";
        QVERIFY(QDir(m_root).mkpath("Bus test"));
        const auto call = [&](const QString &method, const QString &options, const QString &handle) {
            auto *process = new QProcess(this);
            process->start(gdbus, {"call", "--session", "--dest",
                                   "org.freedesktop.impl.portal.desktop.albatross",
                                   "--object-path", "/org/freedesktop/portal/desktop",
                                   "--method", "org.freedesktop.impl.portal.FileChooser." + method,
                                   handle, "com.jgraph.drawio.desktop", "x11:1", "Save as", options});
            return process;
        };
        const QString options = "{'modal': <true>, 'current_name': <'plan.drawio'>, "
                                "'filters': <[('draw.io', [(uint32 0, '*.drawio'), (uint32 1, 'image/png')])]>, "
                                "'current_filter': <('draw.io', [(uint32 0, '*.drawio')])>, "
                                "'accept_label': <'_Save'>, "
                                "'choices': <[('enc', 'Encoding', [('utf8', 'UTF-8'), ('l1', 'Latin-1')], 'utf8')]>, "
                                "'current_folder': <b'" + here + "'>}";
        QProcess *save = call("SaveFile", options, "/org/freedesktop/portal/desktop/request/1_1/t1");
        QTRY_VERIFY(visible("portalName"));
        QCOMPARE(find("portalNameInput")->property("text").toString(), "plan.drawio");
        QCOMPARE(find("portalSheet")->property("folder").toString(), here);
        QCOMPARE(text("portalOk"), "Save"); // "_Save" as GTK writes it.
        QTest::qWait(600);
        clickItem("portalOk");
        QTRY_VERIFY_WITH_TIMEOUT(save->state() == QProcess::NotRunning, 10000);
        const QString answer = QString::fromUtf8(save->readAllStandardOutput());
        QVERIFY2(answer.contains("uint32 0") && answer.contains("plan.drawio"), qPrintable(answer));
        QTRY_VERIFY(!visible("portalSheet"));
        delete save;

        // Said no, and given up by the program.
        QProcess *open = call("OpenFile", "{'multiple': <true>}", "/org/freedesktop/portal/desktop/request/1_1/t2");
        QTRY_VERIFY(visible("portalSheet"));
        QTest::qWait(300);
        press(Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(open->state() == QProcess::NotRunning, 10000);
        QVERIFY2(QString::fromUtf8(open->readAllStandardOutput()).contains("uint32 1"), "no");
        delete open;
        QTRY_VERIFY(!visible("portalSheet"));
        QDir(here).removeRecursively();
    }

    void theDebianScriptRefusesWhatItShould()
    {
        const auto run = [](const QStringList &arguments) {
            QProcess process;
            process.setStandardInputFile(QProcess::nullDevice());
            process.start("/bin/sh", QStringList{ALBATROSS_SOURCE "/distro/package/packages"}
                                                  + arguments);
            process.waitForFinished(30000);
            return QPair<int, QString>(process.exitCode(),
                                       QString::fromUtf8(process.readAllStandardOutput()));
        };
        const QString searchFor = "Search for words, in small letters and numbers.\n";
        QCOMPARE(run({"search", "Paint"}), qMakePair(1, searchFor));
        QCOMPARE(run({"search", "-o"}), qMakePair(1, searchFor));
        QCOMPARE(run({"search", "paint -o"}), qMakePair(1, searchFor));
        QCOMPARE(run({"search", "paint;ls"}), qMakePair(1, searchFor));
        QCOMPARE(run({"search", ""}), qMakePair(1, QString("Type what you are looking for.\n")));
        // Installing and removing is for the administrator, after the owner's password.
        const QString administrator = "This has to be run as administrator.\n";
        for (const char *command : {"install", "remove", "update"})
            QCOMPARE(run({command}), qMakePair(1, administrator));
        QCOMPARE(run({"dictionary"}), qMakePair(1, administrator));
        QCOMPARE(run({"format"}),
                 qMakePair(1, QString("Use: packages search, list, update, install, remove, "
                                      "dictionaries or dictionary.\n")));
        // Pictures come from AppStream's data: the 128 pixel one if it is there,
        // otherwise the 64 pixel one, and nothing for an app without any.
        const QString catalog = m_outside + "/catalog";
        QVERIFY(QDir().mkpath(catalog + "/yaml"));
        QVERIFY(QDir().mkpath(catalog + "/icons/debian-trixie-main/64x64"));
        QVERIFY(QDir().mkpath(catalog + "/icons/debian-trixie-main/128x128"));
        const char *yaml = "---\nFile: DEP-11\nOrigin: debian-trixie-main\n"
                           "---\nType: desktop-application\nPackage: paint\nIcon:\n  cached:\n"
                           "  - name: paint.png\n    width: 64\n    height: 64\n"
                           "  - name: paint.png\n    width: 128\n    height: 128\n  stock: paint\n"
                           "---\nType: desktop-application\nPackage: plain\nIcon:\n  cached:\n"
                           "  - name: plain.png\n    width: 64\n    height: 64\n"
                           "---\nType: desktop-application\nPackage: bare\n";
        QProcess zip;
        zip.setStandardOutputFile(catalog + "/yaml/main.yml.gz");
        zip.start("/usr/bin/gzip", {"-c"});
        zip.write(yaml);
        zip.closeWriteChannel();
        QVERIFY(zip.waitForFinished(10000));
        for (const char *file : {"/icons/debian-trixie-main/64x64/paint.png",
                                 "/icons/debian-trixie-main/128x128/paint.png",
                                 "/icons/debian-trixie-main/64x64/plain.png"}) {
            QFile picture(catalog + file);
            QVERIFY(picture.open(QIODevice::WriteOnly));
        }
        qputenv("ALBATROSS_CATALOG", catalog.toLocal8Bit());
        QProcess pictures;
        pictures.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/packages", "pictures"});
        pictures.write("paint\tDraws\nplain\tPlain\nbare\tNothing\nother\tNo data\n");
        pictures.closeWriteChannel();
        QVERIFY(pictures.waitForFinished(30000));
        QCOMPARE(QString::fromUtf8(pictures.readAllStandardOutput()),
                 "paint\tDraws\t" + catalog + "/icons/debian-trixie-main/128x128/paint.png\n"
                 "plain\tPlain\t" + catalog + "/icons/debian-trixie-main/64x64/plain.png\n"
                 "bare\tNothing\t\nother\tNo data\t\n");
        // A profile that is not an owner gets only apps with a window, never a
        // service such as openssh-server.
        QVERIFY(QFile::remove(catalog + "/yaml/main.yml.gz"));
        QProcess zipped;
        zipped.setStandardOutputFile(catalog + "/yaml/main.yml.gz");
        zipped.start("/usr/bin/gzip", {"-c"});
        zipped.write(QByteArray(yaml) + "---\nPackage: openssh-server\nType: service\n"
                     "---\nType: console-application\nPackage: htop\n");
        zipped.closeWriteChannel();
        QVERIFY(zipped.waitForFinished(10000));
        QProcess windows;
        windows.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/packages", "windows"});
        windows.write("paint\tDraws\nopenssh-server\tSecure shell\nhtop\tTop\nother\tNo data\n");
        windows.closeWriteChannel();
        QVERIFY(windows.waitForFinished(30000));
        QCOMPARE(QString::fromUtf8(windows.readAllStandardOutput()), "paint\tDraws\n");
        qunsetenv("ALBATROSS_CATALOG");
        // Without AppStream's data, nothing is let through.
        windows.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/packages", "windows"});
        windows.write("paint\tDraws\n");
        windows.closeWriteChannel();
        QVERIFY(windows.waitForFinished(30000));
        QCOMPARE(QString::fromUtf8(windows.readAllStandardOutput()), "");
    }

    // A computer with an Intel processor, Intel Wi-Fi and Intel's sound, and the
    // firmware of the ISO for many computers.
    void theFirmwareScriptKeepsWhatThisComputerUses()
    {
        const QString here = m_outside + "/firmware";
        QDir(here).removeRecursively();
        const auto write = [](const QString &path, const QByteArray &contents) {
            QDir().mkpath(QFileInfo(path).path());
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
        };
        const QString info = here + "/root/var/lib/dpkg/info/";
        // Each package's files, with the folders that hold them, as dpkg lists them.
        QVERIFY(write(info + "firmware-iwlwifi.list",
                      "/.\n/usr\n/usr/lib\n/usr/lib/firmware\n"
                      "/usr/lib/firmware/iwlwifi-cc-a0-72.ucode.xz\n"
                      "/usr/lib/firmware/intel\n/usr/lib/firmware/intel/ibt-11-5.sfi.xz\n"));
        QVERIFY(write(info + "firmware-sof-signed.list",
                      "/usr/lib/firmware/intel\n/usr/lib/firmware/intel/sof\n"
                      "/usr/lib/firmware/intel/sof/sof-cnl.ri.xz\n"));
        QVERIFY(write(info + "firmware-amd-graphics.list",
                      "/usr/lib/firmware/amdgpu\n/usr/lib/firmware/amdgpu/raven_gpu_info.bin.xz\n"));
        QVERIFY(write(info + "firmware-atheros.list",
                      "/usr/lib/firmware/ath10k/QCA6174/hw3.0/firmware-6.bin.xz\n"));
        QVERIFY(write(info + "firmware-realtek.list", "/usr/lib/firmware/rtl_nic/rtl8168h-2.fw.xz\n"));
        QVERIFY(write(info + "intel-microcode.list", "/usr/lib/firmware/intel-ucode/06-8e-0a\n"));
        QVERIFY(write(info + "amd64-microcode.list", "/usr/lib/firmware/amd-ucode/microcode_amd.bin\n"));
        QVERIFY(write(info + "firefox-esr.list", "/usr/lib/firefox-esr/firefox-esr\n"));
        // Started from the stick; the sound's firmware was loaded.
        QVERIFY(write(here + "/proc/cmdline",
                      "BOOT_IMAGE=/live/vmlinuz boot=live firmware_class.dyndbg=+p quiet\n"));
        QVERIFY(write(here + "/proc/cpuinfo", "processor\t: 0\nvendor_id\t: GenuineIntel\n"));
        QVERIFY(write(here + "/log", "Linux version 6.12\nsof-audio-pci-intel-cnl 0000:00:1f.3: "
                                     "Loading firmware from /lib/firmware/intel/sof/sof-cnl.ri.xz\n"));
        // The Wi-Fi's driver, which is in use, asks for a newer file than the one there is.
        QVERIFY(QDir().mkpath(here + "/sys/module/iwlwifi"));
        QVERIFY(QDir().mkpath(here + "/sys/bus/pci/devices/0000:00:14.3/driver"));
        QVERIFY(QFile::link("../../../../../module/iwlwifi",
                            here + "/sys/bus/pci/devices/0000:00:14.3/driver/module"));
        QVERIFY(write(here + "/bin/modinfo",
                      "#!/bin/sh\n[ \"$3\" != iwlwifi ] || echo iwlwifi-cc-a0-77.ucode\n"));
        QVERIFY(QFile::setPermissions(here + "/bin/modinfo",
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

        const auto run = [&](const QStringList &arguments) {
            QProcess process;
            QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
            environment.insert("PATH", here + "/bin:" + environment.value("PATH"));
            environment.insert("ALBATROSS_SYS", here + "/sys");
            environment.insert("ALBATROSS_PROC", here + "/proc");
            environment.insert("ALBATROSS_KERNEL_LOG", here + "/log");
            process.setProcessEnvironment(environment);
            process.setStandardInputFile(QProcess::nullDevice());
            process.start("/bin/sh", QStringList{ALBATROSS_SOURCE "/distro/package/firmware"}
                                                  + arguments);
            process.waitForFinished(30000);
            return QPair<int, QString>(process.exitCode(),
                                       QString::fromUtf8(process.readAllStandardOutput()));
        };
        // Wi-Fi, sound, Realtek and Intel's microcode are kept. The sound's folder
        // intel/ is not taken for Intel's Bluetooth, which also lies in intel/.
        QCOMPARE(run({"unneeded", here + "/root"}),
                 qMakePair(0, QString("firmware-amd-graphics\t0\nfirmware-atheros\t0\n"
                                      "amd64-microcode\t0\n")));
        // Without the driver, the Wi-Fi's firmware is kept only if it was loaded.
        QVERIFY(QFile::remove(here + "/sys/bus/pci/devices/0000:00:14.3/driver/module"));
        QCOMPARE(run({"unneeded", here + "/root"}).second,
                 "firmware-amd-graphics\t0\nfirmware-atheros\t0\nfirmware-iwlwifi\t0\n"
                 "amd64-microcode\t0\n");
        QVERIFY(write(here + "/log", "iwlwifi 0000:00:14.3: Loading firmware from "
                                     "/lib/firmware/updates/iwlwifi-cc-a0-72.ucode.zst\n"));
        QCOMPARE(run({"unneeded", here + "/root"}).second,
                 "firmware-amd-graphics\t0\nfirmware-atheros\t0\nfirmware-sof-signed\t0\n"
                 "amd64-microcode\t0\n");

        // Not started from the stick: nothing is known, and nothing is said to be unneeded.
        QVERIFY(write(here + "/proc/cmdline", "BOOT_IMAGE=/boot/vmlinuz root=/dev/sda2 quiet\n"));
        QCOMPARE(run({"unneeded", here + "/root"}),
                 qMakePair(1, QString("Which firmware this computer uses is only known when it "
                                      "was started from the stick.\n")));
        QCOMPARE(run({"unneeded", here + "/nothing"}),
                 qMakePair(1, QString("There is no Debian system in " + here + "/nothing.\n")));
        QCOMPARE(run({"remove", here + "/root"}),
                 qMakePair(1, QString("This has to be run as administrator.\n")));
        QCOMPARE(run({}), qMakePair(1, QString("Use: firmware unneeded [ROOT], or firmware remove ROOT.\n")));
        QDir(here).removeRecursively();
    }

    void theDebianScriptListsWhatWasInstalledByHand()
    {
        // Stand-ins for Debian's tools, and a computer with a little of each.
        const QString here = m_outside + "/by-hand";
        const QString apps = here + "/applications";
        QVERIFY(QDir().mkpath(apps));
        QVERIFY(QDir().mkpath(here + "/bin"));
        QVERIFY(QDir().mkpath(here + "/opt"));
        const auto write = [](const QString &path, const QByteArray &body) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        };
        const auto app = [&](const QString &path, const QByteArray &more = {}) {
            write(path, "[Desktop Entry]\nType=Application\nName=An app\nExec=true %U\n" + more
                        + "[Desktop Action new]\nNoDisplay=true\n");
        };
        // name, status, priority, section, size, depends, recommends
        QByteArray packages;
        const auto package = [&packages](const char *name, const char *priority, const char *section,
                                         const char *size, const char *depends,
                                         const char *recommends = "", const char *status = "ii ") {
            packages += QByteArray("P\t") + name + '\t' + status + "\t1:2.3.4.5-1\t" + priority
                    + '\t' + section + '\t' + size + "\t\t" + depends + '\t' + recommends + "\t\n";
        };
        QByteArray owners;
        const auto owns = [&](const QByteArray &name, const QByteArray &more = {}) {
            const QString file = apps + "/" + name + ".desktop";
            app(file, more);
            owners += name + ": " + file.toUtf8() + '\n';
        };
        QByteArray manual;
        const auto chosen = [&manual](const char *name) { manual += QByteArray(name) + '\n'; };

        // Albatross, what it needs, Debian's base and what came with Debian.
        package("albatross", "optional", "misc", "10", "firefox-esr, shared (>= 1), libc6:any");
        package("firefox-esr", "optional", "web", "10", "");
        package("shared", "optional", "libs", "1000", "");
        package("libc6", "optional", "libs", "1000", "");
        package("editor", "important", "editors", "10", "");
        package("task-desktop", "optional", "tasks", "10", "", "games");
        package("games", "optional", "games", "10", "");
        for (const char *name : {"albatross", "firefox-esr", "editor", "task-desktop", "games"})
            chosen(name);
        owns("firefox-esr");
        owns("editor");
        owns("games");

        // Installed by hand. Its .desktop file is put there when it is installed,
        // and it does not say how large it is.
        package("spotify-client", "optional", "sound", "", "shared");
        chosen("spotify-client");
        app(here + "/opt/spotify.desktop");
        app(apps + "/spotify.desktop");
        owners += "spotify-client: " + here.toUtf8() + "/opt/spotify.desktop\n";

        // A collection, and a part of it that something else chosen needs too.
        package("libreoffice", "optional", "editors", "10",
                "office-writer, office-calc | office-none", "office-math");
        package("office-writer", "optional", "editors", "100", "office-core, shared");
        package("office-calc", "optional", "editors", "200", "office-core");
        package("office-math", "optional", "editors", "5", "");
        package("office-core", "optional", "libs", "4000", "");
        package("office-swedish", "optional", "localization", "1", "office-core");
        chosen("libreoffice");
        chosen("office-swedish");
        owns("office-writer");
        owns("office-calc");
        owns("office-math");

        // No window, a program for the command line, one that the menu hides,
        // libraries to build with, and one that has been removed.
        package("quiet", "optional", "utils", "10", "");
        package("htop", "optional", "utils", "10", "");
        package("secret-tool", "optional", "utils", "10", "");
        package("qt6-tools-dev", "optional", "libdevel", "10", "designer");
        package("designer", "optional", "devel", "10", "");
        package("gone", "optional", "utils", "10", "", "", "rc ");
        for (const char *name : {"quiet", "htop", "secret-tool", "qt6-tools-dev", "gone"})
            chosen(name);
        owns("htop", "Terminal=true\n");
        owns("secret-tool", "NoDisplay=true\n");
        owns("designer");
        owns("gone");

        // Installed from Apps, and listed although it has no window.
        package("server", "optional", "net", "2000", "");
        chosen("server");

        write(here + "/packages", packages);
        write(here + "/owners", owners);
        write(here + "/manual", manual);
        write(here + "/state", "server \n");
        write(here + "/bin/dpkg-query",
              "#!/bin/sh\nhere=$(dirname \"$0\")/..\n"
              "case $1 in\n"
              "--show) cat \"$here/packages\" ;;\n"
              "--search) cat \"$here/owners\" ;;\n"
              "--listfiles) echo \"$here/opt\"; echo \"$here/opt/spotify.desktop\" ;;\n"
              "esac\n");
        write(here + "/bin/apt-mark", "#!/bin/sh\ncat \"$(dirname \"$0\")/../manual\"\n");
        write(here + "/bin/apt-cache",
              "#!/bin/sh\n"
              "block() {\n"
              "    printf '%s:\\n  Installed: 1\\n  Candidate: 1\\n  Version table:\\n' \"$1\"\n"
              "    printf ' *** 1 500\\n        500 %s amd64 Packages\\n"
              "        100 /var/lib/dpkg/status\\n' \"$2\"\n"
              "}\n"
              "shift\n"
              "if [ $# = 0 ]; then\n"
              "    printf 'Package files:\\n 500 http://deb.debian.org/debian trixie/main amd64"
              " Packages\\n     release v=13,o=Debian,a=stable\\n"
              " 500 https://repository.spotify.com stable/non-free amd64 Packages\\n"
              "     release o=Spotify LTD,a=stable\\n'\n"
              "    exit 0\n"
              "fi\n"
              "for name; do\n"
              "    case $name in\n"
              "    spotify-client) block $name 'https://repository.spotify.com stable/non-free' ;;\n"
              "    server) printf '%s:\\n  Version table:\\n *** 1 100\\n"
              "        100 /var/lib/dpkg/status\\n' $name ;;\n"
              "    *) block $name 'http://deb.debian.org/debian trixie/main' ;;\n"
              "    esac\n"
              "done\n");

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("PATH", here + "/bin:" + environment.value("PATH"));
        environment.insert("ALBATROSS_APPLICATIONS", apps);
        environment.insert("ALBATROSS_PACKAGES_STATE", here + "/state");
        QProcess list;
        list.setProcessEnvironment(environment);
        list.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/packages", "list"});
        QVERIFY(list.waitForFinished(30000));
        QCOMPARE(list.exitCode(), 0);
        QStringList lines = QString::fromUtf8(list.readAllStandardOutput())
                                    .split('\n', Qt::SkipEmptyParts);
        lines.sort();
        QCOMPARE(lines.size(), 3);

        // The collection has the windows of its parts. Its size is what goes with
        // it: not what something else needs.
        QStringList office = lines.at(0).split('\t');
        QCOMPARE(office.mid(0, 4), QStringList({"libreoffice", "1:2.3.4.5-1", "315", "Debian"}));
        QStringList parts = office.mid(4);
        parts.sort();
        QCOMPARE(parts, QStringList({"office-calc:" + apps + "/office-calc.desktop",
                                     "office-math:" + apps + "/office-math.desktop",
                                     "office-writer:" + apps + "/office-writer.desktop"}));
        QCOMPARE(lines.at(1), QString("server\t1:2.3.4.5-1\t2000\tFile\t"));
        const QStringList spotify = lines.at(2).split('\t');
        QCOMPARE(spotify.size(), 5);
        QCOMPARE(spotify.at(0), "spotify-client");
        QVERIFY(spotify.at(2).toInt() > 0);
        QCOMPARE(spotify.at(3), "Spotify LTD");
        QCOMPARE(spotify.at(4), "spotify-client:" + apps + "/spotify.desktop");
    }

    // A package that brought several apps gets a group of them, and what was
    // installed by hand shows up by itself.
    void appsInstalledByHandAreShownAndCollectionsGrouped()
    {
        const QString here = m_home.path() + "/by-hand";
        QVERIFY(QDir().mkpath(here + "/watched"));
        const auto desktop = [&here](const char *file, const char *name) {
            QFile entry(here + "/" + file + ".desktop");
            if (entry.open(QIODevice::WriteOnly))
                entry.write(QByteArray("[Desktop Entry]\nType=Application\nName=") + name
                            + "\nExec=touch " + here.toUtf8() + "/ran-" + file + "\n");
        };
        desktop("office-writer", "Office Writer");
        desktop("office-calc", "Office Calc");
        desktop("spotify", "Spotify");
        QFile file(here + "/packages");
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n"
                   "here=$(dirname \"$0\")\n"
                   "[ \"$1\" = list ] || exit 0\n"
                   "[ -f \"$here/no-office\" ] || printf 'office\\t4:25.2.3-2+deb13u2\\t1500000\\t"
                   "Debian\\toffice-writer:%s\\toffice-calc:%s\\n' \"$here/office-writer.desktop\" "
                   "\"$here/office-calc.desktop\"\n"
                   "[ -f \"$here/no-spotify\" ] || printf 'spotify-client\\t1:1.3.4.258.gc60\\t328000"
                   "\\tSpotify LTD\\tspotify-client:%s\\n' \"$here/spotify.desktop\"\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QObject *prefs = singleton("Prefs");
        const QVariant groups = prefs->property("groups");
        prefs->setProperty("groups", "[]");
        qputenv("ALBATROSS_PACKAGES", file.fileName().toLocal8Bit());
        qputenv("ALBATROSS_PACKAGES_WATCH", (here + "/watched").toLocal8Bit());
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "refresh"));

        // The collection is a group, and the other one is by itself. With no
        // store turned on there is no Apps: they are removed under Settings, Apps.
        QTRY_VERIFY(find("app-Office"));
        QTRY_VERIFY(find("app-Spotify"));
        QVERIFY(!find("app-Apps"));
        QVERIFY(!find("app-Office Writer"));
        const auto saved = [prefs] { return prefs->property("groups").toString(); };
        QVERIFY(saved().contains("\"members\":[\"Office Calc\",\"Office Writer\"]"));
        settle(300);
        screenshot("collection-group");

        // A part starts as itself.
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "open",
                                          Q_ARG(QString, "office"),
                                          Q_ARG(QString, here + "/office-calc.desktop")));
        QTRY_VERIFY(QFile::exists(here + "/ran-office-calc"));
        QVERIFY(!QFile::exists(here + "/ran-office-writer"));

        clickApp("app-Settings");
        clickItem("topic-Apps");
        QVERIFY(QMetaObject::invokeMethod(find("settings"), "showBlock", Q_ARG(QVariant, "Installed apps")));
        QTRY_VERIFY(find("act-office"));
        QVERIFY(find("act-spotify-client"));
        // What is written in a row, under the name.
        const auto says = [this](const char *row, const QString &words) {
            QList<QQuickItem *> items{findItem(m_window->contentItem(), row)};
            while (!items.isEmpty()) {
                QQuickItem *item = items.takeFirst();
                if (!item)
                    continue;
                if (item->property("text").toString() == words)
                    return true;
                items += item->childItems();
            }
            return false;
        };
        QVERIFY(says("installed-office", "25.2.3 · 1.5 GB · Debian"));
        QVERIFY(says("installed-spotify-client", "1.3.4 · 336 MB · Spotify LTD"));
        QVERIFY(!visible("icon-office"));
        settle(200);
        screenshot("installed-by-hand");
        closeWithEscape();

        // Taken apart by the user, it is not made again.
        prefs->setProperty("groups", "[]");
        QVERIFY(QMetaObject::invokeMethod(singleton("Packages"), "refresh"));
        QTest::qWait(500);
        QCOMPARE(saved(), "[]");
        QVERIFY(find("app-Office Writer"));

        // Removed outside Albatross, it goes by itself. Installed again, it gets
        // its group anew, and the group goes with it.
        const auto mark = [&here](const char *name, bool there) {
            QFile mark(here + "/" + name);
            if (there)
                QVERIFY(mark.open(QIODevice::WriteOnly));
            else
                QVERIFY(mark.remove());
            mark.close();
            // As when dpkg writes down what it has done.
            static int changes = 0;
            QFile change(here + "/watched/" + QString::number(++changes));
            QVERIFY(change.open(QIODevice::WriteOnly));
        };
        mark("no-office", true);
        QTRY_VERIFY_WITH_TIMEOUT(!find("app-Office Writer"), 10000);
        QTRY_COMPARE(prefs->property("collections").toString(), "{}");
        mark("no-office", false);
        QTRY_VERIFY_WITH_TIMEOUT(find("app-Office"), 10000);
        mark("no-office", true);
        QTRY_VERIFY_WITH_TIMEOUT(!find("app-Office"), 10000);
        QTRY_COMPARE(saved(), "[]");

        mark("no-spotify", true);
        QTRY_VERIFY_WITH_TIMEOUT(!find("app-Spotify"), 10000);
        QTRY_VERIFY(!find("app-Apps"));
        prefs->setProperty("groups", groups);
        qunsetenv("ALBATROSS_PACKAGES_WATCH");
        qunsetenv("ALBATROSS_PACKAGES");
    }

    void debianPackagesAreInstalledWithTheOwnersPassword()
    {
        // A stand-in for the program that does the work as administrator.
        const QString here = m_home.path() + "/debian";
        QVERIFY(QDir().mkpath(here));
        const QString log = here + "/packages.log";
        QVERIFY(QFile::copy(ALBATROSS_SOURCE "/shell/images/apps/software.svg", here + "/paint.svg"));
        QFile desktop(here + "/paint.desktop");
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        desktop.write("[Desktop Entry]\nType=Application\nName=Pixel Paint\n"
                      "Exec=touch " + here.toUtf8() + "/ran %F\nIcon=\n");
        desktop.close();
        QFile file(here + "/packages");
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n"
                   "here=$(dirname \"$0\")\n"
                   "echo \"$@\" >> \"$here/packages.log\"\n"
                   "case $1 in\n"
                   "list) [ -f \"$here/has\" ] && printf 'paint\\t2.0\\t900\\tDebian\\tpaint:%s\\n' \"$here/paint.desktop\" ;;\n"
                   "search) printf 'paint\\tDraw pictures\\t%s\\n' \"$here/paint.svg\" ;;\n"
                   "install|remove|update)\n"
                   "    read -r password\n"
                   "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                   "    [ \"$1\" = update ] && exit 0\n"
                   "    read -r name\n"
                   "    echo \"$1 $name\" >> \"$here/packages.log\"\n"
                   "    if [ \"$1\" = install ]; then touch \"$here/has\"; else rm -f \"$here/has\"; fi ;;\n"
                   "esac\n"
                   "exit 0\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_PACKAGES", file.fileName().toLocal8Bit());
        const auto asked = [&log] {
            QFile file(log);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        QVERIFY(!find("app-Apps"));
        clickApp("app-Settings");
        clickItem("topic-Apps");
        pressStore("debian");
        QVERIFY(settingsContain("debian=true"));
        screenshot("settings-debian");
        closeWithEscape();
        QTRY_VERIFY(find("app-Apps"));

        clickApp("app-Apps");
        QTRY_VERIFY(visible("member-Debian packages"));
        QVERIFY(!find("member-Flathub"));
        clickApp("member-Debian packages");
        QCOMPARE(opened(), "Debian packages");
        QTRY_COMPARE(focused(), "storeSearch");
        // Looking at what is installed asks for no password.
        QTRY_VERIFY(asked().contains("list"));
        type("paint");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("act-paint"));
        QCOMPARE(text("act-paint"), "Install");
        // The picture comes with the result, when AppStream has one.
        QVERIFY(singleton("Packages")->property("results").toList().first().toMap()
                        .value("icon").toString().endsWith("/paint.svg"));
        settle(200);
        screenshot("debian-search");
        // Nothing is installed without asking for the owner's password.
        QVERIFY(!asked().contains("install"));
        press(Qt::Key_Down);
        QCOMPARE(focused(), "act-paint");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "debianPassword");
        settle(200);
        screenshot("debian-install");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("storeProblem"), "Wrong password.");
        QVERIFY(!QFile::exists(here + "/has"));
        QTRY_COMPARE(focused(), "act-paint");

        // Asked again: under load, with the tests in four parts at once, the sheet may take a while.
        press(Qt::Key_Return);
        QTRY_COMPARE_WITH_TIMEOUT(focused(), QString("debianPassword"), 15000);
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("act-paint"), "Installed");
        QVERIFY(asked().contains("install paint"));
        QCOMPARE(text("storeProblem"), "");

        // It has an icon of its own on the home screen, and runs as itself.
        closeWithEscape();
        QCOMPARE(opened(), "");
        QTRY_VERIFY(find("app-Pixel Paint"));
        clickApp("app-Pixel Paint");
        QTRY_VERIFY(QFile::exists(here + "/ran"));
        QCOMPARE(opened(), "");

        // Removing, under Settings, Apps, asks for the password as well.
        clickApp("app-Settings");
        clickItem("topic-Apps");
        QVERIFY(QMetaObject::invokeMethod(find("settings"), "showBlock", Q_ARG(QVariant, "Installed apps")));
        QTRY_VERIFY(find("act-paint"));
        QTest::qWait(200);
        // An app with no picture of its own can be given a colour and a symbol.
        QVERIFY(visible("icon-paint"));
        QVERIFY(!find("app-Pixel Paint")->property("tinted").toBool());
        QVERIFY(QMetaObject::invokeMethod(find("icon-paint"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "appIconChooser");
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        settle(150);
        screenshot("app-icon");
        clickItem("saveIcon");
        QTRY_COMPARE(focused(), "act-paint");
        QVERIFY(find("app-Pixel Paint")->property("tinted").toBool());
        QVERIFY(settingsContain("debian:paint"));
        screenshot("debian-installed");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "debianPassword");
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "act-paint");
        QVERIFY(!asked().contains("remove paint"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "debianPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(asked().contains("remove paint"));
        QTRY_VERIFY(!find("act-paint"));
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QTRY_VERIFY(!find("app-Pixel Paint"));

        // Turned off, the icon of the store is gone.
        clickApp("app-Settings");
        clickItem("topic-Apps");
        pressStore("debian");
        closeWithEscape();
        QTRY_VERIFY(!find("app-Apps"));
        QVERIFY(settingsContain("debian=false"));
        qunsetenv("ALBATROSS_PACKAGES");
    }

    // On Deck is a table of things to do: with a due date, comments and how far
    // each has come, in two tabs, sortable, and in sections.
    void onDeckHasStatusSectionsAndSorting()
    {
        QObject *deck = singleton("Deck");
        QObject *prefs = singleton("Prefs");
        const QVariant keptItems = deck->property("items");
        const QVariant keptSections = deck->property("sectionList");
        const auto put = [deck](const QVariantList &items) {
            QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, QVariant(items))));
        };
        const auto note = [](const char *id, const char *title, const char *due, int progress) {
            return QVariantMap{{"id", id}, {"kind", "note"}, {"title", title}, {"due", due},
                               {"progress", progress}, {"done", progress >= 100}};
        };
        put({note("a", "Alpha", "2026-12-20", 0), note("b", "Bravo", "2020-01-02", 40),
             note("c", "Charlie", "", 0), note("d", "Delta", "2026-12-01", 100)});
        prefs->setProperty("deckSort", "");
        prefs->setProperty("deckGrouped", false);
        QTest::qWait(100);

        openDeck();
        QTRY_VERIFY(find("deck-Alpha"));
        QVERIFY(find("deck-Bravo") && find("deck-Charlie"));
        QVERIFY(!find("deck-Delta")); // It is complete.
        QCOMPARE(text("deckTabActive"), "Active (3)");
        QCOMPARE(text("deckTabComplete"), "Complete (1)");
        QCOMPARE(text("progress-Bravo"), "40%");
        settle(300);
        screenshot("deck-table");
        const auto above = [this](const char *first, const char *second) {
            return centreOf(first).y() < centreOf(second).y();
        };

        // The newest first, as they were put; then by due date, and turned round.
        QVERIFY(above("deck-Alpha", "deck-Bravo") && above("deck-Bravo", "deck-Charlie"));
        clickItem("sort-due");
        QTRY_VERIFY(above("deck-Bravo", "deck-Alpha"));
        QVERIFY(above("deck-Alpha", "deck-Charlie")); // No date: last.
        clickItem("sort-due");
        QTRY_VERIFY(above("deck-Alpha", "deck-Bravo"));
        QVERIFY(above("deck-Bravo", "deck-Charlie")); // Last also turned round.
        clickItem("sort-name");
        QTRY_VERIFY(above("deck-Alpha", "deck-Bravo") && above("deck-Bravo", "deck-Charlie"));
        clickItem("sort-status");
        QTRY_VERIFY(above("deck-Charlie", "deck-Bravo")); // 0 before 40.
        clickItem("sort-status");
        QTRY_VERIFY(above("deck-Bravo", "deck-Alpha"));
        clickItem("sort-status"); // Back to the newest first.
        QTRY_COMPARE(prefs->property("deckSort").toString(), "");
        QTest::qWait(200);
        QCOMPARE(text("due-Bravo"), "2 Jan 2020");

        // The window of one thing: due date, how far it has come, comments.
        clickItem("deck-Alpha");
        QTRY_COMPARE(focused(), "taskName");
        QVERIFY(!find("taskGo")->property("activeFocusOnTab").toBool()); // A note has nowhere to go.
        clickItem("taskTomorrow");
        QVERIFY(!find("taskDue")->property("text").toString().isEmpty());
        clickItem("taskDue");
        clearText("taskDue");
        type("soon");
        clickItem("taskSave");
        QTRY_VERIFY(visible("taskProblem"));
        clearText("taskDue");
        // Far ahead, so that it is never today or tomorrow, which are said in words.
        type("2030-12-24");
        clickItem("taskStatus");
        QCOMPARE(focused(), "taskStatus");
        const int clicked = find("taskStatus")->property("value").toInt();
        QCOMPARE(clicked % 10, 0);
        press(Qt::Key_Right);
        QCOMPARE(find("taskStatus")->property("value").toInt(), clicked + 10);
        press(Qt::Key_End);
        press(Qt::Key_Left);
        QCOMPARE(find("taskStatus")->property("value").toInt(), 90);
        press(Qt::Key_Home);
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        QCOMPARE(find("taskStatus")->property("value").toInt(), 30);
        clickItem("taskComments");
        type("Ask about the key");
        screenshot("deck-task");
        clickItem("taskSave");
        QTRY_VERIFY(!visible("taskSheet"));
        QCOMPARE(text("progress-Alpha"), "30%");
        QCOMPARE(text("due-Alpha"), "24 Dec 2030");
        QCOMPARE(find("deckList")->property("activeFocus").toBool(), true);
        QString comments;
        for (const QVariant &item : deck->property("items").toList()) {
            if (item.toMap().value("id") == "a")
                comments = item.toMap().value("comments").toString();
        }
        QCOMPARE(comments, "Ask about the key");

        // Complete at once from the window, and it moves to the other tab.
        clickItem("deck-Charlie");
        QTRY_VERIFY(visible("taskSheet"));
        QVERIFY(!find("taskComplete")); // The lever does it, or the tick in the list.
        clickItem("taskStatus");
        press(Qt::Key_End);
        QCOMPARE(find("taskStatus")->property("value").toInt(), 100);
        clickItem("taskSave");
        QTRY_VERIFY(!find("deck-Charlie"));
        QCOMPARE(text("deckTabComplete"), "Complete (2)");
        clickItem("deckTabComplete");
        QTRY_VERIFY(find("deck-Charlie") && find("deck-Delta"));
        QCOMPARE(text("progress-Charlie"), "100%");
        // Ticking takes it back, not started.
        clickItem("done-Delta");
        QTRY_VERIFY(!find("deck-Delta"));
        clickItem("deckTabActive");
        QTRY_VERIFY(find("deck-Delta"));
        QCOMPARE(text("progress-Delta"), "0%");

        // Sections: a name, a picture and a colour.
        clickItem("deckNew");
        QTRY_COMPARE(focused(), "deckNewTask");
        clickItem("deckNewCategory");
        QTRY_COMPARE(focused(), "categoryName");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("categoryProblem"));
        type("Work");
        press(Qt::Key_Down);
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        screenshot("deck-section-new");
        clickItem("categoryOk");
        QTRY_COMPARE(deck->property("sectionList").toList().size(), 1);
        QCOMPARE(deck->property("sectionList").toList().first().toMap().value("name").toString(), "Work");

        // A thing is put in it from its window, and then has the icon of the section.
        clickItem("deck-Alpha");
        QTRY_VERIFY(visible("taskCategory"));
        QCOMPARE(find("taskCategory")->property("value").toString(), "No category");
        clickItem("taskCategory"); // A list rolls down.
        QTRY_VERIFY(find("taskCategory")->property("open").toBool());
        screenshot("deck-task-category");
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QCOMPARE(find("taskCategory")->property("value").toString(), "Work");
        clickItem("taskSave");
        QTRY_VERIFY(visible("category-Alpha"));
        QVERIFY(!visible("category-Bravo"));
        settle(200);
        screenshot("deck-list-with-icons");
        clickItem("sort-category");
        QTRY_VERIFY(above("deck-Alpha", "deck-Bravo"));
        clickItem("sort-category");
        clickItem("sort-category");

        // Grouped by category: the sections are headings.
        clickItem("deckGroup");
        QTRY_VERIFY(find("heading-Work") && find("heading-No category"));
        QVERIFY(!visible("category-Alpha"));
        QVERIFY(above("heading-Work", "deck-Alpha"));
        QVERIFY(above("deck-Alpha", "heading-No category"));
        QVERIFY(above("heading-No category", "deck-Bravo"));
        settle(200);
        screenshot("deck-grouped");

        // A section is changed, or deleted, which leaves what was in it.
        clickItem("editCategory-Work");
        QTRY_COMPARE(focused(), "categoryName");
        QVERIFY(visible("deleteCategory"));
        clickItem("deleteCategory");
        QTRY_VERIFY(!find("heading-Work"));
        QCOMPARE(deck->property("sectionList").toList().size(), 0);
        QVERIFY(find("deck-Alpha"));
        QCOMPARE(find("deckList")->property("activeFocus").toBool(), true);

        // At most eight categories.
        for (int i = 0; i < 8; ++i) {
            QVERIFY(QMetaObject::invokeMethod(deck, "addSection",
                    Q_ARG(QVariant, QVariant(QVariantMap{{"name", QString("C%1").arg(i)},
                                                         {"glyph", "star"}, {"tint", "#3a78d8"}}))));
        }
        QVERIFY(QMetaObject::invokeMethod(deck, "addSection",
                Q_ARG(QVariant, QVariant(QVariantMap{{"name", "Ninth"}, {"glyph", "star"},
                                                     {"tint", "#3a78d8"}}))));
        QCOMPARE(deck->property("sectionList").toList().size(), 8);
        clickItem("deckNew");
        QTRY_COMPARE(focused(), "deckNewTask");
        QVERIFY(!find("deckNewCategory")->property("enabled").toBool());
        press(Qt::Key_Escape);
        for (int i = 0; i < 8; ++i) {
            const QString id = deck->property("sectionList").toList().first().toMap().value("id").toString();
            QVERIFY(QMetaObject::invokeMethod(deck, "removeSection", Q_ARG(QVariant, id)));
        }
        QCOMPARE(deck->property("sectionList").toList().size(), 0);

        prefs->setProperty("deckGrouped", false);
        QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, keptItems)));
        closeWithEscape();
        QCOMPARE(opened(), "");
        Q_UNUSED(keptSections);
    }

    // --- Inks: headings and the table of content ---

    // The text is in A4 pages, every line on one of them, and the table of content tells the page.
    void textIsInPagesAndTitlesAreNumbered()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(find("writer")->property("pageCount").toInt(), 1);
        QVERIFY(text("documentInfo").endsWith("1 page"));
        QVERIFY(visible("page-1"));
        QVERIFY(visible("pageNumber-1"));

        const auto style = [this](Qt::Key key) { press(key, Qt::ControlModifier | Qt::AltModifier); };
        style(Qt::Key_1);
        type("Chapter one");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        for (int i = 0; i < 70; ++i)
            press(Qt::Key_Return);
        style(Qt::Key_2);
        type("Part a");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        for (int i = 0; i < 50; ++i)
            press(Qt::Key_Return);
        style(Qt::Key_3);
        type("Detail");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        type("Last words");
        QTest::qWait(300);

        const QObject *writer = find("writer");
        const int pages = writer->property("pageCount").toInt();
        QVERIFY(pages >= 3);
        QVERIFY(text("documentInfo").endsWith(QString::number(pages) + " pages"));
        QVERIFY(visible(("page-" + QString::number(pages)).toLatin1().constData()));
        QVERIFY(visible(("pageNumber-" + QString::number(pages)).toLatin1().constData()));

        // The table of content tells the page of each title, in the order of the pages.
        const QVariantList onPage = writer->property("contentPages").toList();
        QCOMPARE(onPage.size(), 3);
        QCOMPARE(onPage.at(0).toInt(), 1);
        QVERIFY(onPage.at(1).toInt() > 1);
        QVERIFY(onPage.at(2).toInt() >= onPage.at(1).toInt());
        QTRY_COMPARE(text("tocPage-0"), "1");
        QCOMPARE(text("tocPage-1"), QString::number(onPage.at(1).toInt()));

        // No line is cut by the end of a page.
        const QTextDocument *written = textDocument();
        const qreal page = writer->property("pageHeight").toReal();
        for (QTextBlock block = written->begin(); block.isValid(); block = block.next()) {
            const QRectF area = written->documentLayout()->blockBoundingRect(block);
            QCOMPARE(int(area.top() / page), int((area.bottom() - 1) / page));
        }

        // Numbered titles: the box under the list of styles.
        QVERIFY(!doc()->property("numbered").toBool());
        QVERIFY(!visible("headingNumber-1"));
        QVERIFY(QMetaObject::invokeMethod(find("styleChoice"), "forceActiveFocus"));
        press(Qt::Key_Down); // Opens it, on Normal.
        for (int i = 0; i < 5; ++i)
            press(Qt::Key_Down);
        QVERIFY(visible("choiceTick"));
        screenshot("inks-numbering-box");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(doc()->property("numbered").toBool());
        QCOMPARE(find("styleChoice")->property("value").toString(), "Normal"); // Not a style.
        const QVariantList numbered = writer->property("contents").toList();
        QCOMPARE(numbered.at(0).toMap().value("number").toString(), "1");
        QCOMPARE(numbered.at(1).toMap().value("number").toString(), "1.1");
        QCOMPARE(numbered.at(2).toMap().value("number").toString(), "1.1.1");
        QTRY_VERIFY(visible("headingNumber-1.1.1"));
        QVERIFY(visible("headingNumber-1.1"));
        screenshot("inks-numbered");
        // As in Word: the number at the margin, the title after it, the rest at the margin.
        {
            auto *editor = qobject_cast<QQuickItem *>(find("editorText"));
            const auto sceneX = [editor](int position) {
                QRectF place;
                QMetaObject::invokeMethod(editor, "positionToRectangle", Q_RETURN_ARG(QRectF, place),
                                          Q_ARG(int, position));
                return editor->mapToScene(place.topLeft()).x();
            };
            for (const QVariant &title : numbered) {
                const QVariantMap heading = title.toMap();
                auto *number = qobject_cast<QQuickItem *>(
                        find(qPrintable("headingNumber-" + heading.value("number").toString())));
                QVERIFY(number);
                QTRY_VERIFY2(number->mapToScene(QPointF(number->width(), 0)).x()
                                     < sceneX(heading.value("position").toInt()),
                             qPrintable(heading.value("number").toString()));
                const QTextBlock body = written->findBlock(heading.value("position").toInt()).next();
                if (body.isValid() && body.blockFormat().headingLevel() == 0) {
                    QCOMPARE(body.blockFormat().leftMargin(), 0.0);
                    QVERIFY(qAbs(number->mapToScene(QPointF(0, 0)).x() - sceneX(body.position())) < 2);
                }
            }
        }

        // Written as Word numbers titles, with the page number in the footer.
        const QString path = doc()->property("path").toString();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path) && !doc()->property("modified").toBool(), 5000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray bytes = file.readAll();
        file.close();
        QVERIFY(Docx::numberedHeadings(bytes));
        const Zip::Reader zip(bytes);
        QVERIFY(zip.read("word/footer1.xml").contains("PAGE"));
        QVERIFY(zip.read("word/document.xml").contains("footerReference"));
        QVERIFY(zip.read("word/numbering.xml").contains("%1.%2.%3"));
        QTextDocument read;
        read.setDefaultFont(QFont("Arial", 14));
        QVERIFY(Docx::read(bytes, &read));
        QCOMPARE(read.firstBlock().blockFormat().headingLevel(), 1);
        QVERIFY(!read.firstBlock().textList()); // The document numbers it, not a list.

        // Opened again, the titles are still numbered. Taking the tick away takes the numbers away.
        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument", Q_ARG(QVariant, path),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(doc()->property("numbered").toBool());
        QTRY_COMPARE(text("tocPage-0"), "1");
        QVERIFY(QMetaObject::invokeMethod(find("styleChoice"), "forceActiveFocus"));
        press(Qt::Key_Down);
        for (int i = 0; i < 5; ++i)
            press(Qt::Key_Down);
        press(Qt::Key_Return);
        QVERIFY(!doc()->property("numbered").toBool());
        QTRY_VERIFY(!visible("headingNumber-1.1"));
        // The titles are back at the margin.
        for (QTextBlock block = textDocument()->begin(); block.isValid(); block = block.next())
            QCOMPARE(block.blockFormat().leftMargin(), 0.0);
        QVERIFY(QFile::remove(path));
        closeWithEscape();
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void headingsFillTheTableOfContent()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(visible("contentsHint")); // Nothing to show yet.
        QCOMPARE(find("styleChoice")->property("value").toString(), "Normal");

        const auto style = [this](Qt::Key key) { press(key, Qt::ControlModifier | Qt::AltModifier); };
        const auto writer = [this] { return find("writer"); };
        style(Qt::Key_1);
        type("Chapter one");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        type("Some text here");
        press(Qt::Key_Return);
        // The same with the list in the toolbar.
        QVERIFY(QMetaObject::invokeMethod(find("styleChoice"), "forceActiveFocus"));
        press(Qt::Key_Down);   // Opens it, on Normal.
        press(Qt::Key_Down);
        press(Qt::Key_Down);   // Title 2.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        type("Part a");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        type("More text");
        QCOMPARE(find("styleChoice")->property("value").toString(), "Normal");

        const QVariantList headings = writer()->property("contents").toList();
        QCOMPARE(headings.size(), 2);
        QCOMPARE(headings.at(0).toMap().value("level").toInt(), 1);
        QCOMPARE(headings.at(0).toMap().value("text").toString(), "Chapter one");
        QCOMPARE(headings.at(1).toMap().value("level").toInt(), 2);
        QCOMPARE(headings.at(1).toMap().value("text").toString(), "Part a");
        QVERIFY(!visible("contentsHint"));
        QTRY_VERIFY(find("toc-1"));
        QCOMPARE(writer()->property("here").toInt(), 1); // The cursor is under Part a.
        screenshot("inks-headings");

        // A heading looks like one.
        QCOMPARE(formatOf("Chapter one").fontPointSize(), Headings::size(1, 14));
        QVERIFY(isBold("Chapter one"));
        QCOMPARE(formatOf("Part a").fontPointSize(), Headings::size(2, 14));
        QVERIFY(!isBold("Some text here"));
        QCOMPARE(formatOf("Some text here").fontPointSize(), 14.0);

        // Clicking a heading goes there. Tab goes to the list and Enter goes to the
        // heading.
        clickItem("toc-0");
        QCOMPARE(cursorPosition(), headings.at(0).toMap().value("position").toInt());
        QCOMPARE(writer()->property("here").toInt(), 0);
        QTRY_COMPARE(focused(), "editorText");
        press(Qt::Key_Tab);
        QVERIFY(find("contentsList")->property("activeFocus").toBool());
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(cursorPosition(), headings.at(1).toMap().value("position").toInt());

        // Written as the styles that Word has, and read back the same.
        const QString path = doc()->property("path").toString();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path) && !doc()->property("modified").toBool(), 5000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray bytes = file.readAll();
        file.close();
        QTextDocument read;
        read.setDefaultFont(QFont("Arial", 14));
        QVERIFY(Docx::read(bytes, &read));
        QCOMPARE(read.firstBlock().blockFormat().headingLevel(), 1);
        QCOMPARE(read.firstBlock().next().blockFormat().headingLevel(), 0);
        QCOMPARE(read.firstBlock().next().next().blockFormat().headingLevel(), 2);

        // Opened again, the headings are still headings and still look like them.
        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument", Q_ARG(QVariant, path),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(writer()->property("contents").toList().size(), 2);
        QCOMPARE(formatOf("Chapter one").fontPointSize(), Headings::size(1, 14));
        QVERIFY(isBold("Part a"));
        QVERIFY(!isBold("Some text here"));
        QCOMPARE(formatOf("Some text here").fontPointSize(), 14.0);

        // Back to Normal takes the look away.
        clickItem("toc-0");
        style(Qt::Key_0);
        QCOMPARE(writer()->property("contents").toList().size(), 1);
        QVERIFY(!isBold("Chapter one"));
        QCOMPARE(formatOf("Chapter one").fontPointSize(), 14.0);

        closeWithEscape();
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(path));
    }

    // A table in Inks works as in Cells, floats where it is dragged, and is kept in the file.
    void tablesInInksHoldFunctionsAndMove()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        type("Before the table");
        QVERIFY(!find("table-0"));

        const auto shown = [this](int row, int column) {
            return shownIn(find("table-0")->parent()->property("spreadsheet").value<QObject *>(), row, column);
        };
        const auto table = [this] { return find("table-0")->parent(); };

        clickItem("addTable");
        QTRY_COMPARE(focused(), "table-0");
        QVERIFY(find("tableCell-0-C3"));
        QVERIFY(!find("tableCell-0-D1"));
        QVERIFY(visible("tableFunctions-0")); // The buttons are there while it is chosen.

        // Typing goes into the chosen cell, as in Cells.
        for (const char *entry : {"4", "5", "6"}) {
            type(entry);
            press(Qt::Key_Return);
        }
        QCOMPARE(shown(0, 0), "4");
        QCOMPARE(shown(2, 0), "6");
        QCOMPARE(focused(), "table-0");

        // The size is written in a window of its own: a row more.
        clickItem("tableSize-0");
        QVERIFY(visible("sizeSheet"));
        QCOMPARE(focused(), "rowsField");
        screenshot("inks-table-size");
        type("4");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "columnsField");
        press(Qt::Key_Return);
        QVERIFY(!visible("sizeSheet"));
        QCOMPARE(table()->property("rows").toInt(), 4);
        QCOMPARE(table()->property("columns").toInt(), 3);
        QCOMPARE(focused(), "table-0");
        clickItem("tableCell-0-A4");
        clickItem("tableFunctions-0");
        QVERIFY(visible("functionWindow"));
        QCOMPARE(focused(), "fn-SUM");
        screenshot("inks-table-functions");
        // Straight to marking, the numbers above marked already; Enter is OK.
        press(Qt::Key_Return);
        QVERIFY(!visible("functionWindow"));
        QCOMPARE(text("tablePicked-0"), "Marked: A1:A3");
        press(Qt::Key_Return);
        QCOMPARE(shown(3, 0), "15");
        QCOMPARE(focused(), "table-0");

        // Cells are marked by tapping, here for another function in the next column.
        clickItem("tableCell-0-B1");
        clickItem("tableFunctions-0");
        clickItem("fn-AVERAGE");
        QVERIFY(!visible("functionWindow"));
        clickItem("tableCell-0-A1");
        clickItem("tableCell-0-A3");
        QCOMPARE(text("tablePicked-0"), "Marked: A1:A3");
        screenshot("inks-table-picking");
        clickItem("tablePickDone-0");
        QCOMPARE(shown(0, 1), "5");

        // A function in the cell shows on the fx button, and opens as it was built.
        clickItem("tableCell-0-A4");
        QVERIFY(find("tableFunctions-0")->property("checked").toBool());
        clickItem("tableFunctions-0");
        QVERIFY(visible("functionWindow"));
        QCOMPARE(text("formulaPreview"), "=SUM(A1:A3)");
        QCOMPARE(find("field-cells")->property("text").toString(), "A1:A3");
        press(Qt::Key_Escape);
        QVERIFY(!visible("functionWindow"));
        clickItem("tableCell-0-A1");
        QVERIFY(!find("tableFunctions-0")->property("checked").toBool());
        // A changed function replaces it.
        clickItem("tableCell-0-A4");
        clickItem("tableFunctions-0");
        clickItem("field-cells");
        QVERIFY(QMetaObject::invokeMethod(find("field-cells"), "selectAll"));
        type("A1:A2");
        QCOMPARE(text("formulaPreview"), "=SUM(A1:A2)");
        clickItem("fnInsert");
        QCOMPARE(shown(3, 0), "9");

        // The corner is dragged for more columns, and back for fewer.
        const QPoint corner = centreOf("tableCorner-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, corner);
        for (int step = 1; step <= 6; ++step)
            QTest::mouseMove(m_window, corner + QPoint(step * 22, step * 6));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, corner + QPoint(132, 36));
        QTest::qWait(200);
        QCOMPARE(table()->property("columns").toInt(), 4);
        QCOMPARE(table()->property("rows").toInt(), 5);
        QVERIFY(find("tableCell-0-D1"));
        const QPoint back = centreOf("tableCorner-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, back);
        for (int step = 1; step <= 6; ++step)
            QTest::mouseMove(m_window, back - QPoint(step * 22, step * 6));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, back - QPoint(132, 36));
        QTest::qWait(200);
        QCOMPARE(table()->property("columns").toInt(), 3);
        QCOMPARE(table()->property("rows").toInt(), 4);
        QVERIFY(!find("tableCell-0-D1"));
        QCOMPARE(shown(3, 0), "9"); // What is inside is not touched.

        // A column is made wider by dragging the edge of its letter.
        const QPoint edge = centreOf("tableGrip-0-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, edge);
        for (int step = 1; step <= 6; ++step)
            QTest::mouseMove(m_window, edge + QPoint(step * 5, 0));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, edge + QPoint(30, 0));
        QTest::qWait(200);
        QCOMPARE(table()->property("width").toInt(), 3 * 110 + 30 + 1);
        QCOMPARE(find("tableCell-0-A1")->property("width").toInt(), 141);
        // Alt and the arrows do it without a mouse.
        QVERIFY(QMetaObject::invokeMethod(table(), "focusGrid"));
        clickItem("tableCell-0-B1");
        press(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(find("tableCell-0-B1")->property("width").toInt(), 101);
        QCOMPARE(table()->property("columns").toInt(), 3);

        // The table has a paragraph of its own: the text is above it or below it,
        // never beside it, and it moves with the text.
        const auto place = [this, &table] {
            int at = -1;
            QMetaObject::invokeMethod(doc(), "objectAt", Q_RETURN_ARG(int, at),
                                      Q_ARG(int, table()->property("anchor").toInt()));
            return at;
        };
        const int below = int(QStringLiteral("Before the table").size()) + 1;
        QCOMPARE(place(), below);
        // Moved across with the arrow keys on the button, and past a paragraph up and down.
        QVERIFY(QMetaObject::invokeMethod(find("tableMove-0"), "forceActiveFocus"));
        const double x0 = table()->property("relX").toDouble();
        press(Qt::Key_Right);
        QCOMPARE(table()->property("relX").toDouble(), x0 + 12);
        press(Qt::Key_Up);
        QTRY_COMPARE(place(), 0);
        press(Qt::Key_Down);
        QTRY_COMPARE(place(), below);
        press(Qt::Key_Down); // Not past the empty line at the end, which is for writing on.
        QCOMPARE(place(), below);
        // Dragged with the mouse: across as far as wanted, and up to between paragraphs.
        const double tableTop = table()->property("y").toDouble();
        const QPoint grip = centreOf("tableMove-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, grip);
        for (int step = 1; step <= 10; ++step)
            QTest::mouseMove(m_window, grip + QPoint(step * 10, -step * 6));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, grip + QPoint(100, -60));
        QTest::qWait(200);
        // The numbers are in the message, so that a failure on another computer says why.
        const QByteArray where = QStringLiteral("from %1 to %2, room %3, width %4, grip at %5,%6")
                .arg(x0).arg(table()->property("relX").toDouble())
                .arg(table()->property("room").toDouble()).arg(table()->property("width").toDouble())
                .arg(grip.x()).arg(grip.y()).toUtf8();
        QVERIFY2(table()->property("relX").toDouble() > x0 + 60, where.constData());
        QCOMPARE(table()->property("relY").toDouble(), 0.0); // Let go of, it is in its place.
        QTRY_COMPARE(place(), 0);
        QVERIFY(table()->property("y").toDouble() < tableTop);
        QVERIFY(QMetaObject::invokeMethod(find("tableMove-0"), "forceActiveFocus"));
        press(Qt::Key_Down);
        QTRY_COMPARE(place(), below);
        const double x1 = table()->property("relX").toDouble();
        // The cursor goes past the line of the table, and Delete before it chooses it
        // rather than joining the text to it.
        QObject *text = editorText();
        QVERIFY(QMetaObject::invokeMethod(text, "forceActiveFocus"));
        text->setProperty("cursorPosition", below - 1);
        press(Qt::Key_Down);
        QTRY_COMPARE(text->property("cursorPosition").toInt(), below + 2);
        press(Qt::Key_Up);
        QTRY_COMPARE(text->property("cursorPosition").toInt(), below - 1);
        press(Qt::Key_Delete);
        QTRY_COMPARE(focused(), "table-0");
        QCOMPARE(place(), below);
        // It cannot be put outside the sheet.
        QVERIFY(QMetaObject::invokeMethod(table(), "moveTo", Q_ARG(QVariant, -50), Q_ARG(QVariant, 0)));
        QCOMPARE(table()->property("relX").toDouble(), 0.0);
        QVERIFY(QMetaObject::invokeMethod(table(), "moveTo", Q_ARG(QVariant, x1), Q_ARG(QVariant, 0)));
        QVERIFY(QMetaObject::invokeMethod(table(), "edited"));
        screenshot("inks-table");

        // A short Esc leaves the table for the text.
        QVERIFY(QMetaObject::invokeMethod(table(), "focusGrid"));
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "editorText");

        // Kept in the file, as a table that Word shows and exactly as it was made.
        const QString path = doc()->property("path").toString();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path) && !doc()->property("modified").toBool(), 5000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray bytes = file.readAll();
        file.close();
        const QVariantList kept = Docx::tables(bytes);
        QCOMPARE(kept.size(), 1);
        const QVariantMap saved = kept.first().toMap();
        QCOMPARE(saved.value("rows").toInt(), 4);
        QCOMPARE(saved.value("columns").toInt(), 3);
        QCOMPARE(saved.value("widths").toList().value(0).toInt(), 140);
        QCOMPARE(saved.value("widths").toList().value(1).toInt(), 100);
        QCOMPARE(saved.value("x").toDouble(), x1);
        bool formula = false;
        for (const QVariant &cell : saved.value("cells").toList())
            formula |= cell.toMap().value("text").toString() == "=SUM(A1:A2)";
        QVERIFY(formula);
        const QByteArray body = Zip::Reader(bytes).read("word/document.xml");
        QVERIFY(body.contains("<w:tbl>"));
        QVERIFY(body.indexOf("Before the table") < body.indexOf("<w:tbl>")); // Where it is in the text.
        QVERIFY(body.contains(">9<")); // What the cell shows, for other programs.
        QVERIFY(body.contains("w:w=\"2100\"")); // 140 pixels wide.
        // Read as text it is not there twice.
        QTextDocument read;
        QVERIFY(Docx::read(bytes, &read));
        QVERIFY(!read.toPlainText().contains("9"));
        QCOMPARE(read.toPlainText().trimmed(), "Before the table");

        // Opened again, the table is back where it was, with its functions.
        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument", Q_ARG(QVariant, path),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QTRY_VERIFY(find("table-0"));
        QCOMPARE(table()->property("relX").toDouble(), x1);
        QCOMPARE(place(), below);
        QCOMPARE(shown(3, 0), "9");
        QCOMPARE(shown(0, 1), "5");
        QCOMPARE(find("tableCell-0-A1")->property("width").toInt(), 141);
        QVERIFY(!doc()->property("modified").toBool()); // Opening is no change.

        // Removing needs a yes.
        clickItem("tableCell-0-A1");
        clickItem("tableRemove-0");
        QVERIFY(visible("removeTableSheet"));
        QCOMPARE(focused(), "keepTable");
        press(Qt::Key_Return);
        QVERIFY(!visible("removeTableSheet"));
        QVERIFY(find("table-0"));
        clickItem("tableRemove-0");
        clickItem("deleteTable");
        QTRY_VERIFY(!visible("table-0"));
        QCOMPARE(place(), -1);
        QTRY_VERIFY_WITH_TIMEOUT(!doc()->property("modified").toBool(), 5000);
        QVERIFY(Docx::tables([&path] {
            QFile again(path);
            return again.open(QIODevice::ReadOnly) ? again.readAll() : QByteArray();
        }()).isEmpty());

        // Ctrl+Z brings it back where it was.
        QCOMPARE(focused(), "editorText");
        press(Qt::Key_Z, Qt::ControlModifier);
        QTRY_VERIFY(visible("table-0"));
        QCOMPARE(place(), below);
        QCOMPARE(shown(3, 0), "9");

        closeWithEscape();
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(path));
    }

    // After a title comes text: the line after a title is Normal.
    void theLineAfterATitleIsNormal()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        const auto style = [this](Qt::Key key) { press(key, Qt::ControlModifier | Qt::AltModifier); };
        style(Qt::Key_2);
        type("Heading");
        press(Qt::Key_Return);
        type("Body");
        QCOMPARE(find("writer")->property("contents").toList().size(), 1);
        QCOMPARE(find("styleChoice")->property("value").toString(), "Normal");
        QCOMPARE(formatOf("Body").fontPointSize(), 14.0);
        QVERIFY(!isBold("Body"));
        // A title that is split in the middle keeps its style on both parts.
        press(Qt::Key_Up);
        press(Qt::Key_End);
        press(Qt::Key_Left);
        press(Qt::Key_Left);
        press(Qt::Key_Return);
        QCOMPARE(find("writer")->property("contents").toList().size(), 2);
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // One button places the text and shows how it is placed. The brush gives the look of
    // one part to another: a title, or the letters of a cell.
    void inksHasOneAlignmentButtonAndABrush()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        const auto writer = [this] { return find("writer"); };
        const auto shownAlignment = [this] { return find("alignShown")->property("source").toString(); };
        const auto style = [this](Qt::Key key) { press(key, Qt::ControlModifier | Qt::AltModifier); };
        style(Qt::Key_1);
        type("Chapter");
        press(Qt::Key_Return);
        style(Qt::Key_0);
        type("plain words");

        // The four buttons are one, and the list opens below it.
        QVERIFY(visible("alignChoice"));
        QVERIFY(!visible("align-Middle"));
        QVERIFY(shownAlignment().endsWith("align-left.svg"));
        clickItem("alignChoice");
        QVERIFY(visible("align-Left"));
        QVERIFY(visible("align-Middle"));
        QVERIFY(visible("align-Right"));
        QVERIFY(visible("align-Both sides"));
        screenshot("inks-alignment-list");
        clickItem("align-Middle");
        QVERIFY(!visible("align-Middle"));
        QCOMPARE(focused(), "editorText");
        QTRY_VERIFY(shownAlignment().endsWith("align-center.svg"));
        // The symbol follows the cursor through the document.
        press(Qt::Key_Up);
        QTRY_VERIFY(shownAlignment().endsWith("align-left.svg"));
        press(Qt::Key_Down);
        QTRY_VERIFY(shownAlignment().endsWith("align-center.svg"));
        // With the keyboard: open, move, choose.
        QVERIFY(QMetaObject::invokeMethod(find("alignChoice"), "forceActiveFocus"));
        press(Qt::Key_Down);
        QVERIFY(visible("align-Left"));
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QVERIFY(shownAlignment().endsWith("align-right.svg"));

        // The brush takes the title and gives it to the other line.
        QObject *editor = find("editorText");
        QCOMPARE(writer()->property("contents").toList().size(), 1);
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 0), Q_ARG(int, 7)));
        clickItem("brushButton");
        QVERIFY(writer()->property("painting").toBool());
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 8), Q_ARG(int, 13)));
        QTRY_VERIFY_WITH_TIMEOUT(!writer()->property("painting").toBool(), 3000);
        QCOMPARE(writer()->property("contents").toList().size(), 2);
        QCOMPARE(formatOf("plain").fontPointSize(), Headings::size(1, 14));
        QVERIFY(isBold("plain"));
        QTRY_VERIFY(shownAlignment().endsWith("align-left.svg"));
        // Used once: the next choice is left alone.
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 0), Q_ARG(int, 3)));
        QTest::qWait(700);
        QVERIFY(!writer()->property("painting").toBool());

        // The letters get a colour, and the button shows it; none is the usual black.
        QCOMPARE(find("textColor")->property("value").toString(), "");
        QVERIFY(!visible("cellFill")); // Only for the cells of a table.
        clickItem("textColor");
        clickItem("textColor-Blue");
        QCOMPARE(focused(), "editorText");
        QCOMPARE(formatOf("Chap").foreground().color(), QColor("#1f5fae"));
        QTRY_COMPARE(find("textColor")->property("value").toString(), "#1f5fae");
        QVERIFY(!formatOf("ter").hasProperty(QTextFormat::ForegroundBrush));

        // A table has no titles and no lists, but letters and placing.
        press(Qt::Key_End, Qt::ControlModifier);
        clickItem("addTable");
        QTRY_COMPARE(focused(), "table-0");
        QVERIFY(!find("styleChoice")->property("enabled").toBool());
        QVERIFY(!find("bulletButton")->property("enabled").toBool());
        const auto table = [this] { return find("table-0")->parent(); };
        const auto look = [this, table](int row, int column) {
            QVariantMap made;
            QObject *sheet = table()->property("spreadsheet").value<QObject *>();
            QMetaObject::invokeMethod(sheet, "format", Q_RETURN_ARG(QVariantMap, made),
                                      Q_ARG(int, row), Q_ARG(int, column));
            return made;
        };
        type("Hello");
        press(Qt::Key_Return);
        clickItem("tableCell-0-A1");
        const int plainHeight = table()->property("height").toInt();
        clickItem("boldButton");
        QVERIFY(look(0, 0).value("bold").toBool());
        QVERIFY(!look(1, 1).value("bold").toBool());
        QCOMPARE(focused(), "table-0");
        // The size, chosen in the list, which then gives the keyboard back to the table.
        clickItem("sizeChoice");
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QCOMPARE(look(0, 0).value("pointSize").toInt(), 24);
        QCOMPARE(focused(), "table-0");
        QVERIFY(table()->property("height").toInt() > plainHeight); // The row is higher.
        clickItem("alignChoice");
        clickItem("align-Right");
        QCOMPARE(look(0, 0).value("alignment").toInt(), int(Qt::AlignRight));
        QCOMPARE(focused(), "table-0");
        // Colours for the letters of a cell and behind it.
        QVERIFY(visible("cellFill"));
        clickItem("cellFill");
        clickItem("cellFill-Green");
        clickItem("textColor");
        clickItem("textColor-Red");
        QCOMPARE(look(0, 0).value("fill").toString(), "#dcede5");
        QCOMPARE(look(0, 0).value("color").toString(), "#c23b3b");
        QCOMPARE(focused(), "table-0");
        screenshot("inks-table-look");

        // The brush gives it to another cell, once.
        clickItem("tableCell-0-A1");
        clickItem("brushButton");
        QVERIFY(writer()->property("painting").toBool());
        clickItem("tableCell-0-B2");
        QVERIFY(!writer()->property("painting").toBool());
        QVERIFY(look(1, 1).value("bold").toBool());
        QCOMPARE(look(1, 1).value("pointSize").toInt(), 24);
        QCOMPARE(look(1, 1).value("alignment").toInt(), int(Qt::AlignRight));
        QVERIFY(!look(2, 2).value("bold").toBool());

        // Kept in the file, also for a cell without words, and back when it is opened.
        QVERIFY(QMetaObject::invokeMethod(table(), "focusGrid"));
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "editorText");
        const QString path = doc()->property("path").toString();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path) && !doc()->property("modified").toBool(), 5000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray bytes = file.readAll();
        file.close();
        const QVariantList kept = Docx::tables(bytes);
        QCOMPARE(kept.size(), 1);
        bool first = false;
        bool empty = false;
        for (const QVariant &found : kept.first().toMap().value("cells").toList()) {
            const QVariantMap cell = found.toMap();
            if (cell.value("row").toInt() == 0 && cell.value("column").toInt() == 0)
                first = cell.value("bold").toBool() && cell.value("pointSize").toInt() == 24
                        && cell.value("alignment").toInt() == int(Qt::AlignRight)
                        && cell.value("fill").toString() == "#dcede5"
                        && cell.value("color").toString() == "#c23b3b";
            if (cell.value("row").toInt() == 1 && cell.value("column").toInt() == 1)
                empty = cell.value("text").toString().isEmpty() && cell.value("bold").toBool();
        }
        QVERIFY(first);
        QVERIFY(empty);
        const QByteArray body = Zip::Reader(bytes).read("word/document.xml");
        QVERIFY(body.contains("<w:b/>"));
        QVERIFY(body.contains("<w:sz w:val=\"48\"/>"));
        QVERIFY(body.contains("<w:jc w:val=\"right\"/>"));
        QVERIFY(body.contains("<w:color w:val=\"1F5FAE\"/>")); // The blue letters,
        QVERIFY(body.contains("<w:color w:val=\"C23B3B\"/>")); // the red in the cell,
        QVERIFY(body.contains("w:fill=\"DCEDE5\"")); // and the green behind it.

        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument", Q_ARG(QVariant, path),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QTRY_VERIFY(find("table-0"));
        QVERIFY(look(0, 0).value("bold").toBool());
        QCOMPARE(look(0, 0).value("pointSize").toInt(), 24);
        QVERIFY(look(1, 1).value("bold").toBool());
        QVERIFY(!doc()->property("modified").toBool());

        closeWithEscape();
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(path));
    }

    // Claude and ChatGPT, from the AI button beside the half circle: the app installed
    // with an owner's password, and Ask in Search and in Inks, which opens the app with
    // the question written in. The copied answer is put in place of the text in Inks.
    void assistantsAreSetUpFromTheAiButton()
    {
        const QString here = m_home.path() + "/assistants";
        QVERIFY(QDir().mkpath(here));
        const auto program = [&here](const QString &name, const QByteArray &body) {
            QFile file(here + "/" + name);
            if (!file.open(QIODevice::WriteOnly))
                return QByteArray();
            file.write("#!/bin/sh\nhere=$(dirname \"$0\")\n" + body);
            file.close();
            file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return file.fileName().toLocal8Bit();
        };
        const auto touch = [&here](const char *name) {
            QFile file(here + "/" + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        const auto read = [&here](const char *name) {
            QFile log(here + "/" + name);
            return log.open(QIODevice::ReadOnly) ? QString::fromUtf8(log.readAll()) : QString();
        };
        // Claude's app, which writes down what it is started with.
        program("claude", "printf '%s\\n' \"$@\" >> \"$here/claude.log\"\n");
        QFile desktop(here + "/claude.desktop");
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        desktop.write("[Desktop Entry]\nType=Application\nName=Claude\nExec=" + here.toUtf8()
                      + "/claude %U\n");
        desktop.close();
        qputenv("ALBATROSS_PACKAGES", program("packages",
                "[ \"$1\" = list ] && [ -f \"$here/has-claude\" ] && "
                "printf 'claude-desktop\\t20\\t900\\tAnthropic\\tclaude:%s\\n' \"$here/claude.desktop\"\n"
                "exit 0\n"));
        // The program that works as administrator.
        qputenv("ALBATROSS_ASSISTANTS", program("assistants",
                "echo \"$1 $2\" >> \"$here/assistants.log\"\n"
                "read -r password\n"
                "[ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                "echo begun\n"
                "case $1 in\n"
                "install) echo 'dlstatus:1:50:x'\n"
                "    while [ ! -f \"$here/go\" ]; do sleep 0.05; done\n"
                "    touch \"$here/has-claude\"; echo installed ;;\n"
                "remove) rm -f \"$here/has-claude\"; echo removed ;;\n"
                "esac\nexit 0\n"));
        qputenv("ALBATROSS_ARCH", "x86_64");
        QObject *assistants = singleton("Assistants");
        QObject *packages = singleton("Packages");
        QObject *prefs = singleton("Prefs");
        QVERIFY(assistants->property("available").toBool());
        QVERIFY(QMetaObject::invokeMethod(packages, "refresh"));

        // The links that open the apps with a question, which the apps wait to send.
        const auto link = [assistants](const char *key, const char *question) {
            QString result;
            QMetaObject::invokeMethod(assistants, "link", Q_RETURN_ARG(QString, result),
                                      Q_ARG(QString, key), Q_ARG(QString, question));
            return result;
        };
        QCOMPARE(link("claude", "Hej & hå?"), "claude://claude.ai/new?q=Hej%20%26%20h%C3%A5%3F");
        QCOMPARE(link("chatgpt", "Hi"), "codex://threads/new?prompt=Hi");
        QCOMPARE(link("other", "Hi"), "");

        // The AI button: the two, neither installed.
        backHome();
        clickItem("assistantsButton");
        QTRY_VERIFY(visible("assistantSheet"));
        QTRY_COMPARE(focused(), "assistant-claude");
        QCOMPARE(text("assistantState-claude"), "Not installed");
        QCOMPARE(text("assistantState-chatgpt"), "Not installed");
        screenshot("assistants-choose");
        press(Qt::Key_Return);
        // The app, which has to come, and Ask, with what Anthropic collects.
        QTRY_COMPARE(text("assistantInstall"), "Install the app");
        QVERIFY(find("assistantAsk")->property("checked").toBool());
        QCOMPARE(text("assistantCollector"), "Anthropic collects the following:");
        QCOMPARE(text("assistantMain"), "Next");
        settle(1500);
        screenshot("assistants-claude");
        // The app cannot be left out.
        clickItem("assistantInstall");
        QVERIFY(find("assistantInstall")->property("checked").toBool());
        // Esc goes back to the two.
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "assistant-claude");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("assistantMain"), "Next");
        clickItem("assistantMain");
        QTRY_COMPARE(focused(), "assistantPassword");
        QVERIFY(text("assistantExplanation").startsWith("Claude is installed for everyone"));
        find("assistantPassword")->setProperty("text", "secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("assistantSheet"));
        QVERIFY(prefs->property("askClaude").toBool());
        // On the home screen at once, with how far it has come.
        QTRY_VERIFY(find("app-Claude"));
        QTRY_COMPARE(assistants->property("percent").toInt(), 25);
        touch("go");
        QTRY_COMPARE(text("noticeCardText"), "Claude is ready.");
        QVERIFY(QMetaObject::invokeMethod(packages, "refresh"));
        QTRY_COMPARE(packages->property("installed").toList().size(), 1);
        dismissNotices();

        // Ask in Search: the app opens with the question written in.
        backHome();
        press(Qt::Key_Space);
        type("why is the sky blue");
        QTRY_VERIFY(find("result-0"));
        QCOMPARE(find("result-0")->property("title").toString(), "Ask Claude");
        QCOMPARE(find("result-0")->property("detail").toString(), "why is the sky blue");
        screenshot("search-ask");
        press(Qt::Key_Return);
        QTRY_COMPARE(read("claude.log"), "claude://claude.ai/new?q=why%20is%20the%20sky%20blue\n");

        // Ask in Inks, about the chosen text, and the answer put in its place.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        type("hej vi ses");
        QObject *editor = find("editorText");
        QVERIFY(visible("askAssistant"));
        QCOMPARE(find("askAssistant")->property("enabled").toBool(), false); // Nothing is chosen.
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 0), Q_ARG(int, 10)));
        QTRY_VERIFY(find("askAssistant")->property("enabled").toBool());
        clickItem("askAssistant");
        QTRY_VERIFY(visible("askSheet"));
        QTRY_COMPARE(focused(), "askTask-formal");
        screenshot("inks-ask");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("askSheet"));
        QTRY_VERIFY(read("claude.log").endsWith(
                "claude://claude.ai/new?q=Make%20this%20text%20more%20formal.%20Keep%20its%20language."
                "%0A%0Ahej%20vi%20ses\n"));
        // Meanwhile Ask has the column at the left, in place of the table of contents.
        QTRY_VERIFY(visible("askPanel"));
        QVERIFY(!visible("contents"));
        QCOMPARE(text("askPanelQuestion"), "More formal");
        QVERIFY(!visible("putAnswer"));
        screenshot("inks-asked");
        // Copied from the document itself: not an answer.
        QGuiApplication::clipboard()->setText("hej vi ses");
        QTest::qWait(100);
        QVERIFY(!visible("putAnswer"));
        // As the app copies it: Markdown, with a quote, a list and bold.
        QGuiApplication::clipboard()->setText(
                "> Good day,\n>\n> I look forward to seeing you.\n\n"
                "Two things:\n\n- **Time:** at nine\n- **Place:** here\n");
        QTRY_VERIFY(visible("putAnswer"));
        QTRY_COMPARE(focused(), "putAnswerButton");
        QCOMPARE(text("askPanelAnswer"), "Good day,\nI look forward to seeing you.\nTwo things:\n"
                                         "\u2022 Time: at nine\n\u2022 Place: here");
        screenshot("inks-put-answer");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("askPanel"));
        QVERIFY(visible("contents"));
        screenshot("inks-answer-placed");
        // Without the marks, the quote grey, the list a list and bold bold.
        QTextDocument *written = textDocument();
        QCOMPARE(written->toPlainText(), "Good day,\n\nI look forward to seeing you.\n\nTwo things:\n\n"
                                         "Time: at nine\nPlace: here");
        QCOMPARE(editor->property("selectedText").toString().replace(QChar(0x2029), u'\n'),
                 written->toPlainText());
        const auto formatOf = [written](const QString &part) {
            QTextCursor at = written->find(part);
            at.setPosition(at.selectionStart() + 1);
            return at;
        };
        QCOMPARE(formatOf("Good").charFormat().foreground().color(), QColor(0x66, 0x66, 0x66));
        QVERIFY(formatOf("Good").block().blockFormat().intProperty(QTextFormat::BlockQuoteLevel) == 0);
        QVERIFY(!formatOf("Two").charFormat().hasProperty(QTextFormat::ForegroundBrush));
        QVERIFY(formatOf("Time").block().textList());
        QVERIFY(formatOf("Time").charFormat().fontWeight() >= QFont::Bold);
        QVERIFY(formatOf("at nine").charFormat().fontWeight() < QFont::Bold);
        QVERIFY(!formatOf("Two").block().textList());
        closeWithEscape();

        // In Settings too, on a page of its own.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Settings");
        clickItem("topic-AI assistants");
        QTRY_VERIFY(visible("settingsAssistantBoxes"));
        QCOMPARE(text("assistantState-claude"), "Installed · Ask on");
        closeWithEscape();

        // Installed already: only Ask is chosen, and Done keeps it.
        backHome();
        clickItem("assistantsButton");
        QTRY_VERIFY(visible("assistantSheet"));
        clickItem("assistant-claude");
        QTRY_COMPARE(text("assistantInstall"), "The app is installed");
        QCOMPARE(text("assistantMain"), "Done");
        clickItem("assistantAsk");
        clickItem("assistantMain");
        QTRY_VERIFY(!visible("assistantSheet"));
        QVERIFY(!prefs->property("askClaude").toBool());
        dismissNotices();
        press(Qt::Key_Space);
        type("why is the sky blue");
        QTest::qWait(300);
        QVERIFY(!find("result-0") || find("result-0")->property("title").toString() != "Ask Claude");
        press(Qt::Key_Escape);

        // Removed, with the password.
        backHome();
        clickItem("assistantsButton");
        QTRY_VERIFY(visible("assistantSheet"));
        clickItem("assistant-claude");
        QTRY_VERIFY(visible("assistantRemove"));
        clickItem("assistantRemove");
        QTRY_COMPARE(focused(), "assistantPassword");
        QCOMPARE(text("assistantMain"), "Remove");
        find("assistantPassword")->setProperty("text", "secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("noticeCardText"), "Claude is removed.");
        QCOMPARE(read("assistants.log"), "install claude\nremove claude\n");
        dismissNotices();
        QVERIFY(QMetaObject::invokeMethod(packages, "refresh"));
        QTRY_VERIFY(packages->property("installed").toList().isEmpty());
        qunsetenv("ALBATROSS_ASSISTANTS");
        qunsetenv("ALBATROSS_PACKAGES");
        qunsetenv("ALBATROSS_ARCH");
        backHome();
    }

    // Chosen text in Inks becomes a thing to do in On Deck.
    void textFromInksBecomesAThingToDo()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        type("Call the plumber about the leak");
        QCOMPARE(find("addToDeck")->property("enabled").toBool(), false); // Nothing is chosen.

        QObject *editor = find("editorText");
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 0), Q_ARG(int, 16)));
        QTRY_VERIFY(find("addToDeck")->property("enabled").toBool());
        // An icon, which says what it does when the pointer rests on it.
        QVERIFY(!visible("addToDeckTip"));
        QTest::mouseMove(m_window, centreOf("addToDeck"));
        QTRY_VERIFY(visible("addToDeckTip"));
        QCOMPARE(find("addToDeckTip")->property("text").toString(), "Add to On Deck");
        QTest::mouseMove(m_window, centreOf("editorText"));
        QTRY_VERIFY(!visible("addToDeckTip"));
        press(Qt::Key_D, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(focused(), "deckInput");
        QCOMPARE(find("deckInput")->property("text").toString(), "Call the plumber");
        screenshot("inks-add-to-deck");
        press(Qt::Key_Escape); // Gives up.
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(!visible("deckAdded"));

        // With the button, and a better wording.
        QVERIFY(QMetaObject::invokeMethod(editor, "select", Q_ARG(int, 0), Q_ARG(int, 16)));
        clickItem("addToDeck");
        QTRY_COMPARE(focused(), "deckInput");
        QVERIFY(QMetaObject::invokeMethod(find("deckInput"), "selectAll"));
        type("phone the plumber");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "editorText");
        QVERIFY(visible("deckAdded"));
        QCOMPARE(editor->property("selectedText").toString(), "Call the plumber"); // Still chosen.

        closeWithEscape();
        QCOMPARE(opened(), "");
        openDeck();
        QTRY_VERIFY(find("deck-phone the plumber"));
        QVERIFY(!find("deck-Call the plumber"));
        clickItem("remove-phone the plumber");
        QTRY_VERIFY(!find("deck-phone the plumber"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        // The document, with its text, is kept as it was written.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
    }

    // A picture in Inks is chosen with a click, and moved and sized by its frame.
    // A picture has a paragraph of its own, as a table: text above it or below it.
    void picturesSitBetweenParagraphsAndAreKept()
    {
        QImage image(200, 100, QImage::Format_RGB32);
        image.fill(Qt::blue);
        QVERIFY(image.save(m_root + "/Pictures/blue.png"));
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Inks");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "editorText");
        type("Above the picture");

        QVERIFY(QMetaObject::invokeMethod(find("writer"), "addPicture",
                                          Q_ARG(QVariant, m_root + "/Pictures/blue.png")));
        QTRY_COMPARE(focused(), "picture-0");
        const auto picture = [this] { return find("picture-0"); };
        QCOMPARE(picture()->property("width").toInt(), 200);
        QCOMPARE(picture()->property("height").toInt(), 100);
        QVERIFY(visible("pictureMove-0")); // The frame and the handle show while it is chosen.
        QVERIFY(!textDocument()->toHtml().contains("<img")); // It is not in the text.
        QTRY_COMPARE(find("pictureImage-0")->property("status").toInt(), 1); // Ready.
        screenshot("inks-picture");

        const auto place = [this, &picture] {
            int at = -1;
            QMetaObject::invokeMethod(doc(), "objectAt", Q_RETURN_ARG(int, at),
                                      Q_ARG(int, picture()->property("anchor").toInt()));
            return at;
        };
        const int below = int(QStringLiteral("Above the picture").size()) + 1;
        QCOMPARE(place(), below);

        // Arrow keys move it across and past a paragraph, and the handle across.
        const double x0 = picture()->property("relX").toDouble();
        press(Qt::Key_Right);
        QCOMPARE(picture()->property("relX").toDouble(), x0 + 12);
        press(Qt::Key_Up);
        QTRY_COMPARE(place(), 0);
        press(Qt::Key_Down);
        QTRY_COMPARE(place(), below);
        const QPoint grip = centreOf("pictureMove-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, grip);
        for (int step = 1; step <= 10; ++step)
            QTest::mouseMove(m_window, grip + QPoint(step * 10, 0));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, grip + QPoint(100, 0));
        QTest::qWait(200);
        QVERIFY(picture()->property("relX").toDouble() > x0 + 80);
        QCOMPARE(picture()->property("relY").toDouble(), 0.0);
        QCOMPARE(place(), below);

        // The corner makes it larger, in the same shape.
        const QPoint corner = centreOf("pictureCorner-0");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, corner);
        for (int step = 1; step <= 5; ++step)
            QTest::mouseMove(m_window, corner + QPoint(step * 20, 0));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, corner + QPoint(100, 0));
        QTest::qWait(200);
        QCOMPARE(picture()->property("width").toInt(), 300);
        QCOMPARE(picture()->property("height").toInt(), 150);
        const double x1 = picture()->property("relX").toDouble();

        // A click on the text chooses the text, and one on the picture the picture.
        // What is written at the end comes below it.
        QVERIFY(QMetaObject::invokeMethod(find("editorText"), "forceActiveFocus"));
        QVERIFY(!visible("pictureMove-0"));
        press(Qt::Key_End, Qt::ControlModifier);
        type("Below");
        QCOMPARE(place(), below);
        clickItem("pictureImage-0");
        QCOMPARE(focused(), "picture-0");

        // In the file as a picture that Word shows, and exactly where it lies.
        const QString path = doc()->property("path").toString();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path) && !doc()->property("modified").toBool(), 5000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray bytes = file.readAll();
        file.close();
        const QVariantList kept = Docx::images(bytes);
        QCOMPARE(kept.size(), 1);
        QCOMPARE(kept.first().toMap().value("x").toDouble(), x1);
        QCOMPARE(kept.first().toMap().value("width").toInt(), 300);
        const QByteArray body = Zip::Reader(bytes).read("word/document.xml");
        QVERIFY(body.indexOf("Above the picture") < body.indexOf("AlbatrossImage"));
        QVERIFY(body.indexOf("AlbatrossImage") < body.indexOf("Below"));
        QTextDocument read;
        QList<Docx::Place> places;
        QVERIFY(Docx::read(bytes, &read, &places));
        QCOMPARE(read.blockCount(), 2); // Not a second time, in the text.
        QCOMPARE(places.size(), 1);
        QCOMPARE(places.first().before, 1);
        QVERIFY(!read.toHtml().contains("<img"));

        closeWithEscape();
        QCOMPARE(opened(), "");
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(QMetaObject::invokeMethod(find("files"), "openDocument", Q_ARG(QVariant, path),
                                          Q_ARG(QVariant, false)));
        QTRY_COMPARE(focused(), "editorText");
        QTRY_VERIFY(find("picture-0"));
        QCOMPARE(picture()->property("relX").toDouble(), x1);
        QCOMPARE(place(), below);
        QCOMPARE(textDocument()->toPlainText().remove(QChar::ObjectReplacementCharacter),
                 "Above the picture\n\nBelow");
        QCOMPARE(picture()->property("width").toInt(), 300);
        QVERIFY(!doc()->property("modified").toBool());

        // Delete asks first.
        clickItem("pictureImage-0");
        press(Qt::Key_Delete);
        QVERIFY(visible("removeTableSheet"));
        QCOMPARE(focused(), "keepTable");
        press(Qt::Key_Return);
        QVERIFY(find("picture-0"));
        clickItem("pictureRemove-0");
        clickItem("deleteTable");
        QTRY_VERIFY(!visible("picture-0"));
        QCOMPARE(place(), -1);
        QTRY_VERIFY_WITH_TIMEOUT(!doc()->property("modified").toBool(), 5000);
        QFile again(path);
        QVERIFY(again.open(QIODevice::ReadOnly));
        QVERIFY(Docx::images(again.readAll()).isEmpty());

        // Ctrl+Z brings it back where it was.
        QCOMPARE(focused(), "editorText");
        press(Qt::Key_Z, Qt::ControlModifier);
        QTRY_VERIFY(visible("picture-0"));
        QCOMPARE(place(), below);

        closeWithEscape();
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(path));
    }

    // Under Diggy in Settings a pie shows where the disk goes.
    void settingsShowWhereTheDiskGoes()
    {
        const QString home = QString::fromLocal8Bit(qgetenv("HOME"));
        QVERIFY(QDir().mkpath(home + "/.local/share/flatpak/runtime/org.example"));
        const auto fill = [](const QString &path, int megabytes) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(QByteArray(megabytes * 1000000, 'x')) > 0;
        };
        QVERIFY(fill(m_root + "/big-file.bin", 3));
        QVERIFY(fill(home + "/.local/share/flatpak/runtime/org.example/files.bin", 2));

        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        // About comes first, and Settings opens on it.
        QCOMPARE(find("settings")->property("topics").toList().first().toString(), "About");
        QCOMPARE(find("settings")->property("topic").toString(), "About");
        QTRY_VERIFY(visible("aboutBanner") && visible("computerBlock") && visible("updatesBlock"));
        // What the computer is, read from the computer itself.
        QVERIFY(!text("computerName").isEmpty());
        QVERIFY(text("computerMemory").endsWith(" GB"));
        // From the USB stick it is the computer's own disk, which a Mac has not in /sys.
        if (!qEnvironmentVariableIsSet("ALBATROSS_FROM_STICK"))
            QVERIFY(text("computerStorage").endsWith(" GB"));
        screenshot("settings-about");
        // Storage is under the cards in About, and measured as it opens. There is no
        // topic for Files and folders.
        QVERIFY(!find("topic-Files and folders"));
        QVERIFY(visible("storageBlock"));
        QObject *storage = singleton("Storage");
        QVERIFY(storage);
        QTRY_VERIFY_WITH_TIMEOUT(!storage->property("measuring").toBool(), 20000);
        QVERIFY(storage->property("total").toLongLong() > 0);
        QVERIFY(storage->property("free").toLongLong() <= storage->property("total").toLongLong());
        QVERIFY(storage->property("diggy").toLongLong() >= 3000000);
        QVERIFY(storage->property("diggy").toLongLong() < 20000000);
        QVERIFY(storage->property("apps").toLongLong() >= 2000000);
        QVERIFY(storage->property("apps").toLongLong() < 20000000);
        QVERIFY(storage->property("albatross").toLongLong() >= 0);
        // Together they are what lies on the disk, not also what is kept back.
        const QStorageInfo disk(home);
        const qint64 counted = storage->property("albatross").toLongLong()
                + storage->property("diggy").toLongLong() + storage->property("apps").toLongLong();
        QVERIFY(qAbs(counted - (disk.bytesTotal() - disk.bytesFree())) < 500000000);
        QVERIFY(text("storage-apps").startsWith("Apps: "));
        QVERIFY(!text("storage-apps").contains("…"));
        QVERIFY(text("storageTotal").startsWith("Disk: "));
        QVERIFY(QMetaObject::invokeMethod(find("settings"), "showBlock", Q_ARG(QVariant, "Storage")));
        QTRY_VERIFY(find("settings")->property("blockShown").toBool());
        settle(300);
        screenshot("settings-storage");
        // Only from the USB stick does it say that nothing is kept instead.
        QVERIFY(visible("storage") && !visible("storageFromStick"));

        // Encrypting the whole disk: red while it is not, with the way to set it up: what it
        // means, then its password. Not built yet, so the last button cannot be pressed, and
        // nothing is changed.
        QCOMPARE(text("storageEncrypted"), "Not encrypted");
        QCOMPARE(find("storageEncrypted")->property("color").value<QColor>(), QColor("#c23b3b"));
        QVERIFY(!visible("toggle-encryptStorage"));
        QVERIFY(visible("encryptStorage"));
        QVERIFY(QMetaObject::invokeMethod(find("encryptStorage"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("diskSheet"));
        QCOMPARE(focused(), "diskNext");
        QCOMPARE(text("diskNext"), "Encrypt disk");
        settle(300);
        screenshot("disk-encrypt");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "diskPassword");
        QVERIFY(visible("diskNotReady"));
        QVERIFY(!find("diskNext")->property("enabled").toBool());
        screenshot("disk-encrypt-password");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("diskSheet"));
        QCOMPARE(focused(), "encryptStorage");
        settle(300);
        screenshot("settings-storage-encryption");

        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QFile::remove(m_root + "/big-file.bin"));
        QVERIFY(QDir(home + "/.local/share/flatpak").removeRecursively());
    }

    void aFolderIsDeletedFromTheTree()
    {
        QVERIFY(QDir(m_root).mkpath("Old stuff/Deeper"));
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QTRY_VERIFY(find("folder-Old stuff"));
        QTest::qWait(300);
        QVERIFY(!find("more-Old stuff"));
        clickItem("folder-Old stuff"); // A folder opens at once.
        settle(300);
        screenshot("diggy-tree");
        QObject *view = find("files");
        QCOMPARE(view->property("currentPath").toString(), m_root + "/Old stuff");
        QTRY_VERIFY(find("folderMenu-Old stuff"));
        settle(300);
        screenshot("tree-dots");
        clickItem("folderMenu-Old stuff");
        QTRY_COMPARE(focused(), "menuRename");
        clickItem("menuDelete");
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_VERIFY(!QFile::exists(m_root + "/Old stuff"));
        QVERIFY(QFile::exists(m_root + "/.trash/Old stuff/Deeper"));
        QCOMPARE(view->property("currentPath").toString(), m_root);
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // What is deleted goes to the trash, is no longer among the recent ones, and
    // can be put back or deleted for good.
    void theTrashKeepsRestoresAndDeletes()
    {
        QVERIFY(QDir(m_root).mkpath("Bin test"));
        QTest::qWait(1100);
        QVERIFY(QFile::copy(letter(), m_root + "/Bin test/Gone.docx"));
        QFile copy(m_root + "/Bin test/Gone.docx");
        QVERIFY(copy.open(QIODevice::ReadWrite));
        QVERIFY(copy.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime));
        copy.close();

        openFan();
        QCOMPARE(find("fan-0")->property("modelData").toMap().value("name").toString(), "Gone");
        press(Qt::Key_Escape);
        QTest::qWait(400);

        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        QObject *view = find("files");
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root + "/Bin test")));
        QTRY_VERIFY(find("row-Gone.docx"));
        QTest::qWait(300);
        clickItem("row-Gone.docx");
        // The notice that something came on deck lies over the corner for a while.
        dismissNotices();
        clickItem("deleteButton");
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_VERIFY(!QFile::exists(m_root + "/Bin test/Gone.docx"));
        closeWithEscape();

        openFan();
        for (int i = 0; i < 4; ++i) {
            QObject *icon = find(qPrintable(QString("fan-%1").arg(i)));
            QVERIFY(!icon || icon->property("modelData").toMap().value("name").toString() != "Gone");
        }
        press(Qt::Key_Escape);
        QTest::qWait(400);

        // Put back where it was, also when the folder is gone.
        QVERIFY(QDir(m_root + "/Bin test").removeRecursively());
        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        view = find("files"); // Diggy was opened anew.
        clickItem("trash");
        QTRY_VERIFY(find("trashed-Gone.docx"));
        QTest::qWait(300);
        clickItem("trashed-Gone.docx");
        screenshot("trash");
        clickItem("restoreButton");
        QTRY_VERIFY(QFile::exists(m_root + "/Bin test/Gone.docx"));
        QVERIFY(!find("trashed-Gone.docx"));

        // For good only after asking.
        // Old stuff, and in the whole run also what earlier tests removed.
        const int before = trashed().size();
        QVERIFY(before >= 1);
        clickItem("trashed-Old stuff");
        // Remove forever is in the preview, under what it removes.
        QCOMPARE(text("previewFolder"), "Old stuff");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "purgeButton");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "trashed-Old stuff");
        screenshot("trash-folder");
        clickItem("purgeButton");
        QTRY_COMPARE(focused(), "keepTrashButton");
        press(Qt::Key_Return);
        QVERIFY(QFile::exists(m_root + "/.trash/Old stuff"));
        clickItem("purgeButton");
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_VERIFY(!QFile::exists(m_root + "/.trash/Old stuff"));
        QCOMPARE(trashed().size(), before - 1);
        clickItem("emptyButton");
        screenshot("empty-trash");
        clickItem("confirmPurgeButton");
        QCOMPARE(trashed().size(), 0);
        QVERIFY(QFile::exists(m_outside + "/secret.txt")); // Links are not followed.

        // With the keyboard the trash is below the last folder.
        QVERIFY(QMetaObject::invokeMethod(view, "show", Q_ARG(QVariant, m_root)));
        QVERIFY(QMetaObject::invokeMethod(find("folderTree"), "forceActiveFocus"));
        for (int i = 0; i < 40 && !view->property("inTrash").toBool(); ++i)
            press(Qt::Key_Down);
        QVERIFY(view->property("inTrash").toBool());
        press(Qt::Key_Up);
        QVERIFY(!view->property("inTrash").toBool());
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void severalCellsAreMarked()
    {
        newSheetFromHome();
        for (const char *entry : {"1", "2", "3"}) {
            type(entry);
            press(Qt::Key_Return);
        }

        // Dragging with the mouse.
        dragBetween(centreOf("cell-A1"), centreOf("cell-B3"));
        QCOMPARE(text("cellName"), "A1:B3");
        screenshot("several-cells");
        clickItem("cellBold");
        for (const char *cell : {"cell-A1", "cell-A3", "cell-B2"})
            QVERIFY2(cellHas(cell, "bold").toBool(), cell);
        QVERIFY(!cellHas("cell-C1", "bold").toBool());
        press(Qt::Key_Z, Qt::ControlModifier); // All of it in one step.
        QVERIFY(!cellHas("cell-B2", "bold").toBool());

        // Shift and a click, and Shift and the arrows.
        clickItem("cell-A1");
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::ShiftModifier, centreOf("cell-C2"));
        QTest::qWait(200);
        QCOMPARE(text("cellName"), "A1:C2");
        clickItem("cell-A1");
        QCOMPARE(text("cellName"), "A1");
        press(Qt::Key_Down, Qt::ShiftModifier);
        press(Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(text("cellName"), "A1:A3");

        // A function gets the marked cells, marked already, and its result goes below them.
        clickItem("functionsButton");
        press(Qt::Key_Return);
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        press(Qt::Key_Return);
        QCOMPARE(shown(3, 0), "6");
        QCOMPARE(shown(0, 0), "1");

        // The dot in the corner, which is for fingers.
        clickItem("cell-A1");
        dragBetween(centreOf("selectionHandle"), centreOf("cell-A2"));
        QCOMPARE(text("cellName"), "A1:A2");

        press(Qt::Key_Delete);
        QCOMPARE(shown(0, 0), "");
        QCOMPARE(shown(1, 0), "");
        QCOMPARE(shown(2, 0), "3");
        press(Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(shown(1, 0), "2");

        if (QGuiApplication::platformName() == "offscreen") {
            press(Qt::Key_C, Qt::ControlModifier);
            clickItem("cell-C1");
            press(Qt::Key_V, Qt::ControlModifier);
            QCOMPARE(shown(0, 2), "1");
            QCOMPARE(shown(1, 2), "2");
        }
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // --- Squid and Settings ---

    void squidStartsWithoutAnyChats()
    {
        closeWithEscape(); // Leave the document.
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "addFirstAccount");
        // A welcome: the chats meet in the squid, and two sentences on what it is for.
        QVERIFY(isShown("welcomeTitle", "Welcome to Squid"));
        QVERIFY(shownText("welcomeText").startsWith("All your chats in one place."));
        QVERIFY(isShown("welcomeBanner"));
        settle(1600);
        screenshot("squid-empty");
        QVERIFY(!find("tab-whatsapp"));
        press(Qt::Key_Return); // Straight to what can be added, in Squid.
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "addAccount-whatsapp");
        QCOMPARE(opened(), "Squid");
    }

    void aChatAddedInSquidGetsATab()
    {
        // Adding leads through a window: what it is and what the company collects, then ready.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("chatSheet"));
        QCOMPARE(focused(), "chatSheetNext");
        QVERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        QVERIFY(!settingsContain("whatsapp=true"));
        screenshot("squid-chat-about");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("chatSheetNext"), "OK");
        QVERIFY(settingsContain("whatsapp=true"));
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("chatSheet"));
        QTRY_COMPARE(focused(), "tab-whatsapp");
        // Another from the gear: what is added already is not in the list.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        QCOMPARE(focused(), "menu-add");
        press(Qt::Key_Return);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "addAccount-messenger");
        screenshot("squid-add-account");
        press(Qt::Key_Space);
        QTRY_VERIFY(visible("chatSheet"));
        press(Qt::Key_Return);
        QTRY_COMPARE(text("chatSheetNext"), "OK");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("chatSheet"));
        QVERIFY(settingsContain("whatsapp=true"));
        QVERIFY(settingsContain("messenger=true"));
        QTRY_COMPARE(focused(), "tab-whatsapp");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "tab-messenger");
        press(Qt::Key_Return);
        QCOMPARE(find("squid")->property("current").toString(), "messenger");
        screenshot("squid");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Chats are added and removed under the gear in the corner, and not in Settings.
    void theGearAddsAndRemovesChats()
    {
        clickApp("app-Squid");
        QTRY_COMPARE(opened(), "Squid");
        QVERIFY(!find("addChat"));
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-add");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        clickVisible("addAccount-telegram");
        QTRY_VERIFY(visible("chatSheet"));
        // Not before it is turned on in the window.
        QVERIFY(!settingsContain("telegram=true"));
        QTest::qWait(250);
        clickItem("chatSheetNext");
        QVERIFY(settingsContain("telegram=true"));
        QTRY_COMPARE(text("chatSheetNext"), "OK");
        QCOMPARE(text("noticeCardTitle"), "Telegram");
        QCOMPARE(text("noticeCardText"), "Added to Squid.");
        clickItem("chatSheetNext");
        QTRY_VERIFY(!visible("chatSheet"));
        // Taken away at once, without a window.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-manage");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QVERIFY(visibleItem(m_window->contentItem(), "accountAction-whatsapp"));
        screenshot("squid-manage-accounts");
        clickVisible("accountAction-telegram");
        QVERIFY(!visible("chatSheet"));
        QVERIFY(settingsContain("telegram=false"));
        QCOMPARE(text("noticeCardText"), "Removed from Squid.");
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountAction-telegram"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        // Settings has no page for Squid.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        QVERIFY(!find("topic-Squid"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        // As the tests after it expect Squid: on the first chat.
        QVERIFY(QMetaObject::invokeMethod(find("squid"), "select", Q_ARG(QVariant, "whatsapp")));
    }

    // The chat pages themselves are not loaded here, so their counts are given.
    // --- Emails ---

    void emailAccountsAreAddedAndRemoved()
    {
        FakeImap imap;
        MailBox::setTestServer(imap.serverPort(), 0);
        clickApp("app-Emails");
        QTRY_COMPARE(opened(), "Emails");
        QTRY_COMPARE(focused(), "addFirstAccount");
        QVERIFY(!visible("addMail"));
        QVERIFY(isShown("welcomeTitle", "Welcome to Emails"));
        QVERIFY(shownText("welcomeText").startsWith("All your email in one place."));
        QVERIFY(isShown("welcomeBanner"));
        settle(1600);
        screenshot("emails-empty");

        // The gear in the corner adds it, in Emails.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        QCOMPARE(focused(), "menu-add");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "mailName");

        // A name is needed, and then the service, all with the keyboard.
        clickItem("addMailNext");
        QCOMPARE(text("addMailProblem"), "Give the account a name first.");
        QCOMPARE(focused(), "mailName");
        type("Work");
        press(Qt::Key_Return);
        QCOMPARE(focused(), "mailSystem");
        QCOMPARE(find("mailSystem")->property("options").toStringList(),
                 QStringList({"Gmail", "Outlook", "iCloud Mail", "Yahoo Mail"}));
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        settle(250);
        screenshot("add-mail-name");
        press(Qt::Key_Return);
        QCOMPARE(find("mailSystem")->property("value").toString(), "iCloud Mail");
        QCOMPARE(focused(), "addMailNext");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "field-address");
        QVERIFY(!visible("useWeb"));
        QVERIFY(!visible("useOwnApp"));
        settle(250);
        screenshot("add-mail-password");

        // The page where the password is made opens in the browser.
        m_urls.clear();
        clickItem("helpPage");
        QCOMPARE(m_urls, QStringList("https://account.apple.com"));

        // Going back keeps the name, and nothing has been added.
        clickItem("addMailBack");
        QTRY_COMPARE(focused(), "mailName");
        QCOMPARE(text("mailName"), "Work");
        clickItem("addMailNext");
        QTRY_COMPARE(focused(), "field-address");
        type("me@example.com");
        clickItem("field-password");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("signInNotice"), "The address or the app password was not accepted.");
        QVERIFY(!find("account-Work"));
        clearText("field-password");
        type("abcd abcd abcd abcd");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "addMailOk");
        QVERIFY(text("addMailDone").startsWith("Work now has a tab in Emails."));
        QVERIFY(text("addMailDone").contains("me@example.com"));
        QCOMPARE(text("noticeCardTitle"), "Work");
        QCOMPARE(text("noticeCardText"), "Added to Emails.");
        // Apple is told only what is before the @.
        QVERIFY(imap.commands.contains("LOGIN \"me\" \"abcdabcdabcdabcd\""));
        settle(250);
        screenshot("add-mail-done");
        press(Qt::Key_Return);
        const QString workTab = "tab-" + mailKey("Work");
        QTRY_COMPARE(focused(), workTab);

        // Two accounts cannot have the same name.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "mailName");
        type("work");
        clickItem("addMailNext");
        QCOMPARE(text("addMailProblem"), "Another account has that name.");
        press(Qt::Key_Escape); // Closes the window, not Emails.
        QTRY_COMPARE(focused(), workTab);
        QCOMPARE(opened(), "Emails");

        // Five is the most: Add account then shows them, and says so.
        for (const QString name : {"Two", "Three", "Four", "Five", "Six"})
            addMail(name, "gmail");
        QCOMPARE(mailAccounts().size(), 5);
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        press(Qt::Key_Return);
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QVERIFY(!visible("addMailSheet"));
        QVERIFY(find("account-Five"));
        QVERIFY(!find("account-Six"));
        QVERIFY(shownText("accountsNote").startsWith("You have 5 accounts"));
        settle(250);
        screenshot("emails-accounts");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        closeWithEscape();

        // A tab for each, with its name and the picture of the service.
        clickApp("app-Emails");
        const QString work = "tab-" + mailKey("Work");
        QTRY_COMPARE(focused(), work);
        QCOMPARE(find(work)->property("text").toString(), "Work");
        QCOMPARE(find(work)->property("icon").toString(), "icloudmail.png");
        QVERIFY(find("tab-" + mailKey("Five")));
        settle(250);
        screenshot("emails");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // The three dots under Manage accounts: Rename, Sign in again and Remove.
        clickApp("app-Emails");
        QTRY_COMPARE(focused(), work);
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-manage");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "accountAction-Work");
        const QString key = mailKey("Work");
        QVERIFY(!Accounts::load(key).isEmpty());
        clickItem("accountAction-Work");
        QTRY_COMPARE(focused(), "renameMail");
        settle(250);
        screenshot("mail-account");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "mailNewName");
        QCOMPARE(text("mailNewName"), "Work");
        type("Two");
        press(Qt::Key_Return);
        QCOMPARE(text("renameMailProblem"), "Another account has that name.");
        clearText("mailNewName");
        type("Job");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "renameMail");
        QCOMPARE(text("mailAccountDone"), "It is called Job now.");
        QVERIFY(find("account-Job"));
        QCOMPARE(mailKey("Job"), key);

        // Signing in again: the address is there, and a wrong password changes nothing.
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "field-address");
        // In the window, not the tab's own form under it.
        QCOMPARE(within("mailAccountSheet", "field-address")->property("text").toString(), "me@example.com");
        clickWithin("mailAccountSheet", "field-password");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(within("mailAccountSheet", "signInNotice")->property("text").toString(),
                     "The address or the app password was not accepted.");
        QCOMPARE(Accounts::load(key).value("password").toString(), "abcdabcdabcdabcd");
        clickWithin("mailAccountSheet", "field-password");
        within("mailAccountSheet", "field-password")->setProperty("text", QString());
        type("abcd abcd abcd abcd");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "renameMail");
        QCOMPARE(text("mailAccountDone"), "You are signed in again.");

        // Removing asks first, and takes the password away.
        clickItem("removeMail");
        QTRY_COMPARE(focused(), "keepMail");
        settle(250);
        screenshot("remove-mail");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "renameMail");
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "accountAction-Job");
        QVERIFY(find("account-Job"));
        press(Qt::Key_Return);
        clickItem("removeMail");
        clickItem("removeMailYes");
        QTRY_VERIFY(!find("account-Job"));
        QCOMPARE(text("noticeCardTitle"), "Job");
        QCOMPARE(text("noticeCardText"), "Removed from Emails.");
        QVERIFY(Accounts::load(key).isEmpty());
        QVERIFY(shownText("accountsNote").startsWith("Each account has a tab in Emails."));
        // Its key is not used again, as On Deck may still have mail from it.
        addMail("Work", "gmail");
        QVERIFY(mailKey("Work") != key);
        removeAllMail();
        QTRY_VERIFY(!find("account-Two"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        MailBox::setTestServer(0, 0);
    }

    // --- On Deck ---

    void thingsFromDiggyMailAndNotesAreOnDeck()
    {
        QVERIFY(QDir(m_root).mkpath("Later"));
        QVERIFY(!visible("deckBadge"));

        // A folder, from the menu of the three dots in the tree.
        clickApp("app-Files and folders");
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(find("files"), "show", Q_ARG(QVariant, m_root)));
        QTRY_VERIFY(find("folder-Later"));
        QTest::qWait(300);
        QTRY_VERIFY(find("folderMenu-Later"));
        clickItem("folderMenu-Later");
        clickItem("menuDeck");
        QTRY_VERIFY(visible("onDeck-Later"));
        closeWithEscape();
        QTRY_VERIFY(visible("deckBadge"));

        // A mail, in the second of two accounts.
        addMail("Home", "gmail");
        addMail("Work", "yahoomail");
        const QString work = mailKey("Work");
        QVERIFY(QMetaObject::invokeMethod(singleton("Deck"), "add", Q_ARG(QVariant, QVariantMap({
                {"kind", "mail"}, {"service", work}, {"ref", "1:2"}, {"title", "answer Emails"}}))));

        // A note of one's own.
        openDeck();
        QTRY_VERIFY(find("deckList")->property("activeFocus").toBool());
        clickItem("deckNew");
        QTRY_COMPARE(focused(), "deckNewTask");
        clickItem("deckNewTask");
        QTRY_COMPARE(focused(), "deckInput");
        for (const QChar letter : QString("buy milk"))
            QTest::keyClick(m_window, letter.toLatin1());
        press(Qt::Key_Return);
        QTRY_VERIFY(find("deck-buy milk"));
        QVERIFY(find("deck-answer Emails"));
        QVERIFY(find("deck-Later"));
        settle(300);
        screenshot("on-deck");

        // Space ticks off the note, which is first. It is then complete.
        press(Qt::Key_Space);
        QTRY_VERIFY(!find("deck-buy milk"));
        QVERIFY(!visible("deckClear"));
        clickItem("deckTabComplete");
        QTRY_VERIFY(find("deck-buy milk"));
        QVERIFY(visible("deckClear"));
        QCOMPARE(text("progress-buy milk"), "100%");
        clickItem("deckTabActive");
        QTRY_VERIFY(!find("deck-buy milk"));

        // Mail opens where it is, and going back leads to the list.
        openSource("deck-answer Emails");
        QTRY_COMPARE(opened(), "Emails");
        QCOMPARE(find("emails")->property("current").toString(), work);
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");

        QTest::qWait(300);
        openSource("deck-Later");
        QTRY_COMPARE(opened(), "Files and folders");
        QCOMPARE(find("files")->property("currentPath").toString(), m_root + "/Later");
        // A new name is followed.
        QVERIFY(QMetaObject::invokeMethod(find("files"), "show", Q_ARG(QVariant, m_root)));
        QVERIFY(QMetaObject::invokeMethod(find("files"), "askForNewName", Q_ARG(QVariant, m_root + "/Later")));
        for (const QChar letter : QString("Sooner"))
            QTest::keyClick(m_window, letter.toLatin1());
        press(Qt::Key_Return);
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");
        QTRY_VERIFY(find("deck-Sooner"));

        QTest::qWait(300);
        clickItem("deckTabComplete");
        QTRY_VERIFY(find("deck-buy milk"));
        clickItem("deckClear");
        QTRY_VERIFY(!find("deck-buy milk"));
        clickItem("deckTabActive");
        clickItem("remove-answer Emails");
        QTRY_VERIFY(!find("deck-answer Emails"));
        screenshot("on-deck-left");
        clickItem("remove-Sooner");
        QTRY_VERIFY(!find("deck-Sooner"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(!visible("deckBadge"));

        // Back to no mail, as before.
        removeAllMail();
        QVERIFY(QDir(m_root + "/Sooner").removeRecursively());
    }

    void newMessagesShowOnTheSquidIcon()
    {
        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "tab-whatsapp");
        report("whatsapp", 1);
        closeWithEscape();
        QVERIFY(find("squid")); // Running unseen,
        const int before = currentIndex();
        press(Qt::Key_Tab);     // without taking the keyboard.
        QVERIFY(currentIndex() != before);
        QVERIFY(visible("unreadBadge"));
        QCOMPARE(find("unreadCount")->property("text").toString(), "1");
        report("messenger", 2);
        QCOMPARE(find("unreadCount")->property("text").toString(), "3");
        report("messenger", 0);
        screenshot("badge");

        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "tab-whatsapp");
        closeWithEscape();
        QCOMPARE(find("unreadCount")->property("text").toString(), "1");

        // With the chats' notices off they are not kept running, which saves memory.
        quietChats(true);
        QTRY_VERIFY(!find("squid"));
        QVERIFY(!visible("unreadBadge"));
        quietChats(false);
        QTRY_VERIFY(find("squid"));
        quietChats(true);
    }

    // --- Albatross's own views ---

    void mailIsReadAndWritten()
    {
        const auto words = [](const char *text) { return QByteArray(text).toBase64(); };
        const QByteArray raw =
                "From: =?utf-8?B?" + words("Anna Åberg") + "?= <anna@example.com>\r\n"
                "To: me@example.com\r\n"
                "Subject: =?utf-8?Q?Lunch_on_Friday?=\r\n"
                "Date: Fri, 11 Dec 2026 11:30:00 +0100 (CET)\r\n"
                "Message-ID: <lunch@example.com>\r\n"
                "Content-Type: multipart/mixed; boundary=\"outer\"\r\n\r\n"
                "--outer\r\n"
                "Content-Type: multipart/alternative; boundary=inner\r\n\r\n"
                "--inner\r\n"
                "Content-Type: text/plain; charset=iso-8859-1\r\n"
                "Content-Transfer-Encoding: quoted-printable\r\n\r\n"
                "Hej! Ska vi =E4ta lunch?\r\n"
                "--inner\r\n"
                "Content-Type: text/html\r\n\r\n"
                "<img src=\"https://tracker.example.com/x.png\">Hej!\r\n"
                "--inner--\r\n"
                "--outer\r\n"
                "Content-Type: application/pdf\r\n"
                "Content-Disposition: attachment; filename=\"menu.pdf\"\r\n\r\n"
                "%PDF\r\n"
                "--outer--\r\n";
        QCOMPARE(Mime::body(raw), QString("Hej! Ska vi äta lunch?\n\nAttached: menu.pdf"));
        QCOMPARE(Mime::text(Mime::headers(raw).value("subject")), QString("Lunch on Friday"));
        QCOMPARE(Mime::body("Content-Type: text/html\r\n\r\n<p>One</p><p>Two <b>bold</b></p>"),
                 QString("One\nTwo bold"));
        // As a page: the formatting and the mail's own pictures, nothing from elsewhere.
        QVERIFY(Mime::page("Content-Type: text/plain\r\n\r\nOnly text", "image://mail/1/")
                        .html.isEmpty());
        QByteArray png;
        {
            QImage logo(800, 200, QImage::Format_RGB32);
            logo.fill(Qt::red);
            QBuffer buffer(&png);
            buffer.open(QIODevice::WriteOnly);
            logo.save(&buffer, "PNG");
        }
        const QByteArray designed =
                "Content-Type: multipart/mixed; boundary=outer\r\n\r\n"
                "--outer\r\n"
                "Content-Type: multipart/related; boundary=inner\r\n\r\n"
                "--inner\r\n"
                "Content-Type: text/html; charset=utf-8\r\n\r\n"
                "<html><head><link rel=\"stylesheet\" href=\"https://example.com/s.css\">"
                "<style>@import url(https://example.com/t.css); p { color: red }</style></head>"
                "<body background=\"https://example.com/bg.png\">"
                "<p>Hej <b>bold</b> <a href=\"https://example.com/more\">more</a></p>"
                "<table style=\"background-image: url('https://example.com/cell.png')\"><tr><td>"
                "<img src=\"https://tracker.example.com/x.png\" width=\"1\" height=\"1\">"
                "<img src=\"cid:Logo@Example\"><img src=\"file:///etc/hosts\">"
                "<img src=\"cid:missing@example\"></td></tr></table></body></html>\r\n"
                "--inner\r\n"
                "Content-Type: image/png; name=\"logo.png\"\r\n"
                "Content-Disposition: inline; filename=\"logo.png\"\r\n"
                "Content-ID: <logo@example>\r\n"
                "Content-Transfer-Encoding: base64\r\n\r\n"
                + png.toBase64() + "\r\n"
                "--inner--\r\n"
                "--outer\r\n"
                "Content-Type: application/pdf\r\n"
                "Content-Disposition: attachment; filename=\"menu.pdf\"\r\n\r\n"
                "%PDF\r\n"
                "--outer--\r\n";
        const Mime::Page page = Mime::page(designed, "image://mail/7/");
        QCOMPARE(page.pictures.size(), 1);
        QCOMPARE(page.pictures.first().content, png);
        QVERIFY(page.html.contains("font-weight:700") || page.html.contains("font-weight:600"));
        QVERIFY(page.html.contains("href=\"https://example.com/more\""));
        QVERIFY(page.html.contains("<img src=\"image://mail/7/0\" width=\"800\" height=\"200\""));
        QCOMPARE(page.html.count("<img"), 1);
        QVERIFY(!page.html.contains("tracker"));
        QVERIFY(!page.html.contains("file:"));
        QVERIFY(!page.html.contains("bg.png"));
        QVERIFY(!page.html.contains("cell.png"));
        QVERIFY(!page.html.contains(".css"));
        QVERIFY(page.html.contains("Attached: menu.pdf"));
        QVERIFY(!page.html.contains("logo.png"));
        QVERIFY(Mime::fitted(page.html, 400)
                        .contains("<img src=\"image://mail/7/0\" width=\"400\" height=\"100\""));
        QCOMPARE(Mime::fitted(page.html, 1000), page.html);
        QCOMPARE(Mime::addresses("\"Berg, Bo\" <bo@example.com>; c@example.com"),
                 QStringList({"bo@example.com", "c@example.com"}));
        QVERIFY(Mime::addresses("bo@example.com, nonsense").isEmpty());
        QVERIFY(!Mime::compose("a@example.com", {"b@example.com"}, "Hi\r\nBcc: x@example.com",
                               "text", "").contains("\r\nBcc:"));

        FakeImap imap;
        FakeSmtp smtp;
        MailBox::setTestServer(imap.serverPort(), smtp.serverPort());
        imap.inbox = {{10, true, "From: Ad <ad@example.com>\r\nSubject: Buy now\r\n\r\nBuy."},
                      {11, true, "From: Bo <bo@example.com>\r\nSubject: Old news\r\n\r\nOld."},
                      {12, false, raw}};
        // A notice from before would lie over the button that sends.
        dismissNotices();
        const auto starred = [&imap](int uid) {
            for (const auto &mail : std::as_const(imap.inbox)) {
                if (mail.uid == uid)
                    return mail.flagged;
            }
            return false;
        };

        clickApp("app-Emails");
        QTRY_COMPARE(focused(), "addFirstAccount");
        closeWithEscape();
        // An account that is no longer signed in to asks for it in Emails.
        addMail("Home", "gmail");
        clickApp("app-Emails");
        QTRY_COMPARE(focused(), "tab-" + mailKey("Home"));
        QVERIFY(!visible("addToDeck")); // Each mail is put there by itself.
        QVERIFY(!visible("useWeb"));
        clickItem("field-address");
        type("me@example.com");
        clickItem("field-password");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("signInNotice"), "The address or the app password was not accepted.");
        clickItem("field-password");
        clearText("field-password");
        type("abcd abcd abcd abcd");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("mail-Lunch on Friday"));
        QVERIFY(find("mail-Old news"));
        QVERIFY(QFile(m_outside + "/.config/albatross/accounts.json").permissions()
                == (QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
        QTest::qWait(200);

        // With the keyboard: the newest is first, Enter reads it.
        QTRY_VERIFY(find("mailList")->property("activeFocus").toBool());
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "replyMail");
        QCOMPARE(text("mailSubject"), "Lunch on Friday");
        QVERIFY(text("mailText").startsWith("Hej! Ska vi äta lunch?"));
        // Shown as its page, without the picture from elsewhere.
        QVERIFY(visible("mailPage"));
        QVERIFY(!visible("mailText"));
        QVERIFY(text("mailPage").contains("Hej!"));
        QVERIFY(!text("mailPage").contains("tracker"));
        QTRY_VERIFY(imap.inbox.at(1).seen);
        screenshot("mail");

        // Starred at the service, which puts it on deck.
        press(Qt::Key_Right);
        QCOMPARE(focused(), "mailMark");
        QCOMPARE(text("mailMark"), "Star");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("mailMark"), "Starred");
        QVERIFY(starred(12));
        QVERIFY(visible("marked-Lunch on Friday"));
        QTRY_VERIFY(deckHas("Lunch on Friday"));
        // Which is told in a notice, over the corner where Send is.
        QTRY_COMPARE(singleton("Notices")->property("shown").toMap().value("title").toString(), "On Deck");
        dismissNotices();
        press(Qt::Key_Left);

        // Reply.
        press(Qt::Key_Return);
        QCOMPARE(focused(), "mailBody");
        QCOMPARE(text("mailTo"), "Anna Åberg <anna@example.com>");
        QCOMPARE(text("mailSubjectField"), "Re: Lunch on Friday");
        type("Yes");
        screenshot("reply");
        clickItem("sendMail");
        QTRY_VERIFY(!visible("sendMail"));
        QVERIFY(smtp.commands.contains("RCPT TO:<anna@example.com>"));
        QVERIFY(smtp.mail.contains("In-Reply-To: <lunch@example.com>"));
        QVERIFY(QByteArray::fromBase64(smtp.mail.mid(smtp.mail.indexOf("\r\n\r\n")))
                        .startsWith("Yes"));

        // A new mail to nobody is not sent, and not lost.
        clickItem("newMail");
        QCOMPARE(focused(), "mailTo");
        type("nobody");
        clickItem("sendMail");
        QVERIFY(visible("sendMail"));
        press(Qt::Key_Escape);
        clickItem("newMail");
        QCOMPARE(text("mailTo"), "nobody");
        clickItem("discardMail");

        // Removed: moved to the trash, whatever the service calls it.
        clickItem("mail-Old news");
        QTRY_COMPARE(text("mailSubject"), "Old news");
        QTest::qWait(300);
        clickItem("trashMail");
        QTRY_VERIFY(!find("mail-Old news"));
        QCOMPARE(imap.trash, QList<int>{11});
        QVERIFY(imap.commands.contains("UID MOVE 11 \"[Gmail]/Bin\""));
        QCOMPARE(text("mailNotice"), "The mail is in the trash.");
        QVERIFY(!visible("trashMail"));
        // A server that cannot move: a copy, and the one in the inbox taken away.
        imap.capabilities = "IMAP4rev1 UIDPLUS";
        clickItem("mail-Buy now");
        QTRY_COMPARE(text("mailSubject"), "Buy now");
        QTest::qWait(300);
        clickItem("trashMail");
        QTRY_VERIFY(!find("mail-Buy now"));
        QVERIFY(imap.commands.contains("UID EXPUNGE 10"));
        QCOMPARE(imap.inbox.size(), 1);
        QTest::qWait(300);
        closeWithEscape();
        QCOMPARE(opened(), "");

        // From On Deck straight to the mail.
        openDeck();
        QTRY_VERIFY(find("deck-Lunch on Friday"));
        QTest::qWait(300);
        openSource("deck-Lunch on Friday");
        QTRY_COMPARE(opened(), "Emails");
        QTRY_COMPARE(text("mailSubject"), "Lunch on Friday");
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");
        QTest::qWait(300);
        QVERIFY(visible("mark-Lunch on Friday"));
        screenshot("deck-starred");
        // Taken off here, the star goes at Google too.
        clickItem("remove-Lunch on Friday");
        QTRY_VERIFY(!starred(12));
        closeWithEscape();

        // Starred or not in the phone: on deck, and off again, when Emails looks.
        imap.inbox.append({13, false, "From: Cy <cy@example.com>\r\nSubject: Buy now\r\n\r\nHi.", false,
                           true});
        clickApp("app-Emails");
        QTRY_VERIFY(isShown("refreshMail"));
        QTest::qWait(300);
        clickItem("refreshMail");
        QTRY_VERIFY(deckHas("Buy now"));
        QTRY_VERIFY(visible("marked-Buy now"));
        imap.inbox.last().flagged = false;
        clickItem("refreshMail");
        QTRY_VERIFY(!deckHas("Buy now"));
        closeWithEscape();

        // Outlook signs in on Microsoft's page, and is then asked through Graph.
        FakeHttp microsoft;
        bool refused = false;
        QByteArray outlookLogo;
        {
            QImage logo(30, 10, QImage::Format_RGB32);
            logo.fill(Qt::blue);
            QBuffer buffer(&outlookLogo);
            buffer.open(QIODevice::WriteOnly);
            logo.save(&buffer, "PNG");
        }
        microsoft.handle = [&refused, outlookLogo](const FakeHttp::Request &request)
                -> FakeHttp::Reply {
            const QByteArray &to = request.target;
            if (refused)
                return to.endsWith("/token") ? FakeHttp::Reply{400, "{\"error\":\"invalid_grant\"}", {}}
                                             : FakeHttp::Reply{401, "{}", {}};
            if (to.endsWith("/token")) {
                // A work account that tells no address, only the name one signs in with.
                const QByteArray who =
                        QByteArray("{\"preferred_username\":\"me@work.example\"}").toBase64();
                return {200, "{\"access_token\":\"mail-token\",\"refresh_token\":\"r\","
                             "\"expires_in\":3600,\"id_token\":\"x." + who + ".y\"}", {}};
            }
            // Flagged on the web page, in another folder.
            if (to.contains("flagStatus%20eq%20'flagged'"))
                return {200, "{\"value\":[{\"id\":\"M9=\",\"subject\":\"Old contract\","
                             "\"receivedDateTime\":\"2026-10-01T10:30:00Z\"}]}", {}};
            if (to.contains("/mailFolders/inbox/messages"))
                return {200, "{\"value\":[{\"id\":\"M1=\",\"subject\":\"The offer\",\"isRead\":false,"
                             "\"receivedDateTime\":\"2026-12-11T10:30:00Z\","
                             "\"from\":{\"emailAddress\":{\"name\":\"Berg, Bo\","
                             "\"address\":\"bo@example.com\"}}}]}", {}};
            // The logo in the page is fetched, the PDF is only named.
            if (to.contains("/messages/M1%3D/attachments/L1"))
                return {200, "{\"contentId\":\"<Logo@Work>\",\"contentBytes\":\""
                                     + outlookLogo.toBase64() + "\"}", {}};
            if (to.contains("/messages/M1%3D/attachments"))
                return {200, "{\"value\":[{\"id\":\"L1\",\"name\":\"logo.png\",\"isInline\":true,"
                             "\"contentType\":\"image/png\",\"size\":300},"
                             "{\"id\":\"P1\",\"name\":\"offer.pdf\",\"isInline\":false,"
                             "\"contentType\":\"application/pdf\",\"size\":90000}]}", {}};
            if (to.contains("/messages/M1%3D") && request.method == "GET")
                return {200, "{\"subject\":\"The offer\",\"isRead\":false,\"hasAttachments\":true,"
                             "\"receivedDateTime\":\"2026-12-11T10:30:00Z\","
                             "\"internetMessageId\":\"<offer@example.com>\","
                             "\"from\":{\"emailAddress\":{\"name\":\"Berg, Bo\","
                             "\"address\":\"bo@example.com\"}},\"replyTo\":[],"
                             "\"body\":{\"contentType\":\"html\",\"content\":\"<p>Here it is.</p>"
                             "<img src='cid:logo@work'><img src='https://tracker.example.com/o.gif'>\"}}",
                    {}};
            if (to.endsWith("/sendMail"))
                return {202, {}, {}};
            return {200, "{}", {}};
        };
        Net::setTestServer(microsoft.url());
        Accounts::setRegisteredForTest(
                {{"microsoft", QJsonObject{{"clientId", "albatross-id"}}}});
        // One view at a time, as they have the same names in them.
        removeAllMail();
        clickApp("app-Emails");
        QTRY_COMPARE(focused(), "addFirstAccount");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "mailName");
        type("Job");
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "signInButton");
        QVERIFY(!visible("useOwnApp"));
        QVERIFY(!visible("useWeb"));
        settle(250);
        screenshot("add-mail-outlook");
        m_urls.clear();
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        screenshot("sign-in-waiting");
        // Given up, and begun again.
        clickItem("cancelSignIn");
        QVERIFY(mailAccounts().isEmpty());
        m_urls.clear();
        clickItem("signInButton");
        QTRY_COMPARE(m_urls.size(), 1);
        const QUrlQuery asked{QUrl(m_urls.first())};
        QCOMPARE(asked.queryItemValue("client_id"), "albatross-id");
        QVERIFY(m_urls.first().startsWith("https://login.microsoftonline.com/common/oauth2/v2.0/authorize?"));
        QCOMPARE(asked.queryItemValue("scope", QUrl::FullyDecoded),
                 "offline_access openid email profile Mail.ReadWrite Mail.Send");
        const QByteArray after = browserComesBack("good");
        QVERIFY(after.contains("<h1>Signed in</h1>"));
        QVERIFY(after.contains(">Go back to Albatross Emails</a>"));
        QTRY_COMPARE(focused(), "addMailOk");
        QVERIFY(text("addMailDone").contains("me@work.example"));
        QVERIFY(microsoft.asked("POST", "/token").first().body.contains("code=good"));
        // Loaded again, the page is the same and nothing more happens.
        QVERIFY(browserComesBack("good").contains("<h1>Signed in</h1>"));
        QCOMPARE(microsoft.asked("POST", "/token").size(), 1);

        // Its button puts Albatross in front of the browser, as one left it.
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QSignalSpy front(others, &OtherWindows::albatrossAsked);
        others->update(70, "firefox-esr", "Signed in", true);
        QTRY_VERIFY(others->inFront());
        QVERIFY(browse("/back?key=guess").startsWith("HTTP/1.1 404"));
        QVERIFY(front.isEmpty());
        QVERIFY(browse(buttonOn(after)).startsWith("HTTP/1.1 204"));
        QTRY_COMPARE(front.size(), 1);
        others->remove(70);
        QTest::qWait(200);
        QCOMPARE(opened(), "Emails");
        clickItem("addMailOk");
        QTRY_VERIFY(find("tab-" + mailKey("Job")));
        // Signed in to again from the three dots, in the browser.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-manage");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        clickItem("accountAction-Job");
        QTRY_COMPARE(focused(), "renameMail");
        clickItem("signInAgain");
        QTRY_COMPARE(focused(), "signInButton");
        m_urls.clear();
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(browserComesBack("good").contains(">Go back to Albatross Emails</a>"));
        QTRY_COMPARE(focused(), "renameMail");
        QCOMPARE(text("mailAccountDone"), "You are signed in again.");
        // Signed in twice; the tab, open in Emails meanwhile, may also have renewed its token.
        int codes = 0;
        for (const auto &request : microsoft.asked("POST", "/token"))
            codes += request.body.contains("code=good") ? 1 : 0;
        QCOMPARE(codes, 2);
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "accountAction-Job");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));
        QTRY_VERIFY(find("tab-" + mailKey("Job")));
        QTRY_VERIFY(isShown("mail-The offer"));
        QTest::qWait(300);
        const FakeHttp::Request inbox = microsoft.asked("GET", "/mailFolders/inbox").first();
        QCOMPARE(inbox.headers.value("authorization"), QByteArray("Bearer mail-token"));
        QVERIFY(inbox.headers.value("prefer").contains("ImmutableId"));

        // Read, and then marked as read there.
        clickItem("mail-The offer");
        QTRY_COMPARE(text("mailText"), "Here it is.\n\nAttached: offer.pdf");
        QVERIFY(text("mailPage").contains("<img src=\"image://mail/"));
        QCOMPARE(text("mailPage").count("<img"), 1);
        QVERIFY(text("mailPage").contains("Attached: offer.pdf"));
        QVERIFY(!text("mailPage").contains("tracker"));
        QVERIFY(microsoft.asked("GET", "/attachments/P1").isEmpty());
        QVERIFY(microsoft.asked("GET", "/messages/M1%3D?").first().headers.value("prefer")
                        .contains("outlook.body-content-type=\"html\""));
        QTRY_COMPARE(microsoft.asked("PATCH", "/messages/M1%3D").size(), 1);
        QCOMPARE(microsoft.asked("PATCH", "/messages/M1%3D").first().body,
                 QByteArray("{\"isRead\":true}"));
        screenshot("outlook");

        // Answered, as the mail itself and in the same conversation.
        QTest::qWait(300);
        clickItem("replyMail");
        QCOMPARE(text("mailTo"), "\"Berg, Bo\" <bo@example.com>");
        type("Yes");
        clickItem("sendMail");
        QTRY_VERIFY(!visible("sendMail"));
        const FakeHttp::Request letter = microsoft.asked("POST", "/me/sendMail").first();
        QCOMPARE(letter.headers.value("content-type"), QByteArray("text/plain"));
        const QByteArray sentMail = QByteArray::fromBase64(letter.body);
        QVERIFY(sentMail.startsWith("From: <me@work.example>\r\n"));
        QVERIFY(sentMail.contains("To: bo@example.com\r\n"));
        QVERIFY(sentMail.contains("In-Reply-To: <offer@example.com>"));
        QTest::qWait(300);
        clickItem("mail-The offer");
        QTRY_VERIFY(isShown("trashMail"));
        QTRY_VERIFY(deckHas("Old contract"));
        QTest::qWait(300);
        QCOMPARE(text("mailMark"), "Flag");
        clickItem("mailMark");
        QTRY_COMPARE(text("mailMark"), "Flagged");
        QCOMPARE(microsoft.asked("PATCH", "/messages/M1%3D").last().body,
                 QByteArray("{\"flag\":{\"flagStatus\":\"flagged\"}}"));
        QTRY_VERIFY(deckHas("The offer"));
        // In the trash it is no longer on deck, and its flag is left alone.
        const qsizetype patches = microsoft.asked("PATCH", "/messages/M1%3D").size();
        clickItem("trashMail");
        QTRY_COMPARE(microsoft.asked("POST", "/messages/M1%3D/move").size(), 1);
        QCOMPARE(microsoft.asked("POST", "/messages/M1%3D/move").first().body,
                 QByteArray("{\"destinationId\":\"deleteditems\"}"));
        QTRY_VERIFY(!find("mail-The offer"));
        QVERIFY(!deckHas("The offer"));
        QCOMPARE(microsoft.asked("PATCH", "/messages/M1%3D").size(), patches);

        // When Microsoft no longer accepts the sign-in, it is asked for in Emails, and the
        // button on the last page leads there.
        refused = true;
        clickItem("refreshMail"); // The token is turned down,
        QTRY_VERIFY(!microsoft.asked("GET", "/mailFolders/inbox").isEmpty());
        QTest::qWait(300);
        clickItem("refreshMail"); // and no new one is given.
        QTRY_VERIFY(isShown("signInButton"));
        refused = false;
        m_urls.clear();
        clickItem("signInButton");
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(browserComesBack("good").contains(">Go back to Albatross Emails</a>"));
        QTRY_VERIFY(isShown("mail-The offer"));
        closeWithEscape();
        QVERIFY(deckHas("Old contract"));
        removeAllMail();
        QVERIFY(!deckHas("Old contract"));
        Accounts::setRegisteredForTest({});
        QCOMPARE(opened(), "");
        Net::setTestServer({});
        MailBox::setTestServer(0, 0);
    }

    // Files from Diggy and a signature in a mail that is written.
    void filesAndASignatureGoWithAMail()
    {
        // A name with other letters is read as other programs write it, too.
        const QByteArray composed = Mime::compose("a@example.com", {"b@example.com"}, "Hi", "Hej",
                                                  "", {{"hälsning.pdf", "%PDF one"}});
        QCOMPARE(Mime::body(composed), QString("Hej\n\nAttached: hälsning.pdf"));
        QVERIFY(composed.contains("Content-Type: application/pdf;\r\n"));
        QVERIFY(composed.contains("\r\n" + QByteArray("%PDF one").toBase64() + "\r\n--"));

        const auto write = [](const QString &path, const QByteArray &content) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(content);
        };
        QVERIFY(QDir(m_root).mkpath("Attach me/Deep"));
        const QString area = m_root + "/Attach me/";
        write(area + "one.txt", "First file");
        write(area + "Deep/two.txt", "Second file");
        const QByteArray large = QByteArray("0123456789abcdef").repeated(5 * 1024 * 1024 / 16);
        write(area + "large.bin", large);
        write(area + "huge.bin", QByteArray(19 * 1000 * 1000, 'x'));

        FakeImap imap;
        FakeSmtp smtp;
        FakeHttp microsoft;
        bool full = false;
        microsoft.handle = [&](const FakeHttp::Request &request) -> FakeHttp::Reply {
            const QByteArray &to = request.target;
            if (to.endsWith("/token"))
                return {200, "{\"access_token\":\"t\",\"refresh_token\":\"r\",\"expires_in\":3600}", {}};
            if (to.contains("/root/children"))
                return {200, "{\"value\":[{\"id\":\"d1\",\"name\":\"Work\",\"folder\":{}}]}", {}};
            if (to.contains("/items/d1/children"))
                return {200, "{\"value\":[{\"id\":\"f2\",\"name\":\"Cloudy.csv\",\"size\":7}]}", {}};
            if (to == "/content/f2")
                return {200, "1,2,3\r\n", {}};
            if (to.endsWith("/items/f2"))
                return {200, "{\"@microsoft.graph.downloadUrl\":\""
                             + microsoft.url().toString().toLatin1() + "/content/f2\"}", {}};
            if (to.endsWith("/me/messages"))
                return {201, "{\"id\":\"D1=\"}", {}};
            if (to.endsWith("/createUploadSession"))
                return {201, "{\"uploadUrl\":\"" + microsoft.url().toString().toLatin1()
                             + "/upload/1?authtoken=x\"}", {}};
            if (to.startsWith("/upload/1"))
                return full ? FakeHttp::Reply{507, "{}", {}} : FakeHttp::Reply{200, "{}", {}};
            if (to.contains("/mailFolders/inbox/messages"))
                return {200, "{\"value\":[]}", {}};
            return {202, "{}", {}};
        };
        Net::setTestServer(microsoft.url());
        MailBox::setTestServer(imap.serverPort(), smtp.serverPort());
        Accounts::setRegisteredForTest(
                {{"microsoft", QJsonObject{{"clientId", "albatross-id"}}}});
        imap.inbox = {{11, true, "From: Bo <bo@example.com>\r\nSubject: Old news\r\n\r\nOld."}};
        dismissNotices();
        Accounts::save("onedrive", {{"refresh", "r"}});
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("onedrive", true);
        prefs->setProperty("signature", "");
        addMail("Home", "gmail");
        Accounts::save(mailKey("Home"), {{"address", "me@example.com"},
                                         {"password", "abcdabcdabcdabcd"}});

        // Without a signature it is written there and then, in Emails. The mail stays.
        clickApp("app-Emails");
        QTRY_VERIFY(isShown("mail-Old news"));
        QTest::qWait(300);
        clickItem("newMail");
        type("bo@example.com");
        clickItem("mailBody");
        type("Hello");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "attachFile");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "signMail");
        press(Qt::Key_Return);
        QTRY_VERIFY(isShown("signatureSheet"));
        QCOMPARE(focused(), "signatureText");
        QCOMPARE(opened(), "Emails");
        type("Kind regards");
        press(Qt::Key_Return);
        type("Jo");
        QCOMPARE(prefs->property("signature").toString(), "Kind regards\nJo");
        settle(250);
        screenshot("signature");
        // Down from its last line: the box that puts it in every new mail.
        for (int i = 0; i < 3 && focused() == "signatureText"; ++i)
            press(Qt::Key_Down);
        QCOMPARE(focused(), "signatureNew");
        QCOMPARE(text("signatureNew"), "Add to new emails");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "signatureText");
        // Esc puts it away, back to Signature in the mail, which is as it was.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!isShown("signatureSheet"));
        QCOMPARE(focused(), "signMail");
        QCOMPARE(opened(), "Emails");
        QCOMPARE(text("mailBody"), "Hello");

        // It is put in, and taken away if pressed again.
        clickItem("signMail");
        QCOMPARE(text("mailBody"), "Hello\n\nKind regards\nJo");
        QVERIFY(find("signMail")->property("checked").toBool());
        clickItem("signMail");
        QCOMPARE(text("mailBody").trimmed(), "Hello");
        find("mailBody")->setProperty("text", "Hello\n\n> Old.");
        find("mailBody")->setProperty("cursorPosition", 5);
        clickItem("signMail");
        QCOMPARE(text("mailBody"), "Hello\n\nKind regards\nJo\n\n> Old.");

        // Files from two folders on the computer, with the keyboard.
        clickItem("attachFile");
        QTRY_VERIFY(find("attachList")->property("activeFocus").toBool());
        QVERIFY(!find("attachDone")->property("enabled").toBool());
        QTRY_VERIFY(find("attachRow-Attach me"));
        clickItem("attachRow-Attach me");
        QTRY_VERIFY(find("attachRow-one.txt"));
        press(Qt::Key_Return); // Deep comes first.
        QTRY_VERIFY(find("attachRow-two.txt"));
        press(Qt::Key_Return);
        press(Qt::Key_Left);
        QTRY_VERIFY(find("attachRow-one.txt"));
        clickItem("attachRow-huge.bin");
        QVERIFY(text("attachStatus").contains("is too large"));
        clickItem("attachRow-one.txt");
        QCOMPARE(text("attachStatus"), "2 files chosen, 21 bytes");
        settle(250);
        screenshot("attach");

        // And one from a cloud drive that is signed in to.
        clickItem("attachFrom-OneDrive");
        QTRY_VERIFY(find("attachRow-Work"));
        press(Qt::Key_Return);
        QTRY_VERIFY(find("attachRow-Cloudy.csv"));
        press(Qt::Key_Return);
        QCOMPARE(text("attachStatus"), "3 files chosen, 28 bytes");
        screenshot("attach-cloud");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "attachDone");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("attached-Cloudy.csv"));
        QVERIFY(!visible("attachSheet"));
        QCOMPARE(focused(), "attachFile");
        settle(250);
        screenshot("attached");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "attached-Cloudy.csv");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "attached-one.txt");
        press(Qt::Key_Return);
        QTRY_VERIFY(!find("attached-one.txt"));
        QVERIFY(QFile::exists(area + "one.txt"));

        clickItem("sendMail");
        QTRY_VERIFY(!visible("sendMail"));
        QCOMPARE(Mime::body(smtp.mail),
                 QString("Hello\n\nKind regards\nJo\n\n> Old.\n\nAttached: two.txt, Cloudy.csv"));
        QVERIFY(smtp.mail.contains(QByteArray("Second file").toBase64()));
        QVERIFY(smtp.mail.contains(QByteArray("1,2,3\r\n").toBase64()));
        QVERIFY(!smtp.mail.contains(QByteArray("First file").toBase64()));
        // The next mail starts without them.
        clickItem("newMail");
        QVERIFY(!find("attached-two.txt"));
        clickItem("discardMail");
        closeWithEscape();

        // Outlook: small files go with the mail, and large ones in pieces.
        removeAllMail();
        addMail("Job", "outlook");
        Accounts::save(mailKey("Job"), {{"address", "me@work.example"}, {"refresh", "r"}});
        clickApp("app-Emails");
        QTRY_VERIFY(find("tab-" + mailKey("Job")));
        QTest::qWait(500);
        const auto compose = [&](const char *file) {
            clickItem("newMail");
            type("bo@example.com");
            clickItem("attachFile");
            // It opens where it was the last time.
            QTRY_VERIFY(find("attachRow-Attach me") || find(file));
            if (!find(file))
                clickItem("attachRow-Attach me");
            QTRY_VERIFY(find(file));
            clickItem(file);
            clickItem("attachDone");
            QTRY_VERIFY(!visible("attachSheet"));
            clickItem("sendMail");
        };
        compose("attachRow-one.txt");
        QTRY_VERIFY(!visible("sendMail"));
        QCOMPARE(microsoft.asked("POST", "/me/sendMail").size(), 1);
        QCOMPARE(Mime::body(QByteArray::fromBase64(
                         microsoft.asked("POST", "/me/sendMail").first().body)),
                 QString("Attached: one.txt"));

        compose("attachRow-large.bin");
        QTRY_VERIFY(!visible("sendMail"));
        const auto session = microsoft.asked("POST", "/messages/D1%3D/attachments/createUploadSession");
        QCOMPARE(session.size(), 1);
        QVERIFY(session.first().body.contains("\"size\":5242880"));
        const auto pieces = microsoft.asked("PUT", "/upload/1");
        QCOMPARE(pieces.size(), 2);
        QCOMPARE(pieces.at(0).headers.value("content-range"), QByteArray("bytes 0-3145727/5242880"));
        QCOMPARE(pieces.at(1).headers.value("content-range"),
                 QByteArray("bytes 3145728-5242879/5242880"));
        QVERIFY(!pieces.at(0).headers.contains("authorization"));
        QVERIFY(pieces.at(0).body + pieces.at(1).body == large);
        const auto sending = microsoft.asked("POST", "/messages/D1%3D/send");
        QCOMPARE(sending.size(), 1);
        QCOMPARE(sending.first().headers.value("content-length"), QByteArray("0"));
        QCOMPARE(microsoft.asked("POST", "/me/sendMail").size(), 1);

        // It is not left as a draft when it did not work, and not lost here.
        full = true;
        compose("attachRow-large.bin");
        QTRY_COMPARE(microsoft.asked("DELETE", "/messages/D1%3D").size(), 1);
        QTRY_VERIFY(text("composeNotice").startsWith("The mail was not sent."));
        QVERIFY(find("attached-large.bin"));
        QCOMPARE(microsoft.asked("POST", "/messages/D1%3D/send").size(), 1);
        // Taken off the computer before it was sent.
        QVERIFY(QFile::remove(area + "large.bin"));
        clickItem("sendMail");
        QVERIFY(text("composeNotice").contains("is not there any more"));
        clickItem("discardMail");

        // With Add to new emails, a new mail starts with the signature, and an
        // answer has it above what is answered. Signature still takes it away.
        prefs->setProperty("signature", "Kind regards\nJo");
        prefs->setProperty("signatureNew", true);
        QObject *form = find("compose");
        QVERIFY(QMetaObject::invokeMethod(form, "clear"));
        QVERIFY(QMetaObject::invokeMethod(form, "write", Q_ARG(QVariant, QString()), Q_ARG(QVariant, QString()),
                                          Q_ARG(QVariant, QString()), Q_ARG(QVariant, QString())));
        QCOMPARE(text("mailBody"), "\n\nKind regards\nJo");
        QCOMPARE(find("mailBody")->property("cursorPosition").toInt(), 0);
        QTRY_VERIFY(find("signMail")->property("checked").toBool());
        clickItem("signMail");
        QCOMPARE(text("mailBody").trimmed(), "");
        QVERIFY(QMetaObject::invokeMethod(form, "clear"));
        QVERIFY(QMetaObject::invokeMethod(form, "write", Q_ARG(QVariant, QString("ann@example.com")),
                                          Q_ARG(QVariant, QString("Re: Hi")),
                                          Q_ARG(QVariant, QString("\n\nOn 1 Jan 2027, Ann wrote:\n> Hi")),
                                          Q_ARG(QVariant, QString("<1@example.com>"))));
        QCOMPARE(text("mailBody"), "\n\nKind regards\nJo\n\nOn 1 Jan 2027, Ann wrote:\n> Hi");
        prefs->setProperty("signatureNew", false);
        QVERIFY(QMetaObject::invokeMethod(form, "clear"));
        QVERIFY(QMetaObject::invokeMethod(form, "write", Q_ARG(QVariant, QString()), Q_ARG(QVariant, QString()),
                                          Q_ARG(QVariant, QString()), Q_ARG(QVariant, QString())));
        QCOMPARE(text("mailBody"), "");
        clickItem("discardMail");
        closeWithEscape();
        QCOMPARE(opened(), "");

        removeAllMail();
        Accounts::remove("onedrive");
        prefs->setProperty("onedrive", false);
        prefs->setProperty("signature", "");
        Accounts::setRegisteredForTest({});
        Net::setTestServer({});
        MailBox::setTestServer(0, 0);
        QVERIFY(QDir(area).removeRecursively());
    }

    // Spell check in a mail: the same wavy lines as in Inks, and Spelling from its
    // button, in a column at the right. Quoted lines are left alone.
    void aMailIsSpellChecked()
    {
        QObject *spelling = singleton("Spelling");
        if (!spelling->property("available").toBool())
            QSKIP("Built without Hunspell.");
        QObject *prefs = singleton("Prefs");
        const QString before = prefs->property("spellLanguages").toString();
        prefs->setProperty("spellLanguages", "zz_TEST");
        QTRY_VERIFY(spelling->property("active").toBool());

        // Quoted lines are not checked; the word being written is not marked.
        QVariantList found;
        QVERIFY(QMetaObject::invokeMethod(spelling, "misspeltIn", Q_RETURN_ARG(QVariantList, found),
                                          Q_ARG(QString, "Helo\n> Wurld\nhere wurld"), Q_ARG(int, 0),
                                          Q_ARG(int, -1), Q_ARG(int, 21)));
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().toMap().value("start").toInt(), 0);

        FakeImap imap;
        FakeSmtp smtp;
        MailBox::setTestServer(imap.serverPort(), smtp.serverPort());
        imap.inbox = {{11, true, "From: Bo <bo@example.com>\r\nSubject: Old news\r\n\r\nOld."}};
        dismissNotices();
        addMail("Home", "gmail");
        Accounts::save(mailKey("Home"), {{"address", "me@example.com"},
                                         {"password", "abcdabcdabcdabcd"}});
        clickApp("app-Emails");
        QTRY_VERIFY(isShown("mail-Old news"));
        QTest::qWait(300);
        clickItem("newMail");
        type("bo@example.com");
        clickItem("mailBody");
        type("Helo wurld");
        QTRY_VERIFY(visible("spellLine-0"));
        QTest::qWait(400);
        QVERIFY(!visible("spellLine-5"));
        type(" ");
        QTRY_VERIFY(visible("spellLine-5"));

        // From the button, with the keys.
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "attachFile");
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "spellMail");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "Helo");
        QTRY_COMPARE(focused(), "suggestion-Hello");
        settle(250);
        screenshot("mail-spelling");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("spellingWord"), "wurld");
        clickItem("suggestion-world");
        QTRY_COMPARE(text("spellingWord"), "No misspelt words.");
        QCOMPARE(text("mailBody"), "Hello world ");
        // Esc closes it, and not the mail.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("spellingPanel"));
        QVERIFY(visible("mailBody"));
        QCOMPARE(focused(), "mailBody");

        // The right button on a misspelt word opens it there.
        press(Qt::Key_End);
        type("Wurld");
        press(Qt::Key_Home);
        QTRY_VERIFY(visible("spellLine-12"));
        auto *body = qobject_cast<QQuickItem *>(find("mailBody"));
        QRectF place;
        QVERIFY(QMetaObject::invokeMethod(body, "positionToRectangle", Q_RETURN_ARG(QRectF, place),
                                          Q_ARG(int, 14)));
        QTest::mouseClick(body->window(), Qt::RightButton, {}, body->mapToScene(place.center()).toPoint());
        QTRY_VERIFY(visible("spellingPanel"));
        QCOMPARE(text("spellingWord"), "Wurld");
        clickItem("spellingClose");
        QTRY_VERIFY(!visible("spellingPanel"));

        clickItem("discardMail");
        closeWithEscape();
        QCOMPARE(opened(), "");
        removeAllMail();
        MailBox::setTestServer(0, 0);
        prefs->setProperty("spellLanguages", before);
    }

    void aCloudDriveIsBrowsedAndItsFilesEdited()
    {
        QFile letter(this->letter());
        QVERIFY(letter.open(QIODevice::ReadOnly));
        const QByteArray document = letter.readAll();

        FakeHttp cloud;
        cloud.handle = [&](const FakeHttp::Request &request) -> FakeHttp::Reply {
            const QByteArray &to = request.target;
            if (to.endsWith("/token"))
                return {200, "{\"access_token\":\"t\",\"refresh_token\":\"r\",\"expires_in\":3600}", {}};
            if (to.contains("/root/children") && request.method == "GET")
                return {200, "{\"value\":[\n                    {\"id\":\"f1\",\"name\":\"Report.docx\",\"size\":10,\"cTag\":\"v1\"},\n                    {\"id\":\"d1\",\"name\":\"Work\",\"folder\":{}}]}", {}};
            if (to.contains("/items/d1/children"))
                return {200, "{\"value\":[{\"id\":\"f2\",\"name\":\"Inside.csv\",\"size\":3}]}", {}};
            if (to == "/content/f1")
                return {200, document, {}};
            if (to.endsWith("/items/f1") && request.method == "GET")
                return {200, "{\"@microsoft.graph.downloadUrl\":\""
                             + cloud.url().toString().toLatin1() + "/content/f1\"}", {}};
            if (to.contains("$select=cTag"))
                return {200, "{\"cTag\":\"v1\"}", {}};
            return {200, "{}", {}};
        };
        Net::setTestServer(cloud.url());

        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("onedrive", true);
        QTest::qWait(100);
        QTRY_VERIFY(find("place-onedrive"));
        QTest::qWait(200);
        clickItem("place-onedrive");
        clickItem("field-client");
        clearText("field-client");
        type("app-id");
        m_urls.clear();
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(m_urls.first().contains("prompt=select_account"));
        const QByteArray after = browserComesBack("good");
        QVERIFY(after.contains(">Go back to Albatross Files and folders</a>"));
        QTRY_VERIFY(find("cloud-Report.docx"));
        browse(buttonOn(after));
        QTRY_COMPARE(find("files")->property("drive").toString(), "onedrive");
        QTRY_VERIFY(find("cloud-Report.docx"));
        QTest::qWait(300);
        QCOMPARE(cloud.asked("GET", "/root/children").first().headers.value("authorization"),
                 QByteArray("Bearer t"));

        // A folder opens at once, and is in the tree to the left.
        clickItem("cloud-Work");
        QTRY_VERIFY(find("cloud-Inside.csv"));
        clickItem("cloudCrumb-OneDrive");
        QTRY_VERIFY(find("cloud-Report.docx"));
        QTest::qWait(300);
        clickItem("cloudTree-Work");
        QTRY_VERIFY(find("cloud-Inside.csv"));
        QTest::qWait(300);
        QVERIFY(find("cloudTree")->property("activeFocus").toBool());
        press(Qt::Key_Up);
        QTRY_VERIFY(find("cloud-Report.docx"));
        press(Qt::Key_Down);
        QTRY_VERIFY(find("cloud-Inside.csv"));
        press(Qt::Key_Right);
        QVERIFY(find("cloudList")->property("activeFocus").toBool());
        press(Qt::Key_Left);
        QVERIFY(find("cloudTree")->property("activeFocus").toBool());
        clickItem("place-onedrive"); // The top of the drive.
        QTRY_VERIFY(find("cloud-Report.docx"));
        QTest::qWait(300);

        // A file is chosen first, and then opened.
        QVERIFY(!visible("cloudOpen"));
        clickItem("cloud-Report.docx");
        QVERIFY(!m_window->findChild<QObject *>("writer"));
        QTRY_VERIFY(visible("cloudOpen"));
        screenshot("cloud");
        clickItem("cloudDeck");
        QCOMPARE(text("cloudDeck"), "Take off deck");
        clickItem("cloudOpen");
        QTRY_COMPARE(focused(), "editorText");
        moveToEnd();
        type(" Changed");
        screenshot("cloud-editing");
        closeWithEscape();
        QTRY_COMPARE(cloud.asked("PUT", "/items/f1/content").size(), 1);
        const QByteArray sent = cloud.asked("PUT", "/items/f1/content").first().body;
        QVERIFY(sent.startsWith("PK") && sent != document);
        QTRY_COMPARE(text("cloudMessage"), "Saved to the drive.");
        QVERIFY(QDir(m_root + "/.cloud/onedrive").isEmpty());

        // To the hard drive.
        clickItem("cloud-Report.docx");
        clickItem("cloudCopy");
        QTRY_VERIFY(QFile::exists(m_root + "/Report.docx"));
        // Create, as on the computer. A new document is sent when it is closed.
        QTest::qWait(300);
        clickItem("createButton");
        QVERIFY(visible("folderItem"));
        screenshot("cloud-create");
        clickItem("documentItem");
        QTRY_COMPARE(focused(), "editorText");
        type("Made here");
        closeWithEscape();
        QTRY_COMPARE(cloud.asked("PUT", "/root:/Untitled%20document.docx:/content").size(), 1);
        QVERIFY(cloud.asked("PUT", "Untitled").first().body.startsWith("PK"));
        QTRY_COMPARE(text("cloudMessage"), "Saved to the drive.");
        QTRY_VERIFY(find("cloudList")->property("activeFocus").toBool());
        // One that is left empty is made too.
        QTest::qWait(300);
        clickItem("createButton");
        clickItem("spreadsheetItem");
        QTRY_VERIFY(m_window->findChild<QObject *>("cells"));
        QTest::qWait(500);
        closeWithEscape();
        QTRY_COMPARE(cloud.asked("PUT", "/root:/Untitled%20spreadsheet.xlsx:/content").size(), 1);
        QTRY_VERIFY(QDir(m_root + "/.cloud/onedrive/new").isEmpty()
                    || !QDir(m_root + "/.cloud/onedrive/new").exists());
        QTest::qWait(300);
        clickItem("createButton");
        clickItem("folderItem");
        type("Made");
        press(Qt::Key_Return);
        QTRY_COMPARE(cloud.asked("POST", "/root/children").size(), 1);
        QVERIFY(cloud.asked("POST", "/root/children").first().body.contains("Made"));

        // A folder is renamed through its three dots.
        QTRY_VERIFY(find("cloudMenu-Work"));
        QTest::qWait(300);
        clickItem("cloudMenu-Work");
        QVERIFY(!visible("cloudOpen"));
        clickItem("cloudRename");
        type("Job");
        press(Qt::Key_Return);
        QTRY_COMPARE(cloud.asked("PATCH", "/items/d1").size(), 1);
        QCOMPARE(cloud.asked("PATCH", "/items/d1").first().body, QByteArray("{\"name\":\"Job\"}"));

        // Deleting asks first.
        QTest::qWait(300);
        clickItem("cloud-Report.docx");
        clickItem("cloudDelete");
        QCOMPARE(focused(), "cloudKeep");
        press(Qt::Key_Return);
        QVERIFY(cloud.asked("DELETE", "f1").isEmpty());
        clickItem("cloud-Report.docx");
        clickItem("cloudDelete");
        press(Qt::Key_Tab);
        press(Qt::Key_Return);
        QTRY_COMPARE(cloud.asked("DELETE", "/items/f1").size(), 1);
        closeWithEscape();
        QCOMPARE(opened(), "");

        // From On Deck to the file on the drive.
        openDeck();
        QTRY_VERIFY(find("deck-Report.docx"));
        settle(300);
        screenshot("on-deck-cloud");
        openSource("deck-Report.docx");
        QTRY_COMPARE(opened(), "Files and folders");
        QCOMPARE(find("files")->property("drive").toString(), "onedrive");
        QTRY_VERIFY(visible("cloudOpen"));
        clickItem("cloudSignOut");
        QVERIFY(visible("field-client"));
        clickItem("place-harddrive");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("onedrive", true);
        QTest::qWait(100);
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");
        QTest::qWait(300);
        clickItem("remove-Report.docx");
        closeWithEscape();
        QVERIFY(QFile::remove(m_root + "/Report.docx"));
        Net::setTestServer({});
    }

    // The other two sign in in their own ways.
    void dropboxAndGoogleDriveSignIn()
    {
        FakeHttp cloud;
        cloud.handle = [](const FakeHttp::Request &request) -> FakeHttp::Reply {
            if (request.target.endsWith("/token"))
                return {200, "{\"access_token\":\"t\",\"refresh_token\":\"r\",\"expires_in\":3600}", {}};
            if (request.target.contains("list_folder"))
                return {200, "{\"entries\":[{\".tag\":\"file\",\"name\":\"Å.docx\",\n                                             \"path_display\":\"/Å.docx\",\"rev\":\"1\"}]}", {}};
            if (request.target.startsWith("/drive/v3/files?"))
                return {200, "{\"files\":[{\"id\":\"g1\",\"name\":\"Plan\",\n                        \"mimeType\":\"application/vnd.google-apps.document\"}]}", {}};
            return {200, "{}", {}};
        };
        Net::setTestServer(cloud.url());

        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("dropbox", true);
        singleton("Prefs")->setProperty("googledrive", true);
        QTest::qWait(100);
        QTRY_VERIFY(find("place-dropbox"));
        QTest::qWait(200);
        clickItem("place-dropbox");
        m_urls.clear();
        clickItem("field-client");
        type("key");
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(m_urls.first().startsWith("https://www.dropbox.com/oauth2/authorize?client_id=key"));
        QVERIFY(m_urls.first().contains("token_access_type=offline"));
        // As it is registered with Dropbox, to the letter.
        QCOMPARE(QUrlQuery(QUrl(m_urls.first())).queryItemValue("redirect_uri", QUrl::FullyDecoded),
                 "http://localhost:27351");
        QVERIFY(!m_urls.first().contains("scope="));
        browserComesBack("good");
        QTRY_VERIFY(find("cloud-Å.docx"));
        const QByteArray form = cloud.asked("POST", "/oauth2/token").first().body;
        QVERIFY(form.contains("code=good") && form.contains("code_verifier="));
        QVERIFY(form.contains("redirect_uri=http://localhost:27351"));

        clickItem("place-googledrive");
        m_urls.clear();
        clickItem("field-client");
        type("id");
        clickItem("field-secret");
        type("hidden");
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        const QUrl page(m_urls.first());
        QCOMPARE(page.host(), "accounts.google.com");
        QCOMPARE(QUrl(QUrlQuery(page).queryItemValue("redirect_uri", QUrl::FullyDecoded)).host(),
                 "127.0.0.1");
        QCOMPARE(QUrlQuery(page).queryItemValue("access_type"), "offline");
        QCOMPARE(QUrlQuery(page).queryItemValue("prompt"), "consent");
        // The browser is sent back. A stranger without the right state is ignored.
        browserComesBack("bad", "guess");
        QCOMPARE(cloud.asked("POST", "/token").size(), 1); // Only Dropbox's.
        browserComesBack("good");
        QTRY_VERIFY(find("cloud-Plan"));
        QVERIFY(cloud.asked("POST", "/token").last().body.contains("client_secret=hidden"));
        screenshot("google-drive");

        clickItem("cloudSignOut");
        clickItem("place-dropbox");
        clickItem("cloudSignOut");
        clickItem("place-harddrive");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("dropbox", true);
        singleton("Prefs")->setProperty("googledrive", true);
        QTest::qWait(100);
        closeWithEscape();
        QCOMPARE(opened(), "");
        Net::setTestServer({});
    }

    // With an app of Albatross's own registered, only "Sign in" is pressed.
    void signingInWithAlbatrossesOwnApp()
    {
        FakeHttp cloud;
        cloud.handle = [](const FakeHttp::Request &request) -> FakeHttp::Reply {
            if (request.target.endsWith("/token"))
                return {200, "{\"access_token\":\"t\",\"refresh_token\":\"r\",\"expires_in\":3600}", {}};
            if (request.target.contains("list_folder"))
                return {200, "{\"entries\":[{\".tag\":\"file\",\"name\":\"Å.docx\",\n                                             \"path_display\":\"/Å.docx\",\"rev\":\"1\"}]}", {}};
            return {200, "{}", {}};
        };
        Net::setTestServer(cloud.url());
        // What an earlier test left would be the user's own app, which goes first.
        Accounts::remove("dropbox");
        Accounts::remove("googledrive");
        Accounts::setRegisteredForTest(
                {{"microsoft", QJsonObject{{"clientId", "albatross-id"}}},
                 {"dropbox", QJsonObject{{"clientId", "albatross-key"}}},
                 {"google", QJsonObject{{"clientId", "albatross-google"}, {"clientSecret", "shh"}}}});

        // Albatross's ID is not the user's own, also when the user typed it before it was built in.
        Accounts::save("onedrive", {{"clientId", "albatross-id"}});
        QCOMPARE(Accounts::ownClientId("onedrive"), "");
        Accounts::save("onedrive", {{"clientId", "mine"}});
        QCOMPARE(Accounts::ownClientId("onedrive"), "mine");
        Accounts::remove("onedrive");

        clickApp("app-Files and folders");
        QTRY_COMPARE(focused(), "folderTree");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("dropbox", true);
        singleton("Prefs")->setProperty("googledrive", true);
        QTest::qWait(100);
        QTRY_VERIFY(find("place-dropbox"));
        QTest::qWait(200);

        // No ID is asked for, and the own app is a choice away.
        clickItem("place-dropbox");
        QVERIFY(!visible("field-client"));
        QVERIFY(visible("signInButton"));
        QVERIFY(visible("useOwnApp"));
        clickItem("useOwnApp");
        QVERIFY(visible("field-client"));
        QVERIFY(visible("useRegistered"));
        clickItem("useRegistered");
        QVERIFY(!visible("field-client"));

        m_urls.clear();
        clickItem("signInButton");
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(m_urls.first().startsWith("https://www.dropbox.com/oauth2/authorize?client_id=albatross-key"));
        browserComesBack("good");
        QTRY_VERIFY(find("cloud-Å.docx"));
        QVERIFY(Accounts::load("dropbox").value("registered").toBool());
        QCOMPARE(Accounts::load("dropbox").value("clientId").toString(), "albatross-key");

        // Signing out forgets Albatross's ID, so that it is not offered as the user's own.
        clickItem("cloudSignOut");
        QVERIFY(Accounts::load("dropbox").value("clientId").toString().isEmpty());
        QVERIFY(!visible("field-client"));

        // Google gets its secret too.
        clickItem("place-googledrive");
        m_urls.clear();
        clickItem("signInButton");
        QTRY_COMPARE(m_urls.size(), 1);
        QCOMPARE(QUrlQuery(QUrl(m_urls.first())).queryItemValue("client_id"), "albatross-google");
        clickItem("cancelSignIn");

        // An app of the user's own goes first, and is asked for again.
        clickItem("place-dropbox");
        clickItem("useOwnApp");
        clickItem("field-client");
        type("mine");
        m_urls.clear();
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls.size(), 1);
        QVERIFY(m_urls.first().startsWith("https://www.dropbox.com/oauth2/authorize?client_id=mine"));
        browserComesBack("good");
        QTRY_VERIFY(find("cloud-Å.docx"));
        QVERIFY(!Accounts::load("dropbox").value("registered").toBool());
        clickItem("cloudSignOut");
        QCOMPARE(Accounts::load("dropbox").value("clientId").toString(), "mine");

        Accounts::remove("dropbox");
        Accounts::remove("googledrive");
        Accounts::setRegisteredForTest({});
        clickItem("place-harddrive");
        // Added under the gear in the corner (cloudDrivesAreAddedAndShown).
        singleton("Prefs")->setProperty("dropbox", true);
        singleton("Prefs")->setProperty("googledrive", true);
        QTest::qWait(100);
        closeWithEscape();
        QCOMPARE(opened(), "");
        Net::setTestServer({});
    }

    // The real helper, as far as it goes without a phone and without the net.
    void theWhatsAppHelperAnswers()
    {
        const QString helper = QCoreApplication::applicationDirPath() + "/albatross-courier";
        if (!QFileInfo(helper).isExecutable())
            QSKIP("The WhatsApp helper was not built");
        qputenv("ALBATROSS_COURIER", helper.toLocal8Bit());
        Courier courier;
        qputenv("ALBATROSS_COURIER", "none");
        QVERIFY(courier.available());

        QSignalSpy events(&courier, &Courier::received);
        courier.send({{"cmd", "start"}});
        QTRY_VERIFY_WITH_TIMEOUT(!events.isEmpty(), 20000);
        const QVariantMap event = events.first().first().toMap();
        QCOMPARE(event.value("event").toString(), "state");
        QCOMPARE(event.value("state").toString(), "unlinked");

        // What it keeps is for the user alone.
        const QString store = m_outside + "/.local/share/albatross/";
        for (const char *name : {"whatsapp.db", "messages.db"}) {
            QVERIFY(QFile::exists(store + name));
            QVERIFY(!(QFile::permissions(store + name)
                      & (QFile::ReadGroup | QFile::ReadOther | QFile::WriteGroup
                         | QFile::WriteOther)));
        }
    }

    // The test stands in for the helper here.
    void chatsHaveAViewOfTheirOwn()
    {
        QObject *state = m_engine.singletonInstance<QObject *>("Albatross", "WhatsApp");
        auto *courier = qobject_cast<Courier *>(state->property("courier").value<QObject *>());
        QVERIFY(courier);
        QSignalSpy commands(courier, &Courier::sending);
        const auto last = [&commands] {
            return commands.isEmpty() ? QVariantMap() : commands.last().first().toMap();
        };

        QObject *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        // Turned on in Settings by an earlier test, unless the tests run in parts (main).
        prefs->setProperty("whatsapp", true);
        QVERIFY(settingsContain("whatsapp=true"));
        const QString quiet = prefs->property("quietNotices").toString();
        // With its notices off it connects only for Squid.
        chatNotices(false);
        courier->pretend(true);
        QTest::qWait(100);
        QVERIFY(commands.isEmpty());
        clickApp("app-Squid");
        QTRY_COMPARE(last().value("cmd").toString(), "start");
        closeWithEscape();
        QTRY_COMPARE(last().value("cmd").toString(), "stop");
        // With them on, from the start.
        chatNotices(true);
        QTRY_COMPARE(last().value("cmd").toString(), "start");
        courier->deliver("{\"event\":\"state\",\"state\":\"unlinked\"}");

        clickApp("app-Squid");
        QTRY_VERIFY(find("linkChat") && visible("linkChat"));
        QVERIFY(!visible("addToDeck"));
        screenshot("link-whatsapp");
        clickItem("linkChat");
        QCOMPARE(last().value("cmd").toString(), "link");
        courier->deliver("{\"event\":\"state\",\"state\":\"linking\",\"qr\":\"https://example.com/x.png\"}");
        QCOMPARE(find("linkCode")->property("source").toUrl(), QUrl()); // Nothing from the net.

        courier->deliver("{\"event\":\"state\",\"state\":\"connected\"}");
        const QByteArray chats = "{\"event\":\"chats\",\"chats\":[\n            {\"id\":\"anna\",\"name\":\"Anna\",\"last\":\"See you\",\"time\":1797000000,\"unread\":2},\n            {\"id\":\"club\",\"name\":\"Club\",\"last\":\"Hi\",\"time\":1796000000,\"unread\":5,\"muted\":true}]}";
        courier->deliver(QByteArray(chats).replace('\n', ' '));
        closeWithEscape();
        // The number on the home screen, without the muted chat.
        QTRY_VERIFY(visible("unreadBadge"));
        QCOMPARE(find("unreadCount")->property("text").toString(), "2");
        screenshot("chat-badge");

        clickApp("app-Squid");
        QTRY_VERIFY(find("chat-Anna") && visible("chat-Anna"));
        QTest::qWait(300);
        clickItem("chat-Anna");
        QCOMPARE(last().value("cmd").toString(), "open");
        QCOMPARE(last().value("chat").toString(), "anna");
        QCOMPARE(focused(), "chatInput");
        courier->deliver("{\"event\":\"messages\",\"chat\":\"anna\",\"messages\":["
                         "{\"id\":\"m1\",\"text\":\"Can you buy bread?\",\"time\":1797000000},"
                         "{\"id\":\"m2\",\"text\":\"<img src=x> On my way\",\"time\":1797000100,\"mine\":true}]}");
        QTRY_VERIFY(find("message-m2"));
        QTest::qWait(300);

        type("Yes");
        press(Qt::Key_Return);
        QCOMPARE(last().value("cmd").toString(), "send");
        QCOMPARE(last().value("text").toString(), "Yes");
        QCOMPARE(text("chatInput"), "");

        // One message on deck, with the keyboard: up to it, and Enter.
        press(Qt::Key_Up);
        QCOMPARE(find("messageList")->property("activeFocus").toBool(), true);
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("messageDeck-m1"));
        QCOMPARE(text("messageDeck-m1"), "Take off deck");
        screenshot("chat");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QCOMPARE(last().value("cmd").toString(), "close"); // What comes now is unread.

        openDeck();
        QTRY_VERIFY(find("deck-Anna: Can you buy bread?"));
        QTest::qWait(300);
        openSource("deck-Anna: Can you buy bread?");
        QTRY_COMPARE(opened(), "Squid");
        QTRY_COMPARE(last().value("cmd").toString(), "open");
        bool around = false;
        for (const QList<QVariant> &command : std::as_const(commands))
            around = around || command.first().toMap().value("around") == "m1";
        QVERIFY(around);
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");
        QTest::qWait(300);
        clickItem("remove-Anna: Can you buy bread?");
        closeWithEscape();

        courier->pretend(false);
        QTRY_COMPARE(last().value("cmd").toString(), "stop");
        QVERIFY(!visible("unreadBadge"));
        prefs->setProperty("quietNotices", quiet);
    }

    // A notice in the corner for a new message, new mail or an app that is ready.
    // It leads there, and can be turned off for each.
    void noticesTellAndLeadThere()
    {
        QObject *notices = singleton("Notices");
        QObject *prefs = singleton("Prefs");
        QVERIFY(QMetaObject::invokeMethod(notices, "dismiss"));
        QTRY_VERIFY(!visible("noticeCard"));

        // A chat page with more unread than before. A click goes to its tab.
        const QString quiet = prefs->property("quietNotices").toString();
        chatNotices(true);
        prefs->setProperty("telegram", true);
        QTRY_VERIFY(find("squid"));
        report("telegram", 2);
        QTRY_VERIFY(visible("noticeCard"));
        QCOMPARE(text("noticeCardTitle"), "Telegram");
        QCOMPARE(text("noticeCardText"), "2 new messages");
        settle(500);
        screenshot("notice-chat");
        clickItem("noticeCard");
        QTRY_COMPARE(opened(), "Squid");
        QTRY_COMPARE(focused(), "tab-telegram");
        QTRY_VERIFY(!visible("noticeCard"));
        // Nothing while it is seen.
        report("telegram", 3);
        QTest::qWait(100);
        QVERIFY(!visible("noticeCard"));
        closeWithEscape();
        report("telegram", 0);
        // It goes by itself, but not while the pointer rests on it.
        notices->setProperty("stay", 300);
        report("telegram", 1);
        QTRY_VERIFY(visible("noticeCard"));
        QTest::mouseMove(m_window, centreOf("noticeCard"));
        QTest::qWait(600);
        QVERIFY(visible("noticeCard"));
        QTest::mouseMove(m_window, QPoint(20, 300));
        QTRY_VERIFY(!visible("noticeCard"));
        notices->setProperty("stay", 6000);
        report("telegram", 0);
        prefs->setProperty("telegram", false);

        // WhatsApp tells who wrote, and what. Ctrl+Enter goes to the chat.
        QObject *whatsapp = singleton("WhatsApp");
        auto *courier = qobject_cast<Courier *>(whatsapp->property("courier").value<QObject *>());
        QVERIFY(courier);
        prefs->setProperty("whatsapp", true);
        courier->pretend(true);
        QTRY_VERIFY(whatsapp->property("wanted").toBool());
        courier->deliver("{\"event\":\"state\",\"state\":\"connected\"}");
        const auto chats = [courier](int anna, int club) {
            courier->deliver(QStringLiteral(
                    "{\"event\":\"chats\",\"chats\":[{\"id\":\"anna\",\"name\":\"Anna\","
                    "\"last\":\"Are you coming?\",\"unread\":%1},{\"id\":\"club\",\"name\":\"Club\","
                    "\"last\":\"Hi all\",\"unread\":%2,\"muted\":true}]}").arg(anna).arg(club).toUtf8());
        };
        chats(1, 5); // What was there before says nothing,
        QTest::qWait(100);
        QVERIFY(!visible("noticeCard"));
        chats(1, 6); // nor a silenced chat.
        QTest::qWait(100);
        QVERIFY(!visible("noticeCard"));
        chats(2, 6);
        QTRY_VERIFY(visible("noticeCard"));
        QCOMPARE(text("noticeCardTitle"), "Anna");
        QCOMPARE(text("noticeCardText"), "Are you coming?");
        QCOMPARE(opened(), "");
        QSignalSpy commands(courier, &Courier::sending);
        QTest::keyClick(m_window, Qt::Key_Return, Qt::ControlModifier);
        QTRY_COMPARE(opened(), "Squid");
        QTRY_VERIFY(!commands.isEmpty() && commands.last().first().toMap().value("cmd") == "open");
        QCOMPARE(commands.last().first().toMap().value("chat").toString(), "anna");
        closeWithEscape();
        courier->pretend(false);
        QTRY_VERIFY(!whatsapp->property("wanted").toBool());

        // New mail is looked for in the background, and the first look only notes
        // what is there.
        FakeImap imap;
        MailBox::setTestServer(imap.serverPort(), 0);
        imap.inbox = {{21, true, "From: Bo <bo@example.com>\r\nSubject: Old news\r\n\r\nOld."}};
        QObject *watch = find("mailWatch");
        watch->setProperty("first", 50);
        // An account from when there was one for each service is taken over, with its password.
        {
            MailBox box;
            box.setProvider("gmail");
            box.setAccount("gmail");
            box.signInWithPassword("me@example.com", "abcd abcd abcd abcd");
            QTRY_COMPARE(box.state(), QString("ready"));
        }
        prefs->setProperty("gmail", true);
        QVERIFY(QMetaObject::invokeMethod(singleton("Mails"), "takeOver"));
        QVERIFY(!prefs->property("gmail").toBool());
        QCOMPARE(mailKey("Gmail"), QString("gmail"));
        QTRY_VERIFY(find("mailWatch-gmail"));
        QObject *gmail = find("mailWatch-gmail");
        QTRY_COMPARE(gmail->property("messages").toList().size(), 1);
        QTest::qWait(100);
        QVERIFY(!visible("noticeCard"));
        imap.inbox.append({22, false, "From: Cy <cy@example.com>\r\nSubject: Tickets for Saturday"
                                      "\r\n\r\nHi"});
        QVERIFY(QMetaObject::invokeMethod(watch, "look"));
        QTRY_VERIFY(visible("noticeCard"));
        QCOMPARE(text("noticeCardTitle"), "Cy");
        QCOMPARE(text("noticeCardText"), "Tickets for Saturday");
        settle(500);
        screenshot("notice-mail");
        clickItem("noticeCard");
        QTRY_COMPARE(opened(), "Emails");
        QTRY_COMPARE(text("mailSubject"), "Tickets for Saturday");
        closeWithEscape();

        // Turned off in Settings, nothing is told. It is still looked at, for what is starred.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Notices");
        QVERIFY(find("notice-gmail")->property("checked").toBool());
        QVERIFY(visible("notice-flathub"));
        // The notice in the picture comes and goes by itself.
        QTRY_COMPARE_WITH_TIMEOUT(find("noticeExampleCard")->property("opacity").toReal(), 1.0, 6000);
        settle(500);
        screenshot("notices-settings");
        clickItem("notice-gmail");
        QVERIFY(!find("notice-gmail")->property("checked").toBool());
        QVERIFY(notices->property("quiet").toStringList().contains("gmail"));
        closeWithEscape();
        const int asked = imap.commands.count("SELECT INBOX");
        imap.inbox.append({23, false, "From: Di <di@example.com>\r\nSubject: Later\r\n\r\nHi"});
        QVERIFY(QMetaObject::invokeMethod(watch, "look"));
        QTRY_COMPARE(imap.commands.count("SELECT INBOX"), asked + 1);
        QTest::qWait(300);
        QVERIFY(!visible("noticeCard"));
        QVERIFY(QMetaObject::invokeMethod(notices, "allow", Q_ARG(QVariant, "gmail"),
                                          Q_ARG(QVariant, true)));
        removeAllMail();
        MailBox::setTestServer(0, 0);
        watch->setProperty("first", 1000000000);

        // An app that is ready leads to Settings, Apps, where it is listed. Only
        // what went wrong cannot be turned off.
        QObject *jobs = singleton("Jobs");
        const auto ended = [jobs](bool ok) {
            QVERIFY(QMetaObject::invokeMethod(jobs, "ended", Q_ARG(QVariant, "flatpak:org.example.Game"),
                    Q_ARG(QVariant, "org.example.Game"), Q_ARG(QVariant, "Game"), Q_ARG(QVariant, ""),
                    Q_ARG(QVariant, "flathub"), Q_ARG(QVariant, false), Q_ARG(QVariant, ok)));
        };
        ended(true);
        QTRY_COMPARE(text("noticeCardText"), "Game is ready.");
        clickItem("noticeCard");
        QTRY_COMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "Apps");
        press(Qt::Key_Left);
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(QMetaObject::invokeMethod(notices, "allow", Q_ARG(QVariant, "flathub"),
                                          Q_ARG(QVariant, false)));
        ended(true);
        QTest::qWait(100);
        QVERIFY(!visible("noticeCard"));
        ended(false);
        QTRY_COMPARE(text("noticeCardText"), "Game could not be added.");
        QVERIFY(QMetaObject::invokeMethod(jobs, "forget", Q_ARG(QVariant, "flatpak:org.example.Game")));
        clickItem("noticeCardClose");
        QTRY_VERIFY(!visible("noticeCard"));
        QCOMPARE(opened(), "");
        QVERIFY(QMetaObject::invokeMethod(notices, "allow", Q_ARG(QVariant, "flathub"),
                                          Q_ARG(QVariant, true)));
        prefs->setProperty("quietNotices", quiet);
    }

    // Each profile has a password and a home folder of its own.
    void anIconThatIsHeldCanBeMoved()
    {
        QObject *prefs = singleton("Prefs");
        const QPoint from = centreOf("app-Squid");
        const QPoint other = centreOf("app-Emails");
        const QPoint free = from + QPoint(160, -60);

        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, from);
        QTest::qWait(800);
        QTest::mouseMove(m_window, from + QPoint(40, -20));
        QTest::mouseMove(m_window, free);
        QTest::qWait(100);
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, free);
        QTest::qWait(200);
        QCOMPARE(opened(), ""); // Moving it does not open it.
        QVERIFY((centreOf("app-Squid") - free).manhattanLength() <= 2);
        QVERIFY(prefs->property("iconPlaces").toString().contains("Squid"));

        screenshot("home-arranged");

        // Put on another icon, a group is offered. Leaving it changes nothing.
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, free);
        QTest::qWait(400);
        QTest::mouseMove(m_window, other);
        QTest::qWait(100);
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, other);
        QTRY_VERIFY(visible("groupSheet"));
        QCOMPARE(focused(), "groupName");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("groupSheet"));
        QTest::qWait(200);
        QVERIFY((centreOf("app-Squid") - free).manhattanLength() <= 2);
        QVERIFY((centreOf("app-Emails") - other).manhattanLength() <= 2);

        // With the keyboard: hold Enter, push with the arrows, Enter again.
        prefs->setProperty("iconPlaces", "{}");
        QTest::qWait(100);
        goTo("app-Terminal");
        const QPoint before = centreOf("app-Terminal");
        QTest::keyPress(m_window, Qt::Key_Return);
        QTest::qWait(600);
        QTest::keyRelease(m_window, Qt::Key_Return);
        press(Qt::Key_Left);
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QCOMPARE(opened(), "");
        QVERIFY((centreOf("app-Terminal") - before - QPoint(-40, -40)).manhattanLength() <= 2);
        // Esc puts it back where it was.
        QTest::keyPress(m_window, Qt::Key_Return);
        QTest::qWait(600);
        QTest::keyRelease(m_window, Qt::Key_Return);
        press(Qt::Key_Right);
        press(Qt::Key_Escape);
        QVERIFY((centreOf("app-Terminal") - before - QPoint(-40, -40)).manhattanLength() <= 2);
        prefs->setProperty("iconPlaces", "{}");
        QTest::qWait(100);
        goTo("app-Web");
    }

    // An app put on another makes a group, which opens in small icons. The
    // other icons make room, and come back.
    void appsCanBeGroupedAndTheOthersMakeRoom()
    {
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("iconPlaces", "{}");
        prefs->setProperty("groups", "[]");
        QTest::qWait(200);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(200);
        const auto drag = [&](const char *from, const char *onto) {
            const QPoint start = centreOf(from);
            const QPoint end = centreOf(onto);
            QTest::mouseMove(m_window, start);
            QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, start);
            QTest::qWait(450);
            QTest::mouseMove(m_window, (start + end) / 2);
            QTest::mouseMove(m_window, end);
            QTest::qWait(100);
            QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, end);
        };

        drag("app-Squid", "app-Emails");
        QTRY_VERIFY(visible("groupSheet"));
        QCOMPARE(focused(), "groupName");
        press(Qt::Key_Return); // No name yet.
        QTRY_VERIFY(visible("groupProblem"));
        type("Chat");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "groupChooser");
        press(Qt::Key_Right);
        press(Qt::Key_Return); // The second colour.
        press(Qt::Key_Down);
        press(Qt::Key_Return); // The second picture, since the arrows stayed in the second place.
        QCOMPARE(find("groupChooser")->property("tint").toString(), QString("#b8692a"));
        QCOMPARE(find("groupChooser")->property("glyph").toString(), QString("heart"));
        settle(150);
        screenshot("group-new");
        clickItem("groupOk");
        QTRY_VERIFY(find("app-Chat"));
        QVERIFY(!find("app-Squid"));
        QVERIFY(!find("app-Emails"));
        QCOMPARE(find("groupCount")->property("visible").toBool(), true);
        QVERIFY(prefs->property("groups").toString().contains("\"Chat\""));
        settle(300);
        screenshot("group-closed");

        // A click opens it: the apps in it are small, and the others move aside.
        QMap<QString, QPoint> before;
        for (const char *name : {"app-Web", "app-Files and folders", "app-On Deck", "app-Inks"})
            before[name] = centreOf(name);
        clickApp("app-Chat");
        QTRY_VERIFY(visible("member-Squid") && visible("member-Emails") && visible("fan-edit"));
        settle(500);
        screenshot("group-open");
        for (const char *small : {"member-Squid", "member-Emails", "fan-edit"}) {
            for (const char *name : {"app-Web", "app-Files and folders", "app-On Deck", "app-Inks", "app-Terminal"}) {
                if (find(name)->property("visible").toBool())
                    QVERIFY2((centreOf(name) - centreOf(small)).manhattanLength() >= 100,
                             qPrintable(QString("%1 lies on %2").arg(name, small)));
            }
        }
        // They go back when the small ones are folded in.
        press(Qt::Key_Escape);
        QTest::qWait(500);
        for (auto it = before.constBegin(); it != before.constEnd(); ++it)
            QVERIFY2((centreOf(it.key().toLatin1().constData()) - it.value()).manhattanLength() <= 2,
                     qPrintable(it.key()));

        // An app in the group is opened from there.
        clickApp("app-Chat");
        QTRY_VERIFY(visible("member-Squid"));
        QTest::qWait(300);
        clickItem("member-Squid");
        QTRY_COMPARE(opened(), "Squid");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // Ungrouping gives the apps back.
        clickApp("app-Chat");
        QTRY_VERIFY(visible("fan-edit"));
        QTest::qWait(300);
        clickItem("fan-edit");
        QTRY_VERIFY(visible("groupSheet"));
        QVERIFY(visible("ungroup"));
        clickItem("ungroup");
        QTRY_VERIFY(find("app-Squid") && find("app-Emails"));
        QVERIFY(!find("app-Chat"));
        QCOMPARE(prefs->property("groups").toString(), QString("[]"));

        // At most seven in one.
        prefs->setProperty("groups", "[{\"name\":\"Big\",\"glyph\":\"star\",\"tint\":\"#3a78d8\","
                                     "\"members\":[\"Emails\",\"Squid\",\"On Deck\",\"Tick Tock\","
                                     "\"Files and folders\",\"Terminal\",\"Inks\"]}]");
        QTRY_VERIFY(find("app-Big"));
        QTest::qWait(300);
        QCOMPARE(find("groupCount")->property("visible").toBool(), true);
        drag("app-Cells", "app-Big");
        QTRY_VERIFY(visible("notice"));
        QVERIFY(find("app-Cells"));
        QVERIFY(!visible("groupSheet"));
        prefs->setProperty("groups", "[]");
        prefs->setProperty("iconPlaces", "{}");
        QTest::qWait(300);
    }

    // Esc held on the home screen, or the power button, brings Lock, Sign out,
    // Restart and Shut down on a band over the blurred home screen. A press is
    // enough for each; it took holding to get there.
    void escHeldBringsLockSignOutRestartAndShutDown()
    {
        QObject *machine = m_window->findChild<QObject *>("power");
        QVERIFY(machine);
        QSignalSpy asked(machine, SIGNAL(asked(QString)));
        // Asking to be started again would end the tests.
        QObject::disconnect(&m_engine, &QQmlEngine::exit, QCoreApplication::instance(), nullptr);
        QSignalSpy restarts(&m_engine, &QQmlEngine::exit);

        // Nothing waits behind the power button any more.
        QVERIFY(!find("hold-shutdown"));
        QVERIFY(!visible("powerMenu"));

        // A short Esc does nothing. Out of the pointer's way, or the highlight
        // stays under it.
        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        press(Qt::Key_Escape);
        QTest::qWait(1200);
        QVERIFY(!visible("powerMenu"));

        // Held, a circle closes around the bird, and then the band comes.
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(400);
        QVERIFY(find("menuHold")->property("closing").toBool());
        QCOMPARE(text("appName"), "Keep holding");
        QVERIFY(!visible("powerMenu"));
        QTRY_VERIFY_WITH_TIMEOUT(visible("powerMenu"), 2000);
        // Letting go does not close it.
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QTest::qWait(200);
        QVERIFY(visible("powerMenu"));
        // Nobody is logged in here, so there is nothing to lock.
        QVERIFY(!find("power-lock")->property("enabled").toBool());
        QCOMPARE(focused(), "power-logout");
        screenshot("power-menu");
        press(Qt::Key_Escape);
        QVERIFY(!visible("powerMenu"));

        // The power button brings it too, and the arrows go between the four.
        clickItem("powerButton");
        QTRY_VERIFY(visible("powerMenu"));
        QCOMPARE(focused(), "power-logout");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "power-shutdown");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "power-restart");
        press(Qt::Key_Up); // Lock, which cannot be chosen now.
        QCOMPARE(focused(), "power-restart");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "power-shutdown");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "power-logout");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "power-shutdown");
        press(Qt::Key_Left);
        QVERIFY(asked.isEmpty() && restarts.isEmpty());
        press(Qt::Key_Return);
        QTRY_COMPARE(asked.size(), 1);
        QCOMPARE(asked.last().first().toString(), "reboot");
        QVERIFY(!visible("powerMenu"));

        clickItem("powerButton");
        QTRY_VERIFY(visible("powerMenu"));
        clickItem("power-shutdown");
        QTRY_COMPARE(asked.size(), 2);
        QCOMPARE(asked.last().first().toString(), "poweroff");

        // A press beside the band closes it.
        clickItem("powerButton");
        QTRY_VERIFY(visible("powerMenu"));
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
        QTRY_VERIFY(!visible("powerMenu"));
        QCOMPARE(focused(), "powerButton");

        clickItem("powerButton");
        QTRY_VERIFY(visible("powerMenu"));
        clickItem("power-logout");
        QTRY_COMPARE(restarts.size(), 1);
        QCOMPARE(restarts.first().first().toInt(), Profiles::restart);
        QCOMPARE(asked.size(), 2);
        goTo("app-Web");
    }

    // Lock asks for the password of the one logged in before anything is seen
    // or reached again.
    void lockAsksForThePasswordBeforeAnythingIsSeen()
    {
        const QString base = m_outside + "/lock-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        const QString ada = idOf(profiles, "Ada");
        QObject *account = find("account");
        QVERIFY(account);
        // Albatross starts again when somebody logs in; here it is only told.
        qputenv("ALBATROSS_PROFILE", ada.toLatin1());
        QVERIFY(QMetaObject::invokeMethod(account, "changed"));
        m_window->setProperty("embeddedBrowser", false);
        QTest::qWait(200);
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QVERIFY(others && !others->locked());
        QCOMPARE(profiles.unlock("wrong"), "Wrong password.");
        QCOMPARE(profiles.unlock(""), "Wrong password.");
        QCOMPARE(profiles.unlock("secret"), QString());

        // Esc held, and then Enter.
        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(visible("powerMenu"), 2000);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QCOMPARE(focused(), "power-lock");
        QCOMPARE(text("powerMenuName"), "Ada");
        QTest::qWait(300); // It comes softly.
        screenshot("power-menu-profile");
        press(Qt::Key_Return);
        QVERIFY(others->locked());
        QVERIFY(!visible("powerMenu"));
        QTRY_COMPARE(focused(), "lockPassword");
        QCOMPARE(text("lockName"), "Ada");
        screenshot("locked");

        // Nothing behind it can be reached: Esc held brings nothing.
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(1200);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QVERIFY(!visible("powerMenu"));
        QCOMPARE(focused(), "lockPassword");

        // A wrong password is told, and the screen stays locked.
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("lockProblem"), "Wrong password.");
        QVERIFY(others->locked());
        QCOMPARE(text("lockPassword"), QString());
        // Enter with nothing written does nothing.
        press(Qt::Key_Return);
        QVERIFY(others->locked());

        // With a finger: the keyboard on the screen writes in the field.
        clickItem("lockKeyboardButton");
        QTRY_VERIFY(visible("lockKeyboard"));
        clickItem("lockKeyboardButton");
        QTRY_VERIFY(!visible("lockKeyboard"));

        // The right one opens it again, where one was.
        clickItem("lockPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!others->locked());
        QTRY_VERIFY(!find("lockScreen"));
        // The home screen has the keys again.
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(visible("powerMenu"), 2000);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        press(Qt::Key_Escape);
        QVERIFY(!visible("powerMenu"));

        qunsetenv("ALBATROSS_PROFILE");
        QVERIFY(QMetaObject::invokeMethod(account, "changed"));
        m_window->setProperty("embeddedBrowser", false);
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
        QTest::qWait(200);
        goTo("app-Web");
    }

    void anOpenAppHasATurningRingAndSendsOutNotesWhenItPlays()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *sound = m_engine.singletonInstance<Sound *>("Albatross", "Sound");
        QVERIFY(others && sound);
        const auto ringed = [this](const char *name) {
            auto *ring = qobject_cast<QQuickItem *>(find(name));
            return ring && ring->isVisible();
        };
        // An app that sleeps is in the list, and has its ring too.
        m_window->setProperty("asleep", QVariantList());
        QVERIFY(!ringed("open-Web") && !sound->listening());

        // The browser's window is open, but not in front.
        others->update(1, "albatross", "Albatross", true);
        others->update(2, "firefox-esr", "A film", false);
        QTRY_VERIFY(ringed("open-Web"));
        QVERIFY(!ringed("open-Emails"));
        const double before = find("open-Web")->property("rotation").toDouble();
        // It turns clockwise.
        QTRY_VERIFY(find("open-Web")->property("rotation").toDouble() > before);
        QVERIFY(sound->listening());
        QVERIFY(!find("note-Web-0"));

        // What PipeWire tells about a browser that plays, and one that is paused.
        const QByteArray dump = R"([
            {"id": 30, "type": "PipeWire:Interface:Client",
             "info": {"props": {"application.process.binary": "firefox-esr"}}},
            {"id": 31, "type": "PipeWire:Interface:Node",
             "info": {"state": "running", "props": {"media.class": "Stream/Output/Audio",
                      "client.id": 30, "application.name": "Firefox"}}},
            {"id": 32, "type": "PipeWire:Interface:Node",
             "info": {"state": "idle", "props": {"media.class": "Stream/Output/Audio",
                      "application.name": "Quiet"}}}
        ])";
        QCOMPARE(Sound::playingIn(dump), QStringList({"firefox", "firefox-esr"}));
        QVERIFY(Sound::playingIn("not json").isEmpty());
        // pw-dump --monitor writes one array after another, as things change; a part that is
        // not whole yet waits for the rest, and brackets in names do not count.
        QByteArray written = "[\n  {\"id\": 1, \"info\": {\"name\": \"a ] b\"}}\n]\n[\n  {\"id\": 2, \"info\": null}\n]\n[\n  {\"id";
        const QList<QByteArray> arrays = Sound::takeArrays(written);
        QCOMPARE(arrays.size(), 2);
        QCOMPARE(QJsonDocument::fromJson(arrays.at(0)).array().at(0).toObject().value("info")
                         .toObject().value("name").toString(), QString("a ] b"));
        QVERIFY(QJsonDocument::fromJson(arrays.at(1)).array().at(0).toObject().value("info").isNull());
        QCOMPARE(written, QByteArray("[\n  {\"id"));

        // The same, asked for by Albatross itself.
        writeSystemFile("dump.json", dump);
        const QString program = m_home.path() + "/pw-dump";
        QFile script(program);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(("#!/bin/sh\ncat '" + m_home.path() + "/system/dump.json'\n").toUtf8());
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_PWDUMP", program.toLocal8Bit());
        QTRY_VERIFY_WITH_TIMEOUT(find("note-Web-0"), 5000);
        settle(400);
        screenshot("open-and-playing");

        // It stops playing, and then it is closed.
        writeSystemFile("dump.json", "[]");
        QTRY_VERIFY_WITH_TIMEOUT(!find("note-Web-0"), 5000);
        others->remove(2);
        QTRY_VERIFY(!ringed("open-Web"));
        others->remove(1);
        qputenv("ALBATROSS_PWDUMP", "none");
    }

    void theTerminalRunsAShell()
    {
        if (!Terminal::available())
            QSKIP("Built without libvterm.");
        // A pointer left resting on the power button would take the highlight
        // there again whenever an app closes.
        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        goTo("app-Terminal");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Terminal");
        QTRY_COMPARE(focused(), "terminal");
        auto *terminal = qobject_cast<Terminal *>(find("terminal"));
        QVERIFY(terminal);
        const auto shows = [&](const QString &wanted) {
            return terminal->screenText().split('\n').contains(wanted);
        };

        type("echo al''ba");
        press(Qt::Key_Return);
        QTRY_VERIFY2(shows("alba"), qPrintable(terminal->screenText()));
        type("pwd");
        press(Qt::Key_Return);
        QTRY_VERIFY2(terminal->screenText().contains(QFileInfo(QDir::homePath()).fileName()),
                     qPrintable(terminal->screenText()));
        settle(100);
        screenshot("terminal");

        // The keyboard on the screen writes in the terminal too, which is pressed
        // together above it, as Squid is.
        QObject *prefs = singleton("Prefs");
        prefs->setProperty("screenKeyboard", true);
        QTRY_VERIFY(find("autoKeyboard"));
        QTest::qWait(300);
        QVERIFY(centreOf("autoKeyboard").y() > m_window->height() / 2);
        QTRY_VERIFY(terminal->mapToScene(QPointF(0, terminal->height())).y()
                    <= qobject_cast<QQuickItem *>(find("autoKeyboard"))->mapToScene(QPointF(0, 0)).y());
        for (const char *key : {"key-z", "key-q", "key-x"})
            clickItem(key);
        QTRY_VERIFY2(terminal->screenText().contains("zqx"), qPrintable(terminal->screenText()));
        clickItem("key-back");
        QTRY_VERIFY2(!terminal->screenText().contains("zqx"), qPrintable(terminal->screenText()));
        clickItem("key-back");
        clickItem("key-back");
        prefs->setProperty("screenKeyboard", false);
        QTRY_VERIFY(!find("autoKeyboard"));
        QVERIFY(QMetaObject::invokeMethod(terminal, "forceActiveFocus"));

        // Ctrl+W is a key of the shell's: it takes a word away, and the app stays.
        type("echo one two");
#ifdef Q_OS_MACOS
        press(Qt::Key_W, Qt::MetaModifier);
#else
        press(Qt::Key_W, Qt::ControlModifier);
#endif
        press(Qt::Key_Return);
        QTRY_VERIFY2(shows("one"), qPrintable(terminal->screenText()));
        // A short press on Esc goes to the shell too.
        press(Qt::Key_Escape);
        QTest::qWait(1600);
        QCOMPARE(opened(), "Terminal");

        // Held, it closes.
        QTest::keyPress(m_window, Qt::Key_Escape);
        settle(600);
        screenshot("terminal-closing");
        QTest::qWait(1100);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QTRY_COMPARE(opened(), "");

        // The albatross in the corner does the same, and so does ending the shell.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "terminal");
        QTest::qWait(200);
        const QPoint bird = centreOf("terminalHome");
        QVERIFY(bird.x() < 60 && bird.y() < 60);
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, bird);
        QTest::qWait(1700);
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, bird);
        QTRY_COMPARE(opened(), "");
        goTo("app-Terminal");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "terminal");
        type("exit");
        press(Qt::Key_Return);
        QTRY_COMPARE(opened(), "");
        goTo("app-Web");
    }

    void settingsAndPowerHaveTheirPlacesByTheBird()
    {
        // Past the icon furthest to the left is the volume, then the AI button and
        // Settings, and below it power. With nine icons, as long as Apps is not
        // there, that is Terminal.
        goTo("app-Terminal");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "volumeButton");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "assistantsButton");
        QCOMPARE(find("appName")->property("text").toString(), "AI assistants");
        QVERIFY(visible("assistantsGlass"));
        press(Qt::Key_Down);
        QCOMPARE(focused(), "app-Settings");
        QCOMPARE(find("appName")->property("text").toString(), "Settings");
        QVERIFY(visible("settingsGlass") && visible("powerGlass"));
        QVERIFY(visible("networkGlass") && visible("batteryGlass"));
        // In the middle of the lower edge, the name at the very bottom and the
        // six buttons in an arc over it, three mirroring the other three.
        const QPoint middle = centreOf("logo");
        QVERIFY(qAbs(middle.x() - m_window->width() / 2) <= 1);
        QVERIFY(m_window->height() - middle.y() < 40);
        const auto mirrored = [&](const char *left, const char *right) {
            const QPoint a = centreOf(left) - middle;
            const QPoint b = centreOf(right) - middle;
            return qAbs(a.x() + b.x()) <= 1 && qAbs(a.y() - b.y()) <= 1;
        };
        QVERIFY(mirrored("volumeButton", "powerButton"));
        QVERIFY(mirrored("assistantsButton", "battery"));
        QVERIFY(mirrored("app-Settings", "network"));
        QVERIFY(centreOf("volumeButton").x() < centreOf("assistantsButton").x());
        QVERIFY(centreOf("assistantsButton").x() < centreOf("app-Settings").x());
        QVERIFY(centreOf("app-Settings").y() < centreOf("assistantsButton").y());
        QVERIFY(centreOf("assistantsButton").y() < centreOf("volumeButton").y());
        screenshot("settings-highlighted");
        // Along the arc from Settings to power.
        press(Qt::Key_Down);
        QCOMPARE(focused(), "network");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "battery");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "powerButton");
        press(Qt::Key_Right); // Back out to the ring,
        goTo("app-Tick Tock");
        press(Qt::Key_Down);  // and in again from the lowest icon.
        QCOMPARE(focused(), "powerButton");
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        QCOMPARE(focused(), "app-Settings");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Settings");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // Space presses none of them: it opens the search.
        for (int down = 0; down < 6; ++down) {
            goTo("app-Terminal");
            press(Qt::Key_Left);
            for (int i = 0; i < down; ++i)
                press(Qt::Key_Down);
            press(Qt::Key_Space);
            QCOMPARE(focused(), "searchInput");
            QCOMPARE(opened(), "");
            QCOMPARE(text("searchInput"), "");
            press(Qt::Key_Escape);
        }
        // The power button brings the band; Esc takes one back to it.
        goTo("app-Tick Tock");
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_VERIFY(find("powerMenu")->property("visible").toBool());
        press(Qt::Key_Escape);
        QTRY_VERIFY(!find("powerMenu")->property("visible").toBool());
        QCOMPARE(focused(), "powerButton");
        press(Qt::Key_Right);

        // Holding them moves nothing.
        const QPoint place = centreOf("app-Settings");
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, place);
        QTest::qWait(800);
        QTest::mouseMove(m_window, place + QPoint(200, -100));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, place + QPoint(200, -100));
        QCOMPARE(centreOf("app-Settings"), place);
        QCOMPARE(opened(), "");
        goTo("app-Web");
    }

    void theNetworkAndTheBatteryShowHowThingsAre()
    {
        QObject *status = singleton("Status");
        const auto look = [status] {
            QVERIFY(QMetaObject::invokeMethod(status, "refresh"));
            QTest::qWait(100);
        };
        const auto icon = [this] {
            return find("networkIcon")->property("source").toUrl().fileName();
        };
        look();
        QCOMPARE(icon(), "wifi-3.svg");
        QVERIFY(visible("plugIcon") && !visible("charge"));
        goTo("app-Terminal");
        press(Qt::Key_Left);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        QCOMPARE(find("appName")->property("text").toString(), "Connected");
        press(Qt::Key_Down);
        QCOMPARE(find("appName")->property("text").toString(), "Plugged in");

        // A laptop without its cord, and a wireless mouse with a battery of its
        // own, which does not count.
        writeSystemFile("sys/class/power_supply/AC/type", "Mains\n");
        writeSystemFile("sys/class/power_supply/AC/online", "0\n");
        writeSystemFile("sys/class/power_supply/BAT0/type", "Battery\n");
        writeSystemFile("sys/class/power_supply/BAT0/capacity", "78\n");
        writeSystemFile("sys/class/power_supply/BAT0/status", "Discharging\n");
        writeSystemFile("sys/class/power_supply/mouse/type", "Battery\n");
        writeSystemFile("sys/class/power_supply/mouse/scope", "Device\n");
        writeSystemFile("sys/class/power_supply/mouse/capacity", "5\n");
        look();
        QVERIFY(!visible("plugIcon") && visible("charge"));
        QCOMPARE(text("charge"), "78%");
        QCOMPARE(find("appName")->property("text").toString(), "Battery 78%");
        screenshot("battery");

        // Running low, a notice tells so, once at each of 20, 10 and 5 percent.
        dismissNotices();
        const auto told = [this] { return singleton("Notices")->property("shown").toMap(); };
        writeSystemFile("sys/class/power_supply/BAT0/capacity", "19\n");
        look();
        QCOMPARE(told().value("title").toString(), "Battery low");
        QCOMPARE(told().value("text").toString(), "19% left. Plug in the cord soon.");
        screenshot("battery-low");
        dismissNotices();
        writeSystemFile("sys/class/power_supply/BAT0/capacity", "18\n");
        look();
        QVERIFY(told().isEmpty());
        writeSystemFile("sys/class/power_supply/BAT0/capacity", "5\n");
        look();
        QCOMPARE(told().value("text").toString(),
                 "5% left. Plug in the cord now, or the computer turns off soon.");
        dismissNotices();
        // With the cord in, it may be told again.
        writeSystemFile("sys/class/power_supply/AC/online", "1\n");
        look();
        writeSystemFile("sys/class/power_supply/AC/online", "0\n");
        look();
        QCOMPARE(told().value("title").toString(), "Battery low");
        dismissNotices();
        writeSystemFile("sys/class/power_supply/BAT0/capacity", "78\n");
        look();
        QVERIFY(told().isEmpty());
        writeSystemFile("sys/class/power_supply/AC/online", "1\n");
        look();
        QVERIFY(visible("plugIcon") && !visible("charge"));
        QCOMPARE(find("appName")->property("text").toString(), "Plugged in 78%");

        // By cable, and then nothing at all.
        QVERIFY(QDir(m_home.path() + "/system/sys/class/net/wlan0").removeRecursively());
        look();
        QCOMPARE(icon(), "cable.svg");
        writeSystemFile("proc/net/route", "Iface\tDestination\tGateway\tFlags\n");
        look();
        QCOMPARE(icon(), "none.svg");
        press(Qt::Key_Up);
        QCOMPARE(find("appName")->property("text").toString(), "No network");
        screenshot("no-network");
        press(Qt::Key_Escape);
        goTo("app-Web");
    }

    void wirelessNetworksAreListedAndJoined()
    {
        // In place of NetworkManager's program.
        const QString base = m_home.path() + "/nmcli";
        QVERIFY(QDir().mkpath(base));
        QFile script(base + "/nmcli");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "log='" + base.toUtf8() + "/log'\n"
                     "echo \"$*\" >> \"$log\"\n"
                     "case \"$*\" in\n"
                     "*TYPE,DEVICE,STATE*) printf 'ethernet:enp0s1:connected\\nwifi:wlan0:disconnected\\n' ;;\n"
                     "*NAME,UUID,TYPE*) printf 'Home:1b4e28ba-2fa1-11d2-883f-0016d3cca427:802-11-wireless\\n"
                     "Wired:6a1d9c2e-0b6f-4a55-9d5e-2f0c7b1e8d40:802-3-ethernet\\n' ;;\n"
                     // Home is in use once the test says so.
                     "*'wifi list'*) home=' '; [ -f \"$(dirname \"$log\")/active\" ] && home='*'\n"
                     "    printf '%s\\n' ' :40:WPA2:Home' ' :90:WPA2:Cafe\\:Two' "
                     "' :55::Open' \"$home:70:WPA2:Home\" ' :80:WPA2:' ;;\n"
                     "'--ask '*) read -r word; echo \"given $word\" >> \"$log\"; test \"$word\" = right ;;\n"
                     // Slow enough to be seen connecting.
                     "*'connection up'*) sleep 1 ;;\n"
                     "esac\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_NMCLI", script.fileName().toLocal8Bit());
        const auto log = [&base] {
            QFile file(base + "/log");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };

        clickItem("network");
        QCOMPARE(opened(), "Wi-Fi");
        QObject *wifi = singleton("Wifi");
        QTRY_COMPARE(wifi->property("networks").toList().size(), 3);
        // The strongest first, each name once.
        const QVariantList found = wifi->property("networks").toList();
        QCOMPARE(found[0].toMap()["name"].toString(), "Cafe:Two");
        QCOMPARE(found[1].toMap()["name"].toString(), "Home");
        QCOMPARE(found[1].toMap()["signal"].toInt(), 70);
        QVERIFY(found[1].toMap()["known"].toBool());
        QVERIFY(!found[2].toMap()["secured"].toBool());
        // The keyboard is in the list, on one of its rows.
        const auto inList = [this] {
            return find("networks")->property("activeFocus").toBool()
                    && focused() != "wifiPassword";
        };
        QTRY_VERIFY(inList());
        QTRY_VERIFY(find("network-Cafe:Two"));
        screenshot("wifi");

        // A password is asked for in a window, and goes to nmcli unseen by others.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("wifiPasswordSheet"));
        QTRY_COMPARE(focused(), "wifiPassword");
        type("wrong");
        screenshot("wifi-password");
        press(Qt::Key_Return);
        // Connecting is shown on a page of its own, and then what came of it.
        QTRY_VERIFY(visible("wifiJoin"));
        QVERIFY(!visible("wifiPasswordSheet"));
        QVERIFY(!visible("networks"));
        QTRY_COMPARE(text("wifiJoinState"), "Could not connect to Cafe:Two");
        QVERIFY(text("wifiJoinProblem").contains("Check the password"));
        QTRY_COMPARE(focused(), "wifiTryAgain");
        QTRY_VERIFY(log().contains("connection delete id Cafe:Two"));
        QVERIFY(log().contains("--ask device wifi connect Cafe:Two\ngiven wrong"));
        QCOMPARE(log().count("wrong"), 1);
        screenshot("wifi-failed");
        // Try again asks for the password again.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("wifiPasswordSheet"));
        QTRY_COMPARE(focused(), "wifiPassword");
        type("right");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("wifiJoinState"), "Connected to Cafe:Two");
        QVERIFY(log().contains("given right"));
        QTRY_COMPARE(focused(), "wifiJoinOk");
        // Not an owner: nothing to trust.
        QVERIFY(!visible("joinTrust"));
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("wifiJoin"));
        QTRY_VERIFY(!wifi->property("busy").toBool());
        QCOMPARE(wifi->property("problem").toString(), "");

        // A known network needs none. Cancel in the password's window goes back to the list.
        QTRY_VERIFY(inList());
        QCOMPARE(find("networks")->property("currentIndex").toInt(), 0);
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("wifiPasswordSheet"));
        clickItem("wifiPasswordCancel");
        QTRY_VERIFY(!visible("wifiPasswordSheet"));
        QTRY_VERIFY(inList());
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(text("wifiJoinState"), "Connecting to Home…");
        QVERIFY(find("wifiRunning"));
        screenshot("wifi-connecting");
        QTRY_VERIFY(log().contains("connection up id Home"));
        QTRY_COMPARE(text("wifiJoinState"), "Connected to Home");
        QTRY_COMPARE(focused(), "wifiJoinOk");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("wifiJoin"));
        QTRY_VERIFY(!wifi->property("busy").toBool());

        // A restricted profile may only use saved networks: a new one is not
        // asked about, and nmcli is not asked to add it.
        wifi->setProperty("onlySaved", true);
        // On a busy computer the list may not have the keys back yet after the join's window;
        // that they come back is seen above, after Cancel.
        QMetaObject::invokeMethod(find("networks"), "forceActiveFocus");
        QTRY_VERIFY(inList());
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QTRY_COMPARE(text("wifiProblem"),
                     "This profile can only use saved networks. Ask an owner to add this one.");
        QVERIFY(focused() != "wifiPassword");
        QVERIFY(!visible("wifiPasswordSheet"));
        QVERIFY(!visible("wifiJoin"));
        QCOMPARE(log().count("connect Cafe:Two"), 2);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(log().count("connection up id Home"), 2);
        QTRY_COMPARE(focused(), "wifiJoinOk");
        press(Qt::Key_Return);
        QTRY_VERIFY(!wifi->property("busy").toBool());
        wifi->setProperty("onlySaved", false);

        // An owner can trust the saved network in use, with the password, and stop
        // trusting it without. Here with a firewall program of the tests' own.
        QVERIFY(!visible("trustNetwork"));
        QFile firewall(base + "/firewall");
        QVERIFY(firewall.open(QIODevice::WriteOnly));
        firewall.write("#!/bin/sh\n"
                       "cd '" + base.toUtf8() + "'\n"
                       "case $1 in\n"
                       "state) echo on ;;\n"
                       "trust) read -r password; read -r network\n"
                       "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                       "    echo \"$network\" >> trusted ;;\n"
                       "distrust) read -r network; grep -v \"^$network \" trusted > t; mv t trusted ;;\n"
                       "esac\n");
        firewall.close();
        QVERIFY(firewall.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_FIREWALL", firewall.fileName().toLocal8Bit());
        qputenv("ALBATROSS_FIREWALL_TRUSTED", (base + "/trusted").toLocal8Bit());
        const auto trusted = [&base] {
            QFile file(base + "/trusted");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        QFile(base + "/active").open(QIODevice::WriteOnly);
        find("wifi")->setProperty("owner", true);
        QVERIFY(QMetaObject::invokeMethod(singleton("Firewall"), "refresh"));
        QVERIFY(QMetaObject::invokeMethod(wifi, "scan"));
        QTRY_VERIFY(visible("trustNetwork"));
        QVERIFY(!find("trustNetwork")->property("checked").toBool());
        QCOMPARE(text("trustHelp"), "Lets printers, computers and games on Home find and reach this "
                                    "computer. Only for a network you know, such as your own at home.");
        // Under the network in use, which is first.
        QTRY_VERIFY(inList());
        find("networks")->setProperty("currentIndex", 0);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "trustNetwork");
        screenshot("wifi-trust");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallChange"), "Trust Home: devices on it can reach this computer.");
        QCOMPARE(focused(), "firewallPassword");
        type("wrong");
        // The eye after the password shows it, reached with Right from the end of it. TextInput's
        // echoMode is 2 for dots and 0 for the letters.
        QCOMPARE(find("firewallPassword")->property("echoMode").toInt(), 2);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "firewallPasswordEye");
        press(Qt::Key_Return);
        QCOMPARE(find("firewallPassword")->property("echoMode").toInt(), 0);
        settle(300);
        screenshot("password-window");
        press(Qt::Key_Return);
        QCOMPARE(find("firewallPassword")->property("echoMode").toInt(), 2);
        press(Qt::Key_Left);
        QCOMPARE(focused(), "firewallPassword");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("firewallPasswordProblem"), "Wrong password.");
        QCOMPARE(trusted(), "");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("firewallPasswordSheet"));
        QCOMPARE(trusted(), "1b4e28ba-2fa1-11d2-883f-0016d3cca427 Home\n");
        QTRY_VERIFY(find("trustNetwork")->property("checked").toBool());
        QCOMPARE(focused(), "trustNetwork");
        QCOMPARE(text("trustHelp"), "Printers, computers and games on Home can find and reach this computer.");
        // Not trusting it asks for nothing.
        press(Qt::Key_Return);
        QTRY_VERIFY(!find("trustNetwork")->property("checked").toBool());
        QVERIFY(!visible("firewallPasswordSheet"));
        QCOMPARE(trusted(), "");
        press(Qt::Key_Down);
        QTRY_VERIFY(inList());

        // Connected to a saved network, an owner can trust it on the page that shows it.
        QFile::remove(base + "/active");
        QVERIFY(QMetaObject::invokeMethod(wifi, "scan"));
        QTRY_VERIFY(!visible("trustNetwork"));
        QTRY_VERIFY(!wifi->property("busy").toBool());
        QTRY_VERIFY(inList());
        find("networks")->setProperty("currentIndex", 1);
        press(Qt::Key_Return);
        QTRY_COMPARE(text("wifiJoinState"), "Connecting to Home…");
        QFile(base + "/active").open(QIODevice::WriteOnly);
        QTRY_COMPARE(text("wifiJoinState"), "Connected to Home");
        QTRY_VERIFY(visible("joinTrust"));
        QVERIFY(!find("joinTrust")->property("checked").toBool());
        QTRY_COMPARE(focused(), "wifiJoinOk");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "joinTrust");
        screenshot("wifi-connected");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(focused(), "firewallPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("firewallPasswordSheet"));
        QTRY_VERIFY(find("joinTrust")->property("checked").toBool());
        QCOMPARE(focused(), "joinTrust");
        QCOMPARE(trusted(), "1b4e28ba-2fa1-11d2-883f-0016d3cca427 Home\n");
        QCOMPARE(text("joinTrustHelp"), "Printers, computers and games on Home can find and reach this computer.");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "wifiJoinOk");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("wifiJoin"));
        QTRY_VERIFY(inList());
        QVERIFY(find("trustNetwork")->property("checked").toBool());
        QFile::remove(base + "/trusted");
        QFile::remove(base + "/active");
        qunsetenv("ALBATROSS_FIREWALL");
        qunsetenv("ALBATROSS_FIREWALL_TRUSTED");
        QVERIFY(QMetaObject::invokeMethod(singleton("Firewall"), "refresh"));

        closeWithEscape();
        QCOMPARE(opened(), "");
        qunsetenv("ALBATROSS_NMCLI");
        goTo("app-Web");
    }

    void theVolumeKeysShowTheVolume()
    {
        const QByteArray path = standInForWpctl();
        QVERIFY(!visible("volumeBar"));
        press(Qt::Key_VolumeUp);
        QTRY_VERIFY(visible("volumeBar"));
        QTRY_COMPARE(text("volumeText"), "45%");
        const auto *bar = qobject_cast<QQuickItem *>(find("volumeBar"));
        const QPointF corner = bar->mapToScene(QPointF(bar->width(), 0));
        QVERIFY(corner.x() > m_window->width() - 40 && corner.y() < 40);
        settle(200);
        screenshot("volume");
        press(Qt::Key_VolumeDown);
        press(Qt::Key_VolumeDown);
        QTRY_COMPARE(text("volumeText"), "35%");
        press(Qt::Key_VolumeMute);
        QTRY_COMPARE(text("volumeText"), "Off");
        // Gone again by itself.
        QTRY_VERIFY_WITH_TIMEOUT(!visible("volumeBar"), 3000);
        qputenv("PATH", path);
        qunsetenv("ALBATROSS_VOLUME");
    }

    void theVolumeButtonBringsOutPlusMinusAndSoundOff()
    {
        const QByteArray path = standInForWpctl();
        const QString base = m_home.path() + "/sound/";
        auto *sound = m_engine.singletonInstance<Sound *>("Albatross", "Sound");
        QVERIFY(sound);
        sound->look();
        QTRY_COMPARE(sound->level(), 40);
        QVERIFY(!sound->silent());
        const auto heard = [&](const char *name) {
            QFile file(base + name);
            return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed() : QByteArray();
        };
        const auto picture = [this] {
            return find("volumeIcon")->property("source").toUrl().fileName();
        };
        const auto out = [this] { return find("volume-off")->property("enabled").toBool(); };

        QCOMPARE(picture(), "volume-light.svg");
        QVERIFY(!out() && !visible("volume-off") && !visible("volumeSlider"));
        clickItem("volumeButton");
        QTRY_VERIFY(out() && visible("volume-off") && visible("volumeSlider"));
        QTest::qWait(300);
        QCOMPARE(find("appName")->property("text").toString(), "Volume 40%");
        screenshot("volume-buttons");
        // The one that turns the sound off is furthest to the left. Plus is
        // straight above minus, with the line between them.
        const QPoint off = centreOf("volume-off");
        const QPoint plus = centreOf("volume-louder");
        const QPoint minus = centreOf("volume-quieter");
        const QPoint line = centreOf("volumeSlider");
        QVERIFY(off.x() < plus.x() && plus.x() < centreOf("volumeButton").x());
        QVERIFY(qAbs(plus.x() - minus.x()) <= 1 && qAbs(plus.x() - line.x()) <= 1);
        QVERIFY(plus.y() < line.y() && line.y() < minus.y());

        clickItem("volume-louder");
        QTRY_COMPARE(heard("level"), "45");
        QCOMPARE(find("appName")->property("text").toString(), "Louder · 45%");
        clickItem("volume-quieter");
        clickItem("volume-quieter");
        QTRY_COMPARE(heard("level"), "35");
        // The corner is for the keys: here the line shows it.
        QVERIFY(!visible("volumeBar"));

        // The circle is dragged up along the line. What the computer has in the
        // end is where it was let go.
        auto *slider = qobject_cast<QQuickItem *>(find("volumeSlider"));
        const auto along = [&](double share) {
            return slider->mapToScene(QPointF(slider->width() / 2, slider->height() * (1 - share)))
                    .toPoint();
        };
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, along(0.35));
        for (const double share : {0.4, 0.5, 0.6, 0.7, 0.8})
            QTest::mouseMove(m_window, along(share));
        QVERIFY(qAbs(sound->level() - 80) <= 3); // At once.
        screenshot("volume-dragged");
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, along(0.8));
        const int chosen = sound->level();
        QTRY_COMPARE(heard("level"), QByteArray::number(chosen));
        QTest::qWait(300);
        QCOMPARE(sound->level(), chosen);
        // Past the end of the line it stops.
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, along(0.8));
        QTest::mouseMove(m_window, along(2));
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, along(2));
        QTRY_COMPARE(heard("level"), "100");

        // Off: it is seen on the button also when the rest is folded.
        clickItem("volume-off");
        QTRY_VERIFY(QFile::exists(base + "muted"));
        QVERIFY(sound->silent());
        QCOMPARE(sound->level(), 100); // Kept for when it is turned on.
        QCOMPARE(picture(), "muted-light.svg");
        screenshot("volume-off");
        clickItem("volumeButton");
        QTRY_VERIFY(!visible("volume-off"));
        QCOMPARE(picture(), "muted-light.svg");
        QCOMPARE(find("appName")->property("text").toString(), "Sound is off");
        screenshot("volume-off-folded");
        // Quieter leaves it off, and louder turns it on.
        sound->quieter();
        QTRY_COMPARE(heard("level"), "95");
        QVERIFY(QFile::exists(base + "muted"));
        sound->louder();
        QTRY_VERIFY(!QFile::exists(base + "muted"));
        QCOMPARE(picture(), "volume-light.svg");

        // With the keyboard, out of the pointer's way.
        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        goTo("app-Terminal");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "volumeButton");
        const auto chosenOne = [this](const char *name) {
            return find(name)->property("selected").toBool();
        };
        press(Qt::Key_Return);
        QTRY_VERIFY(out());
        QVERIFY(chosenOne("volume-louder"));
        press(Qt::Key_Down);
        QVERIFY(chosenOne("volume-quieter") && !chosenOne("volume-louder"));
        QTRY_COMPARE(heard("level"), "100");
        press(Qt::Key_Return);
        QTRY_COMPARE(heard("level"), "95");
        press(Qt::Key_Left);
        QVERIFY(chosenOne("volume-off"));
        QCOMPARE(find("appName")->property("text").toString(), "Turn off sound");
        press(Qt::Key_Return);
        QTRY_VERIFY(QFile::exists(base + "muted"));
        QCOMPARE(find("appName")->property("text").toString(), "Turn on sound");
        press(Qt::Key_Return);
        QTRY_VERIFY(!QFile::exists(base + "muted"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!out());
        QCOMPARE(focused(), "volumeButton");
        // Tab goes through them and on along the arc.
        press(Qt::Key_Return);
        for (int i = 0; i < 2; ++i)
            press(Qt::Key_Tab);
        QCOMPARE(focused(), "assistantsButton");
        QTRY_VERIFY(!out());
        // A click beside them folds them.
        clickItem("volumeButton");
        QTRY_VERIFY(out());
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));
        QTRY_VERIFY(!out());

        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        qputenv("PATH", path);
        qunsetenv("ALBATROSS_VOLUME");
        sound->look();
        // Nothing to play sound with is not the same as turned off.
        QTRY_COMPARE(sound->level(), -1);
        QCOMPARE(picture(), "muted-light.svg");
        goTo("app-Web");
    }

    void theStripHasTheVolumeWhileTheProgramPlays()
    {
        const QByteArray path = standInForWpctl();
        const QString base = m_home.path() + "/sound/";
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *sound = m_engine.singletonInstance<Sound *>("Albatross", "Sound");
        auto *strip = m_window->findChild<QQuickWindow *>("strip");
        QVERIFY(others && sound && strip);
        const auto plays = [this](const char *program) {
            writeSystemFile("dump.json", QByteArray(R"([{"id": 31, "type": "PipeWire:Interface:Node",
                "info": {"state": "running", "props": {"media.class": "Stream/Output/Audio",
                         "application.process.binary": ")") + program + "\"}}}]");
        };
        writeSystemFile("dump.json", "[]");
        const QString program = m_home.path() + "/pw-dump-strip";
        QFile script(program);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(("#!/bin/sh\ncat '" + m_home.path() + "/system/dump.json'\n").toUtf8());
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_PWDUMP", program.toLocal8Bit());

        auto *control = strip->findChild<QQuickItem *>("stripVolume");
        auto *title = strip->findChild<QQuickItem *>("stripTitle");
        QVERIFY(control && title);
        others->update(1, "albatross", "Albatross", false);
        others->update(2, "firefox-esr", "A film", true);
        QTRY_VERIFY(strip->isVisible());
        QVERIFY(sound->listening());
        QTest::qWait(300);
        QVERIFY(!control->isVisible());
        const double before = title->x();

        // Another program that plays is not this one.
        plays("vlc");
        QTRY_COMPARE_WITH_TIMEOUT(sound->playing(), QStringList{"vlc"}, 5000);
        QVERIFY(!control->isVisible());

        plays("firefox-esr");
        QTRY_VERIFY_WITH_TIMEOUT(control->isVisible(), 5000);
        QTRY_COMPARE(sound->level(), 40);
        QVERIFY(title->x() > before);
        settle(200);
        screenshot("strip-volume", strip);
        const auto middle = [&](const char *name) {
            auto *item = strip->findChild<QQuickItem *>(name);
            return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
        };
        QVERIFY(middle("stripSwitch").x() < middle("volumeQuieter").x());
        QVERIFY(middle("volumeQuieter").x() < middle("volumeTrack").x());
        QVERIFY(middle("volumeTrack").x() < middle("volumeLouder").x());
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle("volumeLouder"));
        QTRY_COMPARE(sound->level(), 45);
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle("volumeQuieter"));
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle("volumeQuieter"));
        QTRY_COMPARE(sound->level(), 35);

        // It does not go away while it is dragged, though the sound stops.
        const QPoint centre = middle("volumeTrack");
        QTest::mousePress(strip, Qt::LeftButton, Qt::NoModifier, centre);
        writeSystemFile("dump.json", "[]");
        QTRY_VERIFY_WITH_TIMEOUT(sound->playing().isEmpty(), 5000);
        QVERIFY(control->isVisible());
        QTest::mouseRelease(strip, Qt::LeftButton, Qt::NoModifier, centre);
        QTRY_VERIFY(!control->isVisible());
        QCOMPARE(title->x(), before);
        QTRY_VERIFY(QFile(base + "level").exists());
        QTRY_COMPARE(sound->level(), 50);

        others->remove(2);
        others->update(1, "albatross", "Albatross", true);
        QTRY_VERIFY(!strip->isVisible());
        others->remove(1);
        qputenv("ALBATROSS_PWDUMP", "none");
        qputenv("PATH", path);
        qunsetenv("ALBATROSS_VOLUME");
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
    }

    // The windows are made up: elsewhere than on Linux there are none to see.
    void theStripClosesAnotherProgramsWindow()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *strip = m_window->findChild<QQuickWindow *>("strip");
        QVERIFY(others && strip);
        QSignalSpy closing(others, &OtherWindows::closeAsked);
        // From home, whatever was left open before.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(200);

        // Albatross's own window is no reason for a strip.
        others->update(1, "albatross", "Albatross", true);
        QTest::qWait(300);
        QVERIFY(!strip->isVisible());
        others->close();
        QCOMPARE(closing.count(), 0);

        clickApp("app-Web");
        QCOMPARE(opened(), "Web");
        others->update(1, "albatross", "Albatross", false);
        others->update(2, "firefox-esr", "<b>DuckDuckGo</b>", true);
        QTRY_VERIFY(strip->isVisible());
        // As high as the bar of an app.
        QVERIFY(strip->height() >= 61);
        auto *title = strip->findChild<QObject *>("stripTitle");
        QCOMPARE(title->property("text").toString(), "<b>DuckDuckGo</b>");

        auto *button = strip->findChild<QQuickItem *>("stripButton");
        const QPoint middle
                = button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QVERIFY(button->width() >= 52);
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle);
        QTest::qWait(1700);
        QCOMPARE(closing.count(), 0); // A short press is not enough.

        QTest::mousePress(strip, Qt::LeftButton, Qt::NoModifier, middle);
        settle(700);
        screenshot("strip", strip);
        QTRY_COMPARE_WITH_TIMEOUT(closing.count(), 1, 3000);
        QTest::mouseRelease(strip, Qt::LeftButton, Qt::NoModifier, middle);
        QCOMPARE(closing.first().first().toULongLong(), 2u);

        // A dialog that closes leaves its window in front, without leaving.
        others->update(3, "firefox-esr", "Save as", true);
        others->remove(3);
        others->update(2, "firefox-esr", "DuckDuckGo", true);
        QTest::qWait(300);
        QVERIFY(strip->isVisible());
        QCOMPARE(opened(), "Web");

        // With the browser gone one is home, without holding anything more.
        others->remove(2);
        others->update(1, "albatross", "Albatross", true);
        QTRY_VERIFY(!strip->isVisible());
        QCOMPARE(opened(), "");
        others->remove(1);
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
    }

    // A game controller is the keyboard of Albatross: the arrows, Enter and Esc,
    // held as Esc is held. Its middle button is the button beside the albatross,
    // and over another program, held, the way back. SDL is not on the Mac, so the
    // buttons are pressed here as SDL would press them.
    void aGameControllerSteersAlbatross()
    {
        QObject *pad = singleton("Gamepad");
        QVERIFY(pad);
        const auto button = [pad](const char *name, bool down) {
            QVERIFY(QMetaObject::invokeMethod(pad, "press", Q_ARG(QString, name), Q_ARG(bool, down)));
        };
        const auto tap = [&](const char *name) {
            button(name, true);
            QTest::qWait(60);
            button(name, false);
            QTest::qWait(60);
        };
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();

        // The arrows move the highlight on the home screen, and the stick does too.
        goTo("app-Web");
        tap("right");
        QVERIFY(!find("app-Web")->property("selected").toBool());
        tap("left");
        QVERIFY(find("app-Web")->property("selected").toBool());
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, 0.9), Q_ARG(qreal, 0.1)));
        QVERIFY(!find("app-Web")->property("selected").toBool());
        // A little back towards the middle is not a let-go and a new press.
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, 0.5), Q_ARG(qreal, 0.0)));
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, 0.9), Q_ARG(qreal, 0.0)));
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, 0.0), Q_ARG(qreal, 0.0)));
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, -0.9), Q_ARG(qreal, 0.0)));
        QVERIFY(QMetaObject::invokeMethod(pad, "stick", Q_ARG(qreal, 0.0), Q_ARG(qreal, 0.0)));
        QVERIFY(find("app-Web")->property("selected").toBool());

        // The lower button opens, the right one held closes.
        goTo("app-Files and folders");
        tap("choose");
        QTRY_COMPARE(opened(), "Files and folders");
        button("back", true);
        QTest::qWait(1200);
        button("back", false);
        QTRY_COMPARE(opened(), "");

        // The middle button: the list of open apps, and again, back.
        tap("home");
        QTRY_VERIFY(visible("switcher"));
        tap("home");
        QTRY_VERIFY(!visible("switcher"));

        // Over another program only the middle button counts, and only held.
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *strip = m_window->findChild<QQuickWindow *>("strip");
        QVERIFY(others && strip);
        clickApp("app-Web");
        others->update(1, "albatross", "Albatross", false);
        others->update(2, "game", "A game", true);
        QTRY_VERIFY(strip->isVisible());
        tap("home");
        QTest::qWait(1000);
        QVERIFY(!visible("switcher"));
        tap("choose");
        QCOMPARE(opened(), "Web");
        button("home", true);
        QTest::qWait(400);
        QCOMPARE(strip->findChild<QObject *>("stripTitle")->property("text").toString(),
                 "Keep holding for open apps");
        QTRY_VERIFY_WITH_TIMEOUT(visible("switcher"), 2000);
        button("home", false);
        QCOMPARE(strip->findChild<QObject *>("stripTitle")->property("text").toString(), "A game");
        // Albatross comes in front for the list. The browser, opened with Web, is
        // then only behind it: the list keeps the highlight, which went to the
        // ring under it, so that both moved (tried from the USB stick).
        others->update(2, "game", "A game", false);
        others->update(1, "albatross", "Albatross", true);
        QTRY_VERIFY(!others->property("inFront").toBool());
        QTest::qWait(100);
        QVERIFY(visible("switcher"));
        QVERIFY(focused().startsWith("switch-"));
        QVERIFY(QMetaObject::invokeMethod(m_window, "closeSwitcher"));
        QTRY_VERIFY(!visible("switcher"));

        others->remove(2);
        others->update(1, "albatross", "Albatross", true);
        QTRY_VERIFY(!strip->isVisible());
        others->remove(1);
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);

        // Under Settings, Devices: which is connected, on its box, and in its window what
        // its buttons do.
        const QVariantList xbox{QVariantMap{{"name", "Xbox Wireless Controller"}, {"kind", "xbox"}}};
        QVERIFY(QMetaObject::invokeMethod(pad, "pretend", Q_ARG(QVariantList, xbox)));
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Devices");
        QTRY_COMPARE(text("deviceState-gamepad"), "Xbox Wireless Controller");
        clickItem("device-gamepad");
        QTRY_VERIFY(visible("deviceSheet"));
        QCOMPARE(text("gamepadConnected"), "Xbox Wireless Controller is connected.");
        QVERIFY(!visible("gamepadPair"));
        QCOMPARE(find("gamepadBack")->property("detail").toString(), "B button. Hold it to close.");
        QVERIFY(find("gamepadHome")->property("detail").toString().startsWith("Xbox button."));
        settle(400);
        screenshot("settings-gamepad");
        const QVariantList dualSense{QVariantMap{{"name", "DualSense Wireless Controller"},
                                                 {"kind", "playstation"}}};
        QVERIFY(QMetaObject::invokeMethod(pad, "pretend", Q_ARG(QVariantList, dualSense)));
        QCOMPARE(find("gamepadChoose")->property("detail").toString(), QString::fromUtf8("Cross ✕"));
        settle(200);
        screenshot("settings-gamepad-playstation");
        // None: the box is greyed, and the window has a way to pair one.
        QVERIFY(QMetaObject::invokeMethod(pad, "pretend", Q_ARG(QVariantList, QVariantList())));
        QCOMPARE(text("deviceState-gamepad"), "None connected");
        QCOMPARE(text("gamepadConnected"), "No game controller is connected.");
        QVERIFY(visible("gamepadPair"));
        QVERIFY(QMetaObject::invokeMethod(find("gamepadPair"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QCOMPARE(find("settings")->property("topic").toString(), "Bluetooth");
        QVERIFY(!visible("deviceSheet"));
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Alt+Tab, which the window manager hands on through a file (distro/package/switch):
    // the list of open apps on the one used before, the next with each press, and
    // letting go of Alt goes there.
    void altTabGoesThroughTheOpenApps()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        clickApp("app-Files and folders");
        QTRY_COMPARE(opened(), "Files and folders");
        const auto altTab = [this] {
            QFile file(m_home.path() + "/switch");
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write(QByteArray::number(QDateTime::currentMSecsSinceEpoch()));
        };

        altTab();
        QTRY_VERIFY(visible("switcher"));
        QTRY_COMPARE(focused(), "switch-Home");
        // Held down, the keys come many times a second, but it goes one step at a
        // time: of two at once, the second is let go.
        QObject *key = m_engine.singletonInstance<QObject *>("Albatross", "SwitchKey");
        QVERIFY(key);
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(key, "pressed"));
        QVERIFY(QMetaObject::invokeMethod(key, "pressed"));
        QCOMPARE(focused(), "switch-Files and folders");
        QTest::keyRelease(m_window, Qt::Key_Alt);
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(opened(), "Files and folders");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Each app of Albatross's own in a window of its own (decisions.md), here by the
    // switch, as it is with the screens extended: the home screen stays in the main
    // window, an app opened again is the same window, the list of open apps comes in
    // the window it was asked from, and the albatross closes the app with its window.
    // Turned off, the apps go back into the main window as they were. (Esc held in a
    // window of its own is tried on Linux; the tests' window system on GitHub does
    // not give it the key as a real one does.)
    void appsOpenInWindowsOfTheirOwn()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QVERIFY(others);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        others->setAppWindows(true);
        // Whatever happens, the tests after this one have the apps as before.
        const auto putBack = qScopeGuard([this, others] {
            others->setAppWindows(false);
            for (const QVariant &session : m_window->property("sessions").toList())
                QMetaObject::invokeMethod(m_window, "closeApp",
                                          Q_ARG(QVariant, session.toMap().value("group")));
            QMetaObject::invokeMethod(m_window, "goHome");
            m_window->requestActivate();
            QTest::qWait(200);
        });
        const auto appWindow = [](const QString &key) -> QQuickWindow * {
            const auto windows = QGuiApplication::topLevelWindows();
            for (QWindow *one : windows) {
                if (one->objectName() == "appWindow-" + key && one->isVisible())
                    return qobject_cast<QQuickWindow *>(one);
            }
            return nullptr;
        };
        const auto has = [this](const char *group) {
            QVariant answer;
            QMetaObject::invokeMethod(m_window, "hasView", Q_RETURN_ARG(QVariant, answer),
                                      Q_ARG(QVariant, QString::fromLatin1(group)));
            return answer.toBool();
        };
        const auto shown = [this] { return m_window->property("shownKey").toString(); };

        clickApp("app-Settings");
        QTRY_VERIFY(appWindow("settings"));
        QQuickWindow *apart = appWindow("settings");
        QCOMPARE(apart->title(), "Albatross: settings");
        QTRY_VERIFY(apart->isActive());
        QCOMPARE(shown(), "settings");
        QQuickItem *view = nullptr;
        QTRY_VERIFY((view = apart->property("view").value<QQuickItem *>()));
        QCOMPARE(view->objectName(), "settings");
        QCOMPARE(view->window(), apart);
        QVERIFY(view->isVisible());

        // Opened again, with a topic: the same window, at that topic.
        const QVariantMap about{{"name", "Settings"}, {"view", "settings"}, {"topic", "About"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, about)));
        QTRY_COMPARE(view->property("topic").toString(), "About");
        QCOMPARE(appWindow("settings"), apart);

        // The main window in front is the home screen.
        m_window->requestActivate();
        QTRY_VERIFY(m_window->isActive());
        QTRY_COMPARE(shown(), QString());
        QVERIFY(has("settings"));

        // Another app has a window of its own too.
        const QVariantMap deck{{"name", "On Deck"}, {"view", "ondeck"}, {"icon", "ondeck.png"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, deck)));
        QTRY_VERIFY(appWindow("ondeck"));
        QQuickWindow *deckWindow = appWindow("ondeck");
        QVERIFY(deckWindow != apart);
        QTRY_VERIFY(deckWindow->isActive());
        QCOMPARE(shown(), "ondeck");

        // The list of open apps comes in the window it was asked from, and Settings
        // chosen in it comes in front in its own.
        auto *switcher = qobject_cast<QQuickItem *>(find("switcher"));
        QVERIFY(switcher);
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(switcher->isVisible());
        QCOMPARE(switcher->window(), deckWindow);
        QVERIFY(!visible("moveApp-Home"));
        // The highlight is on the app it was asked from; Settings is beside it.
        QTRY_VERIFY(find("switch-On Deck")->property("activeFocus").toBool());
        QTest::keyClick(deckWindow, Qt::Key_Right);
        QTRY_VERIFY(find("switch-Settings")->property("activeFocus").toBool());
        QTest::keyClick(deckWindow, Qt::Key_Return);
        QTRY_VERIFY(!switcher->isVisible());
        QCOMPARE(switcher->window(), m_window);
        QTRY_VERIFY(apart->isActive());
        QCOMPARE(shown(), "settings");

        // Turned off, the apps are drawn in the main window again, still open.
        others->setAppWindows(false);
        QTRY_VERIFY(!appWindow("settings") && !appWindow("ondeck"));
        QCOMPARE(view->window(), m_window);
        QVERIFY(has("settings") && has("ondeck"));
        QCOMPARE(shown(), "settings");
        QVERIFY(view->isVisible());

        // On again, the albatross closes Settings and its window; the home screen is still there.
        others->setAppWindows(true);
        QTRY_VERIFY((apart = appWindow("settings")));
        QCOMPARE(view->window(), apart);
        QVERIFY(QMetaObject::invokeMethod(view, "homeClicked"));
        QTRY_VERIFY(!appWindow("settings"));
        QVERIFY(!has("settings"));
        QCOMPARE(shown(), QString());
    }

    // In windows of their own, the documents of Inks share one window, with a tab
    // for each, and those of Cells another; Diggy's own shows only Diggy.
    void documentsOpenInTheirAppsWindowWithTabs()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QVERIFY(others);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        writeFile("First.txt", "one");
        writeFile("Second.txt", "two");
        writeFile("Sums.csv", "1,2");
        others->setAppWindows(true);
        const auto putBack = qScopeGuard([this, others] {
            others->setAppWindows(false);
            for (const QVariant &session : m_window->property("sessions").toList())
                QMetaObject::invokeMethod(m_window, "closeApp",
                                          Q_ARG(QVariant, session.toMap().value("group")));
            QMetaObject::invokeMethod(m_window, "goHome");
            m_window->requestActivate();
            QTest::qWait(200);
        });
        const auto appWindow = [](const QString &key) -> QQuickWindow * {
            const auto windows = QGuiApplication::topLevelWindows();
            for (QWindow *one : windows) {
                if (one->objectName() == "appWindow-" + key && one->isVisible())
                    return qobject_cast<QQuickWindow *>(one);
            }
            return nullptr;
        };
        const auto open = [this](const char *app, const QString &name) {
            QVERIFY(QMetaObject::invokeMethod(m_window, "openDocument", Q_ARG(QVariant, QString::fromLatin1(app)),
                                              Q_ARG(QVariant, m_root + "/" + name), Q_ARG(QVariant, false),
                                              Q_ARG(QVariant, false)));
        };
        // A document's tab in the bar of the one shown: each document has its own bar.
        const auto tabIn = [this](QQuickItem *view, const QString &key) {
            return findItem(view, QByteArray("documentTab-" + key.toLatin1()).constData());
        };
        const auto shown = [this] { return m_window->property("shownKey").toString(); };
        const auto viewIn = [](QQuickWindow *apart) { return apart->property("view").value<QQuickItem *>(); };

        open("inks", "First.txt");
        QTRY_VERIFY(appWindow("inks"));
        QQuickWindow *inks = appWindow("inks");
        QCOMPARE(inks->title(), "Albatross: inks");
        const QString first = shown();
        QVERIFY(first.startsWith("inks:"));
        QQuickItem *firstView = nullptr;
        QTRY_VERIFY((firstView = viewIn(inks)));
        QCOMPARE(firstView->window(), inks);
        QTRY_COMPARE(firstView->property("documentName").toString(), "First");
        // Not in Diggy's window, which is not there at all.
        QVERIFY(!appWindow("files"));
        // One document: the bar in two rows, where it is and no tabs.
        QVERIFY(firstView->property("twoRows").toBool());
        QVERIFY(!tabIn(firstView, first) || !tabIn(firstView, first)->isVisible());

        // A second one comes in the same window, as a tab beside the first.
        open("inks", "Second.txt");
        QTRY_VERIFY(shown() != first && shown().startsWith("inks:"));
        const QString second = shown();
        QCOMPARE(appWindow("inks"), inks);
        QQuickItem *secondView = nullptr;
        QTRY_VERIFY((secondView = viewIn(inks)) && secondView != firstView);
        QCOMPARE(secondView->window(), inks);
        QTRY_VERIFY(secondView->isVisible() && !firstView->isVisible());
        QTRY_VERIFY(tabIn(secondView, first) && tabIn(secondView, first)->isVisible());
        QVERIFY(tabIn(secondView, second)->isVisible());
        QCOMPARE(tabIn(secondView, first)->property("text").toString(), "First");
        QVERIFY(tabIn(secondView, second)->property("checked").toBool());
        QVERIFY(!tabIn(secondView, first)->property("checked").toBool());
        screenshot("inks-tabs", inks);

        // The first tab shows the first document again.
        QQuickItem *firstTab = tabIn(secondView, first);
        // Once they are laid out side by side.
        QTRY_VERIFY(tabIn(secondView, second)->x() >= firstTab->x() + firstTab->width());
        QTest::mouseClick(inks, Qt::LeftButton, Qt::NoModifier,
                          firstTab->mapToScene(QPointF(firstTab->width() / 2, firstTab->height() / 2)).toPoint());
        QTRY_COMPARE(shown(), first);
        QTRY_VERIFY(firstView->isVisible() && !secondView->isVisible());
        QCOMPARE(viewIn(inks), firstView);

        // A spreadsheet has a window of Cells.
        open("cells", "Sums.csv");
        QTRY_VERIFY(appWindow("cells"));
        QVERIFY(appWindow("cells") != inks);
        QTRY_VERIFY(shown().startsWith("cells:"));
        QQuickItem *sheet = nullptr;
        QTRY_VERIFY((sheet = viewIn(appWindow("cells"))));
        QCOMPARE(sheet->window(), appWindow("cells"));

        // Closing the document shown in Inks shows the other one there.
        QVERIFY(QMetaObject::invokeMethod(m_window, "showOpen", Q_ARG(QVariant, first)));
        QTRY_COMPARE(shown(), first);
        QVERIFY(QMetaObject::invokeMethod(m_window, "requestHome"));
        QTRY_COMPARE(shown(), second);
        QCOMPARE(appWindow("inks"), inks);
        QTRY_VERIFY(secondView->isVisible());
        QTRY_VERIFY(!tabIn(secondView, second) || !tabIn(secondView, second)->isVisible());
        QCOMPARE(readFile("First.txt"), "one");

        // Turned off, the documents are drawn in the main window again, over Diggy.
        others->setAppWindows(false);
        QTRY_VERIFY(!appWindow("inks") && !appWindow("cells"));
        QCOMPARE(secondView->window(), m_window);
        QCOMPARE(sheet->window(), m_window);
        QVERIFY(!secondView->property("twoRows").toBool());
    }

    // With one screen too, the documents of Inks open together are tabs in its bar,
    // in one row, where the name was.
    void documentsAreTabsAlsoWithOneScreen()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
        dismissNotices();
        writeFile("Third.txt", "three");
        writeFile("Fourth.txt", "four");
        const auto putBack = qScopeGuard([this] {
            for (const QVariant &session : m_window->property("sessions").toList())
                QMetaObject::invokeMethod(m_window, "closeApp",
                                          Q_ARG(QVariant, session.toMap().value("group")));
            QMetaObject::invokeMethod(m_window, "goHome");
            QTest::qWait(200);
        });
        const auto open = [this](const QString &name) {
            QVERIFY(QMetaObject::invokeMethod(m_window, "openDocument", Q_ARG(QVariant, QString("inks")),
                                              Q_ARG(QVariant, m_root + "/" + name), Q_ARG(QVariant, false),
                                              Q_ARG(QVariant, false)));
        };
        const auto shown = [this] { return m_window->property("shownKey").toString(); };
        const auto viewOf = [this](const QString &key) {
            QVariant view;
            QMetaObject::invokeMethod(find("files"), "documentView", Q_RETURN_ARG(QVariant, view),
                                      Q_ARG(QVariant, key));
            return view.value<QQuickItem *>();
        };
        const auto tabIn = [this](QQuickItem *view, const QString &key) {
            return findItem(view, QByteArray("documentTab-" + key.toLatin1()).constData());
        };

        open("Third.txt");
        QTRY_VERIFY(shown().startsWith("inks:"));
        const QString third = shown();
        QQuickItem *thirdView = nullptr;
        QTRY_VERIFY((thirdView = viewOf(third)));
        QCOMPARE(thirdView->window(), m_window);
        QVERIFY(!thirdView->property("twoRows").toBool());
        QTRY_COMPARE(thirdView->property("documentName").toString(), "Third");
        QVERIFY(!tabIn(thirdView, third) || !tabIn(thirdView, third)->isVisible());

        open("Fourth.txt");
        QTRY_VERIFY(shown() != third && shown().startsWith("inks:"));
        const QString fourth = shown();
        QQuickItem *fourthView = nullptr;
        QTRY_VERIFY((fourthView = viewOf(fourth)));
        QTRY_VERIFY(fourthView->isVisible() && !thirdView->isVisible());
        QTRY_VERIFY(tabIn(fourthView, third) && tabIn(fourthView, third)->isVisible());
        QQuickItem *thirdTab = tabIn(fourthView, third);
        QTRY_VERIFY(tabIn(fourthView, fourth)->x() >= thirdTab->x() + thirdTab->width());
        // Beside the albatross and the button for the open apps, in one row.
        QVERIFY(thirdTab->mapToScene(QPointF(0, 0)).y() < 61);
        screenshot("inks-tabs-one-screen");

        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier,
                          thirdTab->mapToScene(QPointF(thirdTab->width() / 2, thirdTab->height() / 2)).toPoint());
        QTRY_COMPARE(shown(), third);
        QTRY_VERIFY(thirdView->isVisible() && !fourthView->isVisible());

        // Closing it shows the other, as the tab beside it.
        QVERIFY(QMetaObject::invokeMethod(m_window, "requestHome"));
        QTRY_COMPARE(shown(), fourth);
        QTRY_VERIFY(fourthView->isVisible());
        QTRY_VERIFY(!tabIn(fourthView, fourth) || !tabIn(fourthView, fourth)->isVisible());
    }

    // Larger buttons in Firefox: the style goes into each Firefox profile, and
    // one that somebody wrote themselves is left alone.
    void firefoxGetsLargerButtons()
    {
        const auto slurp = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        QTemporaryDir home;
        QVERIFY(home.isValid());
        const QDir root(home.filePath("firefox"));
        QVERIFY(root.mkpath("abc.default-esr"));
        QVERIFY(root.mkpath("own.made"));
        QFile list(root.filePath("profiles.ini"));
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("[Profile0]\nName=default-esr\nIsRelative=1\nPath=abc.default-esr\nDefault=1\n\n"
                   "[Profile1]\nName=own\nIsRelative=1\nPath=own.made\n\n"
                   "[Profile2]\nName=gone\nIsRelative=1\nPath=gone.profile\n\n"
                   "[General]\nStartWithLastProfile=1\nVersion=2\n");
        list.close();
        QVERIFY(root.mkpath("own.made/chrome"));
        QFile own(root.filePath("own.made/chrome/userChrome.css"));
        QVERIFY(own.open(QIODevice::WriteOnly));
        own.write("/* mine */\n");
        own.close();

        QFile style(":/qt/qml/Albatross/firefox/userChrome.css");
        QVERIFY(style.open(QIODevice::ReadOnly));
        const QByteArray wanted = style.readAll();
        QVERIFY(wanted.contains("#firefox-view-button"));
        const QString written = root.filePath("abc.default-esr/chrome/userChrome.css");

        QCOMPARE(FirefoxLook::apply({root.path(), home.filePath("nothing")}), 1);
        QCOMPARE(slurp(written), wanted);
        QCOMPARE(slurp(root.filePath("own.made/chrome/userChrome.css")), QByteArray("/* mine */\n"));
        QVERIFY(!root.exists("gone.profile"));

        // An older one of ours is written anew.
        QFile old(written);
        QVERIFY(old.open(QIODevice::WriteOnly));
        old.write(wanted.left(wanted.indexOf('\n') + 1) + "/* older */\n");
        old.close();
        QCOMPARE(FirefoxLook::apply({root.path()}), 1);
        QCOMPARE(slurp(written), wanted);

        // The saved pages are kept to 100 MB, in a profile of ours and not in one of somebody's own.
        QVERIFY(slurp(root.filePath("abc.default-esr/user.js")).contains("browser.cache.disk.capacity\", 102400"));
        QVERIFY(slurp(root.filePath("abc.default-esr/user.js")).contains("smart_size.enabled\", false"));
        QVERIFY(!root.exists("own.made/user.js"));

        // The same spell check as Albatross: its languages, and the words added in
        // either go to the other. A user.js from an older Albatross is ours too.
        QObject *spelling = singleton("Spelling");
        if (!spelling->property("available").toBool())
            return;
        QObject *prefs = singleton("Prefs");
        const QString before = prefs->property("spellLanguages").toString();
        prefs->setProperty("spellLanguages", "zz_TEST");
        QTRY_VERIFY(spelling->property("active").toBool());
        QFile older(root.filePath("abc.default-esr/user.js"));
        QVERIFY(older.open(QIODevice::WriteOnly));
        older.write("// Albatross: keeps what Firefox has saved of pages small. Written again at each start.\n");
        older.close();
        QFile words(root.filePath("abc.default-esr/persdict.dat"));
        QVERIFY(words.open(QIODevice::WriteOnly));
        words.write("Gullwing\n");
        words.close();
        QVERIFY(QMetaObject::invokeMethod(spelling, "addWord", Q_ARG(QString, "Albatrossy")));
        QCOMPARE(FirefoxLook::apply({root.path()}), 1);
        const QByteArray prefsFile = slurp(root.filePath("abc.default-esr/user.js"));
        QVERIFY(prefsFile.startsWith("// Albatross: written again at each start.\n"));
        QVERIFY(prefsFile.contains("user_pref(\"spellchecker.dictionary\", \"zz-TEST\");"));
        QVERIFY(prefsFile.contains("user_pref(\"spellchecker.dictionary_path\", \"/usr/share/hunspell\");"));
        QVERIFY(prefsFile.contains("user_pref(\"layout.spellcheckDefault\", 1);"));
        const QByteArray firefoxWords = slurp(root.filePath("abc.default-esr/persdict.dat"));
        QVERIFY(firefoxWords.startsWith("Gullwing\n"));
        QVERIFY(firefoxWords.contains("Albatrossy\n"));
        QVERIFY(slurp(root.filePath("own.made/persdict.dat")).contains("Gullwing\n"));
        bool known = false;
        QVERIFY(QMetaObject::invokeMethod(spelling, "correct", Q_RETURN_ARG(bool, known),
                                          Q_ARG(QString, "Gullwing")));
        QVERIFY(known);
        // Without a language, Firefox checks nothing either.
        prefs->setProperty("spellLanguages", "");
        QCOMPARE(FirefoxLook::apply({root.path()}), 1);
        QVERIFY(slurp(root.filePath("abc.default-esr/user.js")).contains("user_pref(\"layout.spellcheckDefault\", 0);"));
        prefs->setProperty("spellLanguages", before);
    }

    // Esc held over another program closes it, as the strip's button does. The
    // helper that reads the keyboards (system/keys.c) is played by a socket here.
    void escHeldClosesAnotherProgramsWindow()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *keys = m_engine.singletonInstance<EscapeKey *>("Albatross", "EscapeKey");
        auto *strip = m_window->findChild<QQuickWindow *>("strip");
        QVERIFY(others && keys && strip);
        QSignalSpy closing(others, &OtherWindows::closeAsked);

        QLocalServer helper;
        const QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                                     .filePath("albatross-keys-test");
        QLocalServer::removeServer(path);
        QVERIFY(helper.listen(path));
        keys->listen(helper.fullServerName());
        QTRY_VERIFY(helper.hasPendingConnections());
        QLocalSocket *albatross = helper.nextPendingConnection();
        QVERIFY(albatross);
        const auto say = [&](const char *line) {
            albatross->write(line);
            albatross->flush();
        };

        // With Albatross in front, Albatross hears Esc itself, and the helper is not listened to.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(200);
        others->update(1, "albatross", "Albatross", true);
        say("down\n");
        QTRY_VERIFY(keys->held());
        QTest::qWait(1200);
        say("up\n");
        QTRY_VERIFY(!keys->held());
        QCOMPARE(closing.count(), 0);

        clickApp("app-Web");
        others->update(1, "albatross", "Albatross", false);
        others->update(2, "firefox-esr", "DuckDuckGo", true);
        QTRY_VERIFY(strip->isVisible());
        auto *button = strip->findChild<QQuickItem *>("stripButton");
        auto *title = strip->findChild<QObject *>("stripTitle");

        // A short press is for the browser, and the circle goes back when Esc is let go.
        say("down\n");
        QTRY_VERIFY(button->property("closing").toBool());
        QCOMPARE(title->property("text").toString(), "Keep holding to close");
        QTest::qWait(300);
        say("up\n");
        QTRY_VERIFY(!button->property("closing").toBool());
        QTest::qWait(1000);
        QCOMPARE(closing.count(), 0);

        // Should the helper go while Esc is held, nothing is closed.
        say("down\n");
        QTRY_VERIFY(button->property("closing").toBool());
        albatross->disconnectFromServer();
        QTRY_VERIFY(!keys->held());
        QVERIFY(!button->property("closing").toBool());
        QTest::qWait(1000);
        QCOMPARE(closing.count(), 0);

        // It is started again and heard again. Held for 0.8 seconds, the window closes.
        QTRY_VERIFY_WITH_TIMEOUT(helper.hasPendingConnections(), 8000);
        albatross = helper.nextPendingConnection();
        QVERIFY(albatross);
        say("down\n");
        QTRY_COMPARE_WITH_TIMEOUT(closing.count(), 1, 3000);
        say("up\n");
        QCOMPARE(closing.first().first().toULongLong(), 2u);

        others->remove(2);
        others->update(1, "albatross", "Albatross", true);
        QTRY_VERIFY(!strip->isVisible());
        others->remove(1);
        helper.close();
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
    }

    // The apps that were used last stay open, at most three together with other
    // programs' windows, and one goes between them with the button by the albatross.
    void appsStayOpenAndOneGoesBetweenThem()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        auto *strip = m_window->findChild<QQuickWindow *>("strip");
        QVERIFY(others && strip);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        // What earlier tests left asleep in the list.
        m_window->setProperty("asleep", QVariantList());
        QTest::qWait(200);
        const auto groups = [&] {
            QStringList found;
            const QVariantList sessions = m_window->property("sessions").toList();
            for (const QVariant &session : sessions)
                found << session.toMap().value("group").toString();
            found.sort();
            return found;
        };
        const auto open = [&](const char *name, const char *view) {
            const QVariant app = QVariantMap{{"name", name}, {"view", view}};
            QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, app)));
            QTest::qWait(100);
        };

        clickApp("app-Settings");
        QCOMPARE(opened(), "Settings");
        clickVisible("switchButton");
        QTRY_VERIFY(visible("switcher"));
        // Home, and the app that is open. The keyboard is on the app it was asked from.
        QVERIFY(find("switch-Home") && find("switch-Settings"));
        QTRY_COMPARE(focused(), "switch-Settings");
        screenshot("switcher-two");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(opened(), "Settings"); // Closing the list stays where it was.

        clickVisible("switchButton");
        QTRY_VERIFY(visible("switcher"));
        press(Qt::Key_Left);
        QCOMPARE(focused(), "switch-Home");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(opened(), "");
        // Settings is open behind the home screen.
        QCOMPARE(groups(), QStringList{"settings"});

        clickApp("app-Files and folders");
        QCOMPARE(opened(), "Files and folders");
        open("Wi-Fi", "wifi");
        QTRY_COMPARE(opened(), "Wi-Fi");
        open("On Deck", "ondeck");
        // A fourth: the one left alone the longest is closed.
        QTRY_COMPARE(groups(), (QStringList{"files", "ondeck", "wifi"}));
        QTRY_VERIFY(!find("topicList"));

        clickVisible("switchButton");
        QTRY_VERIFY(visible("switcher"));
        screenshot("switcher");
        QVERIFY(find("switch-Home") && find("switch-On Deck") && find("switch-Wi-Fi")
                && find("switch-Files and folders"));
        // The one on screen has the keyboard, and the ones used before are beside it.
        QTRY_COMPARE(focused(), "switch-On Deck");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "switch-Wi-Fi");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "switch-Files and folders");
        press(Qt::Key_Return);
        QTRY_COMPARE(opened(), "Files and folders");
        QVERIFY(!visible("switcher"));
        QVERIFY(visible("folderTree"));
        QTRY_VERIFY(focused() != "" && focused() != "switchButton");
        // Closing is as always: the one on screen, and the others stay.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QCOMPARE(opened(), "");
        QCOMPARE(groups(), (QStringList{"ondeck", "wifi"}));

        // Another program's window counts too. The keys of the list are the same.
        QSignalSpy closing(others, &OtherWindows::closeAsked);
        QSignalSpy bringing(others, &OtherWindows::activateAsked);
        others->update(1, "albatross", "Albatross", true);
        QTest::qWait(10);
        others->update(2, "firefox-esr", "A page", true);
        others->update(1, "albatross", "Albatross", false);
        QTRY_VERIFY(strip->isVisible());
        QCOMPARE(groups(), (QStringList{"ondeck", "wifi"})); // Three: nothing is closed.
        QTest::qWait(10);
        others->update(3, "org.gnome.TextEditor", "Notes", true);
        // Four: the oldest of Albatross's own goes.
        QTRY_COMPARE(groups(), (QStringList{"ondeck"}));
        QCOMPARE(closing.count(), 0);

        auto *button = strip->findChild<QQuickItem *>("stripSwitch");
        QVERIFY(button && button->width() >= 52);
        const QPoint middle
                = button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle);
        QTRY_VERIFY(visible("switcher"));
        QVERIFY(find("switch-A page") && find("switch-Notes") && find("switch-On Deck"));
        screenshot("switcher-windows");
        // Nothing chosen: back to the window it came from.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(bringing.count(), 1);
        QCOMPARE(bringing.last().first().toULongLong(), 3u);

        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle);
        QTRY_VERIFY(visible("switcher"));
        clickApp("switch-A page");
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(bringing.count(), 2);
        QCOMPARE(bringing.last().first().toULongLong(), 2u);

        // And one more window pushes the oldest window out.
        QTest::qWait(10);
        others->update(4, "org.gnome.Calculator", "Calculator", true);
        QTRY_COMPARE(groups(), QStringList());
        QTest::qWait(10);
        others->update(5, "org.gnome.Clocks", "Clocks", true);
        QTRY_COMPARE(closing.count(), 1);
        QCOMPARE(closing.first().first().toULongLong(), 2u);

        // Each app has a reddish Close under it in the list, below its card, so
        // that another program can be closed with a game controller too. The list
        // stays, without it, and Esc leaves it.
        QTest::mouseClick(strip, Qt::LeftButton, Qt::NoModifier, middle);
        QTRY_VERIFY(visible("switcher"));
        QVERIFY(!find("closeApp-Home") || !visible("closeApp-Home"));
        QVERIFY(find("closeApp-Calculator")->property("danger").toBool());
        QVERIFY(QMetaObject::invokeMethod(find("switch-Calculator"), "forceActiveFocus"));
        press(Qt::Key_Down);
        QCOMPARE(focused(), "closeApp-Calculator");
        press(Qt::Key_Return);
        QTRY_COMPARE(closing.count(), 2);
        QCOMPARE(closing.last().first().toULongLong(), 4u);
        QVERIFY(visible("switcher"));
        QTRY_VERIFY(!find("switch-Calculator"));
        QVERIFY(focused().startsWith("closeApp-"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("switcher"));

        for (quint64 id = 1; id <= 5; ++id)
            others->remove(id);
        QTest::qWait(300);

        // An app of Albatross's own is closed as when a fourth is opened.
        open("Wi-Fi", "wifi");
        open("On Deck", "ondeck");
        QTRY_COMPARE(groups(), (QStringList{"ondeck", "wifi"}));
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(visible("switcher"));
        clickApp("closeApp-Wi-Fi");
        QTRY_COMPARE(groups(), QStringList{"ondeck"});
        QVERIFY(visible("switcher"));
        QTRY_VERIFY(!find("switch-Wi-Fi"));
        // Closing the one it was opened from leaves the home screen behind it.
        clickApp("closeApp-On Deck");
        QTRY_COMPARE(groups(), QStringList());
        QCOMPARE(opened(), "");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("switcher"));
        // The keyboard is on the home screen, whose surface has no name.
        QTRY_VERIFY(m_window->activeFocusItem());
        QCOMPARE(focused(), "");
    }

    // A screen that is connected shows the same as the built-in one, and a notice
    // says so. Settings, Display chooses only one of them or one desktop over both,
    // where the external screen is put beside the primary one, and Switch screen in
    // the list of open apps moves an app over. A closed lid turns its screen off.
    void screensAreMirroredOrExtended()
    {
        auto *screens = m_engine.singletonInstance<Screens *>("Albatross", "Screens");
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QVERIFY(screens && others);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        m_window->setProperty("asleep", QVariantList());
        QTest::qWait(200);
        const QString lid = m_home.path() + "/lid-state";
        const auto writeLid = [&](const char *state) {
            QFile file(lid);
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write(QByteArray("state:      ") + state + "\n");
        };
        writeLid("open");
        screens->setLidPath(lid);
        // What the window manager would be asked, as "name x,y scale" or "name off".
        const auto asked = [&] {
            QStringList found;
            const QList<Screens::Want> wants = screens->applied();
            for (const Screens::Want &want : wants)
                found << (want.enabled ? QStringLiteral("%1 %2,%3 %4").arg(want.name).arg(want.x).arg(want.y)
                                                 .arg(want.scale, 0, 'f', 3)
                                       : want.name + " off");
            return found;
        };
        // labwc puts a new screen to the right of the others.
        const Screens::Head laptop{"eDP-1", "", "", true, 0, 0, 1, 1920, 1080};
        const Screens::Head monitor{"HDMI-A-1", "Dell", "U2415", true, 1920, 0, 1, 1920, 1200};
        QSignalSpy found(screens, &Screens::found);

        screens->setHeads({laptop});
        QVERIFY(!screens->external());
        QCOMPARE(found.count(), 0);

        screens->setHeads({monitor, laptop});
        QCOMPARE(found.count(), 1);
        QCOMPARE(found.first().first().toString(), "Dell U2415");
        QCOMPARE(screens->mode(), "mirror");
        QVERIFY(!screens->extended());
        // Mirrored: the taller one lies over the built-in one, in the middle of it.
        QCOMPARE(asked(), (QStringList{"eDP-1 0,60 1.000", "HDMI-A-1 0,0 1.000"}));
        QTRY_COMPARE(singleton("Notices")->property("shown").toMap().value("title").toString(),
                     "New screen: Dell U2415");
        QTRY_VERIFY(visible("noticeCard"));
        QCOMPARE(text("noticeCardText"), "It shows the same as this screen. Press here for other choices.");
        settle(500);
        screenshot("screen-notice");

        // The notice leads to Settings, Display.
        clickItem("noticeCard");
        QTRY_COMPARE(opened(), "Settings");
        QTRY_COMPARE(find("settings")->property("topic").toString(), "Display");
        QTRY_VERIFY(visible("displayModes"));
        QVERIFY(!visible("displayOne"));
        QCOMPARE(text("displayScreens"), "Home screen: Built-in screen, 1920 × 1080\nDell U2415, 1920 × 1200");
        QVERIFY(find("choice-mirror")->property("checked").toBool());
        QVERIFY(!visible("screenArrangement"));
        screenshot("display-mirror");

        clickItem("choice-external");
        QCOMPARE(screens->mode(), "external");
        QCOMPARE(asked(), (QStringList{"eDP-1 off", "HDMI-A-1 0,0 1.000"}));
        QCOMPARE(text("displayHelp"), "Only Dell U2415 is used, with the home screen. The built-in one is off.");
        QCOMPARE(find("choice-external")->property("text").toString(), "Only Dell U2415");
        clickItem("choice-primary");
        QCOMPARE(asked(), (QStringList{"eDP-1 0,0 1.000", "HDMI-A-1 off"}));

        // Extended: beside it on the right at first, in the middle of its side.
        clickItem("choice-extend");
        QVERIFY(screens->extended());
        QCOMPARE(asked(), (QStringList{"eDP-1 0,60 1.000", "HDMI-A-1 1920,0 1.000"}));
        QTRY_VERIFY(visible("screenArrangement"));
        QVERIFY(!screens->arranging());
        auto *arrangement = qobject_cast<QQuickItem *>(find("screenArrangement"));
        auto *external = qobject_cast<QQuickItem *>(find("arrangeExternal"));
        auto *primary = qobject_cast<QQuickItem *>(find("arrangePrimary"));
        QVERIFY(arrangement && external && primary);
        QTRY_VERIFY(external->x() > primary->x() + primary->width() - 1);
        // With keys: Enter takes it, an arrow moves it, Enter puts it down. Meanwhile
        // each screen shows its name.
        QVERIFY(QMetaObject::invokeMethod(arrangement, "forceActiveFocus"));
        QVERIFY(screens->arranging());
        press(Qt::Key_Return);
        QVERIFY(arrangement->property("held").toBool());
        screenshot("display-extend");
        press(Qt::Key_Left);
        QCOMPARE(screens->place(), "left");
        QCOMPARE(singleton("Prefs")->property("screenPlace").toString(), "left");
        QCOMPARE(asked(), (QStringList{"eDP-1 1920,60 1.000", "HDMI-A-1 0,0 1.000"}));
        QTRY_VERIFY(external->x() + external->width() < primary->x() + 1);
        press(Qt::Key_Return);
        QVERIFY(!arrangement->property("held").toBool());
        // Not taken, the arrows go on through the page.
        press(Qt::Key_Up);
        QCOMPARE(screens->place(), "left");
        QCOMPARE(focused(), "choice-extend");
        QVERIFY(!screens->arranging());

        // Dragged below the primary one, it lands there.
        QVERIFY(QMetaObject::invokeMethod(arrangement, "forceActiveFocus"));
        const QPoint from = external->mapToScene(QPointF(external->width() / 2, external->height() / 2)).toPoint();
        const QPoint to = primary->mapToScene(QPointF(primary->width() / 2, primary->height() * 1.4)).toPoint();
        // Extended, Settings is in a window of its own.
        QPointer<QQuickWindow> settingsWindow = external->window();
        QCOMPARE(settingsWindow->objectName(), "appWindow-settings");
        // On the home screen, not where the main window was said to be mirrored.
        QCOMPARE(settingsWindow->property("madeOn").toString(), "eDP-1");
        QTest::mousePress(settingsWindow, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; ++step) {
            QTest::mouseMove(settingsWindow, from + (to - from) * step / 10);
            QTest::qWait(16);
        }
        QTest::mouseRelease(settingsWindow, Qt::LeftButton, Qt::NoModifier, to);
        QTRY_COMPARE(screens->place(), "below");
        QCOMPARE(asked(), (QStringList{"eDP-1 0,0 1.000", "HDMI-A-1 0,1080 1.000"}));
        QTRY_VERIFY(external->y() > primary->y() + primary->height() - 1);
        screenshot("display-below");

        // The lid closed: only the external screen, whatever was chosen.
        writeLid("closed");
        QTRY_VERIFY(screens->lidClosed());
        QCOMPARE(asked(), (QStringList{"eDP-1 off", "HDMI-A-1 0,0 1.000"}));
        QVERIFY(!screens->extended());
        QTRY_COMPARE(text("displayHelp"), "The lid is closed, so only Dell U2415 is used.");
        QVERIFY(!visible("screenArrangement"));
        writeLid("open");
        QTRY_VERIFY(!screens->lidClosed());
        QVERIFY(screens->extended());

        // Which way a window goes to come to the other screen, as they stand now.
        screens->setHeads({{"eDP-1", "", "", true, 0, 0, 1, 1920, 1080},
                           {"HDMI-A-1", "Dell", "U2415", true, 0, 1080, 1, 1920, 1200}});
        QCOMPARE(screens->directionFrom("eDP-1"), "down");
        QCOMPARE(screens->directionFrom("HDMI-A-1"), "up");

        // Each strip is over the window on top on its own screen, above Albatross there.
        others->update(1, "albatross", "Albatross", true);
        others->setScreen(1, "eDP-1");
        QTest::qWait(10);
        others->update(2, "firefox-esr", "A page", true);
        others->setScreen(2, "HDMI-A-1");
        others->update(1, "albatross", "Albatross", true);
        QCOMPARE(others->frontOn("HDMI-A-1").value("id").toULongLong(), 2u);
        QVERIFY(others->frontOn("eDP-1").isEmpty());
        QVERIFY(!others->frontOn("HDMI-A-1").value("front").toBool());

        // In the list of open apps, Switch screen beside Close, and which screen each is on.
        // Albatross shows a page behind another program, "Web" behind Firefox, which must not
        // stay alone on this screen when the program goes to the other.
        m_window->setProperty("shownKey", "");
        m_window->setProperty("openedApp", "Web");
        QSignalSpy moving(others, &OtherWindows::moveAsked);
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(visible("switcher"));
        // In the window it was asked from: Settings's own, made anew if the screens changed.
        settingsWindow = qobject_cast<QQuickItem *>(find("settings"))->window();
        QCOMPARE(settingsWindow->objectName(), "appWindow-settings");
        auto *switcher = qobject_cast<QQuickItem *>(find("switcher"));
        QCOMPARE(switcher->window(), settingsWindow.data());
        QVERIFY(visible("moveApp-A page") && visible("moveApp-Settings"));
        // The home screen stays where it is.
        QVERIFY(!visible("moveApp-Home"));
        QCOMPARE(find("moveApp-A page")->property("text").toString(), "Switch screen");
        QVERIFY(visible("screenOf-A page"));
        // Which screen by a picture: the home screen, or an empty one with its name.
        QVERIFY(find("screenPicture-Home")->property("source").toString().endsWith("screen-home.svg"));
        QVERIFY(find("screenPicture-A page")->property("source").toString().endsWith("screen-other.svg"));
        QVERIFY(find("screenPicture-Settings")->property("source").toString().endsWith("screen-other.svg"));
        // Without a real screen, the strip that came and went took the window's keys.
        settingsWindow->requestActivate();
        QTRY_VERIFY(settingsWindow->isActive());
        QVERIFY(QMetaObject::invokeMethod(find("switch-A page"), "forceActiveFocus"));
        QCOMPARE(focused(), "switch-A page");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "closeApp-A page");
        // Side by side on a wide card, Close over Switch screen on a narrow one.
        press(find("switcher")->property("wide").toBool() ? Qt::Key_Left : Qt::Key_Down);
        QCOMPARE(focused(), "moveApp-A page");
        screenshot("switcher-screens");
        press(Qt::Key_Return);
        QTRY_COMPARE(moving.count(), 1);
        QCOMPARE(moving.last().at(0).toULongLong(), 2u);
        QCOMPARE(moving.last().at(1).toString(), "up");
        QTRY_VERIFY(!visible("switcher"));
        QCOMPARE(m_window->property("openedApp").toString(), "");
        // An app of Albatross's own goes alone, in its window, which the window manager knows by its title.
        others->update(8, "albatross", "Albatross: settings", false);
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(visible("switcher"));
        clickApp("moveApp-Settings");
        QTRY_COMPARE(moving.count(), 2);
        QCOMPARE(moving.last().at(0).toULongLong(), 8u);
        QTRY_VERIFY(!visible("switcher"));
        QTRY_COMPARE(opened(), "Settings");
        QTRY_VERIFY(settingsWindow->isActive());
        others->remove(1);
        others->remove(2);
        others->remove(8);

        // Taken away again, the built-in screen is turned on, also when it was off.
        clickItem("choice-external");
        screens->setHeads({{"eDP-1", "", "", false, 0, 0, 1, 1920, 1080}});
        QCOMPARE(asked(), QStringList{"eDP-1 0,0 1.000"});
        QVERIFY(!screens->external());
        QTRY_VERIFY(visible("displayOne"));
        QVERIFY(!visible("displayModes"));
        // Connected again, it is mirrored again. A smaller built-in screen is shown
        // whole on it, scaled.
        screens->setHeads({{"eDP-1", "", "", true, 0, 0, 1, 1366, 768}, monitor});
        QCOMPARE(found.count(), 2);
        QCOMPARE(screens->mode(), "mirror");
        QCOMPARE(asked(), (QStringList{"eDP-1 3,45 1.000", "HDMI-A-1 0,0 1.400"}));

        screens->setLidPath({});
        screens->setHeads({});
        screens->setPlace("right");
        singleton("Prefs")->setProperty("screenPlace", "right");
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(300);
    }

    // An app that was closed because others were used since is asleep in the list
    // of open apps, as on a phone, and is opened again when it is chosen. One that
    // is closed on purpose is not, and the list shows at most six apps.
    void appsLeftLongestSleepInTheList()
    {
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QVERIFY(others);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        m_window->setProperty("asleep", QVariantList());
        QTest::qWait(200);
        const auto groups = [&] {
            QStringList found;
            const QVariantList sessions = m_window->property("sessions").toList();
            for (const QVariant &session : sessions)
                found << session.toMap().value("group").toString();
            found.sort();
            return found;
        };
        const auto sleeping = [&] {
            QStringList found;
            const QVariantList cards = m_window->property("asleep").toList();
            for (const QVariant &card : cards)
                found << card.toMap().value("key").toString();
            return found;
        };
        const auto open = [&](const char *name, const char *view) {
            const QVariant app = QVariantMap{{"name", name}, {"view", view}};
            QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, app)));
            QTest::qWait(100);
        };
        const auto entries = [&] {
            QVariant list;
            [&] { QVERIFY(QMetaObject::invokeMethod(m_window, "openEntries",
                                                    Q_RETURN_ARG(QVariant, list))); }();
            return list.toList();
        };

        open("Settings", "settings");
        open("Wi-Fi", "wifi");
        open("On Deck", "ondeck");
        open("Files and folders", "files");
        QTRY_COMPARE(groups(), (QStringList{"files", "ondeck", "wifi"}));
        QCOMPARE(sleeping(), QStringList{"own:settings"});

        // It is in the list as if it were open, and chosen, it is opened again. The
        // one left alone the longest goes to sleep instead.
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(visible("switcher"));
        QVERIFY(find("switch-Settings") && find("switch-Wi-Fi") && find("switch-On Deck"));
        clickApp("switch-Settings");
        QTRY_VERIFY(!visible("switcher"));
        QTRY_COMPARE(opened(), "Settings");
        QTRY_VERIFY(find("topicList"));
        QCOMPARE(groups(), (QStringList{"files", "ondeck", "settings"}));
        QCOMPARE(sleeping(), QStringList{"own:wifi"});

        // Close under one that is asleep only takes it out of the list.
        QVERIFY(QMetaObject::invokeMethod(m_window, "showSwitcher"));
        QTRY_VERIFY(visible("switcher"));
        clickApp("closeApp-Wi-Fi");
        QTRY_COMPARE(sleeping(), QStringList());
        QTRY_VERIFY(!find("switch-Wi-Fi"));
        QCOMPARE(groups(), (QStringList{"files", "ondeck", "settings"}));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("switcher"));

        // Closed on purpose, with the albatross, it does not sleep.
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QCOMPARE(groups(), (QStringList{"files", "ondeck"}));
        QCOMPARE(sleeping(), QStringList());

        // The browser sleeps too, and Firefox opens its tabs again when it is chosen.
        // A window that Albatross could not open again is only closed.
        QSignalSpy closing(others, &OtherWindows::closeAsked);
        others->update(1, "albatross", "Albatross", false);
        QTest::qWait(10);
        others->update(2, "firefox-esr", "A page", true);
        QTest::qWait(10);
        others->update(3, "org.gnome.TextEditor", "Notes", true);
        QTRY_COMPARE(groups(), QStringList{"files"});
        QCOMPARE(sleeping(), QStringList{"own:ondeck"});
        QTest::qWait(10);
        others->update(4, "org.gnome.Calculator", "Calculator", true);
        QTRY_COMPARE(groups(), QStringList());
        QTest::qWait(10);
        others->update(5, "org.gnome.Clocks", "Clocks", true);
        QTRY_COMPARE(closing.count(), 1);
        QCOMPARE(closing.first().first().toULongLong(), 2u);
        QCOMPARE(sleeping().value(0), "app:web");
        // While its window is still there, the card is not shown twice.
        int pages = 0;
        for (const QVariant &entry : entries())
            pages += entry.toMap().value("name").toString() == "A page";
        QCOMPARE(pages, 1);
        others->remove(2);
        QTest::qWait(50);
        bool found = false;
        for (const QVariant &entry : entries()) {
            const QVariantMap map = entry.toMap();
            if (map.value("key") == "app:web") {
                found = true;
                QCOMPARE(map.value("kind").toString(), "asleep");
                QCOMPARE(map.value("name").toString(), "A page");
                QCOMPARE(map.value("picture").toString(), "images/apps/firefox.png");
            }
        }
        QVERIFY(found);
        // Firefox opened in another way is no longer asleep.
        QTest::qWait(10);
        others->update(6, "firefox-esr", "Another page", true);
        QTRY_VERIFY(!sleeping().contains("app:web"));

        for (quint64 id = 1; id <= 6; ++id)
            others->remove(id);
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));

        // At most six apps in the list, open and asleep together.
        QVariantList many;
        for (int i = 0; i < 8; ++i)
            many << QVariantMap{{"key", QString("own:test%1").arg(i)}, {"name", QString("Test %1").arg(i)},
                                {"picture", ""}, {"thumb", QVariant()}, {"used", i},
                                {"app", QVariantMap{{"name", "Wi-Fi"}, {"view", "wifi"}}}};
        m_window->setProperty("asleep", many);
        QCOMPARE(entries().size(), 1 + m_window->property("mostShown").toInt());
        m_window->setProperty("asleep", QVariantList());
    }

    // Several documents and spreadsheets are open at once, each an app of its own
    // in the list by its name, and the rings on the home screen go round the same
    // apps as the list shows, those asleep too.
    void severalDocumentsAreOpenTogether()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        m_window->setProperty("asleep", QVariantList());
        QTest::qWait(200);
        writeFile("First letter.txt", "one");
        writeFile("Second letter.txt", "two");
        writeFile("Sums.csv", "1,2\n");
        const auto groups = [&] {
            QStringList found;
            const QVariantList sessions = m_window->property("sessions").toList();
            for (const QVariant &session : sessions)
                found << session.toMap().value("group").toString();
            return found;
        };
        const auto documents = [&] {
            QStringList found;
            for (const QString &group : groups()) {
                if (group.startsWith("inks:") || group.startsWith("cells:"))
                    found << group;
            }
            return found;
        };
        // What earlier tests left open.
        for (const QString &group : groups())
            QVERIFY(QMetaObject::invokeMethod(m_window, "closeApp", Q_ARG(QVariant, group)));
        const auto names = [&] {
            QVariant list;
            [&] { QVERIFY(QMetaObject::invokeMethod(m_window, "openEntries",
                                                    Q_RETURN_ARG(QVariant, list))); }();
            QStringList found;
            for (const QVariant &entry : list.toList())
                found << entry.toMap().value("name").toString();
            return found;
        };
        const auto openDocument = [&](const char *view, const QString &file) {
            const QVariant app = QVariantMap{{"name", QString(view) == "cells" ? "Cells" : "Inks"},
                                             {"view", view}, {"document", m_root + "/" + file}};
            QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, app)));
            QTest::qWait(100);
        };
        const auto listed = [&] { return m_window->property("listedApps").toStringList(); };

        openDocument("inks", "First letter.txt");
        QTRY_COMPARE(opened(), "Inks");
        openDocument("inks", "Second letter.txt");
        QCOMPARE(documents().size(), 2);
        QVERIFY(names().contains("First letter") && names().contains("Second letter"));
        // The same file again is the same app.
        openDocument("inks", "First letter.txt");
        QCOMPARE(documents().size(), 2);
        QCOMPARE(groups().value(0), documents().value(0));
        openDocument("cells", "Sums.csv");
        QCOMPARE(documents().size(), 3);
        QVERIFY(names().contains("Sums"));
        QVERIFY(listed().contains("Inks") && listed().contains("Cells"));

        // A fourth app: the document left alone the longest sleeps, by its name,
        // and Inks keeps its ring, for the one that is open and the one asleep.
        const QVariant settings = QVariantMap{{"name", "Settings"}, {"view", "settings"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "open", Q_ARG(QVariant, settings)));
        QTRY_COMPARE(documents().size(), 2);
        const QVariantList asleep = m_window->property("asleep").toList();
        QCOMPARE(asleep.size(), 1);
        QCOMPARE(asleep.first().toMap().value("name").toString(), "Second letter");
        QVERIFY(names().contains("Second letter"));
        QVERIFY(listed().contains("Inks") && listed().contains("Settings"));
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome")); // Settings is closed.
        QVERIFY(!listed().contains("Settings"));

        // Chosen, it opens again with its file.
        QVERIFY(QMetaObject::invokeMethod(m_window, "wake",
                                          Q_ARG(QVariant, asleep.first().toMap().value("key"))));
        QTRY_COMPARE(opened(), "Inks");
        QCOMPARE(documents().size(), 3);
        QVERIFY(m_window->property("asleep").toList().isEmpty());
        QVERIFY(names().contains("Second letter"));

        for (const QString &group : documents())
            QVERIFY(QMetaObject::invokeMethod(m_window, "closeApp", Q_ARG(QVariant, group)));
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        m_window->setProperty("asleep", QVariantList());
        QTRY_VERIFY(documents().isEmpty());
        QVERIFY(listed().isEmpty() || !listed().contains("Inks"));
    }

    // What is put on deck is told in a notice, which cannot be turned off; pressing
    // it opens On Deck, which also opens at once when it is pressed itself.
    void onDeckOpensAtOnce()
    {
        QObject *deck = singleton("Deck");
        QObject *notices = singleton("Notices");
        const QVariant kept = deck->property("items");
        dismissNotices();
        QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, QVariant(QVariantList{}))));
        QVERIFY(QMetaObject::invokeMethod(deck, "add", Q_ARG(QVariant, QVariant(QVariantMap{
            {"kind", "note"}, {"title", "Ask about the key"}}))));
        QTRY_VERIFY(!notices->property("shown").isNull());
        const QVariantMap shown = notices->property("shown").toMap();
        QCOMPARE(shown.value("title").toString(), "On Deck");
        QCOMPARE(shown.value("text").toString(), "Ask about the key is on deck.");
        QCOMPARE(shown.value("source").toString(), QString());
        QTest::qWait(600); // It fades in.
        screenshot("deck-notice");
        QVERIFY(QMetaObject::invokeMethod(notices, "open"));
        QTRY_COMPARE(opened(), "On Deck");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // A mail starred or flagged is told too, and several at once as a number.
        QVERIFY(QMetaObject::invokeMethod(deck, "syncMail", Q_ARG(QVariant, QString("mail1")),
            Q_ARG(QVariant, QVariant(QVariantList{
                QVariantMap{{"ref", "1"}, {"subject", "Rent"}},
                QVariantMap{{"ref", "2"}, {"subject", "Keys"}}}))));
        QTRY_COMPARE(notices->property("shown").toMap().value("text").toString(),
                     "2 emails are on deck.");
        dismissNotices();
        // Already there, it is not told again.
        QVERIFY(QMetaObject::invokeMethod(deck, "syncMail", Q_ARG(QVariant, QString("mail1")),
            Q_ARG(QVariant, QVariant(QVariantList{QVariantMap{{"ref", "1"}, {"subject", "Rent"}}}))));
        QTest::qWait(100);
        QVERIFY(notices->property("shown").isNull());

        // Also with something on it, no small icons come first.
        clickApp("app-On Deck");
        QTRY_COMPARE(opened(), "On Deck");
        QVERIFY(!find("fan-new"));
        QTRY_VERIFY(find("deck-Ask about the key"));
        // Nothing is told to one who is looking at On Deck.
        QVERIFY(QMetaObject::invokeMethod(deck, "add", Q_ARG(QVariant, QVariant(QVariantMap{
            {"kind", "note"}, {"title", "Call the bank"}}))));
        QTest::qWait(100);
        QVERIFY(notices->property("shown").isNull());
        closeWithEscape();
        QCOMPARE(opened(), "");

        QVERIFY(QMetaObject::invokeMethod(deck, "write", Q_ARG(QVariant, kept)));
        goTo("app-Web");
    }

    void profilesAreKeptApart()
    {
        const QString base = m_outside + "/profiles-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());

        Profiles profiles;
        QVERIFY(profiles.list().isEmpty());
        QVERIFY(!profiles.create(" ", "secret").isEmpty());
        QVERIFY(!profiles.create("Ada", "abc").isEmpty());
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        // Another one only with the first one's leave, and under its own name.
        QVERIFY(!profiles.create("Ben", "hidden", "wrong").isEmpty());
        QVERIFY(!profiles.create("ada", "hidden", "secret").isEmpty());
        QCOMPARE(profiles.create("Ben", "hidden", "secret"), QString());

        const QString ada = profiles.list().at(0).toMap().value("id").toString();
        const QString ben = profiles.list().at(1).toMap().value("id").toString();
        QCOMPARE(Profiles::homeOf(ada), base); // Takes over what was there.
        QVERIFY(Profiles::homeOf(ben).startsWith(base + "/.local/share/albatross-profiles/"));

        // No password is kept as it is, and the list is the user's alone.
        QFile file(base + "/.config/albatross/profiles.json");
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray kept = file.readAll();
        QVERIFY(!kept.contains("secret") && !kept.contains("hidden"));
        QVERIFY(!(file.permissions() & (QFile::ReadGroup | QFile::ReadOther)));
        file.close();

        // Web data on the Mac follows the program's name. Nobody and the first
        // one have the program's own; the others get a name of their own.
        const QString program = base + "/albatross";
        QFile made(program);
        QVERIFY(made.open(QIODevice::WriteOnly));
        made.close();
        QCOMPARE(Profiles::programFor(program), program);
        QVERIFY(profiles.logIn(ada, "secret"));
        QCOMPARE(Profiles::programFor(program), program);
        QVERIFY(profiles.ownWebData());
        profiles.logOut();
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        qputenv("HOME", home);

        QVERIFY(!profiles.logIn(ben, "secret"));
        QCOMPARE(qgetenv("HOME"), home);
        QVERIFY(profiles.logIn(ben, "hidden"));
        const QString linked = Profiles::programFor(program);
        QCOMPARE(QFileInfo(linked).fileName(), "albatross-" + ben.left(8));
        QCOMPARE(QFileInfo(linked).canonicalFilePath(), QFileInfo(program).canonicalFilePath());
        QCOMPARE(Profiles::programFor(program), linked);
        // Not started under it, so web pages stay in the computer's browser.
        QVERIFY(!profiles.ownWebData());
        QCOMPARE(QDir::homePath(), Profiles::homeOf(ben));
        QCOMPARE(profiles.currentName(), "Ben");
        QVERIFY(!profiles.owner());
        QVERIFY(!profiles.changePassword("wrong", "changed").isEmpty());
        QCOMPARE(profiles.changePassword("hidden", "changed"), QString());
        profiles.logOut();
        QCOMPARE(QDir::homePath(), base);
        QCOMPARE(profiles.currentId(), QString());
        QVERIFY(!profiles.logIn(ben, "hidden"));
        QVERIFY(profiles.logIn(ben, "changed"));
        profiles.logOut();

        // A list that cannot be read is not taken for an empty one.
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("broken");
        file.close();
        QVERIFY(!profiles.create("Eve", "secret").isEmpty());

        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // Installed, the profiles are the system's users. A script stands in for the
    // program that handles them, and a thread for greetd.
    void installedProfilesAreTheSystemsUsers()
    {
        const QString base = m_outside + "/system-test";
        QVERIFY(QDir().mkpath(base));
        QFile helper(base + "/profiles");
        QVERIFY(helper.open(QIODevice::WriteOnly));
        helper.write("#!/bin/sh\n"
                     "dir=$(dirname \"$0\")\n"
                     "case $1 in\n"
                     "list) cat \"$dir/users\" 2>/dev/null || true ;;\n"
                     "create) read -r user; read -r name; read -r password; read -r owner\n"
                     "    if [ -s \"$dir/users\" ] && [ \"$owner\" != secret ]; then\n"
                     "        echo 'That is not the password of the owner.'; exit 1; fi\n"
                     "    printf '%s\\t%s\\n' \"$user\" \"$name\" >> \"$dir/users\" ;;\n"
                     "password) read -r present; [ \"$present\" = secret ] ||\n"
                     "    { echo 'The present password is wrong.'; exit 1; } ;;\n"
                     "avatar) cat > \"$dir/avatar\" ;;\n"
                     "esac\n");
        helper.close();
        QVERIFY(helper.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

        const QString socket = QStringLiteral("albatross-greetd-test");
        QLocalServer::removeServer(socket);
        QStringList started;
        QString path;
        QSemaphore ready;
        std::unique_ptr<QThread> greetd(QThread::create([&] {
            QLocalServer server;
            server.listen(socket);
            path = server.fullServerName();
            ready.release();
            // One connection for each logging in: a wrong password, then a right one.
            for (int session = 0; session < 2; ++session) {
                if (!server.waitForNewConnection(20000))
                    return;
                QLocalSocket *client = server.nextPendingConnection();
                const auto read = [client](qint64 bytes) {
                    while (client->bytesAvailable() < bytes) {
                        if (!client->waitForReadyRead(5000))
                            return QByteArray();
                    }
                    return client->read(bytes);
                };
                const auto reply = [client](const QJsonObject &message) {
                    const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
                    const quint32 length = json.size();
                    client->write(reinterpret_cast<const char *>(&length), sizeof length);
                    client->write(json);
                    client->waitForBytesWritten(5000);
                };
                QString user;
                for (;;) {
                    const QByteArray header = read(4);
                    if (header.size() != 4)
                        break;
                    quint32 length;
                    memcpy(&length, header.constData(), sizeof length);
                    const QJsonObject asked = QJsonDocument::fromJson(read(length)).object();
                    const QString type = asked["type"].toString();
                    if (type == "create_session") {
                        user = asked["username"].toString();
                        reply({{"type", "auth_message"}, {"auth_message_type", "secret"},
                               {"auth_message", "Password:"}});
                    } else if (type == "post_auth_message_response") {
                        if (asked["response"].toString() == "secret")
                            reply({{"type", "success"}});
                        else
                            reply({{"type", "error"}, {"error_type", "auth_error"}});
                    } else {
                        if (type == "start_session")
                            started << user;
                        reply({{"type", "success"}});
                    }
                }
                delete client;
            }
        }));
        greetd->start();
        ready.acquire();

        qputenv("ALBATROSS_SYSTEM", "1");
        qputenv("ALBATROSS_HELPER", helper.fileName().toLocal8Bit());
        qputenv("GREETD_SOCK", path.toLocal8Bit());
        const QByteArray user = qgetenv("USER");
        qputenv("USER", "_greetd");

        QCOMPARE(Profiles::userFor(QStringLiteral(" Åsa  Öst ")), "asa-ost");
        QCOMPARE(Profiles::userFor(QStringLiteral("123")), "user123");
        // A name the system already has is not taken.
        QCOMPARE(Profiles::userFor(QStringLiteral("root")), "root2");

        // The login screen: the first profile is made and logged in to.
        QObject::disconnect(&m_engine, &QQmlEngine::exit, nullptr, nullptr);
        QSignalSpy exits(&m_engine, &QQmlEngine::exit);
        QQmlComponent component(&m_engine, "Albatross", "Login");
        std::unique_ptr<QObject> login(component.create());
        QVERIFY2(login, qPrintable(component.errorString()));
        QQuickWindow *main = m_window;
        m_window = qobject_cast<QQuickWindow *>(login.get());
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        QTRY_COMPARE(focused(), "newName");
        type("Ada");
        press(Qt::Key_Down);
        type("secret");
        press(Qt::Key_Down);
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(exits.size(), 1);
        // The system's session takes over; Albatross is not started again here.
        QCOMPARE(exits.first().first().toInt(), 0);
        login.reset();
        m_window = main;
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));

        Profiles profiles;
        QCOMPARE(profiles.list().size(), 1);
        QCOMPARE(profiles.list().first().toMap().value("id").toString(), "ada");
        QCOMPARE(profiles.currentId(), QString()); // The login screen is nobody.
        QVERIFY(!profiles.logIn("ada", "wrong"));
        QCOMPARE(profiles.problem(), "Wrong password.");
        // The login screen lists what the helper says about the pictures.
        QVERIFY(profiles.list().first().toMap().value("avatar").toMap().isEmpty());

        QVERIFY(!profiles.create("ada", "hidden", "secret").isEmpty());
        QVERIFY(!profiles.create("Ben, the second", "hidden", "secret").isEmpty());
        QCOMPARE(profiles.create("Ben", "hidden", "wrong"),
                 "That is not the password of the owner.");
        QCOMPARE(profiles.create("Ben", "hidden", "secret"), QString());
        QCOMPARE(profiles.list().size(), 2);

        // In a session, the one who runs it is logged in.
        qputenv("USER", "ada");
        QCOMPARE(profiles.currentName(), "Ada");
        QVERIFY(profiles.owner());
        QCOMPARE(profiles.changePassword("wrong", "changed"), "The present password is wrong.");
        QCOMPARE(profiles.changePassword("secret", "changed"), QString());
        // The picture goes to the helper as lines, and a file as it is.
        QCOMPARE(profiles.setAvatar("star", "#d9473f"), QString());
        const auto slurp = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        QCOMPARE(slurp(base + "/avatar"), QByteArray("icon\nstar\n#d9473f\n"));
        QImage tiny(10, 10, QImage::Format_RGB32);
        tiny.fill(Qt::blue);
        QVERIFY(tiny.save(base + "/tiny.png"));
        QCOMPARE(profiles.setAvatarPicture(base + "/tiny.png"), QString());
        const QByteArray sent = slurp(base + "/avatar");
        QVERIFY(sent.startsWith("image\n\x89PNG"));

        greetd->wait();
        QCOMPARE(started, QStringList{"ada"});
        qunsetenv("ALBATROSS_SYSTEM");
        qunsetenv("ALBATROSS_HELPER");
        qunsetenv("GREETD_SOCK");
        qputenv("USER", user);
    }

    // What Albatross knows about new versions is a signed file. The script that
    // reads it is run as it is, with keys and a "GitHub" made here.
    void onlyASignedVersionIsAccepted()
    {
        const QString base = m_outside + "/update-test";
        QVERIFY(QDir().mkpath(base + "/released"));
        const auto run = [](const QString &program, const QStringList &arguments,
                            const QString &input = {}) {
            QProcess process;
            process.setStandardInputFile(input.isEmpty() ? QProcess::nullDevice() : input);
            process.start(program, arguments);
            process.waitForFinished(30000);
            return QPair<int, QString>(process.exitCode(),
                                       QString::fromUtf8(process.readAllStandardOutput()));
        };
        const auto write = [](const QString &path, const QByteArray &contents) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
        };
        for (const char *key : {"ours", "theirs"}) {
            QCOMPARE(run("ssh-keygen", {"-q", "-t", "ed25519", "-N", "", "-f", base + "/" + key})
                             .first, 0);
        }
        QFile ours(base + "/ours.pub");
        QVERIFY(ours.open(QIODevice::ReadOnly));
        QVERIFY(write(base + "/signers",
                      "albatross namespaces=\"albatross-release\" " + ours.readAll()));

        const QString latest = base + "/released/latest";
        const auto sign = [&](const char *key) {
            QFile::remove(latest + ".sig");
            return run("ssh-keygen", {"-q", "-Y", "sign", "-f", base + "/" + key, "-n",
                                      "albatross-release", latest}).first == 0;
        };
        qputenv("ALBATROSS_SIGNERS", (base + "/signers").toLocal8Bit());
        qputenv("ALBATROSS_MANIFEST_ADDRESS", ("file://" + base + "/released").toLocal8Bit());
        qputenv("ALBATROSS_INSTALLED", "0.2");
        const auto check = [&] {
            return run("/bin/sh", {ALBATROSS_SOURCE "/distro/package/update", "check"});
        };

        // Nothing released yet.
        QCOMPARE(check(), qMakePair(0, QString("current 0.2\n")));

        QVERIFY(write(latest, "albatross 1\nversion 0.10\nnote A clock\nfile 00 x.deb\n"));
        QVERIFY(sign("ours"));
        QCOMPARE(check(), qMakePair(0, QString("current 0.2\navailable 0.10\nnote A clock\n")));
        // The same, or older, is not offered.
        qputenv("ALBATROSS_INSTALLED", "0.10");
        QCOMPARE(check(), qMakePair(0, QString("current 0.10\n")));
        qputenv("ALBATROSS_INSTALLED", "0.2");

        // Changed after it was signed, or signed by somebody else.
        const QString refused = "The signature does not match. Nothing was installed.\n";
        QVERIFY(write(latest, "albatross 1\nversion 9.9\n"));
        QCOMPARE(check(), qMakePair(1, refused));
        QVERIFY(sign("theirs"));
        QCOMPARE(check(), qMakePair(1, refused));

        // Installing is not for just anybody.
        QCOMPARE(run("/bin/sh", {ALBATROSS_SOURCE "/distro/package/update", "install"}),
                 qMakePair(1, QString("This has to be run as administrator.\n")));

        // Debian's updates, from a program in apt-get's place that tells what it is
        // asked. Among them a newer Firefox and a new Linux.
        QVERIFY(write(latest, "albatross 1\nversion 0.2\n"));
        QVERIFY(sign("ours"));
        QVERIFY(write(base + "/apt-get",
                      "#!/bin/sh\n"
                      "echo \"$*\" >> \"$(dirname \"$0\")/apt-asked\"\n"
                      "case \"$*\" in\n"
                      "*--simulate*) [ -f \"$(dirname \"$0\")/apt-done\" ] && exit 0\n"
                      "  echo 'Inst firefox-esr [128.5.0esr-1~deb13u1] (128.6.0esr-1~deb13u1 "
                      "Debian-Security:13/stable-security [amd64])'\n"
                      "  echo 'Inst linux-image-6.12.9-amd64 (6.12.9-1 Debian:13.3/stable [amd64])'\n"
                      "  echo 'Conf firefox-esr (128.6.0esr-1~deb13u1 Debian-Security:13/stable-security [amd64])'\n"
                      "  echo 'Inst libssl3t64 [3.5.1-1] (3.5.4-1~deb13u1 Debian-Security:13/stable-security [amd64])' ;;\n"
                      "*install*) echo 'pmstatus:firefox-esr:50.0:Unpacking' >&3; "
                      "touch \"$(dirname \"$0\")/apt-done\" ;;\n"
                      "esac\n"));
        QVERIFY(QFile::setPermissions(base + "/apt-get", QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_APT_GET", (base + "/apt-get").toLocal8Bit());
        qputenv("ALBATROSS_LISTS_STAMP", (base + "/lists-updated").toLocal8Bit());
        const auto asked = [&base] {
            QFile file(base + "/apt-asked");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        QCOMPARE(check(), qMakePair(0, QString("current 0.2\ndebian 3\nfirefox 128.6.0\nlinux 6.12.9\nothers 1\n")));
        QCOMPARE(asked().count("update"), 1);
        // Checking fetches the lists every time; starting Firefox once an hour.
        const auto firefox = [&](const char *command) {
            return run("/bin/sh", {ALBATROSS_SOURCE "/distro/package/update", command});
        };
        QCOMPARE(firefox("firefox-check"), qMakePair(0, QString("firefox 128.6.0\n")));
        QCOMPARE(firefox("firefox-check"), qMakePair(0, QString("firefox 128.6.0\n")));
        QCOMPARE(asked().count("update"), 1);
        QCOMPARE(firefox("firefox"),
                 qMakePair(0, QString("begun\npart 0 100 firefox\npmstatus:firefox-esr:50.0:Unpacking\n"
                                      "installed firefox 128.6.0\n")));
        QVERIFY(asked().contains("install --yes --only-upgrade --no-install-recommends "
                                 "--option Dpkg::Options::=--force-confold firefox-esr"));
        // Now there is nothing newer.
        QCOMPARE(firefox("firefox-check"), qMakePair(0, QString()));
        QCOMPARE(firefox("firefox"), qMakePair(1, QString("begun\nFirefox is up to date.\n")));
        QCOMPARE(check(), qMakePair(0, QString("current 0.2\n")));

        // What is installed by itself: only an owner chooses, with words on standard input.
        const QString automatic = base + "/automatic";
        qputenv("ALBATROSS_AUTOMATIC", automatic.toLocal8Bit());
        qputenv("ALBATROSS_AUTOMATIC_DONE", (base + "/automatic-done").toLocal8Bit());
        const auto choose = [&](const QByteArray &words) {
            write(base + "/choice", words + "\n");
            return run("/bin/sh", {ALBATROSS_SOURCE "/distro/package/update", "automatic-set"},
                       base + "/choice");
        };
        qputenv("ALBATROSS_OWNER", "0");
        QCOMPARE(choose("firefox"),
                 qMakePair(1, QString("Only an owner of the computer can change that.\n")));
        QVERIFY(!QFile::exists(automatic));
        qputenv("ALBATROSS_OWNER", "1");
        QCOMPARE(choose("system ;rm"), qMakePair(1, QString("Use: system, firefox or nothing.\n")));
        QCOMPARE(choose("firefox"), qMakePair(0, QString()));
        QFile chosen(automatic);
        QVERIFY(chosen.open(QIODevice::ReadOnly));
        QCOMPARE(chosen.readAll(), QByteArray("firefox\n"));
        chosen.close();
        // Once a day: with nothing newer, nothing is installed or written down.
        QCOMPARE(run("/bin/sh", {ALBATROSS_SOURCE "/distro/package/update", "automatic"}),
                 qMakePair(0, QString()));
        QVERIFY(!QFile::exists(base + "/automatic-done"));
        QCOMPARE(choose(""), qMakePair(0, QString()));
        QVERIFY(chosen.open(QIODevice::ReadOnly));
        QCOMPARE(chosen.readAll(), QByteArray("\n"));
        qunsetenv("ALBATROSS_OWNER");
        qunsetenv("ALBATROSS_AUTOMATIC");
        qunsetenv("ALBATROSS_AUTOMATIC_DONE");
        qunsetenv("ALBATROSS_APT_GET");
        qunsetenv("ALBATROSS_LISTS_STAMP");

        // Without keys nothing is accepted.
        QVERIFY(write(base + "/signers", "# No keys yet.\n"));
        QCOMPARE(check(), qMakePair(1, QString("Updates are not set up in this version.\n")));
        qunsetenv("ALBATROSS_SIGNERS");
        qunsetenv("ALBATROSS_MANIFEST_ADDRESS");
        qunsetenv("ALBATROSS_INSTALLED");
    }

    void updatesAreLookedForWhenAskedAndInstalledWithAPassword()
    {
        const QString base = m_outside + "/updater-test";
        QVERIFY(QDir().mkpath(base));
        QFile script(base + "/update");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "echo \"$1\" >> \"$(dirname \"$0\")/asked\"\n"
                     "case $1 in\n"
                     "check) echo 'current 0.2'; echo 'available 0.3'; echo 'note A clock' ;;\n"
                     "install) read -r password\n"
                     "    [ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n"
                     "    echo begun; echo 'progress 50'\n"
                     "    i=0; while [ ! -f \"$(dirname \"$0\")/go\" ] && [ $i -lt 400 ]; "
                     "do sleep 0.05; i=$((i + 1)); done\n"
                     "    echo 'installed 0.3' ;;\n"
                     "esac\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_UPDATER", script.fileName().toLocal8Bit());

        QTest::mouseMove(m_window, QPoint(m_window->width() - 5, 5));
        goTo("app-Web");
        clickItem("app-Settings");
        QCOMPARE(opened(), "Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-About");
        QTRY_VERIFY(visible("checkUpdates"));
        settle(300);
        screenshot("update-check");
        // Nothing has been looked for by itself.
        QVERIFY(!QFile::exists(base + "/asked"));
        press(Qt::Key_Right);
        QCOMPARE(focused(), "checkUpdates");
        press(Qt::Key_Return);
        // What was found is listed, with a name and a description.
        QTRY_COMPARE(text("updateStatus"), "This can be updated:");
        QVERIFY(visible("updateTable") && visible("updateRow-albatross"));
        QVERIFY(!find("updateRow-debian"));
        // Nothing is told of an older version than the one that runs.
        QVERIFY(!visible("updateDetails"));
        // Install is what comes next, and is brought into view. The password is not
        // asked for on the page.
        QTRY_COMPARE(focused(), "installUpdate");
        QTRY_VERIFY(qobject_cast<QQuickItem *>(find("installUpdate"))->mapToScene(QPointF(0, 0)).y()
                    + 40 < m_window->height());
        QVERIFY(!visible("updatePassword"));
        screenshot("update-found");

        // A window asks for it, and says what is installed.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("updateSheet"));
        QCOMPARE(focused(), "updatePassword");
        QCOMPARE(text("installing-albatross"), "•  Albatross 0.3");
        settle(300);
        screenshot("update-password");
        // Esc gives up, and the keyboard is back at Install.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("updateSheet"));
        QCOMPARE(focused(), "installUpdate");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "updatePassword");
        type("wrong");
        press(Qt::Key_Return);
        // A wrong password is told in the window, which stays.
        QTRY_COMPARE(text("updateSheetProblem"), "Wrong password.");
        QVERIFY(visible("updateSheet"));
        QTRY_COMPARE(focused(), "updatePassword");
        QVERIFY(find("updatePassword")->property("text").toString().isEmpty());
        type("secret");
        press(Qt::Key_Return);
        // Once it has begun the window goes, and About shows how far it has come.
        QTRY_VERIFY(!visible("updateSheet"));
        // A bar fills as far as it has come.
        QTRY_COMPARE(text("updatePercent"), "20%");
        QCOMPARE(text("updateStatus"),
                 "Getting version 0.3. Do not turn off the computer.");
        screenshot("update-installing");
        {
            QFile go(base + "/go");
            QVERIFY(go.open(QIODevice::WriteOnly));
        }
        QTRY_VERIFY(visible("restartAlbatross"));
        QTRY_COMPARE(text("noticeCardText"),
                     "Albatross 0.3 is installed. Log in again to use it.");
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "dismiss"));
        QCOMPARE(text("updateStatus"), "Albatross 0.3 is installed. Log in again to use it.");
        screenshot("update-installed");
        closeWithEscape();
        QCOMPARE(opened(), "");
        qunsetenv("ALBATROSS_UPDATER");
    }

    // The apps from Flathub are updated from the same button, as the profile and
    // without a password, and what no app needs any more goes after.
    void appsFromFlathubAreUpdatedWithTheRest()
    {
        const QString base = m_outside + "/flathub-updates";
        QVERIFY(QDir().mkpath(base));
        const auto write = [](const QString &path, const QByteArray &body) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(body);
            file.close();
            QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        };
        write(base + "/update", "#!/bin/sh\n"
                                "echo \"$1\" >> \"$(dirname \"$0\")/asked\"\n"
                                "[ \"$1\" = check ] && echo 'current 0.3'\n"
                                "exit 0\n");
        write(base + "/flatpak", "#!/bin/sh\n"
                                 "here=$(dirname \"$0\")\n"
                                 "echo \"$*\" >> \"$here/flatpak-asked\"\n"
                                 "case $1 in\n"
                                 "remote-ls) [ -f \"$here/updated\" ] && exit 0\n"
                                 "    printf 'app/org.videolan.VLC/x86_64/stable\\tVLC\\n'\n"
                                 "    printf 'app/org.kde.krita/x86_64/stable\\tKrita\\n'\n"
                                 "    printf 'runtime/org.freedesktop.Platform/x86_64/24.08\\tFreedesktop Platform\\n' ;;\n"
                                 "update) touch \"$here/updated\" ;;\n"
                                 "esac\n"
                                 "exit 0\n");
        qputenv("ALBATROSS_UPDATER", (base + "/update").toLocal8Bit());
        qputenv("ALBATROSS_FLATPAK", (base + "/flatpak").toLocal8Bit());
        const auto asked = [&base](const char *name) {
            QFile file(base + "/" + name);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        QObject *updater = singleton("Updater");

        // Without an app from Flathub, Flathub is not asked.
        QVERIFY(QMetaObject::invokeMethod(updater, "check"));
        QTRY_COMPARE(updater->property("state").toString(), "current");
        QVERIFY(asked("flatpak-asked").isEmpty());

        const QString apps = QDir::homePath() + "/.local/share/flatpak/app";
        QVERIFY(QDir().mkpath(apps + "/org.videolan.VLC"));
        clickItem("app-Settings");
        QCOMPARE(opened(), "Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-About");
        QTRY_VERIFY(visible("checkUpdates"));
        press(Qt::Key_Right);
        QCOMPARE(focused(), "checkUpdates");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("updateStatus"), "These can be updated:");
        QVERIFY(asked("flatpak-asked").contains("remote-ls --user --updates --columns=ref,name"));
        // Each app by its name; where it comes from is not what matters.
        QVERIFY(visible("updateRow-app-VLC") && visible("updateRow-app-Krita"));
        QVERIFY(!find("updateRow-flathub") && !find("updateRow-debian"));
        QCOMPARE(updater->property("flathub").toInt(), 3);
        QCOMPARE(updater->property("flathubApps").toStringList(), QStringList({"VLC", "Krita"}));
        QVERIFY(!updater->property("needsPassword").toBool());
        settle(200);
        screenshot("update-flathub");
        // What is installed by itself is chosen in a window of its own, from Settings
        // by Automatic updates; Esc goes back to Settings.
        QVERIFY(text("automaticStatus").endsWith(" of 3 automatic"));
        clickInView("automaticSettings");
        QTRY_VERIFY(visible("automaticSheet"));
        QVERIFY(visible("automaticSystem") && visible("automaticFirefox") && visible("automaticApps"));
        QVERIFY(!visible("automaticBlock"));
        settle(300);
        screenshot("update-automatically");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("automaticSheet"));
        QCOMPARE(focused(), "automaticSettings");
        QCOMPARE(opened(), "Settings");
        QVERIFY(QMetaObject::invokeMethod(find("installUpdate"), "forceActiveFocus"));

        // Install asks for no password: the apps are the profile's own.
        QTRY_COMPARE(focused(), "installUpdate");
        press(Qt::Key_Return);
        QTRY_COMPARE(updater->property("state").toString(), "installed");
        QVERIFY(!visible("updateSheet"));
        QVERIFY(!asked("asked").contains("install"));
        const QString flatpakAsked = asked("flatpak-asked");
        QVERIFY(flatpakAsked.contains("update --user --noninteractive"));
        QVERIFY(flatpakAsked.indexOf("uninstall --user --unused --noninteractive")
                > flatpakAsked.indexOf("update --user"));
        QTRY_COMPARE(text("noticeCardText"), "VLC and Krita are updated.");
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "dismiss"));
        QCOMPARE(text("updateStatus"), "VLC and Krita are updated.");

        // Then there is nothing newer.
        QVERIFY(QMetaObject::invokeMethod(updater, "check"));
        QTRY_COMPARE(text("updateStatus"), "You have the latest version.");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // By themselves, quietly: a notice names the apps.
        QVERIFY(QFile::remove(base + "/updated"));
        QFile::remove(base + "/flatpak-asked");
        QSignalSpy updated(updater, SIGNAL(appsUpdated(QStringList)));
        QVERIFY(QMetaObject::invokeMethod(updater, "updateApps"));
        QTRY_COMPARE(updated.size(), 1);
        QCOMPARE(updated.first().first().toStringList(), QStringList({"VLC", "Krita"}));
        QVERIFY(asked("flatpak-asked").contains("update --user --noninteractive"));
        QCOMPARE(updater->property("state").toString(), "current");
        QTRY_COMPARE(text("noticeCardTitle"), "Apps updated");
        QCOMPARE(text("noticeCardText"), "VLC and Krita.");
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "dismiss"));
        // Nothing new: nothing is said.
        QVERIFY(QMetaObject::invokeMethod(updater, "updateApps"));
        QTRY_COMPARE(updated.size(), 2);
        QVERIFY(updated.last().first().toStringList().isEmpty());
        QVERIFY(QDir(QDir::homePath() + "/.local/share/flatpak").removeRecursively());
        qunsetenv("ALBATROSS_FLATPAK");
        qunsetenv("ALBATROSS_UPDATER");
    }

    // When Firefox starts, Debian is asked for a newer one. Pressing the notice asks
    // whether to update; then Firefox closes, its icon goes round, and it opens again.
    void aNewFirefoxIsOfferedWhenItStarts()
    {
        // A minute after Firefox starts, which the tests do not wait for.
        QCOMPARE(m_window->property("firefoxWait").toInt(), 60000);
        m_window->setProperty("firefoxWait", 0);
        const auto waitAgain = qScopeGuard([this] { m_window->setProperty("firefoxWait", 60000); });
        const QString base = m_outside + "/firefox-test";
        QVERIFY(QDir().mkpath(base));
        QFile script(base + "/update");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "here=$(dirname \"$0\")\n"
                     "echo \"$1\" >> \"$here/asked\"\n"
                     "case $1 in\n"
                     "check) echo 'current 0.3'\n"
                     "    [ -f \"$here/updated\" ] || { echo 'debian 2'; echo 'firefox 128.6.0'; } ;;\n"
                     "firefox-check) [ -f \"$here/updated\" ] || echo 'firefox 128.6.0' ;;\n"
                     "automatic-set) cat > \"$here/automatic\" ;;\n"
                     "firefox) echo begun; echo 'part 0 100 firefox'; echo 'pmstatus:firefox-esr:40:x'\n"
                     "    i=0; while [ ! -f \"$here/go\" ] && [ $i -lt 400 ]; "
                     "do sleep 0.05; i=$((i + 1)); done\n"
                     "    touch \"$here/updated\"; echo 'installed firefox 128.6.0' ;;\n"
                     "esac\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_UPDATER", script.fileName().toLocal8Bit());
        const auto asked = [&base] {
            QFile file(base + "/asked");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        QObject *updater = singleton("Updater");

        // Check for updates tells of Debian's updates and the new Firefox.
        clickItem("app-Settings");
        QCOMPARE(opened(), "Settings");
        clickItem("topic-About");
        QVERIFY(find("automaticFirefox")->property("checked").toBool());
        // The last test left it installed, which hides the button.
        QVERIFY(QMetaObject::invokeMethod(updater, "check"));
        QTRY_COMPARE(text("updateStatus"), "These can be updated:");
        QVERIFY(visible("updateRow-firefox") && visible("updateRow-debian"));
        QVERIFY(!find("updateRow-albatross") && !find("updateRow-linux"));
        QVERIFY(visible("installUpdate"));
        screenshot("update-debian");
        closeWithEscape();
        QCOMPARE(opened(), "");

        m_urls.clear();
        goTo("app-Web");
        press(Qt::Key_Return);
        QCOMPARE(m_urls, QStringList{"https://duckduckgo.com/"});
        QTRY_COMPARE(updater->property("firefoxState").toString(), "found");
        QTRY_COMPARE(text("noticeCardText"), "A new version is ready. Press here to update.");
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "open"));
        QTRY_VERIFY(visible("firefoxSheet"));
        QCOMPARE(focused(), "firefoxUpdate");
        settle(300);
        screenshot("firefox-sheet");
        // Not now: nothing is done, and the next start tells again without asking.
        press(Qt::Key_Left);
        press(Qt::Key_Return);
        QVERIFY(!visible("firefoxSheet"));
        QCOMPARE(asked().count("firefox-check"), 1);
        closeWithEscape();
        QCOMPARE(opened(), "");
        goTo("app-Web");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("noticeCardText"), "A new version is ready. Press here to update.");
        QCOMPARE(asked().count("firefox-check"), 1);

        // Update: home, with the icon going round, and Firefox again when ready.
        QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "open"));
        QTRY_VERIFY(visible("firefoxSheet"));
        m_urls.clear();
        press(Qt::Key_Return);
        QCOMPARE(opened(), "");
        QTRY_COMPARE(updater->property("firefoxState").toString(), "installing");
        QTRY_VERIFY(find("progress-Web"));
        QTRY_COMPARE(updater->property("percent").toInt(), 70);
        screenshot("firefox-updating");
        QVERIFY(m_urls.isEmpty());
        {
            QFile go(base + "/go");
            QVERIFY(go.open(QIODevice::WriteOnly));
        }
        QTRY_COMPARE(m_urls, QStringList{"https://duckduckgo.com/"});
        QCOMPARE(opened(), "Web");
        QTRY_COMPARE(text("noticeCardText"), "Firefox is updated.");
        // It is not looked for again as it opens.
        QCOMPARE(asked().count("firefox-check"), 1);
        closeWithEscape();
        dismissNotices();

        // The next start asks again, and finds nothing newer.
        goTo("app-Web");
        press(Qt::Key_Return);
        QTRY_COMPARE(asked().count("firefox-check"), 2);
        QTRY_COMPARE(updater->property("firefoxState").toString(), "");
        closeWithEscape();

        // Not updated by itself (an owner's choice under Settings, About), nothing
        // is asked when it starts.
        QFile chosen(base + "/automatic");
        QVERIFY(chosen.open(QIODevice::WriteOnly));
        chosen.write("system\n");
        chosen.close();
        qputenv("ALBATROSS_AUTOMATIC", chosen.fileName().toLocal8Bit());
        QVERIFY(QMetaObject::invokeMethod(updater, "readAutomatic"));
        QVERIFY(!updater->property("automatic").toMap().value("firefox").toBool());
        goTo("app-Web");
        press(Qt::Key_Return);
        QTest::qWait(300);
        QCOMPARE(asked().count("firefox-check"), 2);
        closeWithEscape();

        // In Settings, About: two of the three are installed by themselves. The switch
        // turns them all off, and all on again.
        QObject *prefs = singleton("Prefs");
        QVERIFY(prefs->property("appsUpdate").toBool());
        clickItem("app-Settings");
        clickItem("topic-About");
        QTRY_COMPARE(text("automaticStatus"), "2 of 3 automatic");
        clickInView("automaticUpdates");
        QTRY_COMPARE(text("automaticStatus"), "0 of 3 automatic");
        QVERIFY(!prefs->property("appsUpdate").toBool());
        QVERIFY(!updater->property("automatic").toMap().value("system").toBool());
        QVERIFY(QMetaObject::invokeMethod(find("automaticUpdates"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QTRY_COMPARE(text("automaticStatus"), "3 of 3 automatic");
        QVERIFY(prefs->property("appsUpdate").toBool());
        QVERIFY(updater->property("automatic").toMap().value("firefox").toBool());
        closeWithEscape();
        qunsetenv("ALBATROSS_AUTOMATIC");
        QVERIFY(QMetaObject::invokeMethod(updater, "readAutomatic"));
        // Nothing is left to install, as for the tests after this.
        QVERIFY(QMetaObject::invokeMethod(updater, "check"));
        QTRY_COMPARE(updater->property("state").toString(), "current");
        qunsetenv("ALBATROSS_UPDATER");
    }

    void theLoginScreenCreatesAndOpensProfiles()
    {
        const QString base = m_outside + "/login-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        // Asking to be started again would end the tests.
        QObject::disconnect(&m_engine, &QQmlEngine::exit, nullptr, nullptr);
        QSignalSpy restarts(&m_engine, &QQmlEngine::exit);

        QQmlComponent component(&m_engine, "Albatross", "Login");
        std::unique_ptr<QObject> login(component.create());
        QVERIFY2(login, qPrintable(component.errorString()));
        QQuickWindow *main = m_window;
        m_window = qobject_cast<QQuickWindow *>(login.get());
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));

        // The first time there is nobody, so a profile is made.
        QTRY_COMPARE(focused(), "newName");
        type("Ada");
        press(Qt::Key_Down);
        type("secret");
        press(Qt::Key_Down);
        type("secrte");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("loginProblem"));
        QVERIFY(restarts.isEmpty());
        screenshot("profile-create");
        clearText("repeatedPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(restarts.size(), 1);
        QCOMPARE(restarts.first().first().toInt(), Profiles::restart);
        QVERIFY(!qEnvironmentVariableIsEmpty("ALBATROSS_PROFILE"));
        Profiles().logOut();
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        login.reset();

        // Later the profiles are shown, and one needs its password.
        login.reset(component.create());
        QVERIFY(login);
        m_window = qobject_cast<QQuickWindow *>(login.get());
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        QTRY_VERIFY(find("profile-Ada"));
        // Drawn without a graphics card, as here and in a virtual machine, the
        // film cannot be shown, and must not leave the screen white meanwhile.
        QVERIFY(!login->property("filming").toBool());
        // Where there is one, it has the mark faintly in its upper left corner.
        auto *filmMark = qobject_cast<QQuickItem *>(find("filmMark"));
        QVERIFY(filmMark);
        QVERIFY(filmMark->property("source").toUrl().toString().endsWith("watermark.svg"));
        QVERIFY(filmMark->x() < 60 && filmMark->y() < 60);
        // Others are added in Settings, so there is no button for it here.
        QVERIFY(!find("addProfile"));
        QCOMPARE(find("profileList")->property("activeFocus").toBool(), true);
        settle(300);
        screenshot("profile-choose");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginPassword"); // Under the profile.
        settle(200);
        screenshot("profile-password");

        // Accessibility in the lower right corner, before anybody has logged in.
        QVERIFY(visible("loginAccessibility"));
        QVERIFY(centreOf("loginAccessibility").x() > m_window->width() - 100);
        QVERIFY(centreOf("loginAccessibility").y() > m_window->height() - 100);
        // Reached with the keys, past the last profile, and it has its choices.
        for (int i = 0; i < 5 && focused() != "loginAccessibility"; ++i)
            press(Qt::Key_Down);
        QCOMPARE(focused(), "loginAccessibility");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("accessibilitySheet"));
        QCOMPARE(focused(), "toggle-highContrast");
        settle(300);
        screenshot("login-accessibility");
        press(Qt::Key_Return);
        QVERIFY(singleton("Prefs")->property("highContrast").toBool());
        press(Qt::Key_Return);
        QVERIFY(!singleton("Prefs")->property("highContrast").toBool());
        press(Qt::Key_Down);
        QCOMPARE(focused(), "toggle-reduceTransparency");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("accessibilitySheet"));
        QCOMPARE(focused(), "loginAccessibility");
        press(Qt::Key_Left);
        QVERIFY(focused() != "loginAccessibility");
        press(Qt::Key_Escape);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginPassword");
        // A keyboard on the screen, from a button in the lower left corner.
        QVERIFY(visible("loginKeyboardButton"));
        QVERIFY(centreOf("loginKeyboardButton").x() < 100);
        QVERIFY(centreOf("loginKeyboardButton").y() > m_window->height() - 100);
        QVERIFY(!visible("loginKeyboard"));
        clickItem("loginKeyboardButton");
        QVERIFY(visible("loginKeyboard"));
        QCOMPARE(focused(), "loginPassword"); // The writing stays where it was.
        QTest::qWait(300);
        clickItem("key-a");
        clickItem("key-b");
        clickItem("key-back");
        QCOMPARE(text("loginPassword"), "a");
        screenshot("profile-keyboard");
        clickItem("key-back");
        clickItem("loginKeyboardButton");
        QVERIFY(!visible("loginKeyboard"));
        // A press beside it puts it away.
        clickItem("loginKeyboardButton");
        QVERIFY(visible("loginKeyboard"));
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, QPoint(40, 40));
        QTest::qWait(100);
        QVERIFY(!visible("loginKeyboard"));
        QCOMPARE(focused(), "loginPassword");

        // With the arrows: left of the password is the button.
        press(Qt::Key_Left);
        QCOMPARE(focused(), "loginKeyboardButton");
        press(Qt::Key_Return);
        QVERIFY(visible("loginKeyboard"));
        press(Qt::Key_Return); // The first letter.
        QCOMPARE(text("loginPassword"), "q");
        press(Qt::Key_Escape); // Closes the keyboard only.
        QVERIFY(!visible("loginKeyboard"));
        QCOMPARE(focused(), "loginPassword");

        press(Qt::Key_Escape); // Back to the profiles.
        QTRY_VERIFY(find("profileList")->property("activeFocus").toBool());
        QVERIFY(!visible("loginKeyboardButton"));
        QTRY_VERIFY(!visible("loginPassword")); // It goes softly.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginPassword");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("loginProblem"), "Wrong password.");
        QCOMPARE(restarts.size(), 1);
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(restarts.size(), 2);

        Profiles().logOut();
        login.reset();
        m_window = main;
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // The code from the phone: turned on and off in Settings, and asked for at
    // sign-in.
    void aCodeFromThePhoneIsAskedForAtSignIn()
    {
        // The numbers of the standard's own examples (RFC 6238).
        const auto key = totp::fromBase32("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ");
        QCOMPARE(QByteArray(reinterpret_cast<const char *>(key.data()), int(key.size())),
                 QByteArray("12345678901234567890"));
        QCOMPARE(totp::toBase32(key), std::string("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ"));
        QCOMPARE(totp::codeAt(key, 59 / 30), std::string("287082"));
        QCOMPARE(totp::codeAt(key, 1111111109 / 30), std::string("081804"));
        QCOMPARE(totp::codeAt(key, 2000000000 / 30), std::string("279037"));
        // A moment early or late is right too, but not more.
        QVERIFY(totp::matches("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ", "287 082", 59 + 30));
        QVERIFY(!totp::matches("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ", "287082", 59 + 60));
        QVERIFY(qr::make(std::string(135, 'x')).empty());

        const QString base = m_outside + "/code-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        const QString id = profiles.list().first().toMap().value("id").toString();
        QVERIFY(profiles.logIn(id, "secret"));
        const auto codeFor = [](const QString &secret) {
            return QString::fromStdString(totp::codeAt(
                    totp::fromBase32(secret.toStdString()),
                    QDateTime::currentSecsSinceEpoch() / totp::stepSeconds));
        };
        // A code that is certainly not right now.
        const auto wrongFor = [&](const QString &secret) {
            const QString right = codeFor(secret);
            return QString((right.at(0) == u'0' ? QStringLiteral("5") : QStringLiteral("0"))
                           + right.mid(1, 4)
                           + (right.at(5) == u'0' ? QStringLiteral("5") : QStringLiteral("0")));
        };

        clickApp("app-Settings");
        // Settings opens on About, which comes before Profile.
        QTRY_VERIFY(find("topic-Profile") && visible("computerBlock"));
        clickItem("topic-Profile");
        QTRY_VERIFY(visible("changePicture"));
        press(Qt::Key_Right);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "phoneCode");
        QCOMPARE(find("phoneCode")->property("text").toString(), "Set up");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "codePassword");
        screenshot("code-password");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("codePasswordProblem"), "Wrong password.");
        clearText("codePassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "codeFirst");
        const QString secret = text("codeKey").remove(u' ');
        QCOMPARE(secret.size(), 32);
        QVERIFY(find("codePicture")->property("width").toReal() > 150);
        // The squares are drawn: well over a hundred runs of dark ones.
        QVERIFY(find("codePicture")->property("runs").value<QJSValue>().property("length").toInt()
                > 100);
        screenshot("code-scan");
        // Nothing is turned on before the phone shows that it has the key.
        type(qPrintable(wrongFor(secret)));
        press(Qt::Key_Return);
        QTRY_VERIFY(text("codeScanProblem").startsWith("That code is not right."));
        QVERIFY(!profiles.list().first().toMap().value("code").toBool());
        type(qPrintable(codeFor(secret)));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "codeWritten");
        QVERIFY(profiles.list().first().toMap().value("code").toBool());
        const QStringList reserve = text("reserveCodes").remove(u' ').split(u'\n');
        QCOMPARE(reserve.size(), totp::reserveCodes);
        screenshot("code-reserve");
        // Esc does not lose them.
        press(Qt::Key_Escape);
        QVERIFY(visible("codeWritten"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "phoneCode");
        QCOMPARE(find("phoneCode")->property("text").toString(), "Remove");
        screenshot("code-on");

        // Taking it away asks for a code too.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "codeOffPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "codeOffCode");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("codeOffProblem"), "Enter the code from your phone.");
        type(qPrintable(wrongFor(secret)));
        press(Qt::Key_Return);
        QTRY_COMPARE(text("codeOffProblem"), "That code is not right.");
        screenshot("code-off");
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "phoneCode");
        closeWithEscape();
        profiles.logOut();
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        qputenv("HOME", home);

        // Signing in takes both. A reserve code works once.
        QVERIFY(!profiles.logIn(id, "secret"));
        QCOMPARE(profiles.problem(), "Enter the code from your phone.");
        QVERIFY(!profiles.logIn(id, "secret", wrongFor(secret)));
        QCOMPARE(profiles.problem(), "That code is not right.");
        QVERIFY(!profiles.logIn(id, "wrong", codeFor(secret)));
        const auto leave = [&] {
            profiles.logOut();
            qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
            qputenv("HOME", home);
        };
        QVERIFY(profiles.logIn(id, "secret", reserve.at(0)));
        leave();
        QVERIFY(!profiles.logIn(id, "secret", reserve.at(0)));

        // The login screen asks for the code under the password.
        QObject::disconnect(&m_engine, &QQmlEngine::exit, nullptr, nullptr);
        QSignalSpy restarts(&m_engine, &QQmlEngine::exit);
        QQmlComponent component(&m_engine, "Albatross", "Login");
        std::unique_ptr<QObject> login(component.create());
        QVERIFY2(login, qPrintable(component.errorString()));
        QQuickWindow *main = m_window;
        m_window = qobject_cast<QQuickWindow *>(login.get());
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        QTRY_VERIFY(find("profile-Ada"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginPassword");
        // One step at a time: no code field until the password is right.
        QVERIFY(!visible("loginCode"));
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("loginProblem"), "Wrong password.");
        QVERIFY(!visible("loginCode"));
        QVERIFY(!visible("passwordRight"));
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginCode");
        QVERIFY(visible("passwordRight"));
        QVERIFY(!visible("logIn"));
        QVERIFY(visible("logInCode"));
        QVERIFY(restarts.isEmpty());
        settle(300);
        screenshot("code-login-second-step");
        // Esc goes back to the profiles, and the password is asked for anew.
        press(Qt::Key_Escape);
        QVERIFY(!visible("passwordRight"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginPassword");
        type("secret");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "loginCode");
        type(qPrintable(wrongFor(secret)));
        press(Qt::Key_Return);
        QTRY_COMPARE(text("loginProblem"), "That code is not right.");
        QCOMPARE(focused(), "loginCode");
        QVERIFY(visible("passwordRight"));
        settle(300);
        screenshot("code-login");
        type(qPrintable(codeFor(secret)));
        clickItem("logInCode");
        QTRY_COMPARE(restarts.size(), 1);
        login.reset();
        m_window = main;
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));

        // With the password and a reserve code it is taken away.
        QVERIFY(!profiles.turnCodeOff("wrong", reserve.at(1)).isEmpty());
        QCOMPARE(profiles.turnCodeOff("secret", reserve.at(1)), QString());
        leave();
        QVERIFY(profiles.logIn(id, "secret"));
        leave();
        qunsetenv("ALBATROSS_BASE_HOME");
    }

    // Installed, PAM asks for the code after the password, through greetd.
    void greetdIsGivenTheCodeWhenAskedForIt()
    {
        const QString socket = QStringLiteral("albatross-greetd-code-test");
        QLocalServer::removeServer(socket);
        QStringList answers;
        QString path;
        QSemaphore ready;
        std::unique_ptr<QThread> greetd(QThread::create([&] {
            QLocalServer server;
            server.listen(socket);
            path = server.fullServerName();
            ready.release();
            // A right code, a wrong one, none, a wrong password, and the two
            // steps one at a time; then PAM after too many codes.
            for (int session = 0; session < 7; ++session) {
                if (!server.waitForNewConnection(20000))
                    return;
                QLocalSocket *client = server.nextPendingConnection();
                const auto read = [client](qint64 bytes) {
                    while (client->bytesAvailable() < bytes) {
                        if (!client->waitForReadyRead(5000))
                            return QByteArray();
                    }
                    return client->read(bytes);
                };
                const auto reply = [client](const QJsonObject &message) {
                    const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
                    const quint32 length = json.size();
                    client->write(reinterpret_cast<const char *>(&length), sizeof length);
                    client->write(json);
                    client->waitForBytesWritten(5000);
                };
                const auto ask = [&](const char *prompt) {
                    reply({{"type", "auth_message"}, {"auth_message_type", "secret"},
                           {"auth_message", prompt}});
                };
                const QJsonObject refused{{"type", "error"}, {"error_type", "auth_error"}};
                int asked = 0;
                for (;;) {
                    const QByteArray header = read(4);
                    if (header.size() != 4)
                        break;
                    quint32 length;
                    memcpy(&length, header.constData(), sizeof length);
                    const QJsonObject message = QJsonDocument::fromJson(read(length)).object();
                    const QString type = message["type"].toString();
                    const QString response = message["response"].toString();
                    if (type == "create_session") {
                        ask("Password:");
                    } else if (type == "post_auth_message_response") {
                        answers << response;
                        // In the last session no code is asked for at all.
                        if (++asked == 1 && response == "secret" && session < 6)
                            ask("Verification code: ");
                        else if (asked == 2 && response == "123456")
                            reply({{"type", "success"}});
                        else
                            reply(refused);
                    } else {
                        reply({{"type", "success"}});
                    }
                }
                delete client;
            }
        }));
        greetd->start();
        ready.acquire();

        // Typed as the app shows it, with a space: PAM is given only the digits.
        QCOMPARE(greetd::startSession(path, "ada", "secret", " 123 456 ", {"true"}), QString());
        QCOMPARE(greetd::startSession(path, "ada", "secret", "000000", {"true"}),
                 "That code is not right.");
        QCOMPARE(greetd::startSession(path, "ada", "secret", "", {"true"}),
                 "Enter the code from your phone.");
        QCOMPARE(greetd::startSession(path, "ada", "wrong", "123456", {"true"}), "Wrong password.");
        greetd::Session steps;
        QCOMPARE(steps.start(path, "ada", "secret", {"true"}), QString());
        QVERIFY(steps.asksCode());
        QCOMPARE(steps.giveCode("123456", {"true"}), QString());
        QVERIFY(!steps.asksCode());

        // As the login screen does it.
        qputenv("ALBATROSS_SYSTEM", "1");
        qputenv("GREETD_SOCK", path.toLocal8Bit());
        {
            Profiles profiles;
            QVERIFY(profiles.checkPassword("ada", "secret"));
            QVERIFY(profiles.codeAsked());
            QVERIFY(!profiles.logIn("ada", "secret", "000000"));
            QCOMPARE(profiles.problem(), "That code is not right.");
            // The password was right a moment ago, so it is not what is wrong.
            QVERIFY(!profiles.logIn("ada", "secret", "123456"));
            QCOMPARE(profiles.problem(), "Too many tries. Wait half a minute and try again.");
        }
        qunsetenv("ALBATROSS_SYSTEM");
        qunsetenv("GREETD_SOCK");
        greetd->wait();
        QCOMPARE(answers, (QStringList{"secret", "123456", "secret", "000000", "secret", "wrong",
                                       "secret", "123456", "secret", "000000", "secret"}));
    }

    // A profile has a picture that the login screen shows: from the choice, or from a file.
    void aProfileHasAPicture()
    {
        const QString base = m_outside + "/avatar-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        QCOMPARE(profiles.create("Ben", "hidden", "secret"), QString());
        const QString ada = profiles.list().at(0).toMap().value("id").toString();
        QVERIFY(profiles.list().at(0).toMap().value("avatar").toMap().isEmpty());
        // Nobody is logged in, so there is nobody to give a picture.
        QVERIFY(!profiles.setAvatar("star", "#d9473f").isEmpty());

        QVERIFY(profiles.logIn(ada, "secret"));
        QVERIFY(!profiles.setAvatar("../etc", "#d9473f").isEmpty());
        QVERIFY(!profiles.setAvatar("star", "red").isEmpty());
        QCOMPARE(profiles.setAvatar("star", "#d9473f"), QString());
        QVariantMap avatar = profiles.currentAvatar();
        QCOMPARE(avatar.value("kind").toString(), "icon");
        QCOMPARE(avatar.value("glyph").toString(), "star");
        QVERIFY(profiles.list().at(1).toMap().value("avatar").toMap().isEmpty());

        // A picture of any shape becomes a small round one.
        QImage wide(300, 200, QImage::Format_RGB32);
        wide.fill(Qt::red);
        QVERIFY(wide.save(base + "/wide.png"));
        QVERIFY(!profiles.setAvatarPicture(base + "/missing.png").isEmpty());
        QVERIFY(!profiles.setAvatarPicture(base + "/profiles.json").isEmpty()); // Not a picture.
        QCOMPARE(profiles.setAvatarPicture(base + "/wide.png"), QString());
        avatar = profiles.currentAvatar();
        QCOMPARE(avatar.value("kind").toString(), "image");
        QVERIFY(avatar.value("image").toString().startsWith("file://"));
        const QImage kept(base + "/.config/albatross/avatars/" + ada + ".png");
        QCOMPARE(kept.size(), QSize(160, 160));
        QCOMPARE(kept.pixelColor(0, 0).alpha(), 0);          // The corners are clear.
        QCOMPARE(kept.pixelColor(80, 80).red(), 255);        // The middle is the picture.

        // Back to the first letter.
        QCOMPARE(profiles.removeAvatar(), QString());
        QVERIFY(profiles.currentAvatar().isEmpty());
        QVERIFY(!QFileInfo::exists(base + "/.config/albatross/avatars/" + ada + ".png"));
        profiles.logOut();
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // There can be five profiles, and no more.
    void thereCanBeFiveProfiles()
    {
        const QString base = m_outside + "/five-profiles-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(Profiles::most(), 5);
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        for (const char *name : {"Ben", "Cy", "Di", "Ed"})
            QCOMPARE(profiles.create(name, "hidden", "secret"), QString());
        QCOMPARE(profiles.list().size(), 5);
        const QString refused = profiles.create("Fay", "hidden", "secret");
        QVERIFY2(refused.contains("5 profiles"), qPrintable(refused));
        QCOMPARE(profiles.list().size(), 5);
        profiles.logOut();
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // A new password has to pass Debian's rules, which pwscore checks; Albatross has none of its
    // own beyond the shortest length where there is no pwscore. A bar under the field shows it.
    void newPasswordsFollowDebiansRules()
    {
        const QString base = m_outside + "/password-rules-test";
        QVERIFY(QDir().mkpath(base));
        // As Debian's: a score on its own line, or the broken rule and a bad end.
        QFile pwscore(base + "/pwscore");
        QVERIFY(pwscore.open(QIODevice::WriteOnly));
        pwscore.write("#!/bin/sh\n"
                      "read -r password\n"
                      "if [ ${#password} -lt 8 ]; then\n"
                      "    echo 'Password quality check failed:' >&2\n"
                      "    echo ' The password is shorter than 8 characters' >&2; exit 1; fi\n"
                      "case $password in *albatross*) echo 30 ;; *) echo 80 ;; esac\n");
        pwscore.close();
        QVERIFY(pwscore.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        qputenv("ALBATROSS_PWSCORE", pwscore.fileName().toLocal8Bit());

        Profiles profiles;
        QCOMPARE(profiles.check("secret"), "The password is shorter than 8 characters.");
        QCOMPARE(profiles.create("Ada", "secret"), "The password is shorter than 8 characters.");
        QCOMPARE(profiles.create("Ada", "albatross1"), QString());
        QCOMPARE(profiles.list().first().toMap().value("quality").toString(), "fair");
        const QString ada = profiles.list().first().toMap().value("id").toString();
        QVERIFY(profiles.logIn(ada, "albatross1"));
        QCOMPARE(profiles.changePassword("albatross1", "short"),
                 "The password is shorter than 8 characters.");
        QCOMPARE(profiles.changePassword("albatross1", "a long river"), QString());
        QCOMPARE(profiles.list().first().toMap().value("quality").toString(), "strong");
        QCOMPARE(profiles.create("Ben", "albatross2", "a long river"), QString());
        const QString ben = profiles.list().last().toMap().value("id").toString();
        QCOMPARE(profiles.resetPassword(ben, "tin", "a long river"),
                 "The password needs at least 4 characters.");
        QCOMPARE(profiles.resetPassword(ben, "pebbles", "a long river"),
                 "The password is shorter than 8 characters.");
        QCOMPARE(profiles.resetPassword(ben, "stones and moss", "a long river"), QString());
        QCOMPARE(profiles.list().last().toMap().value("quality").toString(), "strong");

        // The bar, as it is typed.
        QQmlComponent component(&m_engine);
        component.setData("import Albatross\nPasswordMeter { width: 400; profiles: Profiles {} }",
                          QUrl());
        std::unique_ptr<QObject> meter(component.create());
        QVERIFY2(meter, qPrintable(component.errorString()));
        QObject *word = meter->findChild<QObject *>("passwordMeterWord");
        QObject *problem = meter->findChild<QObject *>("passwordMeterProblem");
        QVERIFY(word && problem);
        meter->setProperty("password", "abc");
        QTRY_COMPARE(meter->property("quality").toString(), "weak");
        QCOMPARE(word->property("text").toString(), "Too weak");
        QCOMPARE(problem->property("text").toString(), "The password needs at least 4 characters.");
        meter->setProperty("password", "abcdefg");
        QTRY_COMPARE(problem->property("text").toString(),
                     "The password is shorter than 8 characters.");
        meter->setProperty("password", "albatross!");
        QTRY_COMPARE(meter->property("quality").toString(), "fair");
        QCOMPARE(word->property("text").toString(), "Fair");
        QVERIFY(!problem->property("visible").toBool());
        meter->setProperty("password", "a long river");
        QTRY_COMPARE(word->property("text").toString(), "Strong");
        meter->setProperty("password", "");
        QCOMPARE(meter->property("quality").toString(), QString());
        meter.reset();

        // Without pwscore only the length counts, and the bar shows nothing.
        qunsetenv("ALBATROSS_PWSCORE");
        QCOMPARE(profiles.check("abcdefg"), QString());
        QCOMPARE(profiles.check("abc"), "The password needs at least 4 characters.");
        profiles.logOut();
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // The owner adds profiles in Settings, with their own password, up to five.
    void theOwnerAddsProfilesInSettings()
    {
        const QString base = m_outside + "/settings-add-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        QVERIFY(profiles.logIn(profiles.list().first().toMap().value("id").toString(), "secret"));

        clickApp("app-Settings");
        // Settings opens on About, which comes before Profile.
        QTRY_VERIFY(find("topic-Profile") && visible("computerBlock"));
        clickItem("topic-Profile");
        QTRY_VERIFY(visible("changePicture"));
        // The others are under Profiles.
        QVERIFY(!visible("profileBlock"));
        QCOMPARE(find("ownBlock")->property("title").toString(), "Signed in as Ada");
        QCOMPARE(text("fact-name"), "Ada");
        QCOMPARE(text("fact-role"), "Owner");

        const auto encryptionOf = [&profiles](const QString &name) {
            const QVariantList all = profiles.list();
            for (const QVariant &profile : all) {
                if (profile.toMap().value("name").toString() == name)
                    return profile.toMap().value("encryption").toString();
            }
            return QString();
        };

        // From the picture down past the password, the code from the phone and
        // encrypting, which are under Security improvements while they are off, to
        // the button. The fields are in a window that it opens.
        QVERIFY(!visible("newName"));
        QVERIFY(visible("securityHeading"));
        QCOMPARE(text("fact-encryption"), "Off");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "changePicture");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "changePassword");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "phoneCode");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "encryptOwn");

        // Profiles: the others, where one's own is not, and the button that adds.
        clickItem("topic-Profiles");
        QTRY_VERIFY(visible("profileBlock"));
        QCOMPARE(find("profileBlock")->property("title").toString(), "Profiles");
        QCOMPARE(text("profileCount"), "1 of 5 profiles.");
        QVERIFY(!find("profileEntry-Ada"));
        press(Qt::Key_Right);
        QTRY_COMPARE(focused(), "addProfile");
        press(Qt::Key_Return);

        // First the name and what the profile may do, as four boxes. Kiosk is not
        // there yet and cannot be chosen.
        QTRY_COMPARE(focused(), "newName");
        type("Ben");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "role-owner");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "role-restricted");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "role-kiosk");
        press(Qt::Key_Return);
        QCOMPARE(focused(), "role-kiosk");
        QCOMPARE(find("addProfileSheet")->property("role").toString(), QString());
        press(Qt::Key_Up);
        QCOMPARE(focused(), "role-user");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "nextProfile");
        settle(300);
        screenshot("profile-add");
        // Then its password, and encryption, which is ticked from the start.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "newPassword");
        type("hidden");
        press(Qt::Key_Down);
        type("other");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "encryptNew");
        QVERIFY(find("encryptNew")->property("checked").toBool());
        screenshot("profile-add-password");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "toOwner");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("addProfileProblem"), "The two passwords are not the same.");
        clearText("repeatedPassword");
        QVERIFY(QMetaObject::invokeMethod(find("repeatedPassword"), "forceActiveFocus"));
        type("hidden");
        press(Qt::Key_Return);
        // Last, the owner's password.
        QTRY_COMPARE(focused(), "ownerPassword");
        QCOMPARE(text("addProfileSummary"),
                 "Ben is added as a User. The profile is encrypted the first time Ben signs in.");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("addProfileProblem"), "That is not the password of Ada.");
        QCOMPARE(profiles.list().size(), 1);
        QTRY_COMPARE(focused(), "ownerPassword");
        type("secret");
        screenshot("profile-add-owner");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("addProfileResult"), "Ben is added.");
        QTRY_COMPARE(text("profileCount"), "2 of 5 profiles.");
        QVERIFY(find("profileEntry-Ben"));
        QCOMPARE(roleOf(profiles, "Ben"), "user");
        QCOMPARE(encryptionOf("Ben"), "pending");
        QTRY_COMPARE(text("encryption-Ben"), "Encrypted at the next sign-in");
        QVERIFY(!visible("addProfileProblem"));

        QVERIFY(!visible("newName"));
        QTRY_COMPARE(focused(), "addProfile");

        // The rest are made elsewhere, and the form says no when there is no room.
        for (const char *name : {"Cy", "Di", "Ed"})
            QCOMPARE(profiles.create(name, "hidden", "secret"), QString());
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "newName");
        type("Fay");
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "nextProfile");
        press(Qt::Key_Return);
        QTRY_VERIFY(text("addProfileProblem").contains("5 profiles"));
        QCOMPARE(profiles.list().size(), 5);
        press(Qt::Key_Escape);

        // Another profile is pressed to choose what it may do, and the password is
        // asked for after Save.
        clickItem("profileEntry-Ben");
        QTRY_VERIFY(visible("profileSheet"));
        QTRY_COMPARE(focused(), "role-user");
        QVERIFY(!visible("approvePassword"));
        press(Qt::Key_Left);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "role-restricted");
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "encryptProfile");
        QVERIFY(find("encryptProfile")->property("checked").toBool());
        settle(300);
        screenshot("profile-role");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "saveRole");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"), "Ben becomes a Restricted user.");
        type("wrong");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("profileProblem"), "Wrong password.");
        QCOMPARE(roleOf(profiles, "Ben"), "user");
        QTRY_COMPARE(focused(), "approvePassword");
        type("secret");
        screenshot("profile-role-password");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("profileSheet"));
        QCOMPARE(roleOf(profiles, "Ben"), "restricted");
        QTRY_COMPARE(focused(), "profileEntry-Ben");

        // Not encrypted after all, before it was done.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "role-restricted");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "encryptProfile");
        press(Qt::Key_Return);
        QVERIFY(!find("encryptProfile")->property("checked").toBool());
        clickItem("saveRole");
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"), "Ben's profile is not encrypted after all.");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("profileSheet"));
        QCOMPARE(encryptionOf("Ben"), QString());
        QTRY_COMPARE(text("encryption-Ben"), "Not encrypted");

        // An owner gives another profile a new password: the new one twice, then
        // the owner's own.
        clickItem("profileEntry-Ben");
        QTRY_VERIFY(visible("profileSheet"));
        clickItem("resetProfilePassword");
        QTRY_COMPARE(focused(), "resetPassword");
        QVERIFY(!visible("resetWarning"));
        type("fresh");
        press(Qt::Key_Down);
        type("fresh");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"), "Ben gets a new password. Apps ask Ben to sign in again.");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("profileSheet"));

        // One's own profile: Set up opens a window where the box is ticked by
        // choice, and only then Turn on can be pressed, which asks for one's own
        // password. It is done at the next sign-in, and then cannot be undone.
        clickItem("topic-Profile");
        QTRY_VERIFY(visible("encryptOwn"));
        QCOMPARE(find("phoneCode")->property("text").toString(), "Set up");
        clickItem("encryptOwn");
        QTRY_COMPARE(focused(), "encryptProfile");
        QVERIFY(!find("encryptProfile")->property("checked").toBool());
        QCOMPARE(find("saveRole")->property("text").toString(), "Turn on");
        QVERIFY(!find("saveRole")->property("enabled").toBool());
        QVERIFY(!visible("role-owner") && !visible("removeProfile"));
        press(Qt::Key_Return);
        QVERIFY(find("encryptProfile")->property("checked").toBool());
        QVERIFY(find("saveRole")->property("enabled").toBool());
        press(Qt::Key_Down);
        QCOMPARE(focused(), "saveRole");
        screenshot("profile-encrypt-own");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"), "Your profile is encrypted the next time you sign in.");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("profileSheet"));
        QCOMPARE(encryptionOf("Ada"), "pending");
        // It moves up among the rest, without a button, and the keyboard goes to
        // the password.
        QTRY_COMPARE(text("fact-encryption"), "On at the next sign-in");
        QVERIFY(!visible("encryptOwn"));
        QTRY_COMPARE(focused(), "changePassword");
        QVERIFY(find("factRow-encryption")->property("y").toReal()
                < find("securityHeading")->property("y").toReal());
        const QString ada = idOf(profiles, "Ada");
        profiles.logOut();
        QVERIFY(profiles.logIn(ada, "secret"));
        QCOMPARE(encryptionOf("Ada"), "on");
        QCOMPARE(profiles.setEncryption(ada, false, "secret"), "Encryption cannot be turned off.");

        // Ben signs in with the new password. Once encrypted, a new password from an
        // owner cannot open the files: they go, and the profile starts over.
        const QString benId = idOf(profiles, "Ben");
        QCOMPARE(profiles.setEncryption(benId, true, "secret"), QString());
        profiles.logOut();
        QVERIFY(profiles.logIn(benId, "fresh"));
        QCOMPARE(encryptionOf("Ben"), "on");
        QVERIFY(QDir().mkpath(Profiles::homeOf(benId) + "/Albatross"));
        profiles.logOut();
        QVERIFY(profiles.logIn(ada, "secret"));
        // Settings again, to read the profiles anew.
        closeWithEscape();
        clickApp("app-Settings");
        QTRY_VERIFY(find("topic-Profiles"));
        clickItem("topic-Profiles");
        QTRY_COMPARE(text("encryption-Ben"), "Encrypted");
        // Further down than the screen reaches: the keyboard brings it into view.
        QVERIFY(QMetaObject::invokeMethod(find("profileEntry-Ben"), "forceActiveFocus"));
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("profileSheet"));
        clickItem("resetProfilePassword");
        QTRY_COMPARE(focused(), "resetPassword");
        QVERIFY(visible("resetWarning"));
        type("again");
        press(Qt::Key_Down);
        type("again");
        settle(300);
        screenshot("profile-reset");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"),
                 "Ben gets a new password. Ben's files are removed, and the profile starts over empty.");
        type("secret");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("profileSheet"));
        QCOMPARE(encryptionOf("Ben"), "pending");
        QVERIFY(!QDir(Profiles::homeOf(benId) + "/Albatross").exists());

        // Removing asks once more, then for the password, and takes the folder of
        // the profile too.
        const QString ben = idOf(profiles, "Ben");
        const QString benHome = Profiles::homeOf(ben);
        QVERIFY(QDir().mkpath(benHome + "/Albatross"));
        clickItem("profileEntry-Ben");
        QTRY_VERIFY(visible("profileSheet"));
        clickItem("removeProfile");
        QTRY_COMPARE(focused(), "keepProfile");
        QVERIFY(visible("removeWarning"));
        screenshot("profile-remove");
        clickItem("removeForGood");
        QTRY_COMPARE(focused(), "approvePassword");
        QCOMPARE(text("profileSummary"), "Ben is removed, with all of its files.");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("profileProblem"), "Wrong password."); // None was typed.
        QCOMPARE(profiles.list().size(), 5);
        type("secret");
        clickItem("confirmProfile");
        QTRY_VERIFY(!visible("profileSheet"));
        QCOMPARE(profiles.list().size(), 4);
        QVERIFY(!QDir(benHome).exists());
        QTRY_VERIFY(!find("profileEntry-Ben"));
        QTRY_COMPARE(focused(), "addProfile");

        closeWithEscape();
        profiles.logOut();
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    void settingsHaveAPageForTheProfile()
    {
        const QString base = m_outside + "/settings-profile-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        QVERIFY(profiles.logIn(profiles.list().first().toMap().value("id").toString(), "secret"));

        clickApp("app-Settings");
        // Settings opens on About, which comes before Profile.
        QTRY_VERIFY(find("topic-Profile") && visible("computerBlock"));
        clickItem("topic-Profile");
        QTRY_VERIFY(visible("changePicture"));
        // Logging out is done with the power button, not here.
        QVERIFY(!find("logOut"));
        QVERIFY(visible("ownBlock") && !visible("profileBlock"));
        // At the side, the profile is by its name, and the others under Profiles.
        QCOMPARE(text("topicName-Profile"), "Ada");
        QCOMPARE(text("topicName-Profiles"), "Profiles");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "changePicture");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "changePassword");
        // The fields are in a window of their own.
        QVERIFY(!visible("presentPassword"));
        screenshot("profile-settings");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "presentPassword");
        screenshot("profile-password");
        type("wrong");
        press(Qt::Key_Down);
        type("changed");
        press(Qt::Key_Down);
        type("changed");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("passwordProblem"), "The present password is wrong.");
        QVERIFY(!visible("passwordResult"));
        // Esc gives up, and the keyboard is back at the button.
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "changePassword");
        QVERIFY(!visible("presentPassword"));
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "presentPassword");
        QVERIFY(find("presentPassword")->property("text").toString().isEmpty());
        type("secret");
        press(Qt::Key_Down);
        type("changed");
        press(Qt::Key_Down);
        type("changed");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("passwordResult"), "The password is changed.");
        QTRY_COMPARE(focused(), "changePassword");

        // A picture and a colour, shown on the login screen.
        QVERIFY(profiles.list().first().toMap().value("avatar").toMap().isEmpty());
        press(Qt::Key_Up);
        QCOMPARE(focused(), "changePicture");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("avatarChooser"));
        clickItem("tint-5");
        clickItem("glyph-heart");
        screenshot("profile-picture");
        clickItem("saveAvatar");
        QTRY_VERIFY(!visible("avatarChooser"));
        QTRY_COMPARE(focused(), "changePicture");
        const QVariantMap chosen = profiles.list().first().toMap().value("avatar").toMap();
        QCOMPARE(chosen.value("kind").toString(), "icon");
        QCOMPARE(chosen.value("glyph").toString(), "heart");
        QCOMPARE(chosen.value("tint").toString(), "#397b70");
        QCOMPARE(find("profilePicture")->property("kind").toString(), "icon");
        // The same picture stands for Profile among the topics.
        QCOMPARE(find("topicPicture")->property("kind").toString(), "icon");
        screenshot("profile-blocks");

        closeWithEscape();
        profiles.logOut();
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // Security Control, last in Settings and only for an owner, shows how safe the profiles and
    // the computer are, and leads to what can be made safer. The firewall is run from there.
    void theSecurityControlIsForOwners()
    {
        const QString base = m_outside + "/security-center-test";
        QVERIFY(QDir().mkpath(base));
        QFile pwscore(base + "/pwscore");
        QVERIFY(pwscore.open(QIODevice::WriteOnly));
        pwscore.write("#!/bin/sh\nread -r password\n"
                      "case $password in *river*) echo 80 ;; *) echo 20 ;; esac\n");
        pwscore.close();
        QVERIFY(pwscore.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        qputenv("ALBATROSS_PWSCORE", pwscore.fileName().toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "a long river"), QString());
        QCOMPARE(profiles.create("Ben", "hidden", "a long river", "user", true), QString());
        const QVariantList list = profiles.list();
        QVERIFY(profiles.logIn(list.first().toMap().value("id").toString(), "a long river"));

        clickApp("app-Settings");
        QTRY_VERIFY(find("topic-Security Control"));
        // The last topic, below the edge of a small window.
        clickTopic("topic-Security Control");
        QTRY_VERIFY(visible("securitySummary"));
        // A list of what to do: Ada's and Ben's encryption, Ben's password and both codes.
        // The firewall and updates are only for the installed Albatross, and do not count, nor
        // the encryption of the whole disk, which cannot be done yet.
        QCOMPARE(text("actionState-encryption"), "No profile is encrypted, more at the next sign-in");
        QCOMPARE(text("actionState-passwords"), "1 of 2 passwords is strong");
        QCOMPARE(text("actionState-code"), "No profile is protected by one");
        QCOMPARE(text("actionState-firewall"), "Only for the installed Albatross");
        QCOMPARE(text("actionState-updates"), "Only for the installed Albatross");
        QCOMPARE(text("actionState-screen"), "Only for the installed Albatross");
        QCOMPARE(text("securitySummary"), "3 things could be safer.");
        QCOMPARE(text("firewallArrow-in"), "Not known");
        QVERIFY(visible("securityBanner"));
        QCOMPARE(text("securityTitle"), "Security Control");
        screenshot("security-center");

        // The privacy summary gathers what is turned on, in the words of where it was set up.
        // What earlier tests turned on is put aside first, and back afterwards.
        auto *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        QVariantMap before;
        for (const char *key : {"whatsapp", "messenger", "telegram", "discord", "slack", "googlemessages",
                                "element", "onedrive", "googledrive", "dropbox", "protondrive", "flathub",
                                "debian", "xcloud", "webSearch"}) {
            before.insert(key, prefs->property(key));
            prefs->setProperty(key, false);
        }
        before.insert("mailAccounts", prefs->property("mailAccounts"));
        prefs->setProperty("mailAccounts", "[]");
        QTRY_COMPARE(text("privacySummary"), "Albatross collects nothing about you, and nothing you "
                                             "have turned on sends anything about you to a company.");
        QVERIFY(!find("privacyEntry-search"));
        prefs->setProperty("webSearch", true);
        prefs->setProperty("xcloud", true);
        prefs->setProperty("dropbox", true);
        QTRY_COMPARE(text("privacyWho-xcloud"), "Microsoft collects the following:");
        QCOMPARE(text("privacyWho-dropbox"), "Dropbox collects the following:");
        QCOMPARE(text("privacyWho-search"), "DuckDuckGo collects the following:");
        // Down to it, to see it.
        for (QQuickItem *up = qobject_cast<QQuickItem *>(find("privacySummary")); up; up = up->parentItem()) {
            if (up->inherits("QQuickFlickable")) {
                up->setProperty("contentY", up->property("contentHeight").toReal() - up->height());
                break;
            }
        }
        settle(300);
        screenshot("security-control-privacy");
        prefs->setProperty("xcloud", false);
        QTRY_VERIFY(!find("privacyEntry-xcloud"));
        for (auto entry = before.cbegin(); entry != before.cend(); ++entry)
            prefs->setProperty(entry.key().toUtf8(), entry.value());

        // With the keyboard, the first row leads to the profiles.
        press(Qt::Key_Right);
        QCOMPARE(focused(), "action-encryption");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "action-passwords");
        press(Qt::Key_Return);
        QTRY_VERIFY(find("topic-Profiles")->property("current").toBool());
        QTRY_VERIFY(visible("profileBlock"));
        clickTopic("topic-Security Control");

        // The firewall, with its program from the source and stand-ins for nft and systemd.
        const QString wall = base + "/firewall";
        QVERIFY(QDir().mkpath(wall));
        QFile systemctl(wall + "/systemctl");
        QVERIFY(systemctl.open(QIODevice::WriteOnly));
        systemctl.write("#!/bin/sh\nhere=$(dirname \"$0\")\necho \"$*\" >> \"$here/calls\"\n"
                        "case $1 in\nis-active) [ -e \"$here/active\" ] ;;\n"
                        "enable) : > \"$here/active\" ;;\ndisable) rm -f \"$here/active\" ;;\nesac\n");
        systemctl.close();
        QFile nft(wall + "/nft");
        QVERIFY(nft.open(QIODevice::WriteOnly));
        nft.write("#!/bin/sh\ncat > \"$(dirname \"$0\")/applied\"\n");
        nft.close();
        // The password is checked by profiles confirm.
        QFile confirm(wall + "/profiles");
        QVERIFY(confirm.open(QIODevice::WriteOnly));
        confirm.write("#!/bin/sh\nread -r password\n"
                      "[ \"$password\" = \"a long river\" ] || { echo 'Wrong password.'; exit 1; }\n");
        confirm.close();
        for (QFile *program : {&systemctl, &nft, &confirm})
            QVERIFY(program->setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QFile(wall + "/active").open(QIODevice::WriteOnly);
        qputenv("ALBATROSS_PROFILES", confirm.fileName().toLocal8Bit());
        qputenv("ALBATROSS_FIREWALL", ALBATROSS_SOURCE "/distro/package/firewall");
        qputenv("ALBATROSS_FIREWALL_RULES", (wall + "/rules").toLocal8Bit());
        qputenv("ALBATROSS_FIREWALL_BASE", ALBATROSS_SOURCE "/distro/package/firewall.nft");
        qputenv("ALBATROSS_FIREWALL_OFF", (wall + "/off").toLocal8Bit());
        qputenv("ALBATROSS_NFT", nft.fileName().toLocal8Bit());
        qputenv("ALBATROSS_SYSTEMCTL", systemctl.fileName().toLocal8Bit());
        qputenv("ALBATROSS_OWNER", "1");
        const auto rules = [&wall] {
            QFile file(wall + "/rules");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        // What is far down the page is reached with the keyboard, which scrolls to it.
        const auto choose = [this](const char *name) {
            QVERIFY2(find(name), name);
            QMetaObject::invokeMethod(find(name), "forceActiveFocus");
            QTest::qWait(100);
            press(Qt::Key_Return);
        };
        // Each change but turning it on ends with the password, in a window of its own.
        const auto withPassword = [this](const char *password) {
            QTRY_VERIFY(visible("firewallPasswordSheet"));
            QCOMPARE(focused(), "firewallPassword");
            type(password);
            press(Qt::Key_Return);
        };
        clickTopic("topic-About");
        clickTopic("topic-Security Control");
        QTRY_COMPARE(text("firewallArrow-in"), "All stopped");
        QCOMPARE(text("firewallArrow-out"), "All let out");
        // Allow all outgoing traffic is there from the start, so nothing going out is stopped.
        QCOMPARE(text("firewallRule-0"), "Allow all outgoing traffic");
        QCOMPARE(text("firewallRule-port-0"), "All");
        QVERIFY(!visible("firewallStoppedOut"));
        QVERIFY(!visible("firewallLetEverythingOut"));
        QCOMPARE(find("firewallToggle")->property("checked").toBool(), true);
        QVERIFY(visible("firewallNoRules"));
        QCOMPARE(text("actionState-firewall"), "On: what comes in unasked is stopped");
        // Firewall in the overview leads down to the switch beside the firewall's heading.
        choose("action-firewall");
        QTRY_COMPARE(focused(), "firewallToggle");

        // Incoming lets a port in. A known port gets its name and protocol.
        choose("firewallIncoming");
        QTRY_VERIFY(visible("firewallSheet"));
        QCOMPARE(focused(), "firewallPort");
        type("22");
        QCOMPARE(text("firewallName"), "SSH");
        press(Qt::Key_Return);
        QCOMPARE(focused(), "firewallName");
        screenshot("security-control-firewall-add");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("firewallSheet"));
        QCOMPARE(text("firewallChange"), "Incoming: let in SSH, TCP 22, from the home network");
        // A wrong password is told, and nothing is changed.
        withPassword("a short brook");
        QTRY_COMPARE(text("firewallPasswordProblem"), "Wrong password.");
        QVERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(rules(), "");
        screenshot("security-control-firewall-password");
        withPassword("a long river");
        QTRY_VERIFY(!visible("firewallPasswordSheet"));
        QTRY_COMPARE(text("firewallRule-1"), "SSH");
        QCOMPARE(text("firewallRule-way-1"), "Incoming");
        QCOMPARE(text("firewallRule-protocol-1"), "TCP");
        QCOMPARE(text("firewallRule-port-1"), "22");
        QCOMPARE(text("firewallRule-from-1"), "Home network");
        QCOMPARE(rules(), "# allow-only\nout all all any Allow all outgoing traffic\nin tcp 22 local SSH\n");
        QCOMPARE(text("firewallArrow-in"), "Stopped, except 1");
        QCOMPARE(focused(), "firewallIncoming");
        // It is used at once: nft got the rule.
        QFile applied(wall + "/applied");
        QVERIFY(applied.open(QIODevice::ReadOnly));
        QVERIFY(applied.readAll().contains("tcp dport 22 accept"));
        applied.close();

        // Outgoing, under Incoming, lets a port out, to anywhere; the name can be changed.
        press(Qt::Key_Down);
        QCOMPARE(focused(), "firewallOutgoing");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallSheet"));
        QVERIFY(!visible("firewallFrom"));
        type("25");
        QCOMPARE(text("firewallName"), "Email out (SMTP)");
        clickItem("firewallAdd");
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallChange"), "Outgoing: let out Email out (SMTP), TCP 25");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallRule-2"), "Email out (SMTP)");
        QCOMPARE(text("firewallRule-way-2"), "Outgoing");
        QCOMPARE(text("firewallRule-from-2"), "–");
        // Everything is still let out, while that rule is there.
        QCOMPARE(text("firewallArrow-out"), "All let out");
        QCOMPARE(focused(), "firewallOutgoing");

        // A port that cannot be is said at once, and nothing is added.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallSheet"));
        type("70000");
        QCOMPARE(text("firewallName"), "");
        clickItem("firewallAdd");
        QVERIFY(visible("firewallSheet"));
        QVERIFY(visible("firewallSheetProblem"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("firewallSheet"));
        QCOMPARE(rules(), "# allow-only\nout all all any Allow all outgoing traffic\nin tcp 22 local SSH\nout tcp 25 any Email out (SMTP)\n");
        screenshot("security-control-firewall");

        // The table sorts by a column: up, down, then as added.
        const auto order = [this] {
            QStringList names;
            for (QQuickItem *row : findAll("firewallRow-")) {
                if (row->isVisible())
                    names << QString::number(qRound(row->mapToScene({0, 0}).y())) + ":"
                                     + row->objectName().section('-', 1);
            }
            std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
                return a.section(':', 0, 0).toInt() < b.section(':', 0, 0).toInt();
            });
            for (QString &name : names)
                name = name.section(':', 1);
            return names.join(' ');
        };
        QTRY_COMPARE(order(), "0 1 2");
        choose("firewallSort-port");
        QTRY_COMPARE(order(), "0 1 2");
        QVERIFY(text("firewallSort-port").endsWith("▲"));
        press(Qt::Key_Return);
        QTRY_COMPARE(order(), "2 1 0");
        QVERIFY(text("firewallSort-port").endsWith("▼"));
        press(Qt::Key_Return);
        QTRY_COMPARE(order(), "0 1 2");
        choose("firewallSort-way");
        press(Qt::Key_Return);
        QTRY_COMPARE(order(), "0 2 1");
        choose("firewallSort-way");
        press(Qt::Key_Return);
        QTRY_COMPARE(order(), "1 0 2");
        press(Qt::Key_Return);
        press(Qt::Key_Return);
        QTRY_COMPARE(order(), "0 1 2");

        // A chosen row sets its arrow going through the wall, in or out.
        QVERIFY(findAll("firewallRunning-").isEmpty());
        QMetaObject::invokeMethod(find("firewallRow-1"), "forceActiveFocus");
        QTRY_COMPARE(findAll("firewallRunning-in").size(), 3);
        QVERIFY(findAll("firewallRunning-out").isEmpty());
        QVERIFY(!find("firewallGlobe")->property("turning").toBool());
        // Its name where its flow begins.
        QVERIFY(visible("firewallFlowName"));
        QCOMPARE(find("firewallFlowName")->property("out").toBool(), false);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "firewallRow-2");
        QTRY_COMPARE(findAll("firewallRunning-out").size(), 3);
        QVERIFY(findAll("firewallRunning-in").isEmpty());
        QVERIFY(!visible("firewallStoppedOut"));
        QCOMPARE(find("firewallFlowName")->property("out").toBool(), true);
        // The globe turns slowly while a rule going out is chosen.
        QVERIFY(find("firewallGlobe")->property("turning").toBool());
        const qreal turned = find("firewallGlobe")->property("turn").toReal();
        QTRY_VERIFY(find("firewallGlobe")->property("turn").toReal() != turned);
        screenshot("security-control-firewall-chosen");

        // Change opens the rule in its window, to change it with the password.
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallSheet"));
        QCOMPARE(find("firewallSheet")->property("title").toString(), "Change SSH");
        QCOMPARE(text("firewallPort"), "22");
        QCOMPARE(text("firewallName"), "SSH");
        QVERIFY(visible("firewallDirection"));
        QVERIFY(visible("firewallRemove"));
        QCOMPARE(text("firewallAdd"), "Save");
        settle(300);
        screenshot("security-control-firewall-change");
        QMetaObject::invokeMethod(find("firewallSheet"), "close");
        QTRY_VERIFY(!visible("firewallSheet"));
        QTRY_COMPARE(focused(), "firewallRow-1");
        clickItem("firewallRuleChange-1");
        QTRY_VERIFY(visible("firewallSheet"));
        QMetaObject::invokeMethod(find("firewallPort"), "forceActiveFocus");
        press(Qt::Key_Backspace);
        press(Qt::Key_Backspace);
        type("2222");
        QCOMPARE(text("firewallName"), "SSH");
        clickItem("firewallAdd");
        QCOMPARE(text("firewallChange"), "Incoming: let in SSH, TCP 2222, from the home network (was TCP 22)");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallRule-port-1"), "2222");
        QCOMPARE(rules(), "# allow-only\nout all all any Allow all outgoing traffic\nin tcp 2222 local SSH\nout tcp 25 any Email out (SMTP)\n");
        QTRY_COMPARE(focused(), "firewallRow-1");

        // Only an owner: the program says no, and that is shown.
        qputenv("ALBATROSS_OWNER", "0");
        choose("firewallRow-1");
        QTRY_VERIFY(visible("firewallSheet"));
        clickItem("firewallRemove");
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallChange"), "Remove SSH, TCP 2222");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallPasswordProblem"), "Only an owner of the computer can change that.");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallRule-1"), "SSH");
        qputenv("ALBATROSS_OWNER", "1");
        choose("firewallRow-1");
        QTRY_VERIFY(visible("firewallSheet"));
        clickItem("firewallRemove");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallRule-1"), "Email out (SMTP)");
        QVERIFY(!visible("firewallProblem"));
        QCOMPARE(text("firewallArrow-in"), "All stopped");

        // Allow all outgoing traffic is only removed, after it is said what that means, with the
        // web let out in its place unless something else is chosen.
        choose("firewallRow-0");
        QTRY_VERIFY(visible("firewallSheet"));
        QCOMPARE(find("firewallSheet")->property("title").toString(), "Allow all outgoing traffic");
        QCOMPARE(focused(), "firewallCancel");
        QVERIFY(visible("firewallThen"));
        QVERIFY(!visible("firewallAdd"));
        QVERIFY(!visible("firewallPort"));
        settle(300);
        screenshot("security-control-firewall-everything");
        clickItem("firewallRemove");
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallChange"),
                 "Remove Allow all outgoing traffic, and let out the web (TCP 80, TCP and UDP 443)");
        withPassword("a long river");
        QTRY_COMPARE(rules(), "# allow-only\nout tcp 25 any Email out (SMTP)\nout tcp 80 any Web (HTTP)\n"
                              "out both 443 any Web (HTTPS)\n");
        QTRY_COMPARE(text("firewallArrow-out"), "Stopped, except 3");
        QVERIFY(visible("firewallStoppedOut"));
        QCOMPARE(text("actionState-firewall"), "On: only what is let in or out gets through");
        QVERIFY(applied.open(QIODevice::ReadOnly));
        const QString outgoing = QString::fromUtf8(applied.readAll());
        applied.close();
        QVERIFY(outgoing.contains("hook output priority filter; policy drop;"));
        QVERIFY(outgoing.contains("add rule inet albatross output tcp dport 80 accept"));
        QVERIFY(outgoing.contains("add rule inet albatross output meta l4proto { tcp, udp } th dport 443 accept"));
        QVERIFY(outgoing.trimmed().endsWith("add rule inet albatross output reject"));
        screenshot("security-control-firewall-allow-only");
        // Back with one press, and the password.
        choose("firewallLetEverythingOut");
        QTRY_VERIFY(visible("firewallPasswordSheet"));
        QCOMPARE(text("firewallChange"), "Outgoing: allow all outgoing traffic");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallArrow-out"), "All let out");
        QCOMPARE(rules(), "# allow-only\nout all all any Allow all outgoing traffic\nout tcp 25 any Email out (SMTP)\nout tcp 80 any Web (HTTP)\n"
                          "out both 443 any Web (HTTPS)\n");
        QVERIFY(!visible("firewallLetEverythingOut"));
        QVERIFY(applied.open(QIODevice::ReadOnly));
        QVERIFY(!applied.readAll().contains("output"));
        applied.close();

        // Turning it off asks first, and Cancel keeps it.
        choose("firewallToggle");
        QTRY_VERIFY(visible("firewallOffSheet"));
        QCOMPARE(focused(), "keepFirewall");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("firewallOffSheet"));
        QCOMPARE(focused(), "firewallToggle");
        QVERIFY(QFile::exists(wall + "/active"));
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("firewallOffSheet"));
        press(Qt::Key_Right);
        QCOMPARE(focused(), "confirmFirewallOff");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("firewallOffSheet"));
        QCOMPARE(text("firewallChange"), "Turn off the firewall");
        withPassword("a long river");
        QTRY_COMPARE(text("firewallArrow-in"), "All let in");
        QTRY_COMPARE(focused(), "firewallToggle");
        QVERIFY(!QFile::exists(wall + "/active"));
        QVERIFY(QFile::exists(wall + "/off"));
        QCOMPARE(find("firewallToggle")->property("checked").toBool(), false);
        QCOMPARE(text("actionState-firewall"), "Off: everything that comes in is let in");
        // Off, the picture and the rules are greyed out and cannot be chosen.
        QVERIFY(!find("firewallIncoming")->property("enabled").toBool());
        QVERIFY(!find("firewallRow-0")->property("enabled").toBool());
        settle(250);
        screenshot("security-control-firewall-off");
        // On again, without asking or a password.
        press(Qt::Key_Return);
        QTRY_COMPARE(text("firewallArrow-in"), "All stopped");
        QVERIFY(!visible("firewallPasswordSheet"));
        QVERIFY(!QFile::exists(wall + "/off"));
        // Rules from before rules only let through: one going out stopped a port, and is
        // left out, and said, until the rules are changed; everything is let out.
        {
            QFile before(wall + "/rules");
            QVERIFY(before.open(QIODevice::WriteOnly));
            before.write("in tcp 22 local SSH\nout tcp 25 any Mail\n");
        }
        QVERIFY(QMetaObject::invokeMethod(m_engine.singletonInstance<QObject *>("Albatross", "Firewall"),
                                          "refresh"));
        QTRY_VERIFY(visible("firewallDropped"));
        QVERIFY(text("firewallDropped").contains("gone: Mail."));
        QCOMPARE(text("firewallRule-0"), "Allow all outgoing traffic");
        QCOMPARE(text("firewallRule-1"), "SSH");
        QVERIFY(!find("firewallRule-2"));
        QCOMPARE(text("firewallArrow-out"), "All let out");
        for (const char *name : {"ALBATROSS_FIREWALL", "ALBATROSS_FIREWALL_RULES", "ALBATROSS_FIREWALL_BASE",
                                 "ALBATROSS_FIREWALL_OFF", "ALBATROSS_NFT", "ALBATROSS_SYSTEMCTL",
                                 "ALBATROSS_OWNER", "ALBATROSS_PROFILES"})
            qunsetenv(name);

        // Updates leads to About, to update automatically.
        choose("action-updates");
        QTRY_VERIFY(visible("computerBlock"));

        // The screen lock, where the screen can turn off: good after a few minutes, to look at
        // at Never; it leads to the screen's window in Devices.
        auto *prefsForScreen = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        const QVariant sleepBefore = prefsForScreen->property("screenSleep");
        qputenv("ALBATROSS_SWAYIDLE", "/usr/bin/true");
        qputenv("ALBATROSS_WLOPM", "/usr/bin/true");
        prefsForScreen->setProperty("screenSleep", 5);
        clickItem("topic-Security Control");
        QTRY_COMPARE(text("actionState-screen"), "Locks when not used for 5 minutes");
        prefsForScreen->setProperty("screenSleep", 0);
        QTRY_COMPARE(text("actionState-screen"), "Never locks by itself");
        QTRY_COMPARE(text("securitySummary"), "4 things could be safer.");
        choose("action-screen");
        QTRY_VERIFY(visible("deviceSheet"));
        QVERIFY(visible("screenSleepHelp"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("deviceSheet"));
        QCOMPARE(focused(), "device-screen");
        prefsForScreen->setProperty("screenSleep", sleepBefore);
        qunsetenv("ALBATROSS_SWAYIDLE");
        qunsetenv("ALBATROSS_WLOPM");
        closeWithEscape();
        profiles.logOut();

        // Not for a user.
        QVERIFY(profiles.logIn(list.last().toMap().value("id").toString(), "hidden"));
        clickApp("app-Settings");
        QTRY_VERIFY(find("topic-Profile"));
        QVERIFY(!find("topic-Security Control"));
        QVERIFY(!find("topic-Profiles"));
        closeWithEscape();
        profiles.logOut();
        qunsetenv("ALBATROSS_PWSCORE");
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
    }

    // The firewall's program takes only rules that are right, and only from an owner; and a
    // rule in its file that is not right is left out, so that the rest is always loaded.
    void theFirewallTakesOnlyRightRules()
    {
        const QString wall = m_outside + "/firewall-test";
        QVERIFY(QDir().mkpath(wall));
        QFile nft(wall + "/nft");
        QVERIFY(nft.open(QIODevice::WriteOnly));
        nft.write("#!/bin/sh\ncat > \"$(dirname \"$0\")/applied\"\n");
        nft.close();
        QVERIFY(nft.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QFile confirm(wall + "/profiles");
        QVERIFY(confirm.open(QIODevice::WriteOnly));
        confirm.write("#!/bin/sh\nread -r password\n"
                      "[ \"$password\" = secret ] || { echo 'Wrong password.'; exit 1; }\n");
        confirm.close();
        QVERIFY(confirm.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_PROFILES", confirm.fileName().toLocal8Bit());
        qputenv("ALBATROSS_FIREWALL_RULES", (wall + "/rules").toLocal8Bit());
        qputenv("ALBATROSS_FIREWALL_BASE", ALBATROSS_SOURCE "/distro/package/firewall.nft");
        qputenv("ALBATROSS_NFT", nft.fileName().toLocal8Bit());
        // Not running, so nothing is applied when the rules are set.
        qputenv("ALBATROSS_SYSTEMCTL", "false");
        // The password first, then the rules.
        const auto set = [&wall](const QByteArray &rules, const QByteArray &password = "secret") {
            QFile input(wall + "/input");
            input.open(QIODevice::WriteOnly);
            input.write(password + "\n" + rules);
            input.close();
            QProcess process;
            process.setStandardInputFile(input.fileName());
            process.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/firewall", "set"});
            process.waitForFinished(10000);
            return qMakePair(process.exitCode(), QString::fromUtf8(process.readAllStandardOutput()));
        };
        qputenv("ALBATROSS_OWNER", "0");
        QCOMPARE(set("in tcp 22 local SSH\n"),
                 qMakePair(1, QString("Only an owner of the computer can change that.\n")));
        QVERIFY(!QFile::exists(wall + "/rules"));
        qputenv("ALBATROSS_OWNER", "1");
        QCOMPARE(set("in tcp 22 local SSH\n", "guess"), qMakePair(1, QString("Wrong password.\n")));
        QVERIFY(!QFile::exists(wall + "/rules"));
        for (const QByteArray &bad : {QByteArray("in tcp 0 local Zero\n"), QByteArray("in tcp 65536 any Big\n"),
                                      QByteArray("in tcp 022 any Nought\n"), QByteArray("in tcp 30-20 any Back\n"),
                                      QByteArray("in tcp 22;reboot any Semi\n"), QByteArray("in sctp 22 any Odd\n"),
                                      QByteArray("out tcp 25 local Mail\n"), QByteArray("in all all any All\n"),
                                      QByteArray("out all 22 any Half\n"), QByteArray("out tcp all any Half\n"),
                                      QByteArray("out all all local Near\n")})
            QCOMPARE(set(bad), qMakePair(1, QString("That rule cannot be used.\n")));
        QCOMPARE(set("in tcp 22 local\n").first, 1);
        QVERIFY(!QFile::exists(wall + "/rules"));
        QCOMPARE(set("in tcp 22 local SSH\n\nin both 1714-1764 any Phone  link\nout udp 53 any DNS\n"),
                 qMakePair(0, QString()));
        QFile file(wall + "/rules");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("# allow-only\nin tcp 22 local SSH\nin both 1714-1764 any Phone link\n"
                                            "out udp 53 any DNS\n"));
        file.close();

        // Loaded with the rest, in one go; what is not right in the file is left out.
        QVERIFY(file.open(QIODevice::Append));
        file.write("in tcp 99999 any Broken\nnothing\n");
        file.close();
        const auto apply = [&wall] {
            QProcess process;
            process.start("/bin/sh", {ALBATROSS_SOURCE "/distro/package/firewall", "apply"});
            process.waitForFinished(10000);
            QFile applied(wall + "/applied");
            applied.open(QIODevice::ReadOnly);
            return qMakePair(process.exitCode(), QString::fromUtf8(applied.readAll()));
        };
        const auto [code, given] = apply();
        QCOMPARE(code, 0);
        QVERIFY(given.contains("policy drop;"));
        QVERIFY(given.contains("add rule inet albatross input ip saddr { 10.0.0.0/8, 172.16.0.0/12, "
                               "192.168.0.0/16, 169.254.0.0/16 } tcp dport 22 accept"));
        QVERIFY(given.contains("add rule inet albatross input ip6 saddr { fe80::/10, fc00::/7 } tcp dport 22 accept"));
        QVERIFY(given.contains("add rule inet albatross input meta l4proto { tcp, udp } th dport 1714-1764 accept"));
        // Without Allow all outgoing traffic, only what is let out goes, besides what the
        // network needs, and the rest is refused.
        QVERIFY(given.contains("add chain inet albatross output { type filter hook output priority filter; "
                               "policy drop; }"));
        QVERIFY(given.contains("add rule inet albatross output udp dport 53 accept"));
        QVERIFY(given.contains("add rule inet albatross output udp dport 123 accept"));
        QVERIFY(given.trimmed().endsWith("add rule inet albatross output reject"));
        QVERIFY(!given.contains("99999"));
        // Android's address, which this computer gives it.
        QVERIFY(given.contains("add rule inet albatross output oifname \"waydroid0\" udp sport 67 udp dport 68 accept"));
        QCOMPARE(given.count("add rule"), 3 + 9 + 1 + 1);
        // With it, nothing going out is touched.
        QCOMPARE(set("out all all any Allow all outgoing traffic\nin tcp 22 local SSH\nout udp 53 any DNS\n").first, 0);
        QVERIFY(!apply().second.contains("output"));
        // A file from before rules only let through: what went out in it stopped a port, and is
        // left out, and everything is let out.
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("in tcp 22 local SSH\nout tcp 25 any Mail\n");
        file.close();
        const QString before = apply().second;
        QVERIFY(before.contains("tcp dport 22 accept"));
        QVERIFY(!before.contains("output"));
        QVERIFY(!before.contains("dport 25"));
        // Names never go to nft.
        QVERIFY(!given.contains("Phone"));
        for (const char *name : {"ALBATROSS_FIREWALL_RULES", "ALBATROSS_FIREWALL_BASE", "ALBATROSS_NFT",
                                 "ALBATROSS_SYSTEMCTL", "ALBATROSS_OWNER", "ALBATROSS_PROFILES"})
            qunsetenv(name);
    }

    // When earlyoom ends one of this user's programs to free memory, a notice says so;
    // another user's is not told, nor what was ended before Albatross started.
    void aProgramEndedForMemoryIsTold()
    {
        dismissNotices();
        const QString folder = m_outside + "/ended";
        const auto end = [&folder](const QString &file, const QByteArray &line) {
            QFile written(folder + "/" + file);
            QVERIFY(written.open(QIODevice::WriteOnly));
            written.write(line);
        };
        end("2-2", "0 Web Content\n");
        QTest::qWait(500);
        QVERIFY(!visible("noticeCard") || text("noticeCardText") != "A tab was closed to free memory. Reload it to get it back.");
        end("3-3", QByteArray::number(::getuid()) + " Web Content\n");
        QTRY_COMPARE(text("noticeCardText"), "A tab was closed to free memory. Reload it to get it back.");
        dismissNotices();
        end("4-4", QByteArray::number(::getuid()) + " gimp\n");
        QTRY_COMPARE(text("noticeCardTitle"), "gimp");
        QCOMPARE(text("noticeCardText"), "Closed to free memory, which was nearly full.");
        dismissNotices();
    }

    void picturesAndEmojisInChats()
    {
        QObject *state = m_engine.singletonInstance<QObject *>("Albatross", "WhatsApp");
        auto *courier = qobject_cast<Courier *>(state->property("courier").value<QObject *>());
        QVERIFY(courier);
        QSignalSpy commands(courier, &Courier::sending);
        const auto last = [&commands] {
            return commands.isEmpty() ? QVariantMap() : commands.last().first().toMap();
        };
        const auto asked = [&commands](const char *cmd, const char *id) {
            for (const QList<QVariant> &command : std::as_const(commands)) {
                const QVariantMap map = command.first().toMap();
                if (map.value("cmd") == cmd && map.value("id") == id)
                    return true;
            }
            return false;
        };

        // A large picture that is to be sent, and one that has arrived.
        QImage picture(2400, 1200, QImage::Format_ARGB32);
        picture.fill(Qt::transparent);
        {
            QPainter paint(&picture);
            paint.fillRect(600, 300, 1200, 600, QColor("#d9822b"));
        }
        picture.setText("Comment", "a secret note");
        QVERIFY(picture.save(m_root + "/Pictures/holiday.png"));
        QImage arrived(400, 300, QImage::Format_RGB32);
        arrived.fill(QColor("#3a9d5d"));
        QVERIFY(arrived.save(m_outside + "/arrived.jpg"));

        QObject *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        // Whatever the tests before have chosen.
        QVariantMap chosen;
        for (const auto &[name, value] : {std::pair("whatsapp", true), std::pair("whatsappWeb", false)}) {
            chosen.insert(name, prefs->property(name));
            prefs->setProperty(name, value);
        }
        chosen.insert("quietNotices", prefs->property("quietNotices"));
        chatNotices(true);
        courier->pretend(true);
        courier->deliver("{\"event\":\"state\",\"state\":\"connected\"}");
        courier->deliver("{\"event\":\"chats\",\"chats\":[{\"id\":\"anna\",\"name\":\"Anna\","
                         "\"last\":\"[Photo]\",\"time\":1797000000}]}");
        clickApp("app-Squid");
        QTRY_VERIFY(find("tab-whatsapp"));
        QTest::qWait(300);
        clickItem("tab-whatsapp"); // Another chat may have been the last one shown.
        QTRY_VERIFY(find("chat-Anna") && visible("chat-Anna"));
        QTest::qWait(300);
        clickItem("chat-Anna");
        courier->deliver("{\"event\":\"messages\",\"chat\":\"anna\",\"messages\":["
                         "{\"id\":\"g1\",\"text\":\"[GIF]\",\"kind\":\"gif\",\"time\":1797000000},"
                         "{\"id\":\"p1\",\"text\":\"[Photo] Our garden\",\"caption\":\"Our garden\","
                         "\"kind\":\"image\",\"width\":400,\"height\":300,\"time\":1797000100}]}");
        QTRY_VERIFY(find("picture-p1") && visible("picture-p1"));
        // Pictures are fetched as they come into view, GIFs only when opened.
        QTRY_VERIFY(asked("fetch", "p1"));
        QVERIFY(!asked("fetch", "g1"));
        courier->deliver(QJsonDocument(QJsonObject{{"event", "media"}, {"chat", "anna"}, {"id", "p1"},
                                                   {"file", m_outside + "/arrived.jpg"}})
                                 .toJson(QJsonDocument::Compact));
        settle(300);
        screenshot("chat-picture");

        // With the keyboard: up to the picture, and Enter opens it.
        press(Qt::Key_Up);
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("viewedPicture"));
        QCOMPARE(focused(), "viewerClose");
        QVERIFY(!visible("mediaStatus"));
        screenshot("chat-viewer");
        press(Qt::Key_Left);
        press(Qt::Key_Return);
        QTRY_COMPARE(text("viewerDeck"), "Take off deck");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("viewerDeck"), "On Deck");
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("mediaViewer"));
        QCOMPARE(find("messageList")->property("activeFocus").toBool(), true);

        // A GIF is asked for when opened; here it cannot be had.
        clickItem("picture-g1");
        QTRY_VERIFY(visible("mediaViewer"));
        QVERIFY(asked("fetch", "g1"));
        QCOMPARE(text("mediaStatus"), "Fetching...");
        courier->deliver("{\"event\":\"media\",\"chat\":\"anna\",\"id\":\"g1\",\"failed\":true}");
        QTRY_COMPARE(text("mediaStatus"), "It could not be fetched. Look on your phone.");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("mediaViewer"));

        // Emojis: the second one, with the keyboard, where the writing was.
        clickItem("chatInput");
        QVERIFY(!visible("messageDeck-g1"));
        // The arrows go from the writing to the buttons beside it and back.
        press(Qt::Key_Left);
        QCOMPARE(focused(), "emojiButton");
        settle(300);
        screenshot("chat-compose"); // Picture and emoji as icons, with the tip of the one chosen.
        press(Qt::Key_Left);
        QCOMPARE(focused(), "sendPictureButton");
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        QCOMPARE(focused(), "chatInput");
        type("Hi ");
        clickItem("emojiButton");
        QTRY_VERIFY(visible("emojiSheet"));
        QCOMPARE(find("emojiGrid")->property("activeFocus").toBool(), true);
        screenshot("chat-emoji");
        press(Qt::Key_Right);
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("emojiSheet"));
        QCOMPARE(text("chatInput"), QString("Hi ") + QString::fromUtf8("\xf0\x9f\x98\x83"));
        QCOMPARE(focused(), "chatInput");

        // Sending a picture: it is shown first, with what was written under it.
        clickItem("sendPictureButton");
        QTRY_VERIFY(visible("pictureList"));
        // Into Pictures, and the file there.
        const auto row = [this](const QString &name) {
            QQuickItem *list = qobject_cast<QQuickItem *>(find("pictureList"));
            return list ? findText(list, name) : nullptr;
        };
        const auto middle = [](QQuickItem *item) {
            return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
        };
        for (const char *name : {"Pictures", "holiday.png"}) {
            QTRY_VERIFY_WITH_TIMEOUT(row(name), 15000);
            QTest::qWait(300);
            QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, middle(row(name)));
        }
        QTRY_VERIFY(visible("sendSheet"));
        QCOMPARE(text("captionInput"), text("chatInput"));
        settle(300);
        screenshot("chat-send-picture");
        const int before = commands.size();
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("sendSheet"));
        QCOMPARE(commands.size(), before + 1);
        QCOMPARE(last().value("cmd").toString(), "sendPicture");
        QCOMPARE(last().value("width").toInt(), 1600);
        QCOMPARE(last().value("height").toInt(), 800);
        QVERIFY(!last().value("thumb").toString().isEmpty());
        const QImage ready(last().value("path").toString());
        QCOMPARE(ready.size(), QSize(1600, 800));
        QVERIFY(ready.textKeys().isEmpty());
        QCOMPARE(ready.pixelColor(10, 10), QColor(Qt::white));
        QCOMPARE(text("chatInput"), "");
        QVERIFY(!find("unlinkChat") || !visible("unlinkChat")); // In Settings now.

        // With the keyboard on the screen, Squid is pressed together above it, so that
        // what is written is seen, and the keyboard stays at the foot.
        chosen.insert("screenKeyboard", prefs->property("screenKeyboard"));
        prefs->setProperty("screenKeyboard", true);
        QVERIFY(QMetaObject::invokeMethod(find("chatInput"), "forceActiveFocus"));
        QTRY_VERIFY(find("autoKeyboard"));
        QTest::qWait(300);
        QVERIFY(centreOf("autoKeyboard").y() > m_window->height() / 2);
        QQuickItem *board = qobject_cast<QQuickItem *>(find("autoKeyboard"));
        QQuickItem *send = visibleItem(m_window->contentItem(), "sendChat");
        QVERIFY(send->mapToScene(QPointF(0, send->height())).y()
                <= board->mapToScene(QPointF(0, 0)).y());
        screenshot("chat-keyboard");
        prefs->setProperty("screenKeyboard", false);
        QTRY_VERIFY(!find("autoKeyboard"));
        QTest::qWait(200);
        QVERIFY(send->mapToScene(QPointF(0, send->height())).y() > m_window->height() - 40);

        // Taking it away under the gear unlinks it, which is asked about first.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-manage");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "accountAction-whatsapp");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("unlinkSheet"));
        QCOMPARE(focused(), "keepChat");
        screenshot("squid-unlink-whatsapp");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("unlinkSheet"));
        QCOMPARE(focused(), "accountAction-whatsapp");
        QVERIFY(prefs->property("whatsapp").toBool());
        const int sent = commands.size();
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("unlinkSheet"));
        press(Qt::Key_Right);
        QCOMPARE(focused(), "confirmUnlink");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("unlinkSheet"));
        const auto sentSince = [&commands](int from, const QString &cmd) {
            for (int i = from; i < commands.size(); ++i) {
                if (commands.at(i).first().toMap().value("cmd").toString() == cmd)
                    return true;
            }
            return false;
        };
        QVERIFY(sentSince(sent, "unlink"));
        QVERIFY(!prefs->property("whatsapp").toBool());
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountAction-whatsapp"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "accountsSheet"));

        // Adding it again leads through linking, in a window of its own.
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-add");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "accountsSheet"));
        QCOMPARE(focused(), "addAccount-whatsapp");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("chatSheet"));
        QCOMPARE(focused(), "chatSheetNext");
        QVERIFY(visible("chatPrivacy"));
        QCOMPARE(text("chatCollector"), "Meta collects the following:");
        screenshot("squid-whatsapp-about");
        const int linking = commands.size();
        press(Qt::Key_Return);
        QTRY_VERIFY(sentSince(linking, "start"));
        QCOMPARE(focused(), "chatSheetCancel");
        courier->deliver("{\"event\":\"state\",\"state\":\"unlinked\"}");
        QTRY_COMPARE(last().value("cmd").toString(), "link");
        courier->deliver("{\"event\":\"state\",\"state\":\"linking\",\"qr\":\"https://example.com/x.png\"}");
        QCOMPARE(visibleItem(m_window->contentItem(), "chatSheet")->findChild<QObject *>("linkCode")
                         ->property("source").toUrl(), QUrl()); // Nothing from the net.
        screenshot("squid-whatsapp-link");
        courier->deliver("{\"event\":\"state\",\"state\":\"connected\"}");
        QTRY_COMPARE(focused(), "chatSheetNext");
        QCOMPARE(text("chatSheetNext"), "OK");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("chatSheet"));
        QVERIFY(prefs->property("whatsapp").toBool());
        // Back on the tab of the chat shown: another one, if the tests before turned one on,
        // since a chat added does not take the place of the one shown.
        QTRY_VERIFY(focused().startsWith("tab-"));
        QVERIFY(find("tab-whatsapp"));

        closeWithEscape();
        courier->pretend(false);
        for (auto it = chosen.cbegin(); it != chosen.cend(); ++it)
            prefs->setProperty(it.key().toLatin1().constData(), it.value());
    }

    void chatTitlesTellTheNumberOfMessages()
    {
        QQmlComponent component(&m_engine);
        component.setData("import QtQml\n"
                          "import \"qrc:/qt/qml/Albatross/chats.js\" as Chats\n"
                          "QtObject { function run(t: string): int { return Chats.unreadIn(t) } }",
                          QUrl());
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        const QList<std::pair<QString, int>> titles{{"WhatsApp", 0}, {"(1) WhatsApp", 1},
                {"(12) Messenger | Facebook", 12}, {"(20+) Facebook", 20}, {"Call (1)", 0}, {"", 0}};
        for (const auto &[title, count] : titles) {
            int result = -1;
            QVERIFY(QMetaObject::invokeMethod(object.data(), "run", Q_RETURN_ARG(int, result),
                                              Q_ARG(QString, title)));
            QVERIFY2(result == count, qPrintable(title));
        }
    }

    // A picture from Diggy can be the background, kept small and in the settings folder.
    void aPictureOfOneOwnIsTheBackground()
    {
        QImage big(3000, 2000, QImage::Format_RGB32);
        big.fill(Qt::darkGreen);
        QVERIFY(big.save(m_root + "/Photo.png"));
        QVERIFY(find("wallpaper"));
        // A new profile has Mystic; the backgrounds before 0.8.4.4 become the closest of
        // today's, and a name that is not known Mystic.
        QObject *prefs = singleton("Prefs");
        QCOMPARE(prefs->property("wallpaper").toString(), "mystic");
        QCOMPARE(find("wallpaper")->property("status").toInt(), 1 /* Image.Ready */);
        const QList<std::pair<QString, QString>> names{{"dawn", "sunrise"}, {"night", "midnight"},
                {"forest", "misty"}, {"aurora", "aurora"}, {"custom", "custom"}, {"snow", "mystic"}};
        for (const auto &[was, now] : names) {
            QString known;
            QVERIFY(QMetaObject::invokeMethod(prefs, "knownBackground", Q_RETURN_ARG(QString, known),
                                              Q_ARG(QString, was)));
            QCOMPARE(known, now);
        }

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Appearance");
        // Six to choose from and one's own, each with its picture.
        for (const char *name : {"choice-mystic", "choice-aurora", "choice-blue-mountains",
                                 "choice-misty", "choice-midnight", "choice-sunrise", "choice-custom"})
            QVERIFY2(visible(name), name);
        QVERIFY(find("choice-mystic")->property("checked").toBool());
        // Nothing of one's own yet: the seventh box is empty, and looks for a picture.
        QCOMPARE(find("choice-custom")->property("text").toString(), "Choose a picture");
        QVERIFY(!visible("chooseWallpaper"));
        screenshot("settings-backgrounds");
        clickItem("choice-custom");
        QTRY_VERIFY(visible("wallpaperPicker"));
        screenshot("settings-wallpaper-picker");
        // Chosen in the list, which is what Enter or a click does.
        QVERIFY(QMetaObject::invokeMethod(find("wallpaperPicker"), "picked",
                                          Q_ARG(QString, m_root + "/Photo.png")));
        QTRY_VERIFY(!visible("wallpaperPicker"));
        QTRY_COMPARE(focused(), "choice-custom");
        QTRY_VERIFY(settingsContain("wallpaper=custom"));
        QCOMPARE(find("choice-custom")->property("text").toString(), "Your picture");
        QVERIFY(find("choice-custom")->property("checked").toBool());
        QVERIFY(visible("chooseWallpaper"));
        QVERIFY(find("wallpaper")->property("source").toString().startsWith("file://"));
        const QImage kept(QDir::homePath() + "/.config/albatross/wallpaper.jpg");
        QVERIFY(!kept.isNull());
        QVERIFY(kept.width() <= 1920 && kept.height() <= 1080);
        QCOMPARE(kept.width() * 2, kept.height() * 3); // The same shape.
        QTRY_COMPARE(find("wallpaper")->property("status").toInt(), 1 /* Image.Ready */);
        screenshot("home-own-wallpaper");

        // Back and forth between the own and the others.
        clickItem("choice-midnight");
        QTRY_VERIFY(settingsContain("wallpaper=midnight"));
        clickItem("choice-custom"); // Now chosen at once, not looked for again.
        QTRY_VERIFY(settingsContain("wallpaper=custom"));
        QVERIFY(!visible("wallpaperPicker"));
        screenshot("settings-backgrounds-own");
        clickItem("chooseWallpaper");
        QTRY_VERIFY(visible("wallpaperPicker"));
        // Something that is no picture is not used, and the screen is not left empty.
        QVERIFY(QFile::remove(m_root + "/Photo.png"));
        QVERIFY(QFile(m_root + "/Not.png").open(QIODevice::WriteOnly));
        QVERIFY(QMetaObject::invokeMethod(find("wallpaperPicker"), "picked",
                                          Q_ARG(QString, m_root + "/Not.png")));
        QTRY_VERIFY(!text("wallpaperProblem").isEmpty());
        QVERIFY(QFile::remove(m_root + "/Not.png"));

        clickItem("choice-mystic");
        QTRY_VERIFY(settingsContain("wallpaper=mystic"));
        QVERIFY(QFile::remove(QDir::homePath() + "/.config/albatross/wallpaper.jpg"));
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void settingsChangeTheHomeScreen()
    {
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        screenshot("settings");
        clickItem("topic-Appearance"); // Settings opens on About.
        clickItem("choice-midnight");
        clickItem("topic-Regional settings");
        clickInView("choice-false"); // 12-hour clock.
        press(Qt::Key_Left);
        QVERIFY(settingsContain("wallpaper=midnight"));
        QVERIFY(settingsContain("clock24=false"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        goTo("app-Tick Tock");
        screenshot("night");
    }

    // Under Appearance the icons are put in two rows instead of the circle, and back.
    // Nothing changes until Save, which says so in a notice.
    void theIconsCanBeInTwoRows()
    {
        // Pressed with the keyboard, as the block may be below the edge of the page.
        const auto choose = [this](const char *name) {
            QVERIFY(QMetaObject::invokeMethod(find(name), "forceActiveFocus"));
            press(Qt::Key_Return);
        };
        QObject *prefs = singleton("Prefs");
        QObject *notices = singleton("Notices");
        dismissNotices();
        prefs->setProperty("iconPlaces", "{}");
        const QPoint squid = centreOf("app-Squid");
        const QPoint emails = centreOf("app-Emails");

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Appearance");
        QVERIFY(QMetaObject::invokeMethod(find("settings"), "showBlock", Q_ARG(QVariant, "Arrange icons")));
        QVERIFY(find("layout-circle")->property("checked").toBool());
        QVERIFY(!find("saveLayout")->property("enabled").toBool());
        choose("layout-rows");
        QVERIFY(find("layout-rows")->property("checked").toBool());
        QVERIFY(find("saveLayout")->property("enabled").toBool());
        QCOMPARE(prefs->property("iconLayout").toString(), "circle"); // Not yet.
        settle(400);
        screenshot("settings-arrange-icons");
        // Back to the circle, there is nothing to save.
        choose("layout-circle");
        QVERIFY(!find("saveLayout")->property("enabled").toBool());
        choose("layout-rows");
        choose("saveLayout");
        QCOMPARE(prefs->property("iconLayout").toString(), "rows");
        QVERIFY(!find("saveLayout")->property("enabled").toBool());
        QTRY_COMPARE(notices->property("shown").toMap().value("text").toString(),
                     "The icons are now in two rows.");
        dismissNotices();
        closeWithEscape();
        QCOMPARE(opened(), "");

        // Two rows across the middle; the arrows go to the icon beside.
        QTest::qWait(500);
        QSet<int> heights;
        for (const char *name : {"app-Web", "app-Squid", "app-Emails",
                                 "app-Files and folders", "app-On Deck", "app-Tick Tock"})
            heights.insert(centreOf(name).y());
        QCOMPARE(heights.size(), 2);
        goTo("app-Web");
        press(Qt::Key_Right);
        QVERIFY(!find("app-Web")->property("selected").toBool());
        screenshot("home-rows");

        // The small icons of Inks push the icons near them, and those push the ones they
        // come to, also one put in a place of its own: no icon lands on another, none
        // leaves the screen, and all come back when the small ones close.
        const auto noneOnAnother = [&](const char *shot) {
            QMap<QString, QPoint> resting;
            for (const char *name : {"app-Web", "app-Emails", "app-Squid", "app-On Deck",
                                     "app-Tick Tock", "app-Files and folders", "app-Terminal",
                                     "app-Inks", "app-Cells", "app-Apps"}) {
                if (find(name))
                    resting.insert(name, centreOf(name));
            }
            QVERIFY(resting.size() >= 8);
            openFan();
            QTest::qWait(400);
            screenshot(shot);
            // As near as icons are let be: beside each other, and farther above and
            // below, for the name; or as near as they are at rest.
            const auto nearness = [](QPoint a, QPoint b) {
                return std::hypot((b.x() - a.x()) / 104.0, (b.y() - a.y()) / 130.0);
            };
            const QStringList names = resting.keys();
            for (int a = 0; a < names.size(); ++a) {
                const QPoint at = centreOf(names[a].toLatin1().constData());
                QVERIFY2(m_window->contentItem()->contains(at), qPrintable(names[a]));
                for (int b = a + 1; b < names.size(); ++b) {
                    const QPoint other = centreOf(names[b].toLatin1().constData());
                    const double need = std::min(1.0, nearness(resting[names[a]], resting[names[b]]));
                    QVERIFY2(nearness(at, other) >= need - 0.05,
                             qPrintable(names[a] + " on " + names[b]));
                }
            }
            clickApp("app-Inks");
            QTest::qWait(500);
            QVERIFY(!visible("fan-new"));
            for (const QString &name : names)
                QVERIFY2((centreOf(name.toLatin1().constData()) - resting[name]).manhattanLength() <= 2,
                         qPrintable(name));
        };
        noneOnAnother("home-rows-fan");
        if (QTest::currentTestFailed())
            return;
        const QPoint inks = centreOf("app-Inks");
        prefs->setProperty("iconPlaces", QString(R"({"Terminal":[%1,%2]})")
                                                 .arg(inks.x() + 60).arg(inks.y() + 150));
        QTest::qWait(500);
        noneOnAnother("home-rows-arranged-fan");
        if (QTest::currentTestFailed())
            return;
        prefs->setProperty("iconPlaces", "{}");
        QTest::qWait(200);

        // Back to the circle.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Appearance");
        QVERIFY(QMetaObject::invokeMethod(find("settings"), "showBlock", Q_ARG(QVariant, "Arrange icons")));
        QVERIFY(find("layout-rows")->property("checked").toBool());
        choose("layout-circle");
        choose("saveLayout");
        QCOMPARE(prefs->property("iconLayout").toString(), "circle");
        QTRY_COMPARE(notices->property("shown").toMap().value("text").toString(),
                     "The icons are now in a circle.");
        dismissNotices();
        closeWithEscape();
        QTest::qWait(500);
        QCOMPARE(centreOf("app-Squid"), squid);
        QCOMPARE(centreOf("app-Emails"), emails);
        goTo("app-Web");
    }

    // Settings, Bluetooth: on and off, Search, pairing, and the paired devices with
    // the connected first. Here with a bluetoothctl of the tests' own.
    void bluetoothDevicesArePairedAndConnected()
    {
        const QString base = m_home.path() + "/bluetooth";
        QVERIFY(QDir().mkpath(base));
        const auto put = [&base](const char *name, const QByteArray &text) {
            QFile file(base + "/" + name);
            return file.open(QIODevice::WriteOnly) && file.write(text) >= 0;
        };
        QVERIFY(put("power", "yes\n"));
        QVERIFY(put("paired", "Device 11:22:33:44:55:66 Kitchen Speaker\n"));
        QVERIFY(put("connected", ""));
        QVERIFY(put("all", "Device 11:22:33:44:55:66 Kitchen Speaker\n"
                           "Device AA:BB:CC:DD:EE:FF Xbox Wireless Controller\n"
                           "Device 77:88:99:AA:BB:CC 77-88-99-AA-BB-CC\n"));
        QVERIFY(put("bluetoothctl",
                    "#!/bin/sh\n"
                    "cd '" + base.toUtf8() + "'\n"
                    "echo \"$*\" >> log\n"
                    "for word; do last=$word; done\n"
                    "case \"$*\" in\n"
                    // Spoken to on its input, as Albatross pairs, with an agent that
                    // shows numbers and takes yes or no. The Xbox controller asks to
                    // accept, a phone shows numbers to compare, and a keyboard
                    // numbers to type on it.
                    "'--agent DisplayYesNo') echo 'Agent registered'\n"
                    "    while read -r line; do echo \"$line\" >> log; set -- $line\n"
                    "        case \"$line\" in\n"
                    "        'scan on') echo 'Discovery started'; sed 's/^/[NEW] /' all ;;\n"
                    "        'pair 22:'*) device=$2; echo 'Request confirmation'; printf '[agent] Confirm passkey 123456 (yes/no): ' ;;\n"
                    "        'pair 33:'*) device=$2; echo '[agent] Passkey: 654321'; echo '[agent] Passkey: 654321' ;;\n"
                    "        'pair '*) device=$2; echo \"Attempting to pair with $2\"; printf '[agent] Accept pairing (yes/no): ' ;;\n"
                    "        yes) grep \"$device\" all >> paired; echo 'Pairing successful' ;;\n"
                    "        no) echo 'Failed to pair: org.bluez.Error.AuthenticationRejected' ;;\n"
                    "        'trust '*) echo \"Changing $2 trust succeeded\" ;;\n"
                    "        'connect '*) grep \"$2\" paired >> connected; echo 'Connection successful' ;;\n"
                    "        quit) exit 0 ;;\n"
                    "        esac\n"
                    "    done ;;\n"
                    "show) printf 'Controller 00:11:22:33:44:55 (public)\\n\\tPowered: %s\\n' \"$(cat power)\" ;;\n"
                    "'power on') echo yes > power; echo 'Changing power on succeeded' ;;\n"
                    "'power off') echo no > power; echo 'Changing power off succeeded' ;;\n"
                    "'devices Paired') cat paired ;;\n"
                    "'devices Connected') cat connected ;;\n"
                    "devices) cat all ;;\n"
                    "'info AA:'*) printf '\\033[0;94mDevice AA:BB:CC:DD:EE:FF (public)\\033[0m\\n\\tIcon: input-gaming\\n' ;;\n"
                    "'info 11:'*) printf '\\tIcon: audio-card\\n' ;;\n"
                    "*'scan on') exec sleep 30 ;;\n"
                    "'disconnect '*) grep -v \"$last\" connected > c; mv c connected; echo 'Successful disconnected' ;;\n"
                    "*'connect '*) grep \"$last\" paired >> connected; echo 'Connection successful' ;;\n"
                    "'remove '*) grep -v \"$last\" paired > p; mv p paired; echo 'Device has been removed' ;;\n"
                    "esac\n"));
        QVERIFY(QFile::setPermissions(base + "/bluetoothctl", QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_BLUETOOTHCTL", (base + "/bluetoothctl").toLocal8Bit());
        const auto log = [&base] {
            QFile file(base + "/log");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        const auto paired = [this] {
            return singleton("Bluetooth")->property("paired").toList();
        };
        const auto choose = [this](const QString &name) {
            QVERIFY(QMetaObject::invokeMethod(find(qPrintable(name)), "forceActiveFocus"));
            press(Qt::Key_Return);
        };
        QObject *bluetooth = singleton("Bluetooth");
        QObject *notices = singleton("Notices");
        dismissNotices();

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        // After Devices and Display.
        const QStringList topics = find("settings")->property("topics").toStringList();
        QCOMPARE(topics.indexOf("Display"), topics.indexOf("Devices") + 1);
        QCOMPARE(topics.indexOf("Bluetooth"), topics.indexOf("Display") + 1);
        clickItem("topic-Bluetooth");
        QTRY_VERIFY(bluetooth->property("watching").toBool());
        QTRY_VERIFY(visible("toggle-bluetooth"));
        QVERIFY(!visible("bluetoothMissing"));
        QVERIFY(find("toggle-bluetooth")->property("checked").toBool());
        QTRY_COMPARE(paired().size(), 1);
        QCOMPARE(paired().first().toMap().value("kind").toString(), "headphones");
        QCOMPARE(text("pairedState-11:22:33:44:55:66"), "Not connected");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "toggle-bluetooth");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "bluetoothSearch");
        settle(300);
        screenshot("settings-bluetooth");

        // Search lists those nearby that tell their name and are not paired.
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("bluetoothSheet"));
        QCOMPARE(focused(), "bluetoothAgain");
        QVERIFY(bluetooth->property("searching").toBool());
        QCOMPARE(text("bluetoothAgain"), "Stop");
        QTRY_COMPARE(bluetooth->property("found").toList().size(), 1);
        const QVariantMap xbox = bluetooth->property("found").toList().first().toMap();
        QCOMPARE(xbox.value("name").toString(), "Xbox Wireless Controller");
        QCOMPARE(xbox.value("kind").toString(), "gamepad");
        QVERIFY(log().contains("--timeout 30 scan on"));
        settle(300);
        screenshot("bluetooth-search");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "found-AA:BB:CC:DD:EE:FF");
        press(Qt::Key_Return);
        // Paired, trusted so that it comes back by itself, and connected. It
        // waits two seconds for the device to be seen again.
        QTRY_VERIFY_WITH_TIMEOUT(!visible("bluetoothSheet"), 10000);
        QCOMPARE(focused(), "bluetoothSearch");
        QVERIFY(!bluetooth->property("searching").toBool() || QTest::qWaitFor([&] {
            return !bluetooth->property("searching").toBool(); }));
        // In one bluetoothctl, looking meanwhile, and its question answered, in
        // this order (what else is asked meanwhile comes in between).
        const auto inOrder = [&log] {
            const QString done = log();
            qsizetype at = done.indexOf("\nscan on\n");
            for (const char *line : {"pair AA:BB:CC:DD:EE:FF\n", "yes\n", "trust AA:BB:CC:DD:EE:FF\n",
                                     "connect AA:BB:CC:DD:EE:FF\n", "scan off\n", "quit\n"}) {
                if (at < 0)
                    return false;
                at = done.indexOf(QLatin1String("\n") + QLatin1String(line), at);
            }
            return at >= 0;
        };
        QTRY_VERIFY(inOrder());
        QTRY_COMPARE(notices->property("shown").toMap().value("text").toString(),
                     "Xbox Wireless Controller is paired and can be used.");
        dismissNotices();
        // The connected first, in green.
        QTRY_COMPARE(paired().size(), 2);
        QCOMPARE(paired().first().toMap().value("name").toString(), "Xbox Wireless Controller");
        QTRY_COMPARE(text("pairedState-AA:BB:CC:DD:EE:FF"), "Connected");
        QCOMPARE(find("pairedState-AA:BB:CC:DD:EE:FF")->property("color").value<QColor>(),
                 singleton("Theme")->property("ok").value<QColor>());
        QCOMPARE(find("pairedState-11:22:33:44:55:66")->property("color").value<QColor>(),
                 singleton("Theme")->property("muted").value<QColor>());
        QCOMPARE(text("connect-AA:BB:CC:DD:EE:FF"), "Disconnect");
        QCOMPARE(text("connect-11:22:33:44:55:66"), "Connect");
        settle(300);
        screenshot("settings-bluetooth-paired");

        // Disconnected, and connected again.
        choose("connect-AA:BB:CC:DD:EE:FF");
        QTRY_COMPARE(text("pairedState-AA:BB:CC:DD:EE:FF"), "Not connected");
        choose("connect-AA:BB:CC:DD:EE:FF");
        QTRY_COMPARE(text("pairedState-AA:BB:CC:DD:EE:FF"), "Connected");

        // Removing asks first, with Cancel highlighted.
        choose("remove-11:22:33:44:55:66");
        QTRY_VERIFY(visible("forgetSheet"));
        QCOMPARE(focused(), "keepDevice");
        QCOMPARE(find("forgetSheet")->property("title").toString(), "Remove Kitchen Speaker?");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("forgetSheet"));
        QCOMPARE(paired().size(), 2);
        choose("remove-11:22:33:44:55:66");
        QTRY_VERIFY(visible("forgetSheet"));
        press(Qt::Key_Right);
        QCOMPARE(focused(), "confirmForget");
        press(Qt::Key_Return);
        QTRY_COMPARE(paired().size(), 1);
        QVERIFY(log().contains("remove 11:22:33:44:55:66"));
        QCOMPARE(focused(), "bluetoothSearch");

        // A phone shows numbers to compare. They are shown large, and only the person
        // answers: No gives up the pairing, Yes pairs.
        QVERIFY(put("all", "Device AA:BB:CC:DD:EE:FF Xbox Wireless Controller\n"
                           "Device 22:22:22:22:22:22 Pixel\n"
                           "Device 33:33:33:33:33:33 Desk Keyboard\n"));
        const auto sincePairing = [&log](const char *address) {
            const QString done = log();
            const qsizetype at = done.lastIndexOf(QLatin1String("\npair ") + QLatin1String(address));
            return at < 0 ? QString() : done.mid(at);
        };
        choose("bluetoothSearch");
        QTRY_VERIFY(visible("bluetoothSheet"));
        QTRY_VERIFY(find("found-22:22:22:22:22:22"));
        QTRY_VERIFY(find("found-33:33:33:33:33:33"));
        choose("found-22:22:22:22:22:22");
        QTRY_VERIFY_WITH_TIMEOUT(visible("bluetoothCode"), 10000);
        QCOMPARE(text("bluetoothDigits"), "123 456");
        QCOMPARE(text("bluetoothCodeAsk"), "Does Pixel show the same numbers?");
        QCOMPARE(focused(), "bluetoothSame");
        QVERIFY(!visible("bluetoothAgain"));
        QTest::qWait(500);
        QVERIFY(!sincePairing("22:22:22:22:22:22").contains("\nyes\n"));
        screenshot("bluetooth-compare");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "bluetoothNotSame");
        press(Qt::Key_Return);
        QTRY_COMPARE(text("bluetoothProblem"), "Not paired with Pixel: the numbers were not the same.");
        QVERIFY(!visible("bluetoothCode"));
        QCOMPARE(focused(), "bluetoothAgain");
        QTRY_VERIFY(sincePairing("22:22:22:22:22:22").contains("\nno\n"));
        QCOMPARE(paired().size(), 1);
        choose("found-22:22:22:22:22:22");
        QTRY_VERIFY_WITH_TIMEOUT(visible("bluetoothCode"), 10000);
        QCOMPARE(text("bluetoothProblem"), "");
        press(Qt::Key_Return);
        QTRY_VERIFY_WITH_TIMEOUT(!visible("bluetoothSheet"), 10000);
        QTRY_COMPARE(notices->property("shown").toMap().value("text").toString(),
                     "Pixel is paired and can be used.");
        dismissNotices();
        QTRY_COMPARE(paired().size(), 2);

        // A keyboard is given numbers to type on it; Cancel gives it up.
        choose("bluetoothSearch");
        QTRY_VERIFY(visible("bluetoothSheet"));
        QTRY_VERIFY(find("found-33:33:33:33:33:33"));
        choose("found-33:33:33:33:33:33");
        QTRY_VERIFY_WITH_TIMEOUT(visible("bluetoothCode"), 10000);
        QCOMPARE(text("bluetoothDigits"), "654 321");
        QCOMPARE(text("bluetoothCodeAsk"), "Type these numbers on Desk Keyboard, then press Enter on it.");
        QCOMPARE(focused(), "bluetoothStopPairing");
        screenshot("bluetooth-type");
        press(Qt::Key_Return);
        QTRY_VERIFY(!visible("bluetoothCode"));
        QCOMPARE(text("bluetoothProblem"), "");
        QCOMPARE(focused(), "bluetoothAgain");
        QTRY_VERIFY(sincePairing("33:33:33:33:33:33").contains("\nquit\n"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("bluetoothSheet"));
        QCOMPARE(focused(), "bluetoothSearch");

        // Off: nothing to search with, and the keyboard is on the switch.
        choose("toggle-bluetooth");
        QTRY_VERIFY(!bluetooth->property("powered").toBool());
        QVERIFY(!find("bluetoothSearch")->property("enabled").toBool());
        QVERIFY(!visible("connect-AA:BB:CC:DD:EE:FF"));
        choose("toggle-bluetooth");
        QTRY_VERIFY(bluetooth->property("powered").toBool());
        QVERIFY(find("bluetoothSearch")->property("enabled").toBool());

        // Not looked at once the page is left.
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QTRY_VERIFY(!bluetooth->property("watching").toBool());
        qunsetenv("ALBATROSS_BLUETOOTHCTL");
    }

    // Under Devices, Mouse, the wheel can be turned round. It is written into the
    // window manager's settings, here a copy of those that are installed.
    void settingsTurnTheScrollingRound()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath("rc.xml");
        QVERIFY(QFile::copy(ALBATROSS_SOURCE "/distro/package/rc.xml", path));
        qputenv("ALBATROSS_LABWC", folder.path().toLocal8Bit());
        qunsetenv("LABWC_PID");
        const auto written = [path] {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QByteArray before = written();

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Devices");
        // The mouse is the first box, and its window has the switch first.
        press(Qt::Key_Right);
        QCOMPARE(focused(), "device-mouse");
        QCOMPARE(text("deviceState-mouse"), "Scrolls the usual way");
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "toggle-reverseScroll");
        QCOMPARE(written(), before);
        // At first the page follows the fingers, as on a phone: what Albatross
        // writes when it starts.
        QVERIFY(!find("toggle-reverseScroll")->property("checked").toBool());
        QVERIFY(QMetaObject::invokeMethod(singleton("Scrolling"), "setReversed", Q_ARG(bool, true)));
        QVERIFY(written().contains("<naturalScroll>yes</naturalScroll>"));
        QVERIFY(written().contains("A-Tab")); // The rest is as it was.
        // Turned on, the other way: "no" is written out, or the mouse would stay turned.
        press(Qt::Key_Return);
        QVERIFY(written().contains("<naturalScroll>no</naturalScroll>"));
        QCOMPARE(written().count("<libinput>"), 1);
        screenshot("settings-controls");
        press(Qt::Key_Return);
        QVERIFY(written().contains("<naturalScroll>yes</naturalScroll>"));
        QCOMPARE(written().count("<libinput>"), 1);
        press(Qt::Key_Down);
        QCOMPARE(focused(), "deviceDone");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "toggle-reverseScroll");
        // Esc closes it, and the keys are back on its box.
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("deviceSheet"));
        QCOMPARE(focused(), "device-mouse");
        // The others show how they are set too.
        QVERIFY(text("deviceState-keyboard").endsWith("English") || text("deviceState-keyboard").endsWith("Swedish"));
        QCOMPARE(text("deviceState-screen"), "Turns off after 2 minutes");
        screenshot("settings-devices");
        clickItem("device-screen");
        QTRY_VERIFY(visible("screenSleepHelp"));
        clickItem("choice-5");
        QCOMPARE(singleton("Prefs")->property("screenSleep").toInt(), 5);
        QCOMPARE(text("deviceState-screen"), "Turns off after 5 minutes");
        clickItem("choice-0");
        QCOMPARE(text("deviceState-screen"), "Never turns off");
        clickItem("choice-2");
        screenshot("settings-devices-screen");
        clickItem("deviceDone");
        QTRY_VERIFY(!visible("deviceSheet"));

        // Privacy is under Security Control.
        QVERIFY(!find("topic-Privacy"));
        QVERIFY(!find("topic-Emails")); // The signature is in Emails.
        for (const char *topic : {"About", "Appearance", "Accessibility", "Apps", "Notices", "Search"}) {
            clickItem(qPrintable(QStringLiteral("topic-%1").arg(topic)));
            settle(300);
            screenshot(qPrintable(QString("settings-%1").arg(topic).toLower().replace(' ', '-')));
        }
        // About has no block of its own for privacy.
        clickItem("topic-About");
        QVERIFY(!find("privacyBlock"));
        closeWithEscape();
        qunsetenv("ALBATROSS_LABWC");
    }

    // Under Regional settings the zone is chosen and the clock set, only by pressing. It is
    // asked of timedatectl, here a program of the tests' own that keeps what it is
    // told, and refuses everything when there is a file "refuse".
    void settingsSetTheTimeZoneAndTheClock()
    {
        const QString base = m_home.path() + "/timedatectl";
        QVERIFY(QDir().mkpath(base));
        const auto keep = [&base](const char *name, const QByteArray &content) {
            QFile file(base + "/" + name);
            return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
        };
        QVERIFY(keep("zone", "Europe/Stockholm\n"));
        QVERIFY(keep("ntp", "yes\n"));
        QFile script(base + "/timedatectl");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "here='" + base.toUtf8() + "'\n"
                     "[ \"$1\" = --no-ask-password ] || exit 1\n"
                     "shift\n"
                     "echo \"$*\" >> \"$here/log\"\n"
                     "[ \"$1\" != show ] && [ -e \"$here/refuse\" ] && exit 1\n"
                     "case $1 in\n"
                     "show) echo \"Timezone=$(cat \"$here/zone\")\"; echo \"NTP=$(cat \"$here/ntp\")\" ;;\n"
                     "set-timezone) echo \"$2\" > \"$here/zone\" ;;\n"
                     "set-ntp) if [ \"$2\" = true ]; then echo yes; else echo no; fi > \"$here/ntp\" ;;\n"
                     "set-time) grep -qx no \"$here/ntp\" ;;\n"
                     "*) exit 1 ;;\n"
                     "esac\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_TIMEDATECTL", script.fileName().toLocal8Bit());
        const auto log = [&base] {
            QFile file(base + "/log");
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        QObject *zones = singleton("TimeZones");

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Regional settings");
        QTRY_COMPARE(text("timeZoneName"), "Stockholm, Sweden");
        QVERIFY(zones->property("automatic").toBool());
        QVERIFY(!visible("setTimeButton"));
        screenshot("settings-time-zone");

        // The list opens at the place in use. Down and Enter choose the next.
        clickItem("chooseTimeZone");
        QTRY_COMPARE(focused(), "zone-Europe/Stockholm");
        QObject *list = find("timeZoneList");
        const auto current = [list] {
            return list->property("currentItem").value<QObject *>()->property("zone").toString();
        };
        QCOMPARE(current(), "Europe/Stockholm");
        QVERIFY(find("region-Europe")->property("checked").toBool());
        // A map for each part of the world, and a flag before each country.
        QCOMPARE(find("region-Pacific")->property("source").toUrl().fileName(), "pacific.svg");
        QCOMPARE(list->property("currentItem").value<QObject *>()->property("modelData").toMap()
                         .value("flag").toString(), QString::fromUtf8("\U0001F1F8\U0001F1EA"));
        screenshot("time-zone-sheet");
        press(Qt::Key_Down);
        const QString next = current();
        QVERIFY(next.startsWith("Europe/") && next != "Europe/Stockholm");
        press(Qt::Key_Return);
        QVERIFY(!visible("timeZoneSheet"));
        QTRY_COMPARE(zones->property("zone").toString(), next);
        QVERIFY(log().contains("set-timezone " + next));
        QCOMPARE(focused(), "chooseTimeZone");

        // Right goes to the next part of the world, and a place there is pressed.
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "zone-" + next);
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        QVERIFY(find("region-America")->property("checked").toBool());
        const QString american = current();
        QVERIFY(american.startsWith("America/"));
        clickVisible(qPrintable("zone-" + american));
        QTRY_COMPARE(zones->property("zone").toString(), american);
        // Closed without a choice, nothing changes.
        clickItem("chooseTimeZone");
        press(Qt::Key_Down);
        press(Qt::Key_Escape);
        QVERIFY(!visible("timeZoneSheet"));
        QTest::qWait(300);
        QCOMPARE(zones->property("zone").toString(), american);

        // Turned off, the clock is set by hand, with the buttons and the keys.
        QTRY_VERIFY(!zones->property("busy").toBool());
        clickInView("toggle-automaticTime");
        QTRY_VERIFY(!zones->property("automatic").toBool());
        QVERIFY(log().contains("set-ntp false"));
        QTRY_VERIFY(visible("setTimeButton"));
        clickInView("setTimeButton");
        QCOMPARE(focused(), "step-day");
        QObject *sheet = find("timeSetSheet");
        sheet->setProperty("year", 2027);
        sheet->setProperty("month", 1);
        sheet->setProperty("day", 31);
        sheet->setProperty("hour", 23);
        sheet->setProperty("minute", 0);
        screenshot("time-set-sheet");
        // February has fewer days.
        clickItem("up-month");
        QCOMPARE(sheet->property("day").toInt(), 28);
        QCOMPARE(focused(), "step-month");
        press(Qt::Key_Left);
        press(Qt::Key_Up); // Round to the 1st.
        for (int i = 0; i < 4; ++i)
            press(Qt::Key_Right);
        QCOMPARE(focused(), "step-minute");
        press(Qt::Key_Down); // Round to 59.
        press(Qt::Key_Right);
        QCOMPARE(focused(), "setTime");
        press(Qt::Key_Return);
        QVERIFY(!visible("timeSetSheet"));
        QTRY_VERIFY(log().contains("set-time 2027-02-01 23:59:00"));
        QCOMPARE(focused(), "setTimeButton");
        QVERIFY(text("timeProblem").isEmpty());

        // What the computer refuses is told, and nothing is shown as changed.
        // The switch waits while the computer is being asked.
        QTRY_VERIFY(!zones->property("busy").toBool());
        QVERIFY(keep("refuse", ""));
        clickInView("toggle-automaticTime");
        QTRY_VERIFY(!text("timeProblem").isEmpty());
        QVERIFY(!zones->property("automatic").toBool());
        QVERIFY(QFile::remove(base + "/refuse"));
        QTRY_VERIFY(!zones->property("busy").toBool());
        clickInView("toggle-automaticTime");
        QTRY_VERIFY(zones->property("automatic").toBool());
        QVERIFY(text("timeProblem").isEmpty());
        QVERIFY(!visible("setTimeButton"));

        closeWithEscape();
        qunsetenv("ALBATROSS_TIMEDATECTL");
        QVERIFY(QMetaObject::invokeMethod(zones, "refresh"));
    }

    // Regional settings suggests the keyboard and the spell check of the time zone's
    // country, and keeps the spell check languages and how dates are written.
    void regionalSettingsSuggestAndCheckTheSpelling()
    {
        const QString base = m_home.path() + "/timedatectl-region";
        QVERIFY(QDir().mkpath(base));
        QFile script(base + "/timedatectl");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "[ \"$2\" = show ] && { echo Timezone=Europe/Berlin; echo NTP=yes; }\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
        qputenv("ALBATROSS_TIMEDATECTL", script.fileName().toLocal8Bit());
        QObject *zones = singleton("TimeZones");
        QObject *prefs = singleton("Prefs");
        QObject *spelling = singleton("Spelling");
        const bool spellCheck = spelling->property("available").toBool();
        prefs->setProperty("keyboard", "us");
        prefs->setProperty("spellLanguages", "zz_TEST");
        prefs->setProperty("regionDeclined", "");
        prefs->setProperty("dateFormat", "iso");

        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickTopic("topic-Regional settings");
        QTRY_COMPARE(zones->property("zone").toString(), "Europe/Berlin");
        QTRY_VERIFY(visible("regionSuggestion"));
        QCOMPARE(text("regionSuggestionText"), spellCheck
                 ? "Suggested for your region: German keyboard and spell check."
                 : "Suggested for your region: German keyboard.");
        screenshot("regional-settings");
        // Not now: not again for this zone.
        clickItem("declineSuggestions");
        QVERIFY(!visible("regionSuggestion"));
        QCOMPARE(prefs->property("regionDeclined").toString(), "Europe/Berlin");
        prefs->setProperty("regionDeclined", "");
        QTRY_VERIFY(visible("regionSuggestion"));
        // German spell check is not on the computer, so it is downloaded, with the password.
        QTest::qWait(300);
        clickInView("useSuggestions");
        QCOMPARE(prefs->property("keyboard").toString(), "de");
        if (spellCheck) {
            QTRY_VERIFY(visible("spellLanguageSheet"));
            QTRY_COMPARE(focused(), "spellLanguagePassword");
            QCOMPARE(text("spellLanguageSheet", "title"), "Download German");
            clickItem("spellLanguageCancel");
            QTRY_VERIFY(!visible("spellLanguageSheet"));
        }

        // The languages in use, each with an × to take it away, and Add….
        QTRY_VERIFY(visible("spellChip-zz_TEST"));
        clickInView("removeSpell-zz_TEST");
        QTRY_COMPARE(prefs->property("spellLanguages").toString(), "");
        QTRY_COMPARE(focused(), "addSpellLanguage");
        press(Qt::Key_Return);
        QTRY_VERIFY(visible("spellLanguageSheet"));
        QCOMPARE(focused(), "spellLanguageSearch");
        QVERIFY(visible("spellLanguage-sv_SE"));
        type("germ");
        QTRY_VERIFY(!visible("spellLanguage-sv_SE"));
        QVERIFY(visible("spellLanguage-de_DE"));
        screenshot("spell-language-sheet");
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("spellLanguageSheet"));

        // How dates are written.
        clickInView("choice-short");
        QCOMPARE(prefs->property("dateFormat").toString(), "short");
        QVERIFY(QRegularExpression("\\d\\d/\\d\\d/\\d{4}\\.$").match(text("timeNow")).hasMatch());
        prefs->setProperty("dateFormat", "iso");
        QVERIFY(QRegularExpression("\\d{4}-\\d\\d-\\d\\d\\.$").match(text("timeNow")).hasMatch());

        closeWithEscape();
        prefs->setProperty("keyboard", "");
        prefs->setProperty("spellLanguages", "sv_SE,en_US");
        qunsetenv("ALBATROSS_TIMEDATECTL");
        QVERIFY(QMetaObject::invokeMethod(zones, "refresh"));
    }

    void addressBarTellsAddressesFromSearches_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("url");
        QTest::newRow("domain") << "example.com" << "https://example.com";
        QTest::newRow("path") << "debian.org/releases?x=1" << "https://debian.org/releases?x=1";
        QTest::newRow("full") << "http://example.com" << "http://example.com";
        QTest::newRow("router") << "192.168.0.1" << "http://192.168.0.1";
        QTest::newRow("word") << "albatross" << "https://duckduckgo.com/?q=albatross";
        QTest::newRow("sentence") << "what is 2.5 mm" << "https://duckduckgo.com/?q=what%20is%202.5%20mm";
        QTest::newRow("number") << "3.14" << "https://duckduckgo.com/?q=3.14";
        QTest::newRow("script") << "javascript:alert(1)" << "https://duckduckgo.com/?q=javascript%3Aalert(1)";
        QTest::newRow("empty") << "  " << "";
    }

    void addressBarTellsAddressesFromSearches()
    {
        QFETCH(QString, typed);
        QFETCH(QString, url);
        QQmlComponent component(&m_engine);
        component.setData("import QtQml\n"
                          "import \"qrc:/qt/qml/Albatross/address.js\" as Address\n"
                          "QtObject { function run(t: string): string { return Address.toUrl(t) } }",
                          QUrl());
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QString result;
        QVERIFY(QMetaObject::invokeMethod(object.data(), "run", Q_RETURN_ARG(QString, result),
                                          Q_ARG(QString, typed)));
        QCOMPARE(result, url);
    }

    // --- The search box ---

    void spaceOpensTheSearchBoxAndEscapeClosesIt()
    {
        backHome();
        QVERIFY(!visible("searchResults"));
        press(Qt::Key_Space);
        QCOMPARE(focused(), "searchInput");
        QCOMPARE(opened(), "");
        type("in");
        QVERIFY(visible("searchResults"));
        press(Qt::Key_Escape);
        QVERIFY(!visible("searchResults"));
        QCOMPARE(text("searchInput"), "");
        QVERIFY(focused() != "searchInput");
    }

    void theSearchShowsAtMostFiveAndTheClosestFirst()
    {
        for (int i = 1; i <= 7; ++i)
            writeFile(QString("zebra %1.txt").arg(i), "z");
        writeFile(".zebra hidden", "z");
        press(Qt::Key_Space);
        type("zebra");
        // Files are looked for beside the search, and come a moment later.
        QTRY_VERIFY(find("result-4"));
        QVERIFY(!find("result-5"));
        QCOMPARE(find("result-0")->property("title").toString(), "zebra 1.txt");
        press(Qt::Key_Down);
        QVERIFY(find("result-1")->property("selected").toBool());
        screenshot("search");
        press(Qt::Key_Escape);

        // An app whose name starts so comes before anything else.
        press(Qt::Key_Space);
        type("files and");
        QCOMPARE(find("result-0")->property("title").toString(), "Files and folders");
        QCOMPARE(find("result-0")->property("detail").toString(), "App");
        press(Qt::Key_Escape);
        press(Qt::Key_Space);
        type("qqqq");
        QVERIFY(visible("searchNothing"));
        QVERIFY(!find("result-0"));
        press(Qt::Key_Escape);
    }

    // Turned on under Settings, Devices, a keyboard can be shown on the screen
    // while searching.
    void theKeyboardOnTheScreenWritesInTheSearch()
    {
        // Nothing copied, so that there is no Paste above the keys.
        if (QGuiApplication::platformName() == "offscreen")
            QGuiApplication::clipboard()->clear();
        QTemporaryDir folder;
        qputenv("ALBATROSS_LABWC", folder.path().toLocal8Bit());
        qunsetenv("LABWC_PID");
        const auto environment = [&] {
            QFile file(folder.filePath("environment"));
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        backHome();
        press(Qt::Key_Space);
        QVERIFY(!visible("screenKeyboard")); // Off until it is turned on.
        QVERIFY(!find("keyboardButton")); // Only Settings turns it on.
        press(Qt::Key_Escape);
        const QPoint settingsBefore = centreOf("app-Settings");

        // Touch keyboard first, then a clear line, then the keyboard's language.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        openDevice("keyboard");
        QVERIFY(centreOf("toggle-screenKeyboard").y() < centreOf("keyboardDivider").y());
        QVERIFY(centreOf("keyboardDivider").y() < centreOf("choice-se").y());
        QVERIFY(!find("toggle-screenKeyboard")->property("checked").toBool());
        clickItem("toggle-screenKeyboard");
        QVERIFY(find("toggle-screenKeyboard")->property("checked").toBool());
        QCOMPARE(environment(), QByteArray()); // No keyboard has been chosen.
        clickItem("choice-se");
        QCOMPARE(environment(), QByteArray("XKB_DEFAULT_LAYOUT=se\nXKB_DEFAULT_VARIANT=\n"));
        settle(250);
        screenshot("keyboard-settings");
        closeDevice();
        closeWithEscape();
        backHome();

        // The search has it at once, and the buttons by the bird stay where they are.
        press(Qt::Key_Space);
        QVERIFY(visible("screenKeyboard"));
        QCOMPARE(focused(), "searchInput");
        QTest::qWait(300);
        QCOMPARE(centreOf("app-Settings"), settingsBefore);

        // With the mouse or a finger. The writing keeps the focus.
        // In the middle of the screen.
        QVERIFY(qAbs(centreOf("screenKeyboard").x() - m_window->width() / 2) <= 1);
        clickItem("key-shift");
        clickItem("key-a");
        clickItem("key-p");
        clickItem("key-å");
        clickItem("key-space");
        clickItem("key-1");
        QCOMPARE(text("searchInput"), "Apå 1");
        clickItem("key-back");
        clickItem("key-back");
        clickItem("key-back");
        clickItem("key-p");
        QCOMPARE(text("searchInput"), "App");
        screenshot("keyboard");
        // A press beside it closes the search, and the keyboard with it.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, QPoint(40, 300));
        QTest::qWait(200);
        QVERIFY(!visible("screenKeyboard"));
        QVERIFY(!visible("searchInput"));

        // With the arrows or a gamepad: down past the results to the keyboard.
        press(Qt::Key_Space);
        QVERIFY(visible("screenKeyboard"));
        press(Qt::Key_Down);
        QVERIFY(find("key-q")->property("selected").toBool());
        press(Qt::Key_Right);
        press(Qt::Key_Right);
        press(Qt::Key_Return); // e
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        press(Qt::Key_Up);
        QCOMPARE(text("searchInput").size(), 2);
        QVERIFY(text("searchInput").startsWith(u'e'));
        // A real keyboard still writes.
        press(Qt::Key_Backspace);
        press(Qt::Key_Backspace);
        type("fil");
        QCOMPARE(text("searchInput"), "fil");
        // Only one thing is highlighted.
        QVERIFY(find("result-0"));
        QVERIFY(!find("result-0")->property("selected").toBool());
        // What does not fit above the keyboard is scrolled to.
        QVERIFY(find("searchResults")->property("y").toReal()
                        + find("searchResults")->property("height").toReal()
                <= find("screenKeyboard")->property("y").toReal());
        screenshot("keyboard-arrows");
        press(Qt::Key_Up);
        QCOMPARE(focused(), "searchInput");
        QVERIFY(find("result-0")->property("selected").toBool());
        // With something copied, Paste is above the keys, and up goes there first.
        if (QGuiApplication::platformName() == "offscreen") {
            QGuiApplication::clipboard()->setText("files");
            press(Qt::Key_Down);
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-paste"));
            QVERIFY(QMetaObject::invokeMethod(find("screenKeyboard"), "begin"));
            press(Qt::Key_Up);
            QVERIFY(find("keyboardTool-paste")->property("selected").toBool());
            press(Qt::Key_Return);
            QCOMPARE(text("searchInput"), "filfiles");
            press(Qt::Key_Up);
            QCOMPARE(focused(), "searchInput");
            QGuiApplication::clipboard()->clear();
        }
        press(Qt::Key_Escape);
        QVERIFY(!visible("screenKeyboard"));

        // Enter on the screen chooses as Enter does.
        press(Qt::Key_Space);
        type("appear");
        clickItem("key-enter");
        QCOMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "Appearance");

        // Off again, and the search has no keyboard.
        openDevice("keyboard");
        clickItem("toggle-screenKeyboard");
        clickItem("choice-us");
        QVERIFY(environment().contains("XKB_DEFAULT_LAYOUT=us\n"));
        closeDevice();
        closeWithEscape();
        backHome();
        press(Qt::Key_Space);
        QVERIFY(!visible("screenKeyboard"));
        press(Qt::Key_Escape);
        qunsetenv("ALBATROSS_LABWC");
    }

    // With Touch keyboard on, the keyboard on the screen comes by itself where there is
    // something to write, also in other programs, and is turned off on the keyboard
    // itself. Signs are behind "?123", and a field for numbers gets only those.
    void theKeyboardComesByItselfWithTouchKeyboard()
    {
        QObject *prefs = singleton("Prefs");
        auto *typing = m_engine.singletonInstance<Typing *>("Albatross", "Typing");
        // Nothing copied, so that there is no Paste above the keys.
        if (QGuiApplication::platformName() == "offscreen")
            QGuiApplication::clipboard()->clear();
        backHome();
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        openDevice("keyboard");
        clickItem("toggle-screenKeyboard");
        closeDevice();
        closeWithEscape();
        backHome();
        dismissNotices();

        // Three rows of letters, and a row with Space and Touch keyboard. The numbers
        // are to the right. Nothing closes it but a press beside it.
        QVERIFY(typing->outside());
        press(Qt::Key_Space);
        QVERIFY(visible("screenKeyboard"));
        QObject *board = find("screenKeyboard");
        QVERIFY(board->property("height").toReal() < 260);
        QVERIFY(!find("key-close"));
        QVERIFY(!visible("keyboardTouch"));
        QCOMPARE(centreOf("key-touch").y(), centreOf("key-space").y());
        QVERIFY(centreOf("key-touch").x() > centreOf("key-space").x());
        QVERIFY(centreOf("key-a").y() > centreOf("key-q").y());
        QVERIFY(centreOf("key-shift").y() > centreOf("key-a").y());
        QVERIFY(centreOf("key-space").y() > centreOf("key-shift").y());
        QCOMPARE(centreOf("key-1").y(), centreOf("key-q").y());
        QVERIFY(centreOf("key-1").x() > centreOf("key-back").x());
        QCOMPARE(centreOf("key-0").y(), centreOf("key-space").y());
        clickItem("key-1");
        clickItem("key-0");
        QCOMPARE(text("searchInput"), "10");
        clickItem("key-back");
        clickItem("key-back");

        // On a screen higher than wide, the numbers are a row above the letters,
        // and Touch keyboard is in the corner.
        board->setProperty("upright", true);
        QTest::qWait(100); // The rows are laid out again.
        QVERIFY(visible("keyboardTouch"));
        QVERIFY(!find("key-touch"));
        QVERIFY(centreOf("key-1").y() < centreOf("key-q").y());
        QVERIFY(centreOf("keyboardTouch").y() < centreOf("key-1").y());
        screenshot("keyboard-upright");
        board->setProperty("upright", false);
        QTest::qWait(100); // The rows are laid out again.
        QVERIFY(find("key-touch"));

        // Signs, and back to the letters.
        clickItem("key-signs");
        QVERIFY(!find("key-q"));
        clickItem("key-@");
        clickItem("key-?");
        clickItem("key-letters");
        clickItem("key-a");
        QCOMPARE(text("searchInput"), "@?a");
        QCOMPARE(focused(), "searchInput");

        // The search has it at once.
        press(Qt::Key_Escape);
        QVERIFY(!visible("screenKeyboard"));
        press(Qt::Key_Space);
        QVERIFY(visible("screenKeyboard"));
        QCOMPARE(focused(), "searchInput");
        press(Qt::Key_Escape);

        // In an app, when a field gets the keys.
        clickApp("app-Emails");
        QTRY_COMPARE(opened(), "Emails");
        QVERIFY(!find("autoKeyboard"));
        clickVisible("cornerSettings");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "gearMenu"));
        clickVisible("menu-signature");
        QTRY_VERIFY(isShown("signatureText"));
        find("signatureText")->setProperty("text", "");
        clickItem("signatureText");
        QTRY_VERIFY(find("autoKeyboard"));
        QCOMPARE(find("autoKeyboard")->property("kind").toString(), "letters");
        QCOMPARE(focused(), "signatureText");
        clickVisible("key-shift");
        clickVisible("key-h");
        clickVisible("key-i");
        clickVisible("key-enter");
        clickVisible("key-j");
        clickVisible("key-back");
        clickVisible("key-o");
        QCOMPARE(text("signatureText"), "Hi\no");
        QCOMPARE(focused(), "signatureText");
        screenshot("keyboard-auto-app");

        // A press beside it puts it away, and one on the field brings it back.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier,
                          QPoint(m_window->width() - 40, m_window->height() - 40));
        QTRY_VERIFY(!find("autoKeyboard"));
        QCOMPARE(focused(), "signatureText");
        type("k");
        QVERIFY(!find("autoKeyboard"));
        QCOMPARE(text("signatureText"), "Hi\nok");
        clickItem("signatureText");
        QTRY_VERIFY(find("autoKeyboard"));
        find("signatureText")->setProperty("text", "");

        // Above the keys are Copy and On Deck when something is chosen, and Paste
        // once something has been copied. Only off screen, so that running the
        // tests never touches the real clipboard.
        if (QGuiApplication::platformName() == "offscreen") {
            QGuiApplication::clipboard()->clear();
            QObject *signature = find("signatureText");
            signature->setProperty("text", "Lunch at noon");
            QVERIFY(visibleItem(m_window->contentItem(), "keyboardTools"));
            QVERIFY(!visibleItem(m_window->contentItem(), "keyboardTool-copy"));
            QVERIFY(!visibleItem(m_window->contentItem(), "keyboardTool-paste"));
            QVERIFY(QMetaObject::invokeMethod(signature, "selectAll"));
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-copy"));
            QVERIFY(visibleItem(m_window->contentItem(), "keyboardTool-deck"));
            // Touch keyboard stays among the keys.
            QVERIFY(!visibleItem(m_window->contentItem(), "keyboardTouch"));
            // Also for Copy, which needs the choice made.
            QTest::qWait(100);
            screenshot("keyboard-copy");
            clickVisible("keyboardTool-copy");
            QCOMPARE(QGuiApplication::clipboard()->text(), "Lunch at noon");
            QCOMPARE(focused(), "signatureText");
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-paste"));
            // Walked with the arrows, what is chosen stays: ⌫ takes it away, and
            // Paste puts it back.
            QVERIFY(QMetaObject::invokeMethod(find("autoKeyboard"), "begin"));
            QTRY_COMPARE(focused(), "autoKeyboard");
            QCOMPARE(signature->property("selectedText").toString(), "Lunch at noon");
            press(Qt::Key_Up);
            QCOMPARE(find("autoKeyboard")->property("row").toInt(), -1);
            clickVisible("key-back");
            QCOMPARE(text("signatureText"), "");
            QTRY_VERIFY(!visibleItem(m_window->contentItem(), "keyboardTool-copy"));
            // Paste is reached with the arrows and Enter too.
            press(Qt::Key_Up);
            QCOMPARE(find("autoKeyboard")->property("row").toInt(), -1);
            press(Qt::Key_Return);
            QCOMPARE(text("signatureText"), "Lunch at noon");
            // On Deck asks first, with what is chosen as the suggestion.
            QVERIFY(QMetaObject::invokeMethod(signature, "forceActiveFocus"));
            QVERIFY(QMetaObject::invokeMethod(signature, "selectAll"));
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-deck"));
            // Once the row is laid out again.
            QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-deck")->x() > 0);
            clickVisible("keyboardTool-deck");
            QTRY_VERIFY(visible("keyboardDeckSheet"));
            QCOMPARE(find("keyboardDeckInput")->property("text").toString(), "Lunch at noon");
            press(Qt::Key_Escape);
            QTRY_VERIFY(!visible("keyboardDeckSheet"));
            QTRY_COMPARE(focused(), "signatureText");
            signature->setProperty("text", "");
            QGuiApplication::clipboard()->clear();
        }

        // A field for numbers gets a small keyboard with only those.
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\n"
                          "TextInput { objectName: \"numberField\"; width: 200; height: 40;"
                          " inputMethodHints: Qt.ImhDigitsOnly }", QUrl());
        auto *numbers = qobject_cast<QQuickItem *>(component.create());
        QVERIFY(numbers);
        numbers->setParentItem(m_window->contentItem());
        numbers->forceActiveFocus();
        QTRY_VERIFY(find("autoKeyboard"));
        QTest::qWait(100); // Laid out.
        QObject *pad = find("autoKeyboard");
        QCOMPARE(pad->property("kind").toString(), "digits");
        QVERIFY(pad->property("width").toReal() < 400);
        QVERIFY(!visibleItem(m_window->contentItem(), "key-a"));
        QVERIFY(visibleItem(m_window->contentItem(), "keyboardTouch"));
        clickVisible("key-4");
        clickVisible("key-2");
        clickVisible("key-0");
        clickVisible("key-back");
        QCOMPARE(numbers->property("text").toString(), "42");
        // The field is high up, so the keyboard is at the bottom.
        QVERIFY(centreOf("autoKeyboard").y() > m_window->height() / 2);
        screenshot("keyboard-numbers");
        // Low down, it is at the top instead.
        numbers->setY(m_window->height() - 50);
        QTRY_VERIFY(centreOf("autoKeyboard").y() < m_window->height() / 2);
        delete numbers;
        QTRY_VERIFY(!find("autoKeyboard"));

        // Another program that waits for writing gets it in a window of its own.
        auto *others = m_engine.singletonInstance<OtherWindows *>("Albatross", "OtherWindows");
        QObject *shelf = find("keyboardWindow");
        QVERIFY(shelf);
        others->update(951, "browser", "Browser", true);
        QTRY_VERIFY(others->inFront());
        QVERIFY(!shelf->property("visible").toBool());
        // Its window never changes height while shown: under labwc that before it is
        // placed ends Albatross, and the session (layer_surface has never been configured).
        auto *keysWindow = qobject_cast<QQuickWindow *>(shelf);
        typing->setOutsideKind("letters");
        QTRY_VERIFY(shelf->property("visible").toBool());
        QObject *outside = find("keyboardOutside");
        // As high as the keys, Copy and Paste with them.
        QCOMPARE(keysWindow->height(),
                 qRound((outside->property("implicitHeight").toReal() + 16)
                        * shelf->property("unit").toReal()));
        screenshot("keyboard-outside", qobject_cast<QQuickWindow *>(shelf));
        QSignalSpy typed(typing, &Typing::typedOutside);
        QSignalSpy erased(typing, &Typing::erasedOutside);
        QSignalSpy entered(typing, &Typing::enteredOutside);
        const auto pressOutside = [outside](const char *key) {
            const QVariant entry = QVariantMap{{"key", key}, {"label", key}, {"units", 1}};
            QVERIFY(QMetaObject::invokeMethod(outside, "press", Q_ARG(QVariant, entry)));
        };
        pressOutside("a");
        pressOutside("back");
        pressOutside("enter");
        QCOMPARE(typed.size(), 1);
        QCOMPARE(typed.first().first().toString(), "a");
        QCOMPARE(erased.size(), 1);
        QCOMPARE(entered.size(), 1);
        // Copy above its keys, and Paste once something is copied: Ctrl+C and Ctrl+V
        // in the program. No On Deck, as what is chosen there is not told.
        auto *shelfWindow = qobject_cast<QQuickWindow *>(shelf);
        QVERIFY(visibleItem(shelfWindow->contentItem(), "keyboardTool-copy"));
        QVERIFY(!visibleItem(shelfWindow->contentItem(), "keyboardTool-deck"));
        QSignalSpy copying(typing, &Typing::copyingOutside);
        QSignalSpy pasting(typing, &Typing::pastingOutside);
        QVERIFY(QMetaObject::invokeMethod(outside, "pressHead", Q_ARG(QVariant, "copy")));
        QCOMPARE(copying.size(), 1);
        if (QGuiApplication::platformName() == "offscreen") {
            QGuiApplication::clipboard()->setText("Lunch");
            QTRY_VERIFY(typing->copied());
            QTRY_VERIFY(visibleItem(shelfWindow->contentItem(), "keyboardTool-paste"));
            QVERIFY(QMetaObject::invokeMethod(outside, "pressHead", Q_ARG(QVariant, "paste")));
            QCOMPARE(pasting.size(), 1);
            QGuiApplication::clipboard()->clear();
            QTRY_VERIFY(!typing->copied());
        }
        // The keyboard gets lower while shown, here without the row of Copy and
        // Paste: the window is hidden, made lower, and shown again.
        const int withTools = keysWindow->height();
        QSignalSpy shownOrHidden(keysWindow, &QWindow::visibleChanged);
        outside->setProperty("tools", false);
        QTRY_COMPARE(shownOrHidden.size(), 2);
        QVERIFY(keysWindow->isVisible());
        QVERIFY(keysWindow->height() < withTools);
        QCOMPARE(keysWindow->height(),
                 qRound((outside->property("implicitHeight").toReal() + 16)
                        * shelf->property("unit").toReal()));
        typing->setOutsideKind("phone");
        QCOMPARE(outside->property("kind").toString(), "phone");
        // A press in the program beside the field: it waits no longer.
        typing->setOutsideKind("");
        QVERIFY(!shelf->property("visible").toBool());
        others->remove(951);
        QTRY_VERIFY(!others->inFront());

        // Turned off on the keyboard itself: it goes, also over other programs, and it is
        // said where it is turned on again.
        QVERIFY(!find("keyboardOutside"));
        QVERIFY(QMetaObject::invokeMethod(find("signatureSheet"), "close"));
        QTRY_VERIFY(!isShown("signatureSheet"));
        closeWithEscape();
        backHome();
        dismissNotices();
        press(Qt::Key_Space);
        QVERIFY(visible("screenKeyboard"));
        clickItem("key-touch");
        QVERIFY(!prefs->property("screenKeyboard").toBool());
        QVERIFY(!typing->outside());
        QTRY_VERIFY(!visible("screenKeyboard"));
        QTRY_COMPARE(text("noticeCardText"),
                     "Turned off. Turn it on again in Settings, Devices, Keyboard.");
        press(Qt::Key_Escape);
        dismissNotices();
    }

    // Writing is chosen with a controller by Select on the keyboard on the screen, which makes
    // the arrows choose as Shift and the arrows do, and with a finger by a double tap on a
    // word and two handles to drag.
    void writingIsChosenWithAControllerAndAFinger()
    {
        QObject *prefs = singleton("Prefs");
        const bool offscreen = QGuiApplication::platformName() == "offscreen";
        // Nothing copied, so that there is no Paste above the keys.
        if (offscreen)
            QGuiApplication::clipboard()->clear();
        backHome();
        dismissNotices();
        prefs->setProperty("screenKeyboard", true);
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\n"
                          "TextInput { objectName: \"choiceField\"; x: 60; y: 140; width: 600;"
                          " height: 44; font.pixelSize: 28; text: \"Lunch at noon\" }", QUrl());
        auto *field = qobject_cast<QQuickItem *>(component.create());
        QVERIFY(field);
        // Taken away again, also when the test fails.
        const auto cleanup = qScopeGuard([field, prefs] {
            delete field;
            prefs->setProperty("screenKeyboard", false);
        });
        field->setParentItem(m_window->contentItem());
        field->forceActiveFocus();
        QTRY_VERIFY(find("autoKeyboard"));
        QObject *board = find("autoKeyboard");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-select"));
        QVERIFY(!visibleItem(m_window->contentItem(), "keyboardTool-copy"));

        // Walked with the arrows: Select, and then the arrows choose.
        field->setProperty("cursorPosition", 0);
        QVERIFY(QMetaObject::invokeMethod(board, "begin"));
        QTRY_COMPARE(focused(), "autoKeyboard");
        press(Qt::Key_Up);
        QCOMPARE(board->property("row").toInt(), -1);
        QVERIFY(find("keyboardTool-select")->property("selected").toBool());
        press(Qt::Key_Return);
        QVERIFY(board->property("choosing").toBool());
        for (int i = 0; i < 5; ++i)
            press(Qt::Key_Right);
        QCOMPARE(field->property("selectedText").toString(), "Lunch");
        // Copy comes, and the highlight stays on Select.
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "keyboardTool-copy"));
        QTRY_VERIFY(find("keyboardTool-select")->property("selected").toBool());
        QCOMPARE(board->property("row").toInt(), -1);
        // Down chooses to the end of a field of one line.
        press(Qt::Key_Down);
        QCOMPARE(field->property("selectedText").toString(), "Lunch at noon");
        for (int i = 0; i < 5; ++i)
            press(Qt::Key_Left);
        QCOMPARE(field->property("selectedText").toString(), "Lunch at");
        settle(100);
        screenshot("keyboard-select");
        // Enter on Select ends it, and the highlight goes to Copy.
        press(Qt::Key_Return);
        QVERIFY(!board->property("choosing").toBool());
        QTRY_VERIFY(find("keyboardTool-copy")->property("selected").toBool());
        press(Qt::Key_Left);
        QCOMPARE(field->property("selectedText").toString(), "Lunch at");
        if (offscreen) {
            press(Qt::Key_Return);
            QCOMPARE(QGuiApplication::clipboard()->text(), "Lunch at");
        }
        // Esc ends choosing, and only then puts the keyboard away.
        clickVisible("keyboardTool-select");
        QVERIFY(board->property("choosing").toBool());
        press(Qt::Key_Escape);
        QVERIFY(!board->property("choosing").toBool());
        QVERIFY(find("autoKeyboard"));

        // With a finger, without the keyboard on the screen: a double tap chooses the word.
        prefs->setProperty("screenKeyboard", false);
        QTRY_VERIFY(!find("autoKeyboard"));
        field->forceActiveFocus();
        field->setProperty("cursorPosition", 0);
        static QPointingDevice *finger = QTest::createTouchDevice();
        const auto pointAt = [field](int position) {
            QRectF place;
            QMetaObject::invokeMethod(field, "positionToRectangle", Q_RETURN_ARG(QRectF, place),
                                      Q_ARG(int, position));
            return field->mapToScene(QPointF(place.x() + 3, place.center().y())).toPoint();
        };
        const auto tap = [this](QPoint at) {
            QTest::touchEvent(m_window, finger).press(0, at);
            QTest::touchEvent(m_window, finger).release(0, at);
            QTest::qWait(60);
        };
        tap(pointAt(10));
        QCOMPARE(field->property("selectedText").toString(), "");
        tap(pointAt(10));
        QTRY_COMPARE(field->property("selectedText").toString(), "noon");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "choiceStart"));
        QVERIFY(visibleItem(m_window->contentItem(), "choiceEnd"));
        QVERIFY(visibleItem(m_window->contentItem(), "choiceCopy"));
        settle(100);
        screenshot("choosing-with-a-finger");
        // The start handle dragged to the start chooses all of it.
        QQuickItem *start = visibleItem(m_window->contentItem(), "choiceStart");
        QPoint from = start->mapToScene(QPointF(start->width() / 2, start->height() - 12)).toPoint();
        const int to = pointAt(0).x() - 2;
        QTest::touchEvent(m_window, finger).press(0, from);
        for (int x = from.x(); x > to; x -= 20)
            QTest::touchEvent(m_window, finger).move(0, QPoint(x, from.y()));
        QTest::touchEvent(m_window, finger).move(0, QPoint(to, from.y()));
        QTest::touchEvent(m_window, finger).release(0, QPoint(to, from.y()));
        QTRY_COMPARE(field->property("selectedText").toString(), "Lunch at noon");
        // The end, dragged back, chooses less.
        QQuickItem *end = visibleItem(m_window->contentItem(), "choiceEnd");
        from = end->mapToScene(QPointF(end->width() / 2, end->height() - 12)).toPoint();
        const int back = pointAt(5).x() - 3;
        QTest::touchEvent(m_window, finger).press(0, from);
        for (int x = from.x(); x > back; x -= 20)
            QTest::touchEvent(m_window, finger).move(0, QPoint(x, from.y()));
        QTest::touchEvent(m_window, finger).move(0, QPoint(back, from.y()));
        QTest::touchEvent(m_window, finger).release(0, QPoint(back, from.y()));
        QTRY_COMPARE(field->property("selectedText").toString(), "Lunch");
        // Copy above it.
        if (offscreen) {
            QQuickItem *copy = visibleItem(m_window->contentItem(), "choiceCopy");
            tap(copy->mapToScene(QPointF(copy->width() / 2, copy->height() / 2)).toPoint());
            QCOMPARE(QGuiApplication::clipboard()->text(), "Lunch");
            QTRY_VERIFY(!visibleItem(m_window->contentItem(), "choiceStart"));
            QGuiApplication::clipboard()->clear();
        }
        // A tap beside them puts them away.
        QTest::qWait(500);
        tap(pointAt(1));
        tap(pointAt(1));
        QTRY_COMPARE(field->property("selectedText").toString(), "Lunch");
        QTRY_VERIFY(visibleItem(m_window->contentItem(), "choiceStart"));
        QTest::qWait(500);
        tap(QPoint(m_window->width() / 2, m_window->height() - 60));
        QTRY_VERIFY(!visibleItem(m_window->contentItem(), "choiceStart"));
        backHome();
    }

    // The blocks of the chosen topic are listed under it at the side: chosen there, the page
    // goes to them, and the one in view is marked.
    void theBlocksOfATopicAreListedAtTheSide()
    {
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-About");
        QObject *settings = find("settings");
        QObject *page = find("settingsPage");
        QVERIFY(page);
        QTRY_VERIFY(visible("topicBlock-This computer"));
        QVERIFY(visible("topicBlock-Updates"));
        QVERIFY(visible("topicBlock-Storage"));
        QVERIFY(!visible("topicBlock-Background"));
        const int count = settings->property("blocks").toList().size();
        QVERIFY(count >= 3);
        QVERIFY(find("topicBlock-This computer")->property("shown").toBool());
        // Down goes through them, after the topic; the last is brought into view.
        for (int i = 0; i < count; ++i)
            press(Qt::Key_Down);
        QCOMPARE(settings->property("sideRow").toInt(), count - 1);
        QCOMPARE(settings->property("topic").toString(), "About");
        QTRY_VERIFY(page->property("contentY").toReal() > 0);
        QTRY_VERIFY(find("topicBlock-Storage")->property("shown").toBool());
        QVERIFY(!find("topicBlock-This computer")->property("shown").toBool());
        settle(300);
        screenshot("settings-blocks-at-the-side");
        // Up to the topic again goes to the top of the page.
        for (int i = 0; i < count; ++i)
            press(Qt::Key_Up);
        QCOMPARE(settings->property("sideRow").toInt(), -1);
        QTRY_COMPARE(page->property("contentY").toReal(), 0.0);
        // A block pressed at the side, and Right into it; one with nothing to choose keeps
        // the keyboard at the side.
        clickItem("topicBlock-Storage");
        QCOMPARE(focused(), "topicList");
        QTRY_VERIFY(page->property("contentY").toReal() > 0);
        clickItem("topicBlock-This computer");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "topicList");
        clickItem("topicBlock-Updates");
        press(Qt::Key_Right);
        QVERIFY(focused() != "topicList");
        QTRY_VERIFY(find("topicBlock-Updates")->property("shown").toBool());
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        clickItem("topicBlock-Storage");
        // Down from the last block is the next topic, whose blocks are listed instead.
        press(Qt::Key_Down);
        QTRY_VERIFY(settings->property("topic").toString() != "About");
        QTRY_VERIFY(!visible("topicBlock-Storage"));
        // A topic of a single block lists none.
        clickItem("topic-Devices");
        QTRY_COMPARE(settings->property("blocks").toList().size(), 0);
        // The last topic is brought into view at the side when it does not all fit.
        auto *last = qobject_cast<QQuickItem *>(find("topic-Search"));
        QVERIFY(last);
        QMetaObject::invokeMethod(find("topicList"), "forceActiveFocus");
        for (int i = 0; i < 40 && settings->property("topic").toString() != "Search"; ++i)
            press(Qt::Key_Down);
        QCOMPARE(settings->property("topic").toString(), "Search");
        QTRY_VERIFY(last->mapToScene({0, last->height()}).y() <= m_window->height());
        backHome();
    }

    void aTopicOfSettingsIsReachedFromTheSearch()
    {
        press(Qt::Key_Space);
        type("appear");
        QCOMPARE(find("result-0")->property("detail").toString(), "Settings");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "Appearance");
        QVERIFY(!visible("searchResults"));
        backHome();
    }

    // The titles inside the topics are found too: Keyboard is in Devices, Updates in About.
    void aTitleInsideSettingsIsReachedFromTheSearch()
    {
        press(Qt::Key_Space);
        type("keyboards");
        QCOMPARE(find("result-0")->property("title").toString(), "Keyboard");
        QCOMPARE(find("result-0")->property("detail").toString(), "Settings, Devices");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "Devices");
        backHome();

        press(Qt::Key_Space);
        type("updates");
        QCOMPARE(find("result-0")->property("title").toString(), "Updates");
        QCOMPARE(find("result-0")->property("detail").toString(), "Settings, About");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "About");
        // Its block is brought into view, not only its page.
        QTRY_VERIFY(find("settings")->property("blockShown").toBool());
        // And marked at the side.
        QTRY_VERIFY(find("topicBlock-Updates")->property("shown").toBool());
        settle(300);
        screenshot("search-updates");
        backHome();

        // Other words that people search with find the block, under its own name.
        const QList<QStringList> words = {
            { "patching", "Updates", "Settings, About" },
            { "gamepad", "Game controller", "Settings, Devices" },
            { "screen saver", "Screen", "Settings, Devices" },
            { "country", "Time zone", "Settings, Regional settings" },
            { "serial number", "Serial number", "Settings, About" },
            { "memory", "Memory", "Settings, About" },
            { "ram", "Memory", "Settings, About" },
            { "processor", "Processor", "Settings, About" },
            { "operating system", "OS", "Settings, About" },
            { "computer name", "Name", "Settings, About" },
            { "storage", "Storage", "Settings, About" },
        };
        for (const QStringList &word : words) {
            press(Qt::Key_Space);
            type(qPrintable(word[0]));
            QCOMPARE(find("result-0")->property("title").toString(), word[1]);
            QCOMPARE(find("result-0")->property("detail").toString(), word[2]);
            backHome();
        }
        // A row of a table brings its table into view.
        press(Qt::Key_Space);
        type("serial number");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Settings");
        QCOMPARE(find("settings")->property("topic").toString(), "About");
        QTRY_VERIFY(find("topicBlock-This computer")->property("shown").toBool());
        backHome();
    }

    // Every title that the search knows is written on the page that it points to.
    void theTitlesOfTheSearchAreOnTheirPages()
    {
        const auto source = [](const char *name) {
            QFile file(QStringLiteral(":/qt/qml/Albatross/") + QLatin1String(name));
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        const QString topics = source("topics.js");
        const QString pages = source("SettingsView.qml") + source("ProfileSettings.qml")
                              + source("SecurityControl.qml") + source("DeviceBoxes.qml")
                              + source("AccessibilityChoices.qml");
        QVERIFY(!topics.isEmpty());
        QVERIFY(!pages.isEmpty());
        const QRegularExpression entry(QStringLiteral(
                "\\{ name: \"([^\"]+)\", topic: \"([^\"]+)\"(?:, shows: \"([^\"]+)\")?"));
        int found = 0;
        for (auto match = entry.globalMatch(topics); match.hasNext();) {
            const QRegularExpressionMatch next = match.next();
            const QString name = next.captured(1);
            const QString shows = next.captured(3);
            // A row of a table is in the table by its name, in the block it shows.
            if (shows.isEmpty()) {
                QVERIFY2(pages.contains("title: \"" + name + "\""), qPrintable(name));
            } else {
                QVERIFY2(pages.contains("name: \"" + name + "\""), qPrintable(name));
                QVERIFY2(pages.contains("title: \"" + shows + "\""), qPrintable(shows));
            }
            ++found;
        }
        QVERIFY(found >= 20);
    }

    // Each file is a document of its own, open beside the others.
    void aFileIsOpenedFromTheSearch()
    {
        writeFile("walrus.txt", "the walrus");
        writeFile("narwhal.txt", "the narwhal");
        QVERIFY(QDir(m_root).mkpath("Walrus pictures"));
        press(Qt::Key_Space);
        type("walrus.t");
        // Files are looked for beside the search: Enter once the file is found.
        QTRY_COMPARE(text("result-0", "title"), "walrus.txt");
        press(Qt::Key_Return);
        QTRY_COMPARE(opened(), "Inks");
        QTRY_COMPARE(textDocument()->toPlainText(), "the walrus");

        // Home, with the walrus still open behind.
        homeKeepingItOpen();
        press(Qt::Key_Space);
        type("narwhal");
        QTRY_COMPARE(text("result-0", "title"), "narwhal.txt");
        press(Qt::Key_Return);
        QTRY_COMPARE(textDocument()->toPlainText(), "the narwhal");
        QCOMPARE(documentGroups().size(), 2);
        QCOMPARE(readFile("walrus.txt"), "the walrus");

        // A folder opens in Diggy.
        homeKeepingItOpen();
        press(Qt::Key_Space);
        type("walrus pic");
        QTRY_COMPARE(text("result-0", "title"), "Walrus pictures");
        press(Qt::Key_Return);
        QTRY_COMPARE(opened(), "Files and folders");
        QCOMPARE(m_window->property("shownKey").toString(), "files");
        QCOMPARE(find("files")->property("currentPath").toString(), m_root + "/Walrus pictures");
        closeDocuments();
        backHome();
    }

    // "New" gives an empty document beside the one that is open. Choosing the
    // app goes back to the one that is open.
    void aNewDocumentOpensBesideTheOpenOne()
    {
        const auto chooseNew = [this] {
            goTo("app-Inks");
            press(Qt::Key_Return);
            QTRY_VERIFY(find("fan-new"));
            press(Qt::Key_Return);
            QTRY_COMPARE(focused(), "editorText");
        };
        chooseNew();
        type("first words");
        homeKeepingItOpen();

        press(Qt::Key_Space);
        type("inks");
        press(Qt::Key_Return);
        QTRY_COMPARE(textDocument()->toPlainText(), "first words");
        homeKeepingItOpen();

        chooseNew();
        QTRY_COMPARE(textDocument()->toPlainText(), "");
        QCOMPARE(documentGroups().size(), 2);
        // Both are written when they are closed.
        closeDocuments();
        // Written beside the rest: under load, a moment later.
        const auto written = [this] {
            const QStringList made = QDir(m_root).entryList({"Untitled document*.docx"});
            return std::any_of(made.begin(), made.end(), [this](const QString &name) {
                return savedText(name).contains("first words");
            });
        };
        QTRY_VERIFY(written());
        backHome();
    }

    // Only an owner has the terminal, and a restricted profile only the apps that
    // come with Albatross. Only an owner handles the other profiles.
    void whatAProfileMayDoFollowsItsRole()
    {
        const QString base = m_outside + "/roles-test";
        QVERIFY(QDir().mkpath(base));
        const QByteArray home = qgetenv("HOME");
        qputenv("ALBATROSS_BASE_HOME", base.toLocal8Bit());
        Profiles profiles;
        QCOMPARE(profiles.create("Ada", "secret"), QString());
        QCOMPARE(profiles.create("Ben", "hidden", "secret"), QString());
        QCOMPARE(roleOf(profiles, "Ada"), "owner");
        QCOMPARE(roleOf(profiles, "Ben"), "user");
        const QString ada = idOf(profiles, "Ada");
        const QString ben = idOf(profiles, "Ben");

        QObject *account = find("account");
        QVERIFY(account);
        // Albatross starts again when somebody logs in; here it is only told.
        const auto loggedIn = [&](const QString &id) {
            qputenv("ALBATROSS_PROFILE", id.toLatin1());
            QVERIFY(QMetaObject::invokeMethod(account, "changed"));
            // Which on a Mac also turns the built-in browser on again.
            m_window->setProperty("embeddedBrowser", false);
            QTest::qWait(200);
        };
        auto *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        prefs->setProperty("flathub", true);

        loggedIn(ada);
        QTRY_VERIFY(find("app-Terminal") && find("app-Apps"));

        loggedIn(ben);
        QTRY_VERIFY(!find("app-Terminal"));
        QVERIFY(find("app-Apps"));
        QVERIFY(!profiles.owner());
        QVERIFY(!profiles.setRole(ada, "user", "hidden").isEmpty());
        QVERIFY(!profiles.remove(ada, "hidden").isEmpty());
        QVERIFY(!profiles.create("Cy", "hidden", "hidden").isEmpty());

        loggedIn(ada);
        QVERIFY(!profiles.setRole(ada, "user", "secret").isEmpty()); // Not one's own.
        QCOMPARE(profiles.setRole(ben, "restricted", "secret"), QString());
        loggedIn(ben);
        QTRY_VERIFY(!find("app-Apps"));
        QVERIFY(!find("app-Terminal"));
        QVERIFY(find("app-Files and folders"));
        // Of Regional settings only Spell check, among the languages on the computer.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickTopic("topic-Regional settings");
        QTRY_VERIFY(isShown("addSpellLanguage"));
        QVERIFY(!isShown("chooseTimeZone"));
        QVERIFY(!isShown("dateFormat"));
        clickInView("addSpellLanguage");
        QTRY_VERIFY(visible("spellLanguageSheet"));
        QVERIFY(!isShown("spellLanguage-de_DE"));
        QVERIFY(isShown("spellLanguageNone"));
        press(Qt::Key_Escape);
        QTRY_VERIFY(!visible("spellLanguageSheet"));
        closeWithEscape();

        // An owner who is not the first has the same rights, but the first one's
        // folder is never removed.
        loggedIn(ada);
        QCOMPARE(profiles.setRole(ben, "owner", "secret"), QString());
        loggedIn(ben);
        QTRY_VERIFY(find("app-Terminal"));
        QVERIFY(profiles.owner());
        QVERIFY(!profiles.remove(ada, "hidden").isEmpty());
        QCOMPARE(profiles.setRole(ada, "user", "hidden"), QString());
        QCOMPARE(roleOf(profiles, "Ada"), "user");

        prefs->setProperty("flathub", false);
        qunsetenv("ALBATROSS_PROFILE");
        QVERIFY(QMetaObject::invokeMethod(account, "changed"));
        m_window->setProperty("embeddedBrowser", false);
        qunsetenv("ALBATROSS_BASE_HOME");
        qputenv("HOME", home);
        QTest::qWait(200);
    }

    // What is typed goes to DuckDuckGo, here a stand-in, when that is turned on.
    void theSearchBoxSuggestsSearchesOnTheInternet()
    {
        QStringList asked;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            QTcpSocket *client = server.nextPendingConnection();
            connect(client, &QTcpSocket::readyRead, client, [&asked, client] {
                asked << QString::fromLatin1(client->readLine()).section(' ', 1, 1);
                const QByteArray body = "[\"gull\",[\"gulls\",\"gull c++\",\"c\",\"d\",\"e\",\"f\"]]";
                client->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
                              "Connection: close\r\nContent-Length: "
                              + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                client->disconnectFromHost();
            });
        });
        qputenv("ALBATROSS_SUGGEST_URL",
                QStringLiteral("http://127.0.0.1:%1/ac/").arg(server.serverPort()).toLatin1());

        press(Qt::Key_Space);
        type("g");
        QTest::qWait(700);
        QVERIFY(asked.isEmpty()); // One letter is not sent.
        type("ull");
        QTRY_VERIFY(find("result-4"));
        QVERIFY(!find("result-5"));
        QCOMPARE(asked, QStringList{"/ac/?type=list&q=gull"});
        QCOMPARE(find("result-0")->property("title").toString(), "gulls");
        screenshot("search-internet");

        // Choosing one opens what DuckDuckGo finds, in the browser.
        m_urls.clear();
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls, QStringList{"https://duckduckgo.com/?q=gull c%2B%2B"});
        backHome();

        // Under Search in Settings, Google can be chosen instead. The arrows
        // reach it from the switch above.
        auto *prefs = m_engine.singletonInstance<QObject *>("Albatross", "Prefs");
        clickApp("app-Settings");
        QTRY_VERIFY(find("topic-Search"));
        clickItem("topic-Search");
        press(Qt::Key_Right);
        QCOMPARE(focused(), "toggle-webSearch");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "choice-duckduckgo");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "choice-google");
        press(Qt::Key_Return);
        QCOMPARE(prefs->property("searchEngine").toString(), "google");
        QVERIFY(text("searchExplanation").contains("sent to Google"));
        // Above, a word is typed in a search box, and what is found comes under it.
        QTRY_VERIFY_WITH_TIMEOUT(find("searchExampleList")->property("opacity").toReal() == 1, 8000);
        QCOMPARE(text("searchExampleWord"), "search");
        screenshot("search-example");
        press(Qt::Key_Up);
        press(Qt::Key_Up);
        QCOMPARE(focused(), "toggle-webSearch");
        backHome();
        asked.clear();
        press(Qt::Key_Space);
        type("gull");
        QTRY_VERIFY(find("result-4"));
        QCOMPARE(asked, QStringList{"/ac/?client=firefox&ie=utf-8&oe=utf-8&q=gull"});
        m_urls.clear();
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        QTRY_COMPARE(m_urls, QStringList{"https://www.google.com/search?q=gull c%2B%2B"});
        backHome();

        // Turned off under Search in Settings, nothing is sent.
        clickApp("app-Settings");
        QTRY_VERIFY(find("topic-Search"));
        clickItem("topic-Search");
        clickItem("toggle-webSearch");
        QVERIFY(!prefs->property("webSearch").toBool());
        QVERIFY(!visible("choice-google"));
        backHome();
        asked.clear();
        press(Qt::Key_Space);
        type("gull");
        QTest::qWait(900);
        QVERIFY(asked.isEmpty());
        QVERIFY(!find("result-0"));
        press(Qt::Key_Escape);
        prefs->setProperty("webSearch", true);
        prefs->setProperty("searchEngine", "duckduckgo");
        qputenv("ALBATROSS_SUGGEST_URL", "none");
    }

    void theSearchBoxIsReachedWithTheArrowsAndTheMouse()
    {
        for (int i = 0; i < 6; ++i)
            press(Qt::Key_Up);
        QVERIFY(find("searchBox")->property("selected").toBool());
        QCOMPARE(find("appName")->property("text").toString(), "Search");
        press(Qt::Key_Down);
        QVERIFY(!find("searchBox")->property("selected").toBool());

        // A pointer that comes to rest there does not take the highlight, one
        // that moves on it does.
        const QPoint box = centreOf("searchBox");
        QTest::mouseMove(m_window, box + QPoint(0, 300));
        QTest::mouseMove(m_window, box);
        QTest::qWait(100);
        QVERIFY(!find("searchBox")->property("selected").toBool());
        QTest::mouseMove(m_window, box + QPoint(8, 2));
        QTRY_VERIFY(find("searchBox")->property("selected").toBool());

        clickApp("searchBox");
        QCOMPARE(focused(), "searchInput");
        type("tick");
        clickItem("result-0");
        QCOMPARE(opened(), "Tick Tock");
        backHome();

        // A click beside it closes it, and opens nothing.
        clickApp("searchBox");
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, centreOf("app-Files and folders"));
        QTest::qWait(200);
        QCOMPARE(opened(), "");
        QVERIFY(focused() != "searchInput");
    }

private:
    static QString idOf(const Profiles &profiles, const QString &name)
    {
        const QVariantList all = profiles.list();
        for (const QVariant &profile : all) {
            if (profile.toMap().value("name").toString() == name)
                return profile.toMap().value("id").toString();
        }
        return {};
    }

    static QString roleOf(const Profiles &profiles, const QString &name)
    {
        const QVariantList all = profiles.list();
        for (const QVariant &profile : all) {
            if (profile.toMap().value("name").toString() == name)
                return profile.toMap().value("role").toString();
        }
        return {};
    }

    // As when Home is chosen among the apps that are open.
    void homeKeepingItOpen()
    {
        const QVariantMap home{{"kind", "home"}};
        QVERIFY(QMetaObject::invokeMethod(m_window, "goTo", Q_ARG(QVariant, home)));
        QTest::qWait(200);
    }

    // Take a tour, under the ? of the document that is open: from the gear, by the keys.
    void documentTour()
    {
        QQuickItem *gear = visibleItem(m_window->contentItem(), "documentGear");
        QVERIFY(gear);
        gear->forceActiveFocus();
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Down);
        QTRY_COMPARE(focused(), "menu-tour");
        press(Qt::Key_Return);
    }

    // About the app, under the ? of the document that is open.
    void documentAbout()
    {
        QQuickItem *gear = visibleItem(m_window->contentItem(), "documentGear");
        QVERIFY(gear);
        gear->forceActiveFocus();
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "helpButton");
        press(Qt::Key_Down);
        QTRY_COMPARE(focused(), "menu-tour");
        clickVisible("menu-about");
    }

    void backHome()
    {
        QVERIFY(QMetaObject::invokeMethod(m_window, "goHome"));
        QTest::qWait(200);
    }
    // The window that has the keys: an app's own (AppWindow.qml), or else the one tried.
    QQuickWindow *keysWindow() const
    {
        auto *focus = qobject_cast<QQuickWindow *>(QGuiApplication::focusWindow());
        if (focus && focus != m_window && (focus->objectName().startsWith("appWindow-")
                                           || focus->objectName() == "hostWindow"))
            return focus;
        return m_window;
    }

    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::keyClick(keysWindow(), key, modifiers);
        QTest::qWait(100);
    }

    void type(const char *characters)
    {
        QQuickWindow *into = keysWindow();
        for (const char *c = characters; *c; ++c)
            QTest::keyClick(into, *c);
        QTest::qWait(100);
    }

    // Removes any selection and puts the cursor last. The key for this differs
    // between systems.
    void moveToEnd()
    {
        QObject *editor = find("editorText");
        QVERIFY(QMetaObject::invokeMethod(editor, "deselect"));
        editor->setProperty("cursorPosition", editor->property("length").toInt());
    }

    // Holds Esc long enough for the circle to close.
    // Esc held until the circle closes, with a shorter hold than the real 0.8 s, which
    // the tests of the hold itself keep. Where Esc closes at once, it is held 1.5 s.
    // The letter written in Inks early on (savesByItselfAndRenames), made here when the tests
    // run in parts and its part has not run (main, ALBATROSS_TEST_PART).
    QString letter()
    {
        const QString path = m_root + "/Letter.docx";
        if (!QFile::exists(path)) {
            QTextDocument made;
            made.setPlainText("Dear reader\nlastwords");
            QFile file(path);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(Docx::write(made));
                // Written before the tests' own documents, as in the whole run.
                file.setFileTime(QDateTime::currentDateTime().addSecs(-3600),
                                 QFileDevice::FileModificationTime);
            }
        }
        return path;
    }

    void closeWithEscape()
    {
        QObject *theme = m_engine.singletonInstance<QObject *>("Albatross", "Theme");
        const QVariant hold = theme->property("hold");
        theme->setProperty("hold", 150);
        const int done = theme->property("holdsDone").toInt();
        QTest::keyPress(m_window, Qt::Key_Escape);
        // Until the circle has closed, however busy the computer is; some Esc closes at once.
        QTest::qWaitFor([&] { return theme->property("holdsDone").toInt() > done; }, 1500);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        theme->setProperty("hold", hold);
        QTest::qWait(100);
    }

    void report(const char *chat, int count)
    {
        QVERIFY(QMetaObject::invokeMethod(find("squid"), "report", Q_ARG(QVariant, chat),
                                          Q_ARG(QVariant, count)));
        QTest::qWait(50);
    }

    // Turns the notices of WhatsApp and Messenger off or on in Settings, Notices, and
    // goes back home.
    void quietChats(bool quiet)
    {
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Notices");
        for (const char *chat : {"notice-whatsapp", "notice-messenger"}) {
            QTRY_VERIFY(find(chat));
            if (find(chat)->property("checked").toBool() == quiet) {
                // Perhaps below the edge of the page: with the keyboard.
                QVERIFY(QMetaObject::invokeMethod(find(chat), "forceActiveFocus"));
                press(Qt::Key_Return);
            }
            QCOMPARE(find(chat)->property("checked").toBool(), !quiet);
        }
        press(Qt::Key_Left);
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Lets the chats' notices come or not, which keeps them connected or not.
    void chatNotices(bool on)
    {
        for (const char *chat : {"whatsapp", "messenger", "telegram"}) {
            QVERIFY(QMetaObject::invokeMethod(singleton("Notices"), "allow", Q_ARG(QVariant, chat),
                                              Q_ARG(QVariant, on)));
        }
    }

    // Settings is open: the window of a device under Devices, and closing it again.
    void openDevice(const char *key)
    {
        clickItem("topic-Devices");
        clickItem(qPrintable(QStringLiteral("device-%1").arg(QLatin1String(key))));
        QTRY_VERIFY(visible("deviceSheet"));
    }
    void closeDevice()
    {
        clickItem("deviceDone");
        QTRY_VERIFY(!visible("deviceSheet"));
    }

    // Clicks Inks and waits for the small icons to arrive.
    void openFan()
    {
        clickApp("app-Inks");
        QTest::qWait(300);
        QVERIFY(visible("fan-new"));
    }

    // Moves the highlight on the home screen to an app.
    // Opens the window of a thing on deck and goes to where it is from.
    void openSource(const char *row)
    {
        // The source in the table is a link.
        clickItem(QString(row).replace("deck-", "source-").toLatin1().constData());
    }

    void openDeck()
    {
        clickApp("app-On Deck");
    }

    QObject *singleton(const char *name) { return m_engine.singletonInstance<QObject *>("Albatross", name); }

    // Takes away the notice that is shown, and those that wait behind it.
    // A mail of that subject is on deck, and not done.
    bool deckHas(const QString &title)
    {
        const QVariantList items = singleton("Deck")->property("items").toList();
        return std::any_of(items.cbegin(), items.cend(), [&title](const QVariant &item) {
            const QVariantMap map = item.toMap();
            return map.value("kind") == "mail" && map.value("title") == title
                   && !map.value("done").toBool();
        });
    }

    void dismissNotices()
    {
        QObject *notices = singleton("Notices");
        for (int i = 0; i < 10 && !notices->property("shown").isNull(); ++i)
            QVERIFY(QMetaObject::invokeMethod(notices, "dismiss"));
        QVERIFY(notices->property("shown").isNull());
    }

    void goTo(const char *objectName)
    {
        for (int i = 0; i < 20 && !find(objectName)->property("selected").toBool(); ++i)
            press(Qt::Key_Tab);
        QVERIFY(find(objectName)->property("selected").toBool());
    }

    // The settings file is written a moment after a change.
    bool settingsContain(const char *line)
    {
        return QTest::qWaitFor([&] {
            QFile file(m_outside + "/.config/albatross/settings.ini");
            return file.open(QIODevice::ReadOnly) && file.readAll().contains(line);
        }, 3000);
    }

    void clickItem(const char *objectName)
    {
        QVERIFY2(find(objectName), objectName);
        clickApp(objectName);
    }

    // A topic in Settings, after the list at the side is moved so that it is seen,
    // as with the wheel: on a small window the last ones are below the edge. The list
    // grows for a moment as the chosen topic's blocks are laid out under it, so it is
    // moved until the topic stays in view.
    void clickTopic(const char *objectName)
    {
        auto *row = qobject_cast<QQuickItem *>(find(objectName));
        QVERIFY2(row, objectName);
        QQuickItem *list = row->parentItem();
        while (list && !list->inherits("QQuickFlickable"))
            list = list->parentItem();
        QVERIFY(list);
        auto *content = list->property("contentItem").value<QQuickItem *>();
        QVERIFY(content);
        // Up to fifteen seconds: on a slow machine, with the tests in four parts at
        // once, the list may still be laid out (seen on GitHub, 2026-12-29).
        bool seen = false;
        QElapsedTimer waited;
        waited.start();
        while (!seen && waited.elapsed() < 15000) {
            const qreal top = row->mapToItem(content, QPointF(0, 0)).y();
            const qreal y = list->property("contentY").toReal();
            if (top < y)
                list->setProperty("contentY", top);
            else if (top + row->height() > y + list->height())
                list->setProperty("contentY", top + row->height() - list->height());
            QTest::qWait(50);
            const qreal shown = row->mapToItem(list, QPointF(0, 0)).y();
            seen = shown >= 0 && shown + row->height() <= list->height();
        }
        QVERIFY2(seen, objectName);
        clickItem(objectName);
    }

    // In Settings, Apps: the box of a store, then its main button (Set up, Turn off).
    void pressStore(const char *key)
    {
        clickItem(QByteArray("store-") + key);
        QTRY_VERIFY(visible("storeSheet"));
        QTest::qWait(250);
        clickItem("storeMain");
        QTRY_VERIFY(!visible("storeSheet"));
    }

    // Moves the page it is on, as with the wheel, until it is seen, and clicks it.
    void clickInView(const char *objectName)
    {
        auto *item = qobject_cast<QQuickItem *>(find(objectName));
        QVERIFY2(item, objectName);
        QList<QQuickItem *> pages;
        for (QQuickItem *up = item->parentItem(); up; up = up->parentItem()) {
            if (up->inherits("QQuickFlickable"))
                pages.append(up);
        }
        QVERIFY(!pages.isEmpty());
        // Each page it is in, from the nearest out, is scrolled until the item is seen
        // within it; a page may still grow or spring back while it is laid out.
        const auto seen = [&] {
            for (QQuickItem *page : pages) {
                const QRectF in = item->mapRectToItem(page, QRectF(0, 0, item->width(), item->height()));
                if (in.top() < 0 || in.bottom() > page->height())
                    return false;
            }
            const QPointF middle = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
            return m_window->contentItem()->contains(middle);
        };
        // Seen where it was a moment ago too: rows that are still being laid out above it
        // would push it away before the click.
        QPointF before(-1, -1);
        const auto still = [&] {
            const QPointF now = item->mapToScene(QPointF(0, 0));
            return now == std::exchange(before, now);
        };
        for (int tries = 0; tries < 30 && !(still() && seen()); ++tries) {
            for (QQuickItem *page : pages) {
                auto *content = page->property("contentItem").value<QQuickItem *>();
                const qreal top = item->mapToItem(content, QPointF(0, 0)).y();
                const qreal y = page->property("contentY").toReal();
                const qreal shown = std::min<qreal>(page->height(), m_window->height());
                if (top >= y && top + item->height() <= y + shown)
                    continue;
                const qreal most = std::max<qreal>(0, page->property("contentHeight").toReal()
                                                          - page->height());
                page->setProperty("contentY", std::clamp<qreal>(top - shown / 3, 0, most));
            }
            QTest::qWait(100);
        }
        clickItem(objectName);
    }

    void clickVisible(const char *objectName)
    {
        QQuickItem *item = visibleItem(m_window->contentItem(), objectName);
        QVERIFY2(item, objectName);
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier,
                          item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        QTest::qWait(200);
    }

    // What has this name inside the item called outer, as a window over an app that has
    // a field of the same name under it.
    QQuickItem *within(const char *outer, const char *objectName) const
    {
        auto *item = qobject_cast<QQuickItem *>(find(outer));
        return item ? findItem(item, objectName) : nullptr;
    }

    void clickWithin(const char *outer, const char *objectName)
    {
        QQuickItem *item = within(outer, objectName);
        QVERIFY2(item, objectName);
        QTest::mouseClick(item->window(), Qt::LeftButton, Qt::NoModifier,
                          item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        QTest::qWait(200);
    }

    // The text of what is seen with this name, as several apps have windows of the same kind.
    QString shownText(const char *objectName) const
    {
        QQuickItem *item = visibleItem(m_window->contentItem(), objectName);
        return item ? item->property("text").toString() : QString();
    }

    // Like findItem, but only what can be seen: several apps may be open, each
    // with a button of the same name.
    static QQuickItem *visibleItem(QQuickItem *item, const QString &objectName)
    {
        if (item->objectName() == objectName && item->isVisible())
            return item;
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = visibleItem(child, objectName))
                return found;
        }
        return nullptr;
    }

    void clickApp(const char *objectName)
    {
        // A notice lies over the corner for a few seconds, as it would for a person, who
        // would wait or put it away. Clicking what is under it puts it away first.
        const QPoint at = centreOf(objectName);
        auto *card = qobject_cast<QQuickItem *>(find("noticeCard"));
        auto *item = qobject_cast<QQuickItem *>(find(objectName));
        QQuickWindow *in = item && item->window() ? item->window() : m_window;
        if (card && card->isVisible() && card->opacity() > 0 && !QByteArray(objectName).startsWith("noticeCard")
                && card->window() == in && QRectF(card->mapToScene(QPointF(0, 0)), card->size()).contains(at))
            dismissNotices();
        QTest::mouseClick(in, Qt::LeftButton, Qt::NoModifier, at);
        QTest::qWait(200);
    }

    QPoint centreOf(const char *objectName) const
    {
        auto *item = qobject_cast<QQuickItem *>(find(objectName));
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

    // From the tree, up to the Create button above it.
    void toCreate()
    {
        // Up past the drives and On Deck.
        for (int i = 0; i < 6 && focused() != "createButton"; ++i)
            press(Qt::Key_Backtab);
        QCOMPARE(focused(), "createButton");
    }

    // From the tree: to Create, then Folder.
    void openDialog()
    {
        toCreate();
        press(Qt::Key_Return);
        press(Qt::Key_Return);
        QCOMPARE(focused(), "nameInput");
    }

    void createFolder(const char *name)
    {
        openDialog();
        type(name);
        press(Qt::Key_Return);
    }

    int currentIndex() const { return m_window->property("currentIndex").toInt(); }
    QString opened() const { return m_window->property("openedApp").toString(); }

    QString focused() const
    {
        const QQuickItem *item = keysWindow()->activeFocusItem();
        return item ? item->objectName() : QString();
    }

    // Finds an item by name, also among delegates, which are not QObject children.
    static QQuickItem *findItem(QQuickItem *item, const QString &objectName)
    {
        if (item->objectName() == objectName)
            return item;
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = findItem(child, objectName))
                return found;
        }
        return nullptr;
    }

    // All that are shown whose names begin so, among delegates too.
    static void findItems(QQuickItem *item, const QString &start, QList<QQuickItem *> *found)
    {
        if (!item->isVisible())
            return;
        if (item->objectName().startsWith(start))
            found->append(item);
        for (QQuickItem *child : item->childItems())
            findItems(child, start, found);
    }
    QList<QQuickItem *> findAll(const QString &start) const
    {
        QList<QQuickItem *> found;
        findItems(m_window->contentItem(), start, &found);
        return found;
    }

    QObject *find(const QString &objectName) const { return find(objectName.toUtf8().constData()); }
    QObject *find(const char *objectName) const
    {
        if (QObject *object = m_window->findChild<QObject *>(objectName))
            return object;
        if (QQuickItem *item = findItem(m_window->contentItem(), objectName))
            return item;
        // An app in a window of its own (AppWindow.qml).
        const auto windows = QGuiApplication::topLevelWindows();
        for (QWindow *one : windows) {
            auto *quick = qobject_cast<QQuickWindow *>(one);
            if (!quick || quick == m_window || !quick->isVisible())
                continue;
            if (QQuickItem *item = findItem(quick->contentItem(), objectName))
                return item;
        }
        return nullptr;
    }

    QString text(const char *objectName, const char *property = "text") const
    {
        const QObject *item = find(objectName);
        return item ? item->property(property).toString() : QString();
    }

    // Of what is on the screen: several apps have a tour and a welcome, hidden until asked for.
    QVariant ofShown(const char *objectName, const char *property) const
    {
        const QQuickItem *item = visibleItem(m_window->contentItem(), objectName);
        return item ? item->property(property) : QVariant();
    }

    bool visible(const char *objectName) const
    {
        const QObject *item = find(objectName);
        return item && item->property("visible").toBool();
    }

    QObject *doc() const { return find("document"); }

    // The editor of the document shown: others may be open, hidden. They are
    // looked for among what is drawn, as a view made in a Loader is not a child
    // of the window's content as an object.
    QObject *editorText() const
    {
        if (QQuickItem *shown = visibleItem(m_window->contentItem(), "editorText"))
            return shown;
        return find("editorText");
    }

    QTextDocument *textDocument() const
    {
        auto *wrapper = editorText()->property("textDocument").value<QQuickTextDocument *>();
        return wrapper->textDocument();
    }

    int cursorPosition() const { return editorText()->property("cursorPosition").toInt(); }

    // The documents of Inks and Cells that are open, each an app of its own.
    QStringList documentGroups() const
    {
        QStringList found;
        const QVariantList sessions = m_window->property("sessions").toList();
        for (const QVariant &session : sessions) {
            const QString group = session.toMap().value("group").toString();
            if (group.startsWith("inks:") || group.startsWith("cells:"))
                found << group;
        }
        return found;
    }

    // Closes them, which writes them.
    void closeDocuments()
    {
        for (const QString &group : documentGroups())
            QVERIFY(QMetaObject::invokeMethod(m_window, "closeApp", Q_ARG(QVariant, group)));
        QTest::qWait(100);
    }

    void writer(const char *method, bool argument)
    {
        QVERIFY(QMetaObject::invokeMethod(find("writer"), method,
                                          Q_ARG(QVariant, QVariant(argument))));
        QTest::qWait(100);
    }

    // Gives the open document a name through the window of the pencil.
    void setName(const char *name)
    {
        clickItem("renameDocument");
        QVERIFY(visible("renameSheet"));
        QCOMPARE(focused(), "renameName");
        find("renameName")->setProperty("text", name);
        clickItem("renameOk");
    }

    // The format of the first character of the given text.
    QTextCharFormat formatOf(const QString &part) const
    {
        QTextCursor cursor = textDocument()->find(part);
        cursor.setPosition(cursor.selectionStart() + 1);
        return cursor.charFormat();
    }

    bool isBold(const QString &part) const { return formatOf(part).fontWeight() >= QFont::Bold; }

    // A file of the system's, as the tests have it.
    void writeSystemFile(const QString &name, const QByteArray &content)
    {
        const QString path = m_home.path() + "/system/" + name;
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    void writeFile(const QString &name, const QByteArray &content)
    {
        QFile file(m_root + '/' + name);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QString readFile(const QString &name) const
    {
        QFile file(m_root + '/' + name);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    // What a cell of the open spreadsheet shows.
    QString shown(int row, int column) const { return shownIn(find("spreadsheet"), row, column); }

    static QString shownIn(QObject *sheet, int row, int column)
    {
        QString result;
        QMetaObject::invokeMethod(sheet, "display", Q_RETURN_ARG(QString, result), Q_ARG(int, row),
                                  Q_ARG(int, column));
        return result;
    }

    static void call(QObject *sheet, int row, int column, const QString &text)
    {
        QMetaObject::invokeMethod(sheet, "set", Q_ARG(int, row), Q_ARG(int, column), Q_ARG(QString, text));
    }

    QObject *newSpreadsheet()
    {
        QQmlComponent component(&m_engine);
        component.setData("import Albatross\nSpreadsheet {}", QUrl());
        return component.create();
    }

    // The text of a saved document, and with its formatting.
    QString savedText(const QString &name) const { return savedDocument(name, false); }
    QString savedHtml(const QString &name) const { return savedDocument(name, true); }
    QString savedDocument(const QString &name, bool html) const
    {
        QFile file(m_root + '/' + name);
        QTextDocument document;
        document.setDefaultFont(QFont("Arial", 14));
        if (!file.open(QIODevice::ReadOnly) || !Docx::read(file.readAll(), &document))
            return QString();
        return html ? document.toHtml() : document.toPlainText();
    }

    // What has been typed in a cell of a saved spreadsheet.
    QString savedCell(const QString &name, int row, int column)
    {
        QScopedPointer<QObject> sheet(newSpreadsheet());
        QString error, result;
        QMetaObject::invokeMethod(sheet.data(), "load", Q_RETURN_ARG(QString, error),
                                  Q_ARG(QString, m_root + '/' + name));
        QMetaObject::invokeMethod(sheet.data(), "input", Q_RETURN_ARG(QString, result),
                                  Q_ARG(int, row), Q_ARG(int, column));
        return result;
    }

    QVariant cellHas(const char *cell, const char *property) const
    {
        return find(cell)->property(property);
    }

    void newSheetFromHome()
    {
        clickApp("app-Cells");
        QTest::qWait(300);
        clickApp("fan-new");
        QTRY_COMPARE(focused(), "cellGrid");
    }

    // Opens the list of kinds of file in the window of the pencil and moves one
    // step up or down in it.
    void chooseKind(Qt::Key step)
    {
        QVERIFY(QMetaObject::invokeMethod(find("renameKind"), "forceActiveFocus"));
        press(Qt::Key_Down);
        press(step);
        press(Qt::Key_Return);
    }

    QVariantList trashed() const
    {
        QVariantList result;
        QObject *model = find("files")->property("folderModel").value<QObject *>();
        QMetaObject::invokeMethod(model, "trashed", Q_RETURN_ARG(QVariantList, result));
        return result;
    }

    void dragBetween(const QPoint &from, const QPoint &to)
    {
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; ++step) {
            QTest::mouseMove(m_window, from + (to - from) * step / 10);
            QTest::qWait(20);
        }
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, to);
        QTest::qWait(200);
    }

    // The browser is sent back to this computer from the sign-in page that was opened last,
    // with a code from the company, and with the right state unless another is given.
    // Gives the page that is shown there then.
    // Email accounts, without going through Settings.
    void addMail(const QString &name, const QString &service)
    {
        QVariant key;
        QVERIFY(QMetaObject::invokeMethod(singleton("Mails"), "nextKey", Q_RETURN_ARG(QVariant, key)));
        QVERIFY(QMetaObject::invokeMethod(singleton("Mails"), "add", Q_ARG(QVariant, key),
                                          Q_ARG(QVariant, name), Q_ARG(QVariant, service)));
    }

    QVariantList mailAccounts()
    {
        return singleton("Mails")->property("list").toList();
    }

    // What the account with this name is kept under.
    QString mailKey(const QString &name)
    {
        for (const QVariant &account : mailAccounts()) {
            if (account.toMap().value("name") == name)
                return account.toMap().value("key").toString();
        }
        return {};
    }

    void removeAllMail()
    {
        for (const QVariant &account : mailAccounts()) {
            const QVariant key = account.toMap().value("key");
            Accounts::remove(key.toString());
            QVERIFY(QMetaObject::invokeMethod(singleton("Mails"), "remove", Q_ARG(QVariant, key)));
        }
    }

    QByteArray browserComesBack(const QByteArray &code, const QByteArray &state = {})
    {
        const QUrlQuery asked{QUrl(m_urls.last())};
        return browse("/?code=" + code + "&state="
                      + (state.isEmpty() ? asked.queryItemValue("state").toLatin1() : state));
    }

    // What the browser gets from the address it was sent back to.
    QByteArray browse(const QByteArray &target)
    {
        const QUrl home(QUrlQuery(QUrl(m_urls.last())).queryItemValue("redirect_uri",
                                                                      QUrl::FullyDecoded));
        QTcpSocket socket;
        QByteArray answer;
        connect(&socket, &QTcpSocket::readyRead, &socket, [&] { answer += socket.readAll(); });
        socket.connectToHost(QHostAddress::LocalHost, quint16(home.port()));
        if (!socket.waitForConnected(2000))
            return {};
        socket.write("GET " + target + " HTTP/1.1\r\nHost: x\r\n\r\n");
        QTest::qWait(300);
        return answer;
    }

    // Where the button on that page leads.
    static QByteArray buttonOn(const QByteArray &page)
    {
        return page.mid(page.indexOf("href=\"") + 6).split('"').first();
    }

    // Whether some item of this name can be seen and says this. There is one
    // sign-in form for each mail service.
    bool isShown(const char *objectName, const QString &words = {}) const
    {
        QList<QQuickItem *> waiting{m_window->contentItem()};
        while (!waiting.isEmpty()) {
            QQuickItem *item = waiting.takeFirst();
            if (item->objectName() == objectName && item->isVisible()
                    && (words.isNull() || item->property("text").toString() == words))
                return true;
            waiting += item->childItems();
        }
        return false;
    }

    void clearText(const char *objectName)
    {
        QVERIFY2(find(objectName), objectName);
        find(objectName)->setProperty("text", QString());
    }

    // Drags with the mouse from an item to a point, in several steps.
    void drag(const char *objectName, const QPoint &to)
    {
        const QPoint from = centreOf(objectName) - QPoint(100, 0);
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; ++step) {
            QTest::mouseMove(m_window, from + (to - from) * step / 10);
            QTest::qWait(20);
        }
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, to);
        QTest::qWait(200);
    }

    // The item with the given file name, as shown in the folder tree.
    static QQuickItem *findText(QQuickItem *item, const QString &fileName)
    {
        if (item->property("fileName").toString() == fileName)
            return item;
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = findText(child, fileName))
                return found;
        }
        return nullptr;
    }

    // The real script for the volume, with a stand-in for the sound server's
    // program: 40 percent, and on. Gives back what PATH was.
    QByteArray standInForWpctl()
    {
        const QString base = m_home.path() + "/sound";
        QDir(base).removeRecursively();
        QDir().mkpath(base);
        QFile script(base + "/wpctl");
        if (!script.open(QIODevice::WriteOnly))
            qFatal("no stand-in for wpctl");
        script.write("#!/bin/sh\n"
                     "cd '" + base.toUtf8() + "'\n"
                     "level=$(cat level 2>/dev/null || echo 40)\n"
                     "case \"$*\" in\n"
                     "*'5%+') echo $((level + 5)) > level ;;\n"
                     "*'5%-') echo $((level - 5)) > level ;;\n"
                     "set-volume*'%') echo \"$3\" | tr -d % > level ;;\n"
                     "*'set-mute'*toggle) touch muted ;;\n"
                     "*'set-mute'*' 1') touch muted ;;\n"
                     "*'set-mute'*) rm -f muted ;;\n"
                     "get-volume*) echo $level | awk '{ printf \"Volume: %.2f\", $1 / 100 }'; "
                     "if [ -e muted ]; then printf ' [MUTED]'; fi; echo ;;\n"
                     "esac\n");
        script.close();
        script.setPermissions(QFile::ReadOwner | QFile::ExeOwner);
        const QByteArray path = qgetenv("PATH");
        qputenv("PATH", base.toLocal8Bit() + ':' + path);
        qputenv("ALBATROSS_VOLUME", ALBATROSS_SOURCE "/distro/package/volume");
        return path;
    }

    // Saves pictures when ALBATROSS_SCREENSHOTS names a folder.
    // Waits for what moves to come to rest, before a screenshot: only when they are taken.
    static void settle(int ms)
    {
        if (!qEnvironmentVariableIsEmpty("ALBATROSS_SCREENSHOTS"))
            QTest::qWait(ms);
    }

    void screenshot(const char *name, QQuickWindow *window = nullptr)
    {
        const QString folder = qEnvironmentVariable("ALBATROSS_SCREENSHOTS");
        if (!folder.isEmpty())
            (window ? window : keysWindow())->grabWindow().save(folder + '/' + name + ".png");
    }

    QTemporaryDir m_home;
    QString m_root;
    QString m_outside;
    QStringList m_urls;
    QQmlApplicationEngine m_engine;
    QQuickWindow *m_window = nullptr;
    // Albatross's own window, which some tests swap for another in m_window.
    QQuickWindow *m_main = nullptr;
};

// The tests in parts that run at the same time, each in a program of its own
// (CMakeLists.txt, ctest -j4): ALBATROSS_TEST_PART "2/4" runs the second of four.
// A part is the tests in the order they are written, from the one named here to the
// one before the next part's, so a new test goes with those around it.
namespace {
// Chosen 2026-12-29 so that the parts take about as long, some 3.5 minutes each.
const char *const partStarts[] = {"theNameOfTheProcessorIsMadeShort",
                                  "textIsInPagesAndTitlesAreNumbered",
                                  "dropboxAndGoogleDriveSignIn",
                                  "greetdIsGivenTheCodeWhenAskedForIt"};

QStringList testsOfPart(const QString &part)
{
    const int which = part.section(u'/', 0, 0).toInt();
    const int parts = part.section(u'/', 1, 1).toInt();
    if (parts != int(std::size(partStarts)) || which < 1 || which > parts)
        qFatal("ALBATROSS_TEST_PART is 1/%d to %d/%d, not %s", int(std::size(partStarts)),
               int(std::size(partStarts)), int(std::size(partStarts)), qPrintable(part));
    QStringList all;
    const QMetaObject &meta = ShellTest::staticMetaObject;
    for (int i = meta.methodOffset(); i < meta.methodCount(); ++i) {
        const QMetaMethod method = meta.method(i);
        const QString name = QString::fromLatin1(method.name());
        if (method.methodType() != QMetaMethod::Slot || method.access() != QMetaMethod::Private
                || method.parameterCount() != 0 || name.endsWith(QLatin1String("_data"))
                || name == QLatin1String("initTestCase") || name == QLatin1String("cleanupTestCase")
                || name == QLatin1String("init") || name == QLatin1String("cleanup"))
            continue;
        all << name;
    }
    QList<qsizetype> starts;
    for (const char *start : partStarts) {
        const qsizetype at = all.indexOf(QLatin1String(start));
        if (at < 0)
            qFatal("The part that begins with %s has no such test", start);
        starts << at;
    }
    starts << all.size();
    return all.mid(starts.at(which - 1), starts.at(which) - starts.at(which - 1));
}
} // namespace

int main(int argc, char *argv[])
{
    QTest::Internal::callInitMain<ShellTest>();
    QTEST_MAIN_SETUP()
    ShellTest test;
    QTEST_SET_MAIN_SOURCE_PATH
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    const QString part = qEnvironmentVariable("ALBATROSS_TEST_PART");
    if (!part.isEmpty())
        arguments << testsOfPart(part);
    return QTest::qExec(&test, arguments);
}
#include "tst_shell.moc"
