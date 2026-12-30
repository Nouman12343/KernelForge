#include <QStackedWidget>
#include <QButtonGroup>
#include <QStyle>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QGuiApplication>
#include <functional>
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

// An input box that remembers previous commands, which you can browse using the Up and Down arrow keys.
class HistoryLineEdit : public QLineEdit {
public:
    std::function<void()> onInterrupt; // Called when Ctrl+C is pressed
    void remember(const QString &cmd) {
        if (history.isEmpty() || history.last() != cmd) {
            history << cmd;
        }
        pos = history.size(); // One past the newest = Empty line
    }
protected:
    void keyPressEvent(QKeyEvent *e) override {
        if (e->key() == Qt::Key_C && (e->modifiers() & Qt::ControlModifier) && !hasSelectedText()) {
            if(onInterrupt) {
                onInterrupt();
            }
            return;
        }
        if (e->key() == Qt::Key_Up) {
            if (pos > 0) {
                pos--;
                setText(history[pos]);
            }
        } else if (e->key() == Qt::Key_Down) {
            if (pos < history.size() - 1) {
                pos++;
                setText(history[pos]);
            } else {
                pos = history.size();
                clear();
            }
        } else {
            QLineEdit::keyPressEvent(e);
        }
    }
private: 
    QStringList history;
    int pos = 0;
};

// One terminal session: output area, input row and its own ShellRunner.
// Each tab will hold one of these.
class TerminalSession : public QWidget {
public:
    explicit TerminalSession(QWidget *parent = nullptr) : QWidget(parent) {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        // Output area (read-only; displayed in a monospace font)
        output = new QPlainTextEdit;
        output->setReadOnly(true);
        output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

        // Input row
        QFrame *inputBar = new QFrame;
        inputBar->setObjectName("cardFooter");
        QHBoxLayout *inputRow = new QHBoxLayout(inputBar);
        inputRow->setContentsMargins(24, 12, 24, 12);
        input = new HistoryLineEdit;
        input->setPlaceholderText("Type a command, e.g. echo hello");
        input->setObjectName("terminalInput");
        QLabel *promptLabel = new QLabel;
        promptLabel->setObjectName("prompt");

        inputRow->addWidget(promptLabel);
        inputRow->addWidget(input, 1);

        layout->addWidget(output, 1);
        layout->addWidget(inputBar);

        shell = new ShellRunner(this);
        // Builds the prompt text from the current folder, e.g. [guest@kernelforge debug]$
        auto promptText = [this]() -> QString {
            QDir dir(shell->currentDir());
            QString name = dir.dirName();
            if (name.isEmpty()) {
                name = QDir::toNativeSeparators(dir.path()); // A drive root like C:
            }
            if (name.length() > 20) {
                name = "..." + name.right(17); // Keep the end of long names
            }
            return QString("[guest@kernelforge %1]$").arg(name);
        };
        promptLabel->setText(promptText());

        // Colors for the different kinds of text
        const QColor promptColor(62, 207, 142);
        const QColor commandColor(242, 242, 242);
        const QColor resultColor(190, 190, 198);
        const QColor errorColor(255, 123, 114);
        const QColor dimColor(107, 107, 115);

        // Append colored text at the end without forcing a new line (needed for streaming).
        auto appendColored = [this](const QString &text, const QColor &color) {
            QTextCursor cursor = output->textCursor();
            cursor.movePosition(QTextCursor::End);
            QTextCharFormat format;
            format.setForeground(color);
            cursor.insertText(text, format);
            output->setTextCursor(cursor);
            output->ensureCursorVisible();
        };

        appendColored("KernelForge terminal. Type a command and press Enter.", dimColor);

        QObject::connect(shell, &ShellRunner::outputReceived, this, [=](const QString &text) {
            appendColored(text, resultColor);
        });
        QObject::connect(shell, &ShellRunner::errorReceived, this, [=](const QString &text) {
            appendColored(text, errorColor);
        });
        QObject::connect(shell, &ShellRunner::finished, this, [=](int code) {
            appendColored(QString("\n[finished, exit code %1]\n").arg(code), dimColor);
            promptLabel->setText(promptText());
        });

        auto submit = [=]() {
            input->setFocus();
            QString cmd = input->text().trimmed();
            if (cmd.isEmpty()) return;
            if (cmd == "clear" || cmd == "cls") {
                input->remember(cmd);
                input->clear();
                output->clear();
                return;
            }
            if (shell->isRunning()) {
                appendColored("\n[a command is still running]\n", dimColor);
                return;
            }
            appendColored("\n" + promptText() + " ", promptColor);
            appendColored(cmd + "\n", commandColor);
            input->remember(cmd);
            input->clear();
            shell->start(cmd);
        };

        QObject::connect(input, &QLineEdit::returnPressed, this, submit);
        // Add the Ctrl+C handler right after that returnPressed connect:
        input->onInterrupt = [=]() {
            if (shell->isRunning()) {
                appendColored("^C\n", dimColor);
                shell->cancel();
            } else {
                input->clear(); // Nothing running: Just clear the typed text
            }
        };
    }

    // Things the tab bar needs from a session
    void clearOutput() { output->clear(); }
    QString allText() const { return output->toPlainText(); }
    void cancelRunning() { if (shell->isRunning()) shell->cancel(); }
    void focusInput() { input->setFocus(); }

private:
    QPlainTextEdit *output;
    HistoryLineEdit *input;
    ShellRunner *shell;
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