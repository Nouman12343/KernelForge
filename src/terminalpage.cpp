#include <QVBoxLayout>
#include <QKeyEvent>
#include <QGuiApplication>
#include <QFrame>
#include <QTextCharFormat>
#include <QColor>
#include <QClipboard>
#include <QDir>
#include <QStringList>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFontDatabase>
#include <QTextCursor>
#include "pages.h"
#include "shell.h"
#include "icons.h"

// An input box that remembers previous commands, which you can browse using the Up and Down arrow keys.
class HistoryLineEdit : public QLineEdit {
public:
    void remember(const QString &cmd) {
        if (history.isEmpty() || history.last() != cmd) {
            history << cmd;
        }
        pos = history.size(); // One past the newest = Empty line
    }
protected:
    void keyPressEvent(QKeyEvent *e) override {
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
 
QWidget *createTerminalPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(32, 32, 32, 32); // Space around the card

    QFrame *card = new QFrame;
    card->setObjectName("card");
    pageLayout->addWidget(card);

    QVBoxLayout *root = new QVBoxLayout(card);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header row: Title and buttons
    QFrame *headerBar = new QFrame;
    headerBar->setObjectName("cardHeader");
    QHBoxLayout *header = new QHBoxLayout(headerBar);
    header->setContentsMargins(24, 14, 24, 14);
    QPushButton *clearButton = new QPushButton("Clear");
    QPushButton *copyButton = new QPushButton("Copy");
    copyButton->setObjectName("flatButton");
    clearButton->setObjectName("flatButton");
    copyButton->setIcon(makeButtonIcon("copy"));
    clearButton->setIcon(makeButtonIcon("trash"));
    copyButton->setIconSize(QSize(16, 16));
    clearButton->setIconSize(QSize(16, 16));
    QLabel *title = new QLabel("Command Prompt");
    title->setObjectName("pageTitle");
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(copyButton);
    header->addWidget(clearButton);

    // Output area (read-only; displayed in a monospace font)
    QPlainTextEdit *output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    // Input row
    QFrame *inputBar = new QFrame;
    inputBar->setObjectName("cardFooter");
    QHBoxLayout *inputRow = new QHBoxLayout(inputBar);
    inputRow->setContentsMargins(24, 12, 24, 12);
    HistoryLineEdit *input = new HistoryLineEdit;
    input->setPlaceholderText("Type a command, e.g. echo hello");
    input->setObjectName("terminalInput");
    QLabel *promptLabel = new QLabel;
    promptLabel->setObjectName("prompt");
    QPushButton *runButton = new QPushButton("Run");
    QPushButton *cancelButton = new QPushButton("Cancel");
    cancelButton->setObjectName("flatButton");
    runButton->setObjectName("runButton");

    inputRow->addWidget(promptLabel);
    inputRow->addWidget(input, 1);
    inputRow->addWidget(runButton);
    inputRow->addWidget(cancelButton);

    root->addWidget(headerBar);
    root->addWidget(output, 1);
    root->addWidget(inputBar);

    ShellRunner *shell = new ShellRunner(page);
    // Builds the prompt text from the current folder, e.g. [guest@kernelforge debug]$
    auto promptText = [shell]() -> QString {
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
    const QColor promptColor(62, 207, 142); // Green prompt
    const QColor commandColor(242, 242, 242); // Bright prompt
    const QColor resultColor(190, 190, 198);  // Normal output
    const QColor errorColor(255, 123, 114);   // Error output
    const QColor dimColor(107, 107, 115);     // Notes like [finished...]

    // Append colored text at the end without forcing a new line (needed for streaming).
    auto appendColored = [=](const QString &text, const QColor &color) {
        QTextCursor cursor = output->textCursor();
        cursor.movePosition(QTextCursor::End);
        QTextCharFormat format;
        format.setForeground(color);
        cursor.insertText(text, format);
        output->setTextCursor(cursor);
        output->ensureCursorVisible();
    };

    // Plain output uses the normal result color
    auto append = [=](const QString &text) {
        appendColored(text, resultColor);
    };

    appendColored("KernelForge terminal. Type a command and press Enter.", dimColor);

    QObject::connect(shell, &ShellRunner::outputReceived, page, append);
    QObject::connect(shell, &ShellRunner::errorReceived, page, [=](const QString &text) {
        appendColored(text, errorColor);
    });
    QObject::connect(shell, &ShellRunner::finished, page, [=](int code) {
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

    QObject::connect(input, &QLineEdit::returnPressed, page, submit);
    QObject::connect(runButton, &QPushButton::clicked, page, submit);
    QObject::connect(cancelButton, &QPushButton::clicked, page, [=]() {
        if (shell->isRunning()) {
            shell->cancel();
        } else {
            appendColored("\n[nothing to cancel]\n", dimColor);
        }
    });
    QObject::connect(clearButton, &QPushButton::clicked, page, [=]() {
        output->clear();
    });
    QObject::connect(copyButton, &QPushButton::clicked, page, [=]() {
        QGuiApplication::clipboard()->setText(output->toPlainText());
    });

    return page;
}