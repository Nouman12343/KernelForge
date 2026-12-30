#include <QStackedWidget>
#include <QButtonGroup>
#include <QStyle>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <functional>
#include <QMimeData>
#include <QFrame>
#include <QTextCharFormat>
#include <QColor>
#include <QClipboard>
#include <QDir>
#include <QMenu>
#include <QAction>
#include <QStringList>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFontDatabase>
#include <QTextCursor>
#include <QMenu>
#include <QAction>
#include "pages.h"
#include "shell.h"
#include "icons.h"

// A console-like text area: you type right after the prompt, inside the text itself.
// Only the text after the last prompt can be edited.
class TerminalView : public QPlainTextEdit {
public:
    std::function<void(const QString &)> onCommand;
    std::function<void()> onInterrupt;

    explicit TerminalView(QWidget *parent = nullptr) : QPlainTextEdit(parent) {
        setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        setUndoRedoEnabled(false);
        setContextMenuPolicy(Qt::DefaultContextMenu);
        viewport()->setAcceptDrops(false);
        setCursorWidth(2);

        inputFormat.setForeground(QColor(242, 242, 242));
    }

    // Appends colored text to the terminal.
    void appendText(const QString &text, const QColor &color) {
        QTextCursor c(document());
        c.movePosition(QTextCursor::End);

        QTextCharFormat format;
        format.setForeground(color);

        c.insertText(text, format);
        moveCursor(QTextCursor::End);
        ensureCursorVisible();
    }

    private:
    // Replaces the editable text after the prompt.
    void setInputText(const QString &text) {
        QTextCursor c = textCursor();

        c.setPosition(inputStart);
        c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
        c.removeSelectedText();

        c.insertText(text, inputFormat);
        setTextCursor(c);
    }

    // Submits the command when Enter is pressed.
    void submit() {
        QTextCursor c = textCursor();
        
        c.setPosition(inputStart);
        c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);

        const QString text = c.selectedText();

        QTextCursor endCursor = textCursor();
        endCursor.movePosition(QTextCursor::End);
        endCursor.insertText("\n", inputFormat);

        setTextCursor(endCursor);
        locked = true;

        if (onCommand) {
            onCommand(text);
        }
    }

    public:
    // Displays the green prompt and enables command input.
    void showPrompt(const QString &prompt) {
        QTextCursor c(document());
        c.movePosition(QTextCursor::End);

        if (document()->characterCount() > 1 &&
            document()->characterAt(document()->characterCount() - 2) != QChar('\n')) {
            c.insertText("\n");
        }

        QTextCharFormat promptFormat;
        promptFormat.setForeground(QColor(62, 207, 142));

        c.insertText(prompt + " ", promptFormat);

        inputStart = document()->characterCount() - 1;
        locked = false;
        pos = history.size();

        moveCursor(QTextCursor::End);
        setCurrentCharFormat(inputFormat);
        ensureCursorVisible();
    }

    // Saves commands for Up and Down arrow navigation.
    void remember(const QString &cmd) {
        if (history.isEmpty() || history.last() != cmd) {
            history << cmd;
        }

        pos = history.size();
    }

    protected:
    void keyPressEvent(QKeyEvent *e) override {
        const bool ctrl = e->modifiers() & Qt::ControlModifier;
        const int key = e->key();

        // Ctrl+C: Copy selected text or interrupt a running command.
        if (ctrl && key == Qt::Key_C) {
            if (textCursor().hasSelection()) {
                copy();
            } else if (onInterrupt) {
                onInterrupt();
            }
            return;
        }

        if (locked) return;

        if (ctrl && key == Qt::Key_A) {
            selectAll();
            return;
        }

        if (ctrl && key == Qt::Key_X) {
            copy();
            return;
        }

        if (ctrl && (key == Qt::Key_Z || key == Qt::Key_Y))
            return;

        if (key == Qt::Key_Tab || key == Qt::Key_Backtab)
            return;

        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            submit();
            return;
        }

        // Previous command.
        if (key == Qt::Key_Up) {
            if (pos > 0) {
                --pos;
                setInputText(history[pos]);
            }
            return;
        }

        // Next command.
        if (key == Qt::Key_Down) {
            if (pos < history.size() - 1) {
                ++pos;
                setInputText(history[pos]);
            } else {
                pos = history.size();
                setInputText("");
            }
            return;
        }

        // Prevent moving the cursor before the prompt.
        if (key == Qt::Key_Home) {
            QTextCursor c = textCursor();

            c.setPosition(inputStart,
                (e->modifiers() & Qt::ShiftModifier)
                    ? QTextCursor::KeepAnchor
                    : QTextCursor::MoveAnchor);

            setTextCursor(c);
            return;
        }

        if (key == Qt::Key_Left) {
            if (textCursor().position() <= inputStart)
                return;

            QPlainTextEdit::keyPressEvent(e);
            return;
        }

        if (key == Qt::Key_Right || key == Qt::Key_End ||
            key == Qt::Key_PageUp || key == Qt::Key_PageDown) {

            QPlainTextEdit::keyPressEvent(e);
            return;
        }

        // Prevent deleting the prompt.
        if (key == Qt::Key_Backspace) {
            QTextCursor c = textCursor();

            if (!c.hasSelection() && c.position() <= inputStart)
                return;

            if (c.hasSelection() &&
                qMin(c.position(), c.anchor()) < inputStart)
                return;

            QPlainTextEdit::keyPressEvent(e);
            return;
        }

        if (key == Qt::Key_Delete) {
            QTextCursor c = textCursor();

            if (qMin(c.position(), c.anchor()) < inputStart)
                return;

            QPlainTextEdit::keyPressEvent(e);
            return;
        }

        // Typing in previous output jumps to the current input line.
        if (!e->text().isEmpty() || (ctrl && key == Qt::Key_V)) {
            QTextCursor c = textCursor();

            if (c.position() < inputStart || c.anchor() < inputStart)
                moveCursor(QTextCursor::End);

            setCurrentCharFormat(inputFormat);
        }

        QPlainTextEdit::keyPressEvent(e);
    }

    // Pasted text always becomes a single line.
    void insertFromMimeData(const QMimeData *source) override {
        if (locked)
            return;

        QTextCursor c = textCursor();

        if (c.position() < inputStart || c.anchor() < inputStart)
            moveCursor(QTextCursor::End);

        QString text = source->text();

        text.replace('\n', ' ').replace('\r', ' ');

        setCurrentCharFormat(inputFormat);
        insertPlainText(text);
    }

    void contextMenuEvent(QContextMenuEvent *event) override {
        QMenu menu(this);

        QAction *copyAction = menu.addAction(tr("Copy"));
        copyAction->setEnabled(textCursor().hasSelection());
        connect(copyAction, &QAction::triggered, this, [this]() {
            copy();
        });

        QAction *pasteAction = menu.addAction(tr("Paste"));
        pasteAction->setEnabled(
            !locked && !QGuiApplication::clipboard()->text().isEmpty());
        connect(pasteAction, &QAction::triggered, this, [this]() {
            paste();
        });

        menu.addSeparator();

        QAction *selectAllAction = menu.addAction(tr("Select All"));
        connect(selectAllAction, &QAction::triggered, this, [this]() {
            selectAll();
        });

        menu.exec(event->globalPos());
        event->accept();
    }

private:
    QStringList history;
    int pos = 0;
    int inputStart = 0;
    bool locked = false;
    QTextCharFormat inputFormat;
};

// One terminal session: a TerminalView plus its own ShellRunner.
class TerminalSession : public QWidget {
public:
    explicit TerminalSession(QWidget *parent = nullptr) : QWidget(parent) {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        view = new TerminalView;
        layout->addWidget(view);

        shell = new ShellRunner(this);

        view->appendText(
            "KernelForge terminal. Type a command and press Enter.\n",
            dimColor
        );

        view->showPrompt(promptText());

        QObject::connect(shell, &ShellRunner::outputReceived,
                         this, [this](const QString &text) {
            view->appendText(text, resultColor);
        });

        QObject::connect(shell, &ShellRunner::errorReceived,
                         this, [this](const QString &text) {
            view->appendText(text, errorColor);
        });

        QObject::connect(shell, &ShellRunner::finished,
                         this, [this](int code) {
            view->appendText(
                QString("\n[finished, exit code %1]\n").arg(code),
                dimColor
            );
            view->showPrompt(promptText());
        });

        view->onCommand = [this](const QString &raw) {
            runCommand(raw);
        };

        view->onInterrupt = [this]() {
            view->appendText("^C\n", dimColor);

            if (shell->isRunning()) {
                shell->cancel();
            } else {
                view->showPrompt(promptText());
            }
        };
    }

    // Functions used by the tab management.
    void clearOutput() {
        view->clear();

        if (!shell->isRunning())
            view->showPrompt(promptText());
    }

    QString allText() const {
        return view->toPlainText();
    }

    void cancelRunning() {
        if (shell->isRunning())
            shell->cancel();
    }

    void focusInput() {
        view->setFocus();
    }

private:
    // Builds the prompt using the current folder.
    QString promptText() const {
        QDir dir(shell->currentDir());
        QString name = dir.dirName();

        if (name.isEmpty()) {
            name = QDir::toNativeSeparators(dir.path());
        }

        if (name.length() > 20) {
            name = "..." + name.right(17);
        }

        return QString("[guest@kernelforge %1]$").arg(name);
    }

    // Handles submitted commands.
    void runCommand(const QString &raw) {
        const QString cmd = raw.trimmed();

        if (cmd.isEmpty()) {
            view->showPrompt(promptText());
            return;
        }

        view->remember(cmd);

        if (cmd == "clear" || cmd == "cls") {
            view->clear();
            view->showPrompt(promptText());
            return;
        }

        shell->start(cmd);
    }

    TerminalView *view;
    ShellRunner *shell;

    const QColor resultColor{190, 190, 198};
    const QColor errorColor{255, 123, 114};
    const QColor dimColor{107, 107, 115};
};
 
QWidget *createTerminalPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    QFrame *card = new QFrame;
    card->setObjectName("card");
    pageLayout->addWidget(card);

    QVBoxLayout *root = new QVBoxLayout(card);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Tab bar: the tabs, then + and a menu arrow
    QFrame *headerBar = new QFrame;
    headerBar->setObjectName("tabBar");
    QHBoxLayout *header = new QHBoxLayout(headerBar);
    header->setContentsMargins(0, 0, 10, 0);
    header->setSpacing(4);

    QHBoxLayout *tabsLayout = new QHBoxLayout; // the tabs go in here
    tabsLayout->setSpacing(2);

    QPushButton *newTabButton = new QPushButton;
    QPushButton *menuButton = new QPushButton;
    newTabButton->setObjectName("tabButton");
    menuButton->setObjectName("tabButton");
    newTabButton->setIcon(makeButtonIcon("plus"));
    menuButton->setIcon(makeButtonIcon("chevron-down"));
    for (QPushButton *b : {newTabButton, menuButton}) {
        b->setIconSize(QSize(14, 14));
        b->setFixedSize(24, 24);
    }

    header->addLayout(tabsLayout);
    header->addWidget(newTabButton);
    header->addWidget(menuButton);
    header->addStretch(1);

    QMenu *menu = new QMenu(menuButton);
    QAction *copyAction = menu->addAction(makeButtonIcon("copy"), "Copy all");
    QAction *clearAction = menu->addAction(makeButtonIcon("trash"), "Clear");

    // One page per tab; only the current one is visible
    QStackedWidget *sessions = new QStackedWidget;
    sessions->setObjectName("sessions");
    root->addWidget(headerBar);
    root->addWidget(sessions, 1);

    // Makes sure only one tab is highlighted at a time
    QButtonGroup *tabGroup = new QButtonGroup(page);
    tabGroup->setExclusive(true);

    // Creates a new tab together with its own terminal session
    auto addTab = [=]() {
        TerminalSession *session = new TerminalSession;
        sessions->addWidget(session);

        QFrame *tab = new QFrame;
        tab->setObjectName("tab");
        tab->setFixedWidth(200);
        tab->setProperty("active", false);
        QHBoxLayout *tabLayout = new QHBoxLayout(tab);
        tabLayout->setContentsMargins(12, 7, 6, 7);
        tabLayout->setSpacing(4);

        QPushButton *titleButton = new QPushButton("Command Prompt");
        titleButton->setObjectName("tabTitle");
        titleButton->setCheckable(true);
        titleButton->setIcon(makeButtonIcon("terminal"));
        titleButton->setIconSize(QSize(16, 16));

        QPushButton *closeButton = new QPushButton;
        closeButton->setObjectName("tabButton");
        closeButton->setIcon(makeButtonIcon("x"));
        closeButton->setIconSize(QSize(14, 14));
        closeButton->setFixedSize(24, 24);

        tabLayout->addWidget(titleButton, 1);
        tabLayout->addWidget(closeButton);
        tabGroup->addButton(titleButton);
        tabsLayout->addWidget(tab);

        // Highlight the tab when it becomes the active one
        QObject::connect(titleButton, &QPushButton::toggled, tab, [=](bool on) {
            tab->setProperty("active", on);
            tab->style()->unpolish(tab);
            tab->style()->polish(tab);
        });

        // Clicking the tab shows its session
        QObject::connect(titleButton, &QPushButton::clicked, page, [=]() {
            sessions->setCurrentWidget(session);
            session->focusInput();
        });

        // ✕ closes this tab and its session
        QObject::connect(closeButton, &QPushButton::clicked, page, [=]() {
            session->cancelRunning(); // stop its running command first

            if (sessions->count() == 1) { // last tab: close the app
                page->window()->close();
                return;
            }

            bool wasActive = titleButton->isChecked();
            int index = sessions->indexOf(session);

            tab->hide();
            tabsLayout->removeWidget(tab);
            tab->deleteLater();
            sessions->removeWidget(session);
            session->deleteLater();

            if (wasActive) {
                // show the neighbouring tab and highlight it
                int next = qMin(index, sessions->count() - 1);
                sessions->setCurrentIndex(next);
                if (QLayoutItem *item = tabsLayout->itemAt(next)) {
                    if (QPushButton *b = item->widget()->findChild<QPushButton *>("tabTitle"))
                        b->setChecked(true);
                }
                if (TerminalSession *s = static_cast<TerminalSession *>(sessions->currentWidget()))
                    s->focusInput();
            }
        });

        // The new tab becomes the active one
        titleButton->setChecked(true);
        sessions->setCurrentWidget(session);
        session->focusInput();
    };

    addTab(); // the first tab
    QObject::connect(newTabButton, &QPushButton::clicked, page, addTab);

    // The session that is currently visible
    auto currentSession = [=]() {
        return static_cast<TerminalSession *>(sessions->currentWidget());
    };

    QObject::connect(menuButton, &QPushButton::clicked, page, [=]() {
        menu->popup(menuButton->mapToGlobal(QPoint(0, menuButton->height())));
    });
    QObject::connect(clearAction, &QAction::triggered, page, [=]() {
        if (TerminalSession *s = currentSession()) s->clearOutput();
    });
    QObject::connect(copyAction, &QAction::triggered, page, [=]() {
        if (TerminalSession *s = currentSession())
            QGuiApplication::clipboard()->setText(s->allText());
    });

    return page;
}