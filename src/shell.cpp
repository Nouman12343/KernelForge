#include "shell.h"
#include <QDir>

ShellRunner::ShellRunner(QObject *parent):QObject(parent), proc(new QProcess(this)) {
    workingDir = QDir::currentPath();

    // Live output: Fires every time the command prints something.
    connect(proc, &QProcess::readyReadStandardOutput, this, [this]() {
        emit outputReceived(QString::fromLocal8Bit(proc->readAllStandardOutput()));
    });
    connect(proc, &QProcess::readyReadStandardError, this, [this]() {
        emit errorReceived(QString::fromLocal8Bit(proc->readAllStandardError()));
    });
    connect(proc, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus) {
        emit finished(exitCode);
    });
    connect(proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            emit errorReceived("Could not start the command.\n");
            emit finished(-1);
        }
    });
}

bool ShellRunner::isRunning() const {
    return proc->state() != QProcess::NotRunning;
}

// Starts a command without blocking the window
void ShellRunner::start(const QString &command) {
    if (isRunning()) return;
    QString cmd = command.trimmed();
    if (cmd == "cd" || cmd.startsWith("cd ")) {
        QString arg = cmd.mid(2).trimmed();
        if (arg.startsWith("/d ", Qt::CaseInsensitive)) {
            arg = arg.mid(3).trimmed();
        }
        if (arg.size() >= 2 && arg.startsWith('"') && arg.endsWith('"')) {
            arg = arg.mid(1, arg.size() - 2);
        }

        if (arg.isEmpty()) {
            emit outputReceived(QDir::toNativeSeparators(workingDir) + "\n");
            emit finished(0);
            return;
        }
        QDir dir(workingDir);
        if (dir.cd(arg)) {
            workingDir = dir.absolutePath();
            emit outputReceived(QDir::toNativeSeparators(workingDir) + "\n");
            emit finished(0);
        } else {
            emit errorReceived("The system cannot find the path specified.\n");
            emit finished(1);
        }
        return;
    }
    proc->setWorkingDirectory(workingDir);
#ifdef Q_OS_WIN
    proc->start("cmd", {"/c", command});
#else
    proc->start("sh", {"-c", command});
#endif
}
void ShellRunner::cancel() {
    if (!isRunning()) return;
#ifdef Q_OS_WIN 
    QProcess::execute("taskkill", {"/F", "/T", "/PID", QString::number(proc->processId())});
#else   
    proc->kill();
#endif
}