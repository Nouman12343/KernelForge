#pragma once
#include <QObject>
#include <QProcess>
#include <QString>

// Runs one command at a time without blocking the window.
// Output arrives through signals while the command is still running.
class ShellRunner : public QObject {
    Q_OBJECT
public:
    explicit ShellRunner(QObject *parent = nullptr);
    void start(const QString &command);
    bool isRunning() const;
    void cancel();
    QString currentDir() const {
        return workingDir;
    }

signals:
    void outputReceived(const QString &text);
    void errorReceived(const QString &text);
    void finished(int exitCode);

private:
    QProcess *proc;
    QString workingDir;
};