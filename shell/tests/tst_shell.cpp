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
        press(Qt::Key_Backtab); // Back to the tree.
        QCOMPARE(focused(), "folderTree");
    }

    // --- Inks ---

    void createsADocumentFromFiles()
    {
        press(Qt::Key_Backtab);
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

    void savesAndRenames()
    {
        setName("Letter");
        press(Qt::Key_S, Qt::ControlModifier);
        QVERIFY(QFile::exists(m_root + "/Letter.html"));
        QVERIFY(!QFile::exists(m_root + "/Untitled document.html"));
        QVERIFY(!doc()->property("modified").toBool());

        writeFile("Taken.html", "other");
        setName("Taken");
        press(Qt::Key_S, Qt::ControlModifier);
        QVERIFY(text("saveStatus").contains("already"));
        QCOMPARE(readFile("Taken.html"), "other");
        setName("Letter");
        press(Qt::Key_S, Qt::ControlModifier);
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
        press(Qt::Key_S, Qt::ControlModifier);
        QVERIFY(textDocument()->toPlainText().startsWith("hello world"));
        QVERIFY(readFile("Letter.html").contains("data:image/"));
        QTest::qWait(300);
        screenshot("writer");
    }

    void escapeAsksBeforeUnsavedChangesAreLost()
    {
        moveToEnd();
        type(" unsaved");
        closeWithEscape();
        QTRY_COMPARE(focused(), "saveFirstButton");
        // Esc may still be held when the question appears: its repeats are ignored.
        QKeyEvent repeat(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier, QString(), true);
        QCoreApplication::sendEvent(m_window, &repeat);
        QTest::qWait(100);
        QCOMPARE(focused(), "saveFirstButton");
        screenshot("unsaved");
        press(Qt::Key_Escape); // Cancel: the dialog closes at once.
        QTRY_COMPARE(focused(), "editorText");

        QVERIFY(!m_window->close()); // Quitting asks too.
        QTRY_COMPARE(focused(), "saveFirstButton");
        press(Qt::Key_Tab);
        QCOMPARE(focused(), "discardButton");
        press(Qt::Key_Return);
        QTRY_VERIFY(!m_window->findChild<QObject *>("writer"));
        QVERIFY(!readFile("Letter.html").contains("unsaved"));
    }

    void inksStartsWithAnEmptyPage()
    {
        closeWithEscape(); // Leave Files.
        QCOMPARE(opened(), "");
        const QStringList before = QDir(m_root).entryList(QDir::Files);
        clickApp("app-Inks");
        QTRY_COMPARE(focused(), "editorText");
        QCOMPARE(opened(), "Inks");
        QCOMPARE(doc()->property("words").toInt(), 0);
        closeWithEscape(); // Nothing written: no question, and no file left behind.
        QCOMPARE(opened(), "");
        QCOMPARE(QDir(m_root).entryList(QDir::Files), before);

        clickApp("app-Inks");
        QTRY_COMPARE(focused(), "editorText");
        type("first words");
        press(Qt::Key_S, Qt::ControlModifier);
        QVERIFY(readFile("Untitled document.html").contains("first words"));
        screenshot("inks");
        closeWithEscape();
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

    // --- Squid and Settings ---

    void squidStartsWithoutAnyChats()
    {
        closeWithEscape(); // Leave the document, which has unsaved changes.
        QTRY_COMPARE(focused(), "saveFirstButton");
        press(Qt::Key_Tab);
        press(Qt::Key_Return); // Don't save.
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
        QVERIFY(settingsContain("background=night"));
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

    // From the tree: Shift+Tab to Create, then Folder.
    void openDialog()
    {
        press(Qt::Key_Backtab);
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
