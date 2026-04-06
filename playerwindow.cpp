#include "playerwindow.h"

#include <QAudioOutput>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressDialog>
#include <QSlider>
#include <QToolButton>
#include <QUrl>
#include <QVideoWidget>
#include <QWidget>

#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QEvent>
#include <QHoverEvent>
#include <QApplication>

#include "transcoder.h"

static constexpr int kSeekGranularityMs = 1000; // slider is in seconds

PlayerWindow::PlayerWindow(QWidget *parent) : QMainWindow(parent) {
    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_player->setAudioOutput(m_audio);

    m_video = new QVideoWidget(this);
    m_player->setVideoOutput(m_video);

    m_transcoder = new Transcoder(this);

    m_central = new QWidget(this);
    m_central->setAutoFillBackground(true);
    m_defaultCentralPalette = m_central->palette();

    m_rootLayout = new QVBoxLayout(m_central);
    m_rootLayout->setContentsMargins(8, 8, 8, 8);
    m_rootLayout->setSpacing(0);
    m_rootLayout->addWidget(m_video, 1);

    // Controls row
    m_controlsBar = new QWidget(this);
    auto *controls = new QHBoxLayout(m_controlsBar);
    m_controlsBar->setLayout(controls);
    m_controlsBar->setFixedHeight(46);
    m_controlsBar->setMouseTracking(true);
    m_controlsBar->setAutoFillBackground(true);
    m_controlsBar->setStyleSheet(
        "#qt_controlbar { background: rgba(255, 255, 255, 200); } "
        "QToolButton { background: transparent; color: black; } "
        "QLabel { background: transparent; color: black; } "
        "QSlider { background: transparent; } "
        "QComboBox { background: transparent; color: black; } "
        "QComboBox QAbstractItemView { background: white; color: black; }"
    );
    m_controlsBar->setObjectName("qt_controlbar");

    m_controlsHideTimer = new QTimer(this);
    m_controlsHideTimer->setSingleShot(true);
    connect(m_controlsHideTimer, &QTimer::timeout, this, &PlayerWindow::hideControlsForFullscreen);

    setMouseTracking(true);
    if (m_central) m_central->setMouseTracking(true);

    m_video->setMouseTracking(true);
    m_video->setAttribute(Qt::WA_Hover, true);

    // Catch movement events reliably (including native video surfaces).
    qApp->installEventFilter(this);
    m_video->installEventFilter(this);

    m_openBtn = new QToolButton(this);
    m_openBtn->setText("Open");

    m_playPauseBtn = new QToolButton(this);
    m_playPauseBtn->setText("Play");

    m_fullscreenBtn = new QToolButton(this);
    m_fullscreenBtn->setText("Fullscreen");

    m_seek = new QSlider(Qt::Horizontal, this);
    m_seek->setRange(0, 0);

    m_timeLabel = new QLabel("00:00 / 00:00", this);
    m_timeLabel->setMinimumWidth(140);

    m_volume = new QSlider(Qt::Horizontal, this);
    m_volume->setRange(0, 100);
    m_volume->setValue(100);

    m_rate = new QComboBox(this);
    m_rate->addItem("0.5x", 0.5);
    m_rate->addItem("0.75x", 0.75);
    m_rate->addItem("1.0x", 1.0);
    m_rate->addItem("1.25x", 1.25);
    m_rate->addItem("1.5x", 1.5);
    m_rate->addItem("2.0x", 2.0);
    m_rate->setCurrentIndex(2);

    controls->addWidget(m_openBtn);
    controls->addWidget(m_playPauseBtn);
    controls->addWidget(m_fullscreenBtn);
    controls->addWidget(m_seek, 1);
    controls->addWidget(m_timeLabel);
    controls->addWidget(new QLabel("Vol", this));
    controls->addWidget(m_volume);
    controls->addWidget(new QLabel("Rate", this));
    controls->addWidget(m_rate);

    m_rootLayout->addWidget(m_controlsBar);

    setCentralWidget(m_central);
    setWindowTitle("Qt Video Player");

    // Signals
    connect(m_openBtn, &QToolButton::clicked, this, &PlayerWindow::openFile);
    connect(m_playPauseBtn, &QToolButton::clicked, this, &PlayerWindow::togglePlayPause);
    connect(m_fullscreenBtn, &QToolButton::clicked, this, &PlayerWindow::toggleFullscreen);

    connect(m_player, &QMediaPlayer::durationChanged, this, &PlayerWindow::onDurationChanged);
    connect(m_player, &QMediaPlayer::positionChanged, this, &PlayerWindow::onPositionChanged);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &PlayerWindow::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, &PlayerWindow::onPlaybackStateChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this, &PlayerWindow::onErrorOccurred);

    connect(m_seek, &QSlider::sliderPressed, this, &PlayerWindow::onSeekSliderPressed);
    connect(m_seek, &QSlider::sliderReleased, this, &PlayerWindow::onSeekSliderReleased);

    connect(m_volume, &QSlider::valueChanged, this, &PlayerWindow::onVolumeChanged);
    connect(m_rate, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PlayerWindow::onRateChanged);

    connect(m_transcoder, &Transcoder::finished, this, &PlayerWindow::onTranscodeFinished);

    m_audio->setVolume(1.0);
    m_player->setPlaybackRate(1.0);
}

void PlayerWindow::openFile() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Open video",
        QString(),
        "Video Files (*.mp4 *.mkv *.avi *.mov *.webm *.flv *.m4v);;All Files (*)");

    if (path.isEmpty()) return;
    loadMedia(path);
}

void PlayerWindow::loadMedia(const QString &filePath) {
    m_currentInput = filePath;
    m_currentPlayable.clear();
    m_transcodeTried = false;

    m_player->stop();
    m_player->setSource(QUrl::fromLocalFile(filePath));
    m_player->play();

    m_playPauseBtn->setText("Pause");
}

void PlayerWindow::togglePlayPause() {
    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
        m_player->pause();
        m_playPauseBtn->setText("Play");
    } else {
        m_player->play();
        m_playPauseBtn->setText("Pause");
    }
}

void PlayerWindow::toggleFullscreen() {
    if (isFullScreen()) {
        showNormal();
        m_fullscreenBtn->setText("Fullscreen");

        if (m_rootLayout) m_rootLayout->setContentsMargins(m_normalMargin, m_normalMargin, m_normalMargin, m_normalMargin);

        // Restore normal palette so controls remain readable.
        if (m_central) m_central->setPalette(m_defaultCentralPalette);

        if (m_controlsHideTimer) m_controlsHideTimer->stop();
        if (m_controlsBar) m_controlsBar->show();
        m_controlsVisible = true;
    } else {
        showFullScreen();
        m_fullscreenBtn->setText("Exit FS");

        if (m_rootLayout) m_rootLayout->setContentsMargins(0, 0, 0, 0);

        // Only in fullscreen, make background black to eliminate white borders.
        if (m_central) {
            QPalette pal = m_defaultCentralPalette;
            pal.setColor(QPalette::Window, Qt::black);
            m_central->setPalette(pal);
        }

        // Start in "controls visible" state, then the hide timer will apply.
        showControlsTemporarily();
    }
}

bool PlayerWindow::eventFilter(QObject *watched, QEvent *event) {
    // During fullscreen, show the controls when the mouse approaches the bottom.
    // Some video backends don't reliably deliver MouseMove unless a button is pressed, so we also use HoverMove.
    if (isFullScreen()) {
        if (watched == m_video || watched == this || watched == m_central) {
            const bool isMove = (event->type() == QEvent::MouseMove) ||
                                (event->type() == QEvent::HoverMove);
            if (isMove && m_video) {
                QPoint globalPos;
                if (event->type() == QEvent::MouseMove) {
                    auto *me = static_cast<QMouseEvent *>(event);
                    globalPos = me->globalPosition().toPoint();
                } else {
                    auto *he = static_cast<QHoverEvent *>(event);
                    globalPos = QCursor::pos();
                    (void)he;
                }

                const QPoint local = m_video->mapFromGlobal(globalPos);
                const int y = local.y();
                const int h = m_video->height();
                const bool nearBottom = (h - y) <= m_revealZonePx;
                if (nearBottom) {
                    showControlsTemporarily();
                }
            }
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void PlayerWindow::keyPressEvent(QKeyEvent *event) {
    if (isFullScreen()) {
        // Show controls on any keystroke. We'll auto-hide only if playing.
        showControlsTemporarily();
    }

    if (event->key() == Qt::Key_Escape && isFullScreen()) {
        toggleFullscreen();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_F11) {
        toggleFullscreen();
        event->accept();
        return;
    }

    QMainWindow::keyPressEvent(event);
}

void PlayerWindow::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        toggleFullscreen();
        event->accept();
        return;
    }
    QMainWindow::mouseDoubleClickEvent(event);
}

void PlayerWindow::mouseMoveEvent(QMouseEvent *event) {
    // Intentionally don't show controls here (we gate it by "near bottom" via eventFilter on m_video).
    QMainWindow::mouseMoveEvent(event);
}

void PlayerWindow::hideControlsForFullscreen() {
    if (!isFullScreen()) return;
    if (!m_controlsBar) return;

    // Don't auto-hide when paused / stopped.
    if (m_player->playbackState() != QMediaPlayer::PlayingState) return;

    m_controlsBar->hide();
    m_controlsVisible = false;
}

void PlayerWindow::showControlsTemporarily() {
    if (!isFullScreen()) return;
    if (!m_controlsBar || !m_controlsHideTimer) return;

    if (!m_controlsVisible) {
        m_controlsBar->show();
        m_controlsVisible = true;
    }

    // Auto-hide only while actually playing.
    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
        m_controlsHideTimer->start(2000);
    } else {
        m_controlsHideTimer->stop();
    }
}

void PlayerWindow::onPlaybackStateChanged(QMediaPlayer::PlaybackState state) {
    if (!isFullScreen()) return;

    if (state == QMediaPlayer::PlayingState) {
        // If controls are visible, resume auto-hide.
        if (m_controlsVisible && m_controlsHideTimer) {
            m_controlsHideTimer->start(2000);
        }
    } else {
        // Paused/Stopped: keep controls visible.
        if (m_controlsHideTimer) m_controlsHideTimer->stop();
        if (m_controlsBar) m_controlsBar->show();
        m_controlsVisible = true;
    }
}

void PlayerWindow::onDurationChanged(qint64 durationMs) {
    m_durationMs = durationMs;
    const int durationS = (durationMs <= 0) ? 0 : int(durationMs / kSeekGranularityMs);
    m_seek->setRange(0, durationS);
    m_timeLabel->setText(QString("%1 / %2")
                             .arg(formatTime(m_player->position()))
                             .arg(formatTime(durationMs)));
}

void PlayerWindow::onPositionChanged(qint64 positionMs) {
    if (!m_userSeeking) {
        m_seek->setValue(int(positionMs / kSeekGranularityMs));
    }
    m_timeLabel->setText(QString("%1 / %2")
                             .arg(formatTime(positionMs))
                             .arg(formatTime(m_durationMs)));
}

void PlayerWindow::onMediaStatusChanged(QMediaPlayer::MediaStatus status) {
    if (status == QMediaPlayer::EndOfMedia) {
        m_playPauseBtn->setText("Play");
    }
}

void PlayerWindow::onErrorOccurred(QMediaPlayer::Error error, const QString &errorString) {
    if (error == QMediaPlayer::NoError) return;

    // Only auto-transcode on format errors (codec unsupported).
    if (error == QMediaPlayer::FormatError && !m_transcodeTried && !m_currentInput.isEmpty()) {
        m_transcodeTried = true;
        startTranscode(m_currentInput);
        return;
    }

    QMessageBox::critical(this, "Playback error", errorString);
}

void PlayerWindow::onSeekSliderPressed() {
    m_userSeeking = true;
}

void PlayerWindow::onSeekSliderReleased() {
    const qint64 targetMs = qint64(m_seek->value()) * kSeekGranularityMs;
    m_player->setPosition(targetMs);
    m_userSeeking = false;
}

void PlayerWindow::onVolumeChanged(int v) {
    m_audio->setVolume(double(v) / 100.0);
}

void PlayerWindow::onRateChanged(int index) {
    const double rate = m_rate->itemData(index).toDouble();
    m_player->setPlaybackRate(rate);
}

void PlayerWindow::startTranscode(const QString &inputPath) {
    if (m_progress) {
        m_progress->deleteLater();
        m_progress = nullptr;
    }

    m_progress = new QProgressDialog("Transcoding with ffmpeg...", QString(), 0, 0, this);
    m_progress->setWindowModality(Qt::WindowModal);
    m_progress->setCancelButton(nullptr);
    m_progress->setMinimumDuration(0);
    m_progress->show();

    m_playPauseBtn->setEnabled(false);
    m_openBtn->setEnabled(false);
    m_seek->setEnabled(false);

    m_transcoder->start(inputPath);
}

void PlayerWindow::onTranscodeFinished(bool ok, const QString &outputPath, const QString &message) {
    if (m_progress) {
        m_progress->hide();
        m_progress->deleteLater();
        m_progress = nullptr;
    }

    m_playPauseBtn->setEnabled(true);
    m_openBtn->setEnabled(true);
    m_seek->setEnabled(true);

    if (!ok) {
        QMessageBox::critical(this, "Transcode failed", message);
        return;
    }

    m_currentPlayable = outputPath;
    m_player->stop();
    m_player->setSource(QUrl::fromLocalFile(outputPath));
    m_player->play();
    m_playPauseBtn->setText("Pause");
}

QString PlayerWindow::formatTime(qint64 ms) {
    if (ms < 0) ms = 0;
    const qint64 totalSec = ms / 1000;
    const qint64 sec = totalSec % 60;
    const qint64 min = (totalSec / 60) % 60;
    const qint64 hr = totalSec / 3600;

    if (hr > 0) {
        return QString("%1:%2:%3")
            .arg(hr, 2, 10, QLatin1Char('0'))
            .arg(min, 2, 10, QLatin1Char('0'))
            .arg(sec, 2, 10, QLatin1Char('0'));
    }

    return QString("%1:%2")
        .arg(min, 2, 10, QLatin1Char('0'))
        .arg(sec, 2, 10, QLatin1Char('0'));
}
