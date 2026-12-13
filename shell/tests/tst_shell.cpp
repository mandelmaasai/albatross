#include <QClipboard>
#include <QCursor>
#include <QScreen>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QMimeData>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickTextDocument>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextList>
#include <QtQml/qqmlextensionplugin.h>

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
        QVERIFY(m_home.isValid());
        m_root = QFileInfo(m_home.path()).canonicalFilePath();
        qputenv("HOME", m_root.toLocal8Bit());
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

        QDesktopServices::setUrlHandler("https", this, "openUrl");
        m_engine.loadFromModule("Albatross", "Main");
        QVERIFY(!m_engine.rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine.rootObjects().first());
        QVERIFY(m_window);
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
    }

    void cleanupTestCase() { QDesktopServices::unsetUrlHandler("https"); }

    // --- Home screen ---

    void theLogoIsOnBlurredBackground()
    {
        // Near the top of the circle, above the logo.
        const QPoint glass = centreOf("logo") - QPoint(0, 74);
        QTRY_VERIFY(m_window->grabWindow().pixelColor(glass).isValid());
        QVERIFY(find("frost")->property("source").toUrl().toString().endsWith("background-aurora.jpg"));
        QTest::qWait(300);
        const QColor blurred = m_window->grabWindow().pixelColor(glass);
        find("frost")->setProperty("visible", false);
        QTest::qWait(300);
        const QColor bare = m_window->grabWindow().pixelColor(glass);
        find("frost")->setProperty("visible", true);
        QVERIFY(blurred != bare);
    }

    void arrowsMoveAlongTheRing()
    {
        screenshot("home");
        press(Qt::Key_Right);
        QCOMPARE(currentIndex(), 1);
        press(Qt::Key_Left);
        press(Qt::Key_Left);
        QCOMPARE(currentIndex(), 12);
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
        QTest::qWait(600);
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
        QTest::qWait(700);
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
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, centreOf("app-Diggy"));
        QTRY_COMPARE(focused(), "folderTree");
        QCOMPARE(opened(), "Diggy");
        closeWithEscape();
        QCOMPARE(opened(), "");
        // Back to Web, where the next test counts from.
        while (currentIndex() != 0)
            press(Qt::Key_Tab);
    }

    // --- Diggy ---

    void diggyOpensWithTheTreeFocused()
    {
        goTo("app-Diggy");
        press(Qt::Key_Return);
        QCOMPARE(opened(), "Diggy");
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
        QTest::qWait(500);
        screenshot("files");
    }

    void refusesBadNames()
    {
        press(Qt::Key_Left); // Up to Documents.
        press(Qt::Key_Left); // Collapse Documents.
        press(Qt::Key_Up);   // Home, where notes.txt is.
        for (const char *name : {"notes.txt", "a/b", ".hidden", "  "}) {
            openDialog();
            type(name);
            press(Qt::Key_Return);
            QCOMPARE(focused(), "nameInput");
            QVERIFY2(!text("errorText").isEmpty(), name);
            press(Qt::Key_Escape);
            QCOMPARE(opened(), "Diggy");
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
        QVERIFY(QFile::exists(m_root + "/Untitled document.html"));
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

    // There is no save button: text is written by itself, and a new name applies
    // when the name has been typed.
    void savesByItselfAndRenames()
    {
        QVERIFY(!find("saveButton"));
        QTRY_VERIFY_WITH_TIMEOUT(readFile("Untitled document.html").contains("world"), 3000);
        QTRY_VERIFY(!doc()->property("modified").toBool());

        setName("Letter");
        QVERIFY(QMetaObject::invokeMethod(find("writer"), "rename"));
        QVERIFY(QFile::exists(m_root + "/Letter.html"));
        QVERIFY(!QFile::exists(m_root + "/Untitled document.html"));

        writeFile("Taken.html", "other");
        setName("Taken");
        QVERIFY(QMetaObject::invokeMethod(find("writer"), "rename"));
        QVERIFY(text("saveStatus").contains("already"));
        QCOMPARE(readFile("Taken.html"), "other");
        setName("Letter");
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
        QVERIFY(readFile("Letter.html").contains("data:image/"));
        QTest::qWait(300);
        screenshot("writer");
    }

    void leavingSavesWithoutAsking()
    {
        moveToEnd();
        type(" lastwords");
        closeWithEscape(); // Sooner than the automatic save.
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QVERIFY(readFile("Letter.html").contains("lastwords"));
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
        QTRY_VERIFY_WITH_TIMEOUT(readFile("Untitled document.html").contains("first words"), 3000);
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
        clickApp("app-Diggy");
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

        QTRY_VERIFY(find("more-Old name.html"));
        QTest::qWait(300);
        clickItem("more-Old name.html");
        QTRY_COMPARE(focused(), "menuRename");
        screenshot("row-menu");
        clickItem("menuSelect"); // Marked things are handled from the top bar.
        QTRY_VERIFY(visible("renameButton"));
        QVERIFY(visible("moveButton"));
        QVERIFY(visible("deleteButton"));
        screenshot("marked");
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

        QTRY_VERIFY(find("more-New name.html"));
        clickItem("more-New name.html");
        clickItem("menuDelete");
        QTRY_COMPARE(focused(), "keepFilesButton");
        press(Qt::Key_Escape);
        QVERIFY(QFile::exists(m_root + "/Desk/New name.html"));
        clickItem("more-New name.html");
        clickItem("menuDelete");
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
        QTRY_VERIFY(find("more-Move me.html"));
        QTest::qWait(300);
        clickItem("more-Move me.html");
        clickItem("menuMove");
        QTRY_COMPARE(focused(), "target-Hard drive");
        screenshot("move");
        clickItem("target-Pictures");
        QTRY_VERIFY(QFile::exists(m_root + "/Pictures/Move me.html"));
        QVERIFY(!QFile::exists(m_root + "/Desk/Move me.html"));

        // With the keyboard only: Space opens the menu, F2 renames.
        writeFile("Desk/Keys.html", "k");
        QTRY_VERIFY(find("row-Keys.html"));
        QTest::qWait(300);
        QObject *list = find("fileList");
        QVERIFY(QMetaObject::invokeMethod(list, "forceActiveFocus"));
        while (find("fileList")->property("currentItem").value<QObject *>()->objectName() != "row-Keys.html")
            press(Qt::Key_Down);
        for (const bool selected : {true, false}) {
            press(Qt::Key_Space);
            QCOMPARE(focused(), "menuRename");
            press(Qt::Key_Backtab);
            QCOMPARE(focused(), "menuDeck");
            press(Qt::Key_Backtab);
            QCOMPARE(focused(), "menuSelect");
            press(Qt::Key_Return);
            QCOMPARE(visible("moveButton"), selected);
        }
        press(Qt::Key_F2);
        QTRY_COMPARE(focused(), "nameInput");
        press(Qt::Key_Escape);

        // Onto a folder in the list, and onto a folder in the tree.
        QTRY_VERIFY(find("row-Drag me.html"));
        QTest::qWait(300);
        drag("row-Drag me.html", centreOf("row-Inner"));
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

    void cloudDrivesAreAddedAndShown()
    {
        QObject *view = find("files");
        QVERIFY(!find("tab-onedrive"));
        clickItem("addDrive");
        QTRY_COMPARE(focused(), "drive-onedrive");
        press(Qt::Key_Return);
        QVERIFY(settingsContain("onedrive=true"));
        screenshot("add-drive");
        press(Qt::Key_Escape); // Closes the list, not Diggy.
        QCOMPARE(opened(), "Diggy");

        QTRY_VERIFY(find("tab-onedrive"));
        QTest::qWait(200);
        // The tabs with the keyboard: from "+" back to the albatross, and forward again.
        QCOMPARE(focused(), "addDrive");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "tab-onedrive");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "tab-harddrive");
        press(Qt::Key_Backtab);
        QCOMPARE(focused(), "homeButton");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "tab-harddrive");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "tab-onedrive");
        press(Qt::Key_Return);
        QCOMPARE(view->property("drive").toString(), "onedrive");
        press(Qt::Key_Tab);
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "homeButton"); // Nothing hidden takes the keyboard.
        clickItem("tab-harddrive");
        clickItem("tab-onedrive");
        QCOMPARE(view->property("drive").toString(), "onedrive");
        QVERIFY(!visible("fileList"));
        QVERIFY(!visible("createButton"));
        screenshot("drive");
        clickItem("tab-harddrive");
        QCOMPARE(view->property("drive").toString(), "");
        QVERIFY(visible("fileList"));
        closeWithEscape();

        // The same drives are handled in Settings.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Drives");
        QVERIFY(find("toggle-onedrive")->property("checked").toBool());
        screenshot("settings-drives");
        clickItem("toggle-onedrive");
        QVERIFY(settingsContain("onedrive=false"));
        press(Qt::Key_Left);
        closeWithEscape();
        clickApp("app-Diggy");
        QTRY_COMPARE(focused(), "folderTree");
        QVERIFY(!find("tab-onedrive"));
        closeWithEscape();
        QCOMPARE(opened(), "");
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
        QTRY_VERIFY_WITH_TIMEOUT(readFile("Untitled spreadsheet.csv").contains("apples"), 3000);
        QCOMPARE(readFile("Untitled spreadsheet.csv"), "12\n\"3,5\"\n=A1+A2\n=SUM(A1:A3)*2\napples\n");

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
        QTest::qWait(200);
        screenshot("cells");
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(readFile("Untitled spreadsheet.csv").contains("=SUM(A1:A3)*2,7"));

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

        // Just below numbers, adding them is offered ready made.
        clickItem("functionsButton");
        QVERIFY(visible("functionWindow"));
        QCOMPARE(focused(), "fn-SUM");
        screenshot("functions");
        press(Qt::Key_Return);
        QCOMPARE(text("formulaPreview"), "=SUM(A1:A3)");
        QCOMPARE(focused(), "fnInsert");
        press(Qt::Key_Return);
        QCOMPARE(shown(3, 0), "15");
        QCOMPARE(focused(), "cellGrid");

        // Elsewhere the cells are marked by tapping the first and the last.
        clickItem("cell-C1");
        clickItem("functionsButton");
        clickItem("fn-AVERAGE");
        clickItem("pick-cells");
        QVERIFY(!visible("functionWindow"));
        clickItem("cell-A1");
        clickItem("cell-A3");
        QCOMPARE(text("pickedRange"), "Marked: A1:A3");
        screenshot("picking");
        clickItem("pickDone");
        screenshot("function-form");
        clickItem("fnInsert");
        QCOMPARE(shown(0, 2), "5");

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
        clickItem("pick-cells");
        press(Qt::Key_Escape); // Gives up the marking, not the spreadsheet.
        QVERIFY(visible("functionWindow"));
        QCOMPARE(opened(), "Cells");
        clickItem("pick-cells");
        for (int i = 0; i < 4; ++i)
            press(Qt::Key_Left);
        press(Qt::Key_Return);
        press(Qt::Key_Down);
        press(Qt::Key_Down);
        press(Qt::Key_Return);
        press(Qt::Key_Return);
        QCOMPARE(focused(), "fnInsert");
        press(Qt::Key_Return);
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

    // --- Squid and Settings ---

    void squidStartsWithoutAnyChats()
    {
        closeWithEscape(); // Leave the document.
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "openSettings");
        screenshot("squid-empty");
        QVERIFY(!find("tab-whatsapp"));
        press(Qt::Key_Return); // Straight to the right page in Settings.
        QTRY_COMPARE(focused(), "topicList");
        QCOMPARE(find("settings")->property("topic").toString(), "Squid");
    }

    void aChatTurnedOnInSettingsGetsATab()
    {
        press(Qt::Key_Right);
        QTRY_COMPARE(focused(), "toggle-whatsapp");
        press(Qt::Key_Return);
        QVERIFY(find("toggle-whatsapp")->property("checked").toBool());
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "toggle-messenger");
        press(Qt::Key_Space);
        QVERIFY(settingsContain("whatsapp=true"));
        QVERIFY(settingsContain("messenger=true"));
        screenshot("settings-squid");
        press(Qt::Key_Left);
        QCOMPARE(focused(), "topicList");
        closeWithEscape();

        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "tab-whatsapp");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "tab-messenger");
        press(Qt::Key_Return);
        QCOMPARE(find("squid")->property("current").toString(), "messenger");
        screenshot("squid");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    void plusAddsAndRemovesChats()
    {
        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "tab-whatsapp");
        clickItem("addChat");
        QTRY_COMPARE(focused(), "add-whatsapp");
        press(Qt::Key_Down);
        QCOMPARE(focused(), "add-telegram");
        press(Qt::Key_Return);
        QVERIFY(settingsContain("telegram=true"));
        screenshot("add-chat");
        press(Qt::Key_Escape); // A short press closes the list, not Squid.
        QTRY_COMPARE(focused(), "tab-telegram");
        QCOMPARE(opened(), "Squid");
        QCOMPARE(find("squid")->property("current").toString(), "telegram");

        clickItem("addChat");
        clickItem("add-telegram");
        clickItem("addDone");
        QVERIFY(!find("tab-telegram"));
        QTRY_COMPARE(focused(), "tab-whatsapp");
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // The chat pages themselves are not loaded here, so their counts are given.
    // --- Robin Email ---

    void mailServicesAreAddedAndShown()
    {
        clickApp("app-Robin Email");
        QTRY_COMPARE(opened(), "Robin Email");
        QTRY_COMPARE(focused(), "openSettings");
        QVERIFY(!find("tab-gmail"));
        screenshot("robin-empty");

        clickItem("addMail");
        QTRY_COMPARE(focused(), "add-gmail");
        press(Qt::Key_Return);
        QVERIFY(settingsContain("gmail=true"));
        screenshot("add-mail");
        press(Qt::Key_Escape); // Closes the list, not Robin.
        QCOMPARE(opened(), "Robin Email");
        QTRY_COMPARE(focused(), "tab-gmail");
        QCOMPARE(find("robin")->property("current").toString(), "gmail");
        screenshot("robin");
        closeWithEscape();
        QCOMPARE(opened(), "");

        // The same accounts are handled in Settings.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Robin Email");
        QVERIFY(find("toggle-gmail")->property("checked").toBool());
        screenshot("settings-mail");
        clickItem("toggle-gmail");
        QVERIFY(settingsContain("gmail=false"));
        press(Qt::Key_Left);
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // --- On Deck ---

    void thingsFromDiggyMailAndNotesAreOnDeck()
    {
        QVERIFY(QDir(m_root).mkpath("Later"));
        QVERIFY(!visible("deckBadge"));

        // A folder, from the menu of the three dots.
        clickApp("app-Diggy");
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(find("files"), "show", Q_ARG(QVariant, m_root)));
        QTRY_VERIFY(find("row-Later"));
        QTest::qWait(300);
        clickItem("more-Later");
        clickItem("menuDeck");
        QTRY_VERIFY(visible("onDeck-Later"));
        closeWithEscape();
        QTRY_VERIFY(visible("deckBadge"));

        // Mail, without a web page the text is typed.
        clickApp("app-Robin Email");
        QTRY_COMPARE(focused(), "openSettings");
        clickItem("addMail");
        press(Qt::Key_Return); // Gmail.
        press(Qt::Key_Escape);
        QTRY_COMPARE(focused(), "tab-gmail");
        clickItem("addToDeck");
        QTRY_COMPARE(focused(), "deckInput");
        for (const QChar letter : QString("answer Robin"))
            QTest::keyClick(m_window, letter.toLatin1());
        press(Qt::Key_Return);
        QTRY_COMPARE(focused(), "tab-gmail");
        closeWithEscape();

        // A note of one's own.
        clickApp("app-On Deck");
        QTRY_VERIFY(find("deckList")->property("activeFocus").toBool());
        clickItem("deckNew");
        for (const QChar letter : QString("buy milk"))
            QTest::keyClick(m_window, letter.toLatin1());
        press(Qt::Key_Return);
        QTRY_VERIFY(find("deck-buy milk"));
        QVERIFY(find("deck-answer Robin"));
        QVERIFY(find("deck-Later"));
        QTest::qWait(300);
        screenshot("on-deck");

        // Space ticks off the note, which is first.
        press(Qt::Key_Space);
        QTest::qWait(300);
        QVERIFY(visible("deckClear"));

        // Mail opens where it is, and going back leads to the list.
        clickItem("deck-answer Robin");
        QTRY_COMPARE(opened(), "Robin Email");
        QCOMPARE(find("robin")->property("current").toString(), "gmail");
        closeWithEscape();
        QTRY_COMPARE(opened(), "On Deck");

        QTest::qWait(300);
        clickItem("deck-Later");
        QTRY_COMPARE(opened(), "Diggy");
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
        clickItem("deckClear");
        QTRY_VERIFY(!find("deck-buy milk"));
        clickItem("remove-answer Robin");
        QTRY_VERIFY(!find("deck-answer Robin"));
        screenshot("on-deck-left");
        clickItem("remove-Sooner");
        QTRY_VERIFY(!find("deck-Sooner"));
        closeWithEscape();
        QCOMPARE(opened(), "");
        QVERIFY(!visible("deckBadge"));

        // Back to no mail, as before.
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Robin Email");
        clickItem("toggle-gmail");
        press(Qt::Key_Left);
        closeWithEscape();
        QVERIFY(QDir(m_root + "/Sooner").removeRecursively());
    }

    void whereTheOutlookInboxTurnedUpIsRemembered()
    {
        clickApp("app-Robin Email");
        QTRY_COMPARE(opened(), "Robin Email");
        const QVariantMap outlook{
            {"key", "outlook"}, {"url", "https://outlook.office.com/mail/"},
            {"inboxes", QStringList{"https://outlook.live.com/mail/"}},
            {"signedOut", "https://www.microsoft.com/"}};
        const auto land = [&](const QString &address) {
            QVERIFY(QMetaObject::invokeMethod(find("robin"), "landed",
                                              Q_ARG(QVariant, outlook), Q_ARG(QVariant, address)));
        };
        land("https://login.live.com/");
        QVERIFY(!settingsContain("outlookAddress=https"));
        land("https://outlook.live.com/mail/0/inbox");
        QVERIFY(settingsContain("outlookAddress=https://outlook.live.com/mail/"));
        land("https://www.microsoft.com/outlook"); // Signed out.
        // Written a moment later.
        QTRY_VERIFY([&] {
            QFile file(m_outside + "/.config/albatross/settings.ini");
            return file.open(QIODevice::ReadOnly) && !file.readAll().contains("outlookAddress=https");
        }());
        closeWithEscape();
    }

    void newMessagesShowOnTheSquidIcon()
    {
        clickApp("app-Squid");
        QTRY_COMPARE(focused(), "tab-whatsapp");
        report("whatsapp", 1);
        closeWithEscape();
        QVERIFY(!visible("unreadBadge")); // Off until chosen: Squid is gone.

        switchNotices();
        QVERIFY(settingsContain("notices=true"));
        QVERIFY(find("squid")); // Running unseen,
        const int before = currentIndex();
        press(Qt::Key_Tab);     // without taking the keyboard.
        QVERIFY(currentIndex() != before);
        QVERIFY(!visible("unreadBadge"));
        report("whatsapp", 1);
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

        switchNotices();
        QVERIFY(settingsContain("notices=false"));
        QTRY_VERIFY(!find("squid"));
        QVERIFY(!visible("unreadBadge"));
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

    void settingsChangeTheHomeScreen()
    {
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        screenshot("settings");
        clickItem("choice-night");
        clickItem("choice-false"); // 12-hour clock.
        press(Qt::Key_Left);
        clickItem("topic-Controls");
        clickItem("choice-0.8");
        QVERIFY(settingsContain("wallpaper=night"));
        QVERIFY(settingsContain("clock24=false"));
        QVERIFY(settingsContain("holdSeconds=0.8"));

        // The shorter hold time applies at once.
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(1100);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QCOMPARE(opened(), "");
        goTo("app-Tick Tock");
        screenshot("night");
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

private:
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::keyClick(m_window, key, modifiers);
        QTest::qWait(100);
    }

    void type(const char *characters)
    {
        for (const char *c = characters; *c; ++c)
            QTest::keyClick(m_window, *c);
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
    void closeWithEscape()
    {
        QTest::keyPress(m_window, Qt::Key_Escape);
        QTest::qWait(1700);
        QTest::keyRelease(m_window, Qt::Key_Escape);
        QTest::qWait(100);
    }

    void report(const char *chat, int count)
    {
        QVERIFY(QMetaObject::invokeMethod(find("squid"), "report", Q_ARG(QVariant, chat),
                                          Q_ARG(QVariant, count)));
        QTest::qWait(50);
    }

    // Turns "new messages on the home screen" on or off, and goes back home.
    void switchNotices()
    {
        clickApp("app-Settings");
        QTRY_COMPARE(focused(), "topicList");
        clickItem("topic-Squid");
        clickItem("toggle-notices");
        press(Qt::Key_Left);
        closeWithEscape();
        QCOMPARE(opened(), "");
    }

    // Clicks Inks and waits for the small icons to arrive.
    void openFan()
    {
        clickApp("app-Inks");
        QTest::qWait(300);
        QVERIFY(visible("fan-new"));
    }

    // Moves the highlight on the home screen to an app.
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

    void clickApp(const char *objectName)
    {
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, centreOf(objectName));
        QTest::qWait(200);
    }

    QPoint centreOf(const char *objectName) const
    {
        auto *item = qobject_cast<QQuickItem *>(find(objectName));
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

    // From the tree, on to the button above the list.
    void toCreate()
    {
        press(Qt::Key_Tab);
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
        const QQuickItem *item = m_window->activeFocusItem();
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

    QObject *find(const char *objectName) const
    {
        if (QObject *object = m_window->findChild<QObject *>(objectName))
            return object;
        return findItem(m_window->contentItem(), objectName);
    }

    QString text(const char *objectName) const
    {
        const QObject *item = find(objectName);
        return item ? item->property("text").toString() : QString();
    }

    bool visible(const char *objectName) const
    {
        const QObject *item = find(objectName);
        return item && item->property("visible").toBool();
    }

    QObject *doc() const { return find("document"); }

    QTextDocument *textDocument() const
    {
        auto *wrapper = find("editorText")->property("textDocument").value<QQuickTextDocument *>();
        return wrapper->textDocument();
    }

    int cursorPosition() const { return find("editorText")->property("cursorPosition").toInt(); }

    void writer(const char *method, bool argument)
    {
        QVERIFY(QMetaObject::invokeMethod(find("writer"), method,
                                          Q_ARG(QVariant, QVariant(argument))));
        QTest::qWait(100);
    }

    void setName(const char *name) { find("documentName")->setProperty("text", name); }

    // The format of the first character of the given text.
    QTextCharFormat formatOf(const QString &part) const
    {
        QTextCursor cursor = textDocument()->find(part);
        cursor.setPosition(cursor.selectionStart() + 1);
        return cursor.charFormat();
    }

    bool isBold(const QString &part) const { return formatOf(part).fontWeight() >= QFont::Bold; }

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

    // Saves pictures when ALBATROSS_SCREENSHOTS names a folder.
    void screenshot(const char *name)
    {
        const QString folder = qEnvironmentVariable("ALBATROSS_SCREENSHOTS");
        if (!folder.isEmpty())
            m_window->grabWindow().save(folder + '/' + name + ".png");
    }

    QTemporaryDir m_home;
    QString m_root;
    QString m_outside;
    QStringList m_urls;
    QQmlApplicationEngine m_engine;
    QQuickWindow *m_window = nullptr;
};

QTEST_MAIN(ShellTest)
#include "tst_shell.moc"
