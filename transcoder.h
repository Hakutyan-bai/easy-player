#pragma once

#include <QObject>
#include <QProcess>

class Transcoder : public QObject {
    Q_OBJECT

public:
    explicit Transcoder(QObject *parent = nullptr);

    void start(const QString &inputPath);

signals:
    void finished(bool ok, const QString &outputPath, const QString &message);

private slots:
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    QString makeOutputPath(const QString &inputPath) const;

    QProcess *m_proc = nullptr;
    QString m_outputPath;
};
