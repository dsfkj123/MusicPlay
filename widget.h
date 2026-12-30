#ifndef WIDGET_H
#define WIDGET_H

#include <QImage>
#include <QStringList>
#include <QWidget>

QT_BEGIN_NAMESPACE
class QAudioOutput;
class QLabel;
class QListWidget;
class QMediaPlayer;
class QPushButton;
class QSlider;
QT_END_NAMESPACE

// 本地音乐播放器主窗口：自己构建界面，负责播放列表与 QMediaPlayer 的交互
class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

    // 追加文件到播放列表（也用于命令行传参）
    void addFiles(const QStringList &files);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void buildUi();
    void importFiles();
    void importFolder();
    void playRow(int row);
    void togglePlayPause();
    void playPrevious();
    void playNext();
    void playFromStart();
    void updateProgress();
    void updateTrackInfo();
    void updatePlayButton();
    void updateEmptyState();
    void setCover(const QImage &image);
    void showPlaylistMenu(const QPoint &pos);
    void removeRow(int row);
    void selectCoverPlaceholder();

    // 界面控件
    QListWidget *m_playlist = nullptr;
    QLabel *m_hint = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_cover = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_artist = nullptr;
    QLabel *m_positionLabel = nullptr;
    QLabel *m_durationLabel = nullptr;
    QSlider *m_progress = nullptr;
    QSlider *m_volume = nullptr;
    QPushButton *m_prevButton = nullptr;
    QPushButton *m_playButton = nullptr;
    QPushButton *m_nextButton = nullptr;

    // 播放引擎
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
};

#endif // WIDGET_H
