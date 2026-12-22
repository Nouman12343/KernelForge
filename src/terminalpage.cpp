#include "pages.h"
#include "shell.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFontDatabase>
#include <QTextCursor>

// TEMPORARY stub, replaced in the terminal page step
QWidget *createTerminalPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *root = new QVBoxLayout(page);

    // Output area (read-only; displayed in a monospace font)
    QPlainTextEdit *output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    output->appendPlainText("KernelForge terminal. Type a command and press Enter.");

    // Input row
    QHBoxLayout *inputRow = new QHBoxLayout;
    QLineEdit *input = new QLineEdit;
    input->setPlaceholderText("Type a command, e.g. echo hello");
    QPushButton *runButton = new QPushButton("Run");
    QPushButton *cancelButton = new QPushButton("Cancel");

    inputRow->addWidget(new QLabel(">"));
    inputRow->addWidget(input, 1);
    inputRow->addWidget(runButton);
    inputRow->addWidget(cancelButton);

    root->addWidget(output, 1);
    root->addLayout(inputRow);

    ShellRunner *shell = new ShellRunner(page);

    // Append text without automatically starting a new line (required for streaming).
    auto append = [=](const QString &text) {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(text);
        output->moveCursor(QTextCursor::End);
    };

    QObject::connect(shell, &ShellRunner::outputReceived, page, append);
    QObject::connect(shell, &ShellRunner::errorReceived, page, append);
    QObject::connect(shell, &ShellRunner::finished, page, [=](int code) {
        append(QString("\n[finished, exit code %1]\n").arg(code));
    });

    auto submit = [=]() {
        QString cmd = input->text().trimmed();
        if (cmd.isEmpty()) return;
        if (shell->isRunning()) {
            append("\n[a command is still running]\n");
            return;
        }
        append("\n> " + cmd + "\n");
        input->clear();
        shell->start(cmd);
    };

    QObject::connect(input, &QLineEdit::returnPressed, page, submit);
    QObject::connect(runButton, &QPushButton::clicked, page, submit);
    QObject::connect(cancelButton, &QPushButton::clicked, page, [=]() {
        if (shell->isRunning()) {
            shell->cancel();
        } else {
            append("\n[nothing to cancel]\n");
        }
    });

    return page;
}