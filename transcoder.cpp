#include "transcoder.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

Transcoder::Transcoder(QObject *parent) : QObject(parent) {
    m_proc = new QProcess(this);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &Transcoder::onFinished);
}

void Transcoder::start(const QString &inputPath) {
    if (m_proc->state() != QProcess::NotRunning) {
        m_proc->kill();
        m_proc->waitForFinished(2000);
    }

    m_outputPath = makeOutputPath(inputPath);

    QStringList args;
    args << "-y"
         << "-i" << inputPath
         << "-c:v" << "libx264"
         << "-preset" << "veryfast"
         << "-crf" << "23"
         << "-pix_fmt" << "yuv420p"
         << "-c:a" << "aac"
         << "-b:a" << "192k"
         << "-movflags" << "+faststart"
         << m_outputPath;

    // Use ffmpeg from PATH.
    m_proc->setProgram("ffmpeg");
    m_proc->setArguments(args);

    // Merge stderr for a single readable message on failure.
    m_proc->setProcessChannelMode(QProcess::MergedChannels);

    m_proc->start();
    if (!m_proc->waitForStarted(2000)) {
        emit finished(false, QString(), "Failed to start ffmpeg. Please ensure ffmpeg is in PATH.");
    }
}

void Transcoder::onFinished(int exitCode, QProcess::ExitStatus exitStatus) {
    const QByteArray out = m_proc->readAll();

    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
        const QString msg = QString::fromLocal8Bit(out);
        emit finished(false, QString(), msg.isEmpty() ? "ffmpeg failed." : msg);
        return;
    }

    emit finished(true, m_outputPath, QString());
}

QString Transcoder::makeOutputPath(const QString &inputPath) const {
    const QString tmp = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QFileInfo fi(inputPath);

    const QString base = fi.completeBaseName();
    const QString stamp = QString::number(QDateTime::currentMSecsSinceEpoch());

    QDir d(tmp);
    return d.filePath(QString("%1_qttrans_%2.mp4").arg(base, stamp));
}
