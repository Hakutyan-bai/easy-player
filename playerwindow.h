#pragma once

#include <QMainWindow>
#include <QMediaPlayer>

#include <QPointer>
#include <QPalette>

class QEvent;
class QKeyEvent;
class QMouseEvent;
class QTimer;
class QVBoxLayout;
class QWidget;

class QAudioOutput;
class QVideoWidget;
class QSlider;
class QLabel;
class QToolButton;
class QComboBox;
class QProgressDialog;

class Transcoder;

class PlayerWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit PlayerWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void openFile();
    void togglePlayPause();
    void toggleFullscreen();
    void hideControlsForFullscreen();
    void showControlsTemporarily();
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);

    void onDurationChanged(qint64 durationMs);
    void onPositionChanged(qint64 positionMs);
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onErrorOccurred(QMediaPlayer::Error error, const QString &errorString);

    void onSeekSliderPressed();
    void onSeekSliderReleased();

    void onVolumeChanged(int v);
    void onRateChanged(int index);

    void onTranscodeFinished(bool ok, const QString &outputPath, const QString &message);

private:
    void loadMedia(const QString &filePath);
    void startTranscode(const QString &inputPath);

    static QString formatTime(qint64 ms);

private:
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
    QVideoWidget *m_video = nullptr;

    QToolButton *m_openBtn = nullptr;
    QToolButton *m_playPauseBtn = nullptr;
    QToolButton *m_fullscreenBtn = nullptr;

    QSlider *m_seek = nullptr;     // seconds
    QLabel *m_timeLabel = nullptr;

    QSlider *m_volume = nullptr;   // 0..100
    QComboBox *m_rate = nullptr;

    QPointer<QWidget> m_central;
    QPalette m_defaultCentralPalette;

    QPointer<QVBoxLayout> m_rootLayout;
    int m_normalMargin = 8;

    QPointer<QWidget> m_controlsBar;
    QPointer<QTimer> m_controlsHideTimer;
    bool m_controlsVisible = true;
    int m_revealZonePx = 90;

    bool m_userSeeking = false;
    qint64 m_durationMs = 0;

    QString m_currentInput;
    QString m_currentPlayable;
    bool m_transcodeTried = false;

    Transcoder *m_transcoder = nullptr;
    QProgressDialog *m_progress = nullptr;
};
