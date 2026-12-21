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

// TEMPORARY empty versions, replaced in the next steps
void ShellRunner::start(const QString &command) {
    if (isRunning()) {
        return;
    }
    proc->setWorkingDirectory(workingDir);
#ifdef Q_OS_WIN
    proc->start("cmd", {"/c", command});
#else
    proc->start("sh", {"-c", command});
#endif
} 
void ShellRunner::cancel() {}