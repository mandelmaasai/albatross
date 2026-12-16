#include "terminal.h"

#include <QClipboard>
#include <QCursor>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QtMath>

#ifdef ALBATROSS_VTERM

#include <QDir>
#include <QFile>
#include <QSocketNotifier>

#include <cerrno>
#include <deque>
#include <vector>

#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef Q_OS_MACOS
#include <util.h>
#else
#include <pty.h>
#endif
#include <vterm.h>

extern char **environ;

namespace {

constexpr int margin = 10;
// Lines that have left the screen and can be scrolled back to.
constexpr int history = 1000;

const QColor background(0x0f, 0x16, 0x26);
const QColor foreground(0xe6, 0xec, 0xf8);
const QColor selected(0x3f, 0x6f, 0xc8);

using Line = std::vector<VTermScreenCell>;

// A place in all the lines, the history first.
struct Spot
{
    int line = 0;
    int column = 0;
    bool before(const Spot &other) const
    {
        return line < other.line || (line == other.line && column < other.column);
    }
};

}

struct Terminal::Session
{
    Terminal *item = nullptr;
    VTerm *vt = nullptr;
    VTermScreen *screen = nullptr;
    VTermScreenCallbacks callbacks{};
    int rows = 24;
    int columns = 80;

    int fd = -1;
    pid_t child = -1;
    QSocketNotifier *reader = nullptr;
    QSocketNotifier *writer = nullptr;
    QByteArray pending;
    bool ended = false;

    std::deque<Line> lines;
    // How many lines up from the newest the view is.
    int offset = 0;
    VTermPos cursor{0, 0};
    bool cursorShown = true;
    // A program that draws the whole screen, such as an editor.
    bool fullScreen = false;

    Spot from, to;
    bool marking = false;
    bool marked = false;
    qreal touchAt = 0;
    bool touching = false;

    void write(const char *data, qsizetype length)
    {
        if (fd < 0 || ended)
            return;
        pending.append(data, length);
        flush();
    }

    void flush()
    {
        while (!pending.isEmpty()) {
            const ssize_t written = ::write(fd, pending.constData(), pending.size());
            if (written <= 0)
                break;
            pending.remove(0, written);
        }
        // The shell is slow to take it; the rest goes when it has room.
        if (writer)
            writer->setEnabled(!pending.isEmpty());
    }

    void read()
    {
        char buffer[16384];
        const ssize_t got = ::read(fd, buffer, sizeof buffer);
        if (got > 0) {
            vterm_input_write(vt, buffer, got);
            item->update();
        } else if (got == 0 || (errno != EAGAIN && errno != EINTR)) {
            ended = true;
            reader->setEnabled(false);
            // Later: whoever hears of it takes the terminal away.
            QMetaObject::invokeMethod(item, &Terminal::finished, Qt::QueuedConnection);
        }
    }

    int scrolledBack() const { return fullScreen ? 0 : offset; }

    void scroll(int upwards)
    {
        offset = qBound(0, offset + upwards, static_cast<int>(lines.size()));
        item->update();
    }

    bool cellAt(const Spot &spot, VTermScreenCell *cell) const
    {
        const int past = static_cast<int>(lines.size());
        if (spot.line < past) {
            const Line &line = lines[spot.line];
            if (spot.column >= static_cast<int>(line.size()))
                return false;
            *cell = line[spot.column];
            return true;
        }
        const VTermPos position{spot.line - past, spot.column};
        return position.row < rows && vterm_screen_get_cell(screen, position, cell) != 0;
    }

    static QString textOf(const VTermScreenCell &cell)
    {
        // The second half of a wide character.
        if (cell.chars[0] == static_cast<uint32_t>(-1))
            return {};
        QString text;
        for (int i = 0; i < VTERM_MAX_CHARS_PER_CELL && cell.chars[i]; ++i) {
            const char32_t c = cell.chars[i];
            text += QString::fromUcs4(&c, 1);
        }
        return text.isEmpty() ? QStringLiteral(" ") : text;
    }

    QString lineText(int line, int first, int end) const
    {
        QString text;
        VTermScreenCell cell;
        for (int column = first; column < end; ++column) {
            if (cellAt({line, column}, &cell))
                text += textOf(cell);
        }
        while (text.endsWith(u' '))
            text.chop(1);
        return text;
    }

    bool inSelection(const Spot &spot) const
    {
        if (!marked)
            return false;
        const Spot &first = from.before(to) ? from : to;
        const Spot &last = from.before(to) ? to : from;
        return !spot.before(first) && !last.before(spot);
    }

    QString selection() const
    {
        if (!marked)
            return {};
        const Spot &first = from.before(to) ? from : to;
        const Spot &last = from.before(to) ? to : from;
        QStringList text;
        for (int line = first.line; line <= last.line; ++line) {
            text.append(lineText(line, line == first.line ? first.column : 0,
                                 line == last.line ? last.column + 1 : columns));
        }
        return text.join(u'\n');
    }

    void paste(QClipboard::Mode mode)
    {
        QString text = QGuiApplication::clipboard()->text(mode);
        if (text.isEmpty())
            return;
        text.replace(QLatin1String("\r\n"), QLatin1String("\r"));
        text.replace(u'\n', u'\r');
        // Tells a program that wants to know that this was not typed.
        vterm_keyboard_start_paste(vt);
        const QByteArray bytes = text.toUtf8();
        write(bytes.constData(), bytes.size());
        vterm_keyboard_end_paste(vt);
        offset = 0;
    }

    static int damage(VTermRect, void *user)
    {
        static_cast<Session *>(user)->item->update();
        return 1;
    }

    static int moveCursor(VTermPos position, VTermPos, int, void *user)
    {
        auto *self = static_cast<Session *>(user);
        self->cursor = position;
        self->item->update();
        return 1;
    }

    static int setProperty(VTermProp property, VTermValue *value, void *user)
    {
        auto *self = static_cast<Session *>(user);
        if (property == VTERM_PROP_CURSORVISIBLE)
            self->cursorShown = value->boolean;
        else if (property == VTERM_PROP_ALTSCREEN)
            self->fullScreen = value->boolean;
        self->item->update();
        return 1;
    }

    static int pushLine(int count, const VTermScreenCell *cells, void *user)
    {
        auto *self = static_cast<Session *>(user);
        self->lines.emplace_back(cells, cells + count);
        // What is being looked at stays where it is.
        if (self->offset > 0)
            ++self->offset;
        if (self->lines.size() > history) {
            self->lines.pop_front();
            self->offset = qMin(self->offset, history);
            self->marked = false;
        }
        return 1;
    }

    // The screen grows again, and takes back what it can.
    static int popLine(int count, VTermScreenCell *cells, void *user)
    {
        auto *self = static_cast<Session *>(user);
        if (self->lines.empty())
            return 0;
        const Line &line = self->lines.back();
        VTermScreenCell blank{};
        blank.width = 1;
        vterm_state_get_default_colors(vterm_obtain_state(self->vt), &blank.fg, &blank.bg);
        for (int i = 0; i < count; ++i)
            cells[i] = i < static_cast<int>(line.size()) ? line[i] : blank;
        self->lines.pop_back();
        self->offset = qMin(self->offset, static_cast<int>(self->lines.size()));
        return 1;
    }

    static void output(const char *data, size_t length, void *user)
    {
        static_cast<Session *>(user)->write(data, static_cast<qsizetype>(length));
    }
};

bool Terminal::available() { return true; }

Terminal::Terminal(QQuickItem *parent) : QQuickPaintedItem(parent), d(new Session)
{
    d->item = this;
    setOpaquePainting(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton);
    setFlag(ItemAcceptsInputMethod);
    setActiveFocusOnTab(true);
    setCursor(Qt::IBeamCursor);

    // By name: what the system calls its fixed font is not always one.
    m_font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_font.setFamilies({QStringLiteral("DejaVu Sans Mono"), QStringLiteral("Menlo"),
                        QStringLiteral("Liberation Mono")});
    m_font.setStyleHint(QFont::Monospace);
    m_font.setPixelSize(15);
    const QFontMetricsF metrics(m_font);
    const qreal advance = metrics.horizontalAdvance(u'M');
    m_cellWidth = qCeil(advance);
    m_cellHeight = qCeil(metrics.height());
    m_ascent = metrics.ascent();
    // So that a run of letters ends where its cells do.
    m_font.setLetterSpacing(QFont::AbsoluteSpacing, m_cellWidth - advance);
    m_font.setKerning(false);

    d->vt = vterm_new(d->rows, d->columns);
    vterm_set_utf8(d->vt, 1);
    vterm_output_set_callback(d->vt, &Session::output, d.get());

    VTermState *state = vterm_obtain_state(d->vt);
    VTermColor text, back;
    vterm_color_rgb(&text, foreground.red(), foreground.green(), foreground.blue());
    vterm_color_rgb(&back, background.red(), background.green(), background.blue());
    vterm_state_set_default_colors(state, &text, &back);
    // The usual dark blue cannot be read on a dark background.
    VTermColor blue;
    vterm_color_rgb(&blue, 0x5c, 0x94, 0xf0);
    vterm_state_set_palette_color(state, 4, &blue);

    d->screen = vterm_obtain_screen(d->vt);
    d->callbacks.damage = &Session::damage;
    d->callbacks.movecursor = &Session::moveCursor;
    d->callbacks.settermprop = &Session::setProperty;
    d->callbacks.sb_pushline = &Session::pushLine;
    d->callbacks.sb_popline = &Session::popLine;
    vterm_screen_set_callbacks(d->screen, &d->callbacks, d.get());
    vterm_screen_enable_altscreen(d->screen, 1);
    vterm_screen_reset(d->screen, 1);
}

Terminal::~Terminal()
{
    delete d->reader;
    delete d->writer;
    if (d->fd >= 0)
        ::close(d->fd);
    if (d->child > 0) {
        // As when a terminal window is closed: the shell and its programs end.
        kill(-d->child, SIGHUP);
        int status = 0;
        for (int i = 0; i < 20 && waitpid(d->child, &status, WNOHANG) == 0; ++i)
            usleep(10000);
        if (waitpid(d->child, &status, WNOHANG) == 0) {
            kill(-d->child, SIGKILL);
            waitpid(d->child, &status, 0);
        }
    }
    vterm_free(d->vt);
}

void Terminal::start(const QString &command)
{
    if (d->fd >= 0)
        return;
    QByteArray shell = qgetenv("SHELL");
    if (shell.isEmpty()) {
        const passwd *user = getpwuid(getuid());
        shell = user && user->pw_shell && *user->pw_shell ? user->pw_shell : "/bin/sh";
    }
    // A leading "-" makes it a login shell, which reads the user's settings.
    QByteArray name = "-" + shell.mid(shell.lastIndexOf('/') + 1);

    // Everything is prepared here: after forking, little may be done.
    QList<QByteArray> variables{"TERM=xterm-256color", "COLORTERM=truecolor"};
    for (char **entry = ::environ; *entry; ++entry) {
        const QByteArray variable(*entry);
        // What concerns how Albatross itself is drawn is not for other programs.
        if (!variable.startsWith("TERM=") && !variable.startsWith("COLORTERM=")
            && !variable.startsWith("QT_QUICK_BACKEND=")
            && !variable.startsWith("QT_QPA_PLATFORM=")) {
            variables.append(variable);
        }
    }
    std::vector<char *> environment;
    for (QByteArray &variable : variables)
        environment.push_back(variable.data());
    environment.push_back(nullptr);
    QByteArray run = command.toLocal8Bit();
    char dashC[] = "-c";
    char *arguments[] = {name.data(), dashC, run.data(), nullptr};
    if (command.isEmpty())
        arguments[1] = nullptr;
    const QByteArray home = QFile::encodeName(QDir::homePath());

    winsize size{};
    size.ws_row = d->rows;
    size.ws_col = d->columns;
    int fd = -1;
    const pid_t child = forkpty(&fd, nullptr, nullptr, &size);
    if (child < 0)
        return;
    if (child == 0) {
        signal(SIGPIPE, SIG_DFL);
        if (chdir(home.constData()) != 0) { /* It then starts where Albatross is. */ }
        execve(shell.constData(), arguments, environment.data());
        _exit(127);
    }
    d->child = child;
    d->fd = fd;
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    d->reader = new QSocketNotifier(fd, QSocketNotifier::Read);
    connect(d->reader, &QSocketNotifier::activated, this, [this] { d->read(); });
    d->writer = new QSocketNotifier(fd, QSocketNotifier::Write);
    d->writer->setEnabled(false);
    connect(d->writer, &QSocketNotifier::activated, this, [this] { d->flush(); });
}

void Terminal::sendEscape()
{
    d->offset = 0;
    d->write("\x1b", 1);
}

QString Terminal::screenText() const
{
    QStringList text;
    const int past = static_cast<int>(d->lines.size());
    for (int row = 0; row < d->rows; ++row)
        text.append(d->lineText(past + row, 0, d->columns));
    return text.join(u'\n');
}

void Terminal::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), background);
    painter->setFont(m_font);
    const int top = static_cast<int>(d->lines.size()) - d->scrolledBack();

    const auto colour = [this](VTermColor value) {
        vterm_screen_convert_color_to_rgb(d->screen, &value);
        return QColor(value.rgb.red, value.rgb.green, value.rgb.blue);
    };

    for (int row = 0; row < d->rows; ++row) {
        const qreal y = margin + row * m_cellHeight;
        // Letters that look alike are drawn together.
        QString run;
        qreal runAt = 0;
        QColor runColour;
        bool runBold = false, runUnder = false;
        const auto draw = [&] {
            if (run.isEmpty())
                return;
            QFont font = m_font;
            font.setBold(runBold);
            font.setUnderline(runUnder);
            painter->setFont(font);
            painter->setPen(runColour);
            painter->drawText(QPointF(runAt, y + m_ascent), run);
            run.clear();
        };

        VTermScreenCell cell;
        for (int column = 0; column < d->columns; ++column) {
            const Spot spot{top + row, column};
            if (!d->cellAt(spot, &cell))
                continue;
            const qreal x = margin + column * m_cellWidth;
            const int width = qMax<int>(1, cell.width);
            QColor text = colour(cell.fg);
            QColor back = colour(cell.bg);
            if (cell.attrs.reverse)
                qSwap(text, back);
            if (d->inSelection(spot))
                back = selected;
            const bool cursor = d->cursorShown && d->scrolledBack() == 0 && row == d->cursor.row
                    && column == d->cursor.col;
            if (cursor && hasActiveFocus()) {
                back = foreground;
                text = background;
            }
            if (back != background)
                painter->fillRect(QRectF(x, y, width * m_cellWidth, m_cellHeight), back);
            if (cursor && !hasActiveFocus()) {
                painter->setPen(foreground);
                painter->drawRect(QRectF(x, y, m_cellWidth - 1, m_cellHeight - 1));
            }

            const QString glyph = Session::textOf(cell);
            const bool simple = width == 1 && glyph.size() == 1 && glyph.at(0).unicode() < 0x250;
            if (!simple || text != runColour || bool(cell.attrs.bold) != runBold
                || bool(cell.attrs.underline) != runUnder || run.isEmpty()) {
                draw();
                runAt = x;
                runColour = text;
                runBold = cell.attrs.bold;
                runUnder = cell.attrs.underline;
            }
            run += glyph;
            // Anything unusual may be of another width, and is drawn by itself.
            if (!simple)
                draw();
        }
        draw();
    }
}

void Terminal::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    Qt::KeyboardModifiers modifiers = event->modifiers();
#ifdef Q_OS_MACOS
    // Qt calls Command "Control" on the Mac, and Control "Meta".
    const bool clipboard = modifiers & Qt::ControlModifier;
    const bool control = modifiers & Qt::MetaModifier;
#else
    const bool control = modifiers & Qt::ControlModifier;
    const bool clipboard = control && (modifiers & Qt::ShiftModifier);
#endif
    event->accept();

    if (clipboard && key == Qt::Key_C) {
        if (d->marked)
            QGuiApplication::clipboard()->setText(d->selection());
        return;
    }
    if ((clipboard && key == Qt::Key_V)
        || (key == Qt::Key_Insert && (modifiers & Qt::ShiftModifier))) {
        d->paste(QClipboard::Clipboard);
        return;
    }
    if ((modifiers & Qt::ShiftModifier) && (key == Qt::Key_PageUp || key == Qt::Key_PageDown)) {
        d->scroll(key == Qt::Key_PageUp ? d->rows / 2 : -d->rows / 2);
        return;
    }

    int mod = VTERM_MOD_NONE;
    if (modifiers & Qt::ShiftModifier)
        mod |= VTERM_MOD_SHIFT;
    if (modifiers & Qt::AltModifier)
        mod |= VTERM_MOD_ALT;
    if (control)
        mod |= VTERM_MOD_CTRL;

    int special = VTERM_KEY_NONE;
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter: special = VTERM_KEY_ENTER; break;
    case Qt::Key_Tab: special = VTERM_KEY_TAB; break;
    case Qt::Key_Backtab: special = VTERM_KEY_TAB; mod |= VTERM_MOD_SHIFT; break;
    case Qt::Key_Backspace: special = VTERM_KEY_BACKSPACE; break;
    case Qt::Key_Escape: special = VTERM_KEY_ESCAPE; break;
    case Qt::Key_Up: special = VTERM_KEY_UP; break;
    case Qt::Key_Down: special = VTERM_KEY_DOWN; break;
    case Qt::Key_Left: special = VTERM_KEY_LEFT; break;
    case Qt::Key_Right: special = VTERM_KEY_RIGHT; break;
    case Qt::Key_Insert: special = VTERM_KEY_INS; break;
    case Qt::Key_Delete: special = VTERM_KEY_DEL; break;
    case Qt::Key_Home: special = VTERM_KEY_HOME; break;
    case Qt::Key_End: special = VTERM_KEY_END; break;
    case Qt::Key_PageUp: special = VTERM_KEY_PAGEUP; break;
    case Qt::Key_PageDown: special = VTERM_KEY_PAGEDOWN; break;
    default:
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
            special = VTERM_KEY_FUNCTION(key - Qt::Key_F1 + 1);
    }

    d->marked = false;
    if (special != VTERM_KEY_NONE) {
        d->offset = 0;
        vterm_keyboard_key(d->vt, static_cast<VTermKey>(special), static_cast<VTermModifier>(mod));
    } else {
        QByteArray bytes = event->text().toUtf8();
        // Control and a letter is one of the first 26 characters. Not every
        // system says so in the text.
        if (control && key >= Qt::Key_A && key <= Qt::Key_Z)
            bytes = QByteArray(1, static_cast<char>(key - Qt::Key_A + 1));
        else if (control && key == Qt::Key_Space)
            bytes = QByteArray(1, '\0');
        if (bytes.isEmpty())
            return;
        if (modifiers & Qt::AltModifier)
            bytes.prepend('\x1b');
        d->offset = 0;
        d->write(bytes.constData(), bytes.size());
    }
    update();
}

// Letters put together by the system, such as accents typed in two steps.
void Terminal::inputMethodEvent(QInputMethodEvent *event)
{
    const QByteArray bytes = event->commitString().toUtf8();
    if (!bytes.isEmpty()) {
        d->offset = 0;
        d->write(bytes.constData(), bytes.size());
    }
    event->accept();
}

QVariant Terminal::inputMethodQuery(Qt::InputMethodQuery query) const
{
    if (query == Qt::ImEnabled)
        return true;
    return QQuickPaintedItem::inputMethodQuery(query);
}

void Terminal::mousePressEvent(QMouseEvent *event)
{
    forceActiveFocus(Qt::MouseFocusReason);
    event->accept();
    if (event->button() == Qt::MiddleButton) {
        d->paste(QGuiApplication::clipboard()->supportsSelection() ? QClipboard::Selection
                                                                   : QClipboard::Clipboard);
        return;
    }
    // A finger scrolls; a mouse marks.
    d->touching = event->source() != Qt::MouseEventNotSynthesized;
    d->touchAt = event->position().y();
    d->marked = false;
    d->marking = !d->touching;
    const int top = static_cast<int>(d->lines.size()) - d->scrolledBack();
    d->from = d->to = {top + qBound(0, int((event->position().y() - margin) / m_cellHeight),
                                    d->rows - 1),
                       qBound(0, int((event->position().x() - margin) / m_cellWidth),
                              d->columns - 1)};
    update();
}

void Terminal::mouseMoveEvent(QMouseEvent *event)
{
    if (d->touching) {
        const int steps = static_cast<int>((event->position().y() - d->touchAt) / m_cellHeight);
        if (steps != 0) {
            d->touchAt += steps * m_cellHeight;
            d->scroll(steps);
        }
        return;
    }
    if (!d->marking)
        return;
    const int top = static_cast<int>(d->lines.size()) - d->scrolledBack();
    d->to = {top + qBound(0, int((event->position().y() - margin) / m_cellHeight), d->rows - 1),
             qBound(0, int((event->position().x() - margin) / m_cellWidth), d->columns - 1)};
    d->marked = d->from.before(d->to) || d->to.before(d->from);
    update();
}

void Terminal::mouseReleaseEvent(QMouseEvent *event)
{
    d->marking = false;
    d->touching = false;
    // Where there is a selection of its own, as on Linux, the middle button pastes it.
    if (d->marked && QGuiApplication::clipboard()->supportsSelection())
        QGuiApplication::clipboard()->setText(d->selection(), QClipboard::Selection);
    event->accept();
}

void Terminal::wheelEvent(QWheelEvent *event)
{
    event->accept();
    const int steps = event->angleDelta().y() / 40;
    if (!d->fullScreen) {
        d->scroll(steps);
        return;
    }
    // An editor or a pager has no history here, and moves with the arrows.
    for (int i = 0; i < qAbs(steps); ++i)
        vterm_keyboard_key(d->vt, steps > 0 ? VTERM_KEY_UP : VTERM_KEY_DOWN, VTERM_MOD_NONE);
}

void Terminal::focusInEvent(QFocusEvent *) { update(); }

void Terminal::focusOutEvent(QFocusEvent *) { update(); }

void Terminal::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.width() <= 0 || newGeometry.height() <= 0)
        return;
    const int columns = qMax(2, int((newGeometry.width() - 2 * margin) / m_cellWidth));
    const int rows = qMax(1, int((newGeometry.height() - 2 * margin) / m_cellHeight));
    if (columns == d->columns && rows == d->rows)
        return;
    d->columns = columns;
    d->rows = rows;
    d->marked = false;
    vterm_set_size(d->vt, rows, columns);
    if (d->fd >= 0) {
        winsize size{};
        size.ws_row = rows;
        size.ws_col = columns;
        ioctl(d->fd, TIOCSWINSZ, &size);
    }
    update();
}

#else // Built without libvterm.

struct Terminal::Session
{
};

bool Terminal::available() { return false; }
Terminal::Terminal(QQuickItem *parent) : QQuickPaintedItem(parent) {}
Terminal::~Terminal() = default;
void Terminal::start(const QString &) {}
void Terminal::sendEscape() {}
QString Terminal::screenText() const { return {}; }
void Terminal::paint(QPainter *) {}
void Terminal::keyPressEvent(QKeyEvent *event) { event->ignore(); }
void Terminal::inputMethodEvent(QInputMethodEvent *event) { event->ignore(); }
QVariant Terminal::inputMethodQuery(Qt::InputMethodQuery query) const
{
    return QQuickPaintedItem::inputMethodQuery(query);
}
void Terminal::mousePressEvent(QMouseEvent *event) { event->ignore(); }
void Terminal::mouseMoveEvent(QMouseEvent *event) { event->ignore(); }
void Terminal::mouseReleaseEvent(QMouseEvent *event) { event->ignore(); }
void Terminal::wheelEvent(QWheelEvent *event) { event->ignore(); }
void Terminal::focusInEvent(QFocusEvent *) {}
void Terminal::focusOutEvent(QFocusEvent *) {}
void Terminal::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
}

#endif
