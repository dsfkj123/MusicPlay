#include "widget.h"

#include <QAudioOutput>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMenu>
#include <QMimeData>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSet>
#include <QShortcut>
#include <QSlider>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#include <limits>

namespace {

const QStringList &audioNameFilters()
{
    static const QStringList filters{
        QStringLiteral("*.mp3"), QStringLiteral("*.wav"), QStringLiteral("*.flac"),
        QStringLiteral("*.aac"), QStringLiteral("*.m4a"), QStringLiteral("*.ogg"),
        QStringLiteral("*.opus"), QStringLiteral("*.wma"), QStringLiteral("*.aiff"),
        QStringLiteral("*.ape")
    };
    return filters;
}

bool isAudioFile(const QString &path)
{
    static const QStringList suffixes{
        QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("flac"),
        QStringLiteral("aac"), QStringLiteral("m4a"), QStringLiteral("ogg"),
        QStringLiteral("opus"), QStringLiteral("wma"), QStringLiteral("aiff"),
        QStringLiteral("ape")
    };
    return suffixes.contains(QFileInfo(path).suffix().toLower());
}

QStringList collectAudioFiles(const QString &dir)
{
    QStringList files;
    QDirIterator it(dir, audioNameFilters(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
        files << it.next();
    files.sort(Qt::CaseInsensitive);
    return files;
}

QString formatTime(qint64 milliseconds)
{
    const qint64 totalSeconds = qMax<qint64>(0, milliseconds) / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;
    if (hours > 0)
        return QStringLiteral("%1:%2:%3").arg(hours)
                .arg(minutes, 2, 10, QLatin1Char('0'))
                .arg(seconds, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2").arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString metaText(const QMediaMetaData &data, QMediaMetaData::Key key)
{
    const QVariant value = data.value(key);
    if (value.metaType().id() == QMetaType::QStringList)
        return value.toStringList().join(QStringLiteral(" / ")).trimmed();
    return value.toString().trimmed();
}

const char *kStyleSheet = R"QSS(
#pageTitle {
    color: #1c1c1e;
    font-size: 15px;
    font-weight: 600;
}
#countLabel {
    color: #9a9aa2;
    font-size: 12px;
}
#hint {
    color: #a3a3ab;
    font-size: 12px;
}

QPushButton#ghostButton {
    color: #7c7c84;
    background-color: transparent;
    border: none;
    border-radius: 8px;
    padding: 6px 10px;
    font-size: 12px;
}
QPushButton#ghostButton:hover {
    color: #1c1c1e;
    background-color: #f0f0f3;
}
QPushButton#ghostButton:pressed {
    background-color: #e8e8ec;
}

QFrame#divider {
    background-color: #ebebef;
    border: none;
}

#trackTitle {
    color: #1c1c1e;
    font-size: 13px;
    font-weight: 600;
}
#trackArtist {
    color: #8a8a90;
    font-size: 11px;
}
#timeLabel {
    color: #a3a3ab;
    font-size: 10px;
}

QPushButton#roundButton {
    color: #6e6e76;
    background-color: transparent;
    border: none;
    border-radius: 15px;
    font-family: "Segoe UI Symbol";
    font-size: 10px;
}
QPushButton#roundButton:hover {
    color: #1c1c1e;
}
QPushButton#playButton {
    color: #fafafb;
    background-color: #1c1c1e;
    border: none;
    border-radius: 20px;
    font-family: "Segoe UI Symbol";
    font-size: 13px;
}
QPushButton#playButton:hover {
    background-color: #33333a;
}
QPushButton#playButton:pressed {
    background-color: #000000;
}

QListWidget#playlist {
    background-color: transparent;
    border: none;
    padding: 0;
    outline: 0;
}
QListWidget#playlist::item {
    color: #4a4a52;
    padding: 8px 10px;
    border-radius: 6px;
}
QListWidget#playlist::item:hover {
    background-color: #f4f4f6;
    color: #1c1c1e;
}
QListWidget#playlist::item:selected {
    background-color: #ececf0;
    color: #1c1c1e;
}

QSlider::groove:horizontal {
    height: 3px;
    background-color: #e2e2e7;
    border-radius: 1px;
}
QSlider::sub-page:horizontal {
    background-color: #1c1c1e;
    border-radius: 1px;
}
QSlider::handle:horizontal {
    width: 9px;
    height: 9px;
    margin: -3px 0;
    border-radius: 4px;
    background-color: #1c1c1e;
}
QSlider::handle:horizontal:hover {
    background-color: #000000;
}
QSlider#volumeSlider::handle:horizontal {
    width: 7px;
    height: 7px;
    margin: -2px 0;
    border-radius: 3px;
}

QScrollBar:vertical {
    background: transparent;
    width: 6px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background-color: #dcdce1;
    border-radius: 3px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover {
    background-color: #c4c4cb;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}

QMenu {
    background-color: #ffffff;
    border: 1px solid #e8e8ec;
    border-radius: 8px;
    padding: 5px;
    color: #3a3a42;
}
QMenu::item {
    padding: 6px 20px 6px 14px;
    border-radius: 5px;
}
QMenu::item:selected {
    background-color: #f0f0f3;
    color: #1c1c1e;
}
QMenu::separator {
    height: 1px;
    background-color: #ececf0;
    margin: 4px 8px;
}
)QSS";

} // namespace

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , m_player(new QMediaPlayer(this))
    , m_audio(new QAudioOutput(this))
{
    // 音频输出挂在播放器上，音量默认 70%
    m_player->setAudioOutput(m_audio);
    m_audio->setVolume(0.7f);

    buildUi();
    setStyleSheet(QString::fromUtf8(kStyleSheet));

    setAcceptDrops(true);
    setWindowTitle(QStringLiteral("音乐播放器"));
    resize(900, 600);
    setMinimumSize(640, 420);

    updatePlayButton();
    updateProgress();
    updateEmptyState();
    selectCoverPlaceholder();
}

Widget::~Widget() = default;

void Widget::buildUi()
{
    // 整体三段式：顶部标题栏、中间播放列表、底部播放控制
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 18, 24, 18);
    rootLayout->setSpacing(14);

    // 顶部标题与导入按钮
    auto *titleLabel = new QLabel(QStringLiteral("音乐"));
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    m_countLabel = new QLabel;
    m_countLabel->setObjectName(QStringLiteral("countLabel"));

    auto *addFilesButton = new QPushButton(QStringLiteral("＋ 文件"));
    addFilesButton->setObjectName(QStringLiteral("ghostButton"));
    addFilesButton->setCursor(Qt::PointingHandCursor);

    auto *addFolderButton = new QPushButton(QStringLiteral("＋ 文件夹"));
    addFolderButton->setObjectName(QStringLiteral("ghostButton"));
    addFolderButton->setCursor(Qt::PointingHandCursor);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(10);
    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(m_countLabel, 0, Qt::AlignBottom);
    headerLayout->addStretch();
    headerLayout->addWidget(addFilesButton);
    headerLayout->addWidget(addFolderButton);

    // 播放列表 / 空状态提示
    m_playlist = new QListWidget;
    m_playlist->setObjectName(QStringLiteral("playlist"));
    m_playlist->setFrameShape(QFrame::NoFrame);
    m_playlist->setSelectionMode(QAbstractItemView::SingleSelection);
    m_playlist->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_playlist->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_playlist->setContextMenuPolicy(Qt::CustomContextMenu);

    m_hint = new QLabel(QStringLiteral("拖入音乐文件，或点击右上角「＋ 文件」"));
    m_hint->setObjectName(QStringLiteral("hint"));
    m_hint->setAlignment(Qt::AlignCenter);

    auto *listArea = new QWidget;
    auto *listLayout = new QVBoxLayout(listArea);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(0);
    listLayout->addWidget(m_hint, 1);
    listLayout->addWidget(m_playlist, 1);

    // 底部分隔线与播放控制
    auto *divider = new QFrame;
    divider->setObjectName(QStringLiteral("divider"));
    divider->setFixedHeight(1);

    m_cover = new QLabel;
    m_cover->setFixedSize(44, 44);

    m_title = new QLabel(QStringLiteral("未在播放"));
    m_title->setObjectName(QStringLiteral("trackTitle"));
    m_artist = new QLabel(QStringLiteral("添加本地音乐开始"));
    m_artist->setObjectName(QStringLiteral("trackArtist"));

    auto *textColumn = new QVBoxLayout;
    textColumn->setSpacing(2);
    textColumn->addWidget(m_title);
    textColumn->addWidget(m_artist);

    m_prevButton = new QPushButton(QStringLiteral("◀◀"));
    m_prevButton->setObjectName(QStringLiteral("roundButton"));
    m_prevButton->setFixedSize(30, 30);
    m_prevButton->setToolTip(QStringLiteral("上一首"));
    m_prevButton->setCursor(Qt::PointingHandCursor);

    m_playButton = new QPushButton(QStringLiteral("▶"));
    m_playButton->setObjectName(QStringLiteral("playButton"));
    m_playButton->setFixedSize(40, 40);
    m_playButton->setCursor(Qt::PointingHandCursor);

    m_nextButton = new QPushButton(QStringLiteral("▶▶"));
    m_nextButton->setObjectName(QStringLiteral("roundButton"));
    m_nextButton->setFixedSize(30, 30);
    m_nextButton->setToolTip(QStringLiteral("下一首"));
    m_nextButton->setCursor(Qt::PointingHandCursor);

    m_positionLabel = new QLabel(QStringLiteral("00:00"));
    m_positionLabel->setObjectName(QStringLiteral("timeLabel"));
    m_positionLabel->setMinimumWidth(34);
    m_positionLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_durationLabel = new QLabel(QStringLiteral("00:00"));
    m_durationLabel->setObjectName(QStringLiteral("timeLabel"));
    m_durationLabel->setMinimumWidth(34);
    m_durationLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_progress = new QSlider(Qt::Horizontal);
    m_progress->setObjectName(QStringLiteral("progressSlider"));
    m_progress->setRange(0, 0);
    m_progress->setPageStep(5000);

    m_volume = new QSlider(Qt::Horizontal);
    m_volume->setObjectName(QStringLiteral("volumeSlider"));
    m_volume->setRange(0, 100);
    m_volume->setValue(70);
    m_volume->setFixedWidth(72);
    m_volume->setToolTip(QStringLiteral("音量"));

    auto *progressLayout = new QHBoxLayout;
    progressLayout->setSpacing(12);
    progressLayout->addWidget(m_positionLabel);
    progressLayout->addWidget(m_progress, 1);
    progressLayout->addWidget(m_durationLabel);

    auto *controlLayout = new QHBoxLayout;
    controlLayout->setSpacing(12);
    controlLayout->addWidget(m_cover);
    controlLayout->addLayout(textColumn);
    controlLayout->addStretch();
    controlLayout->addWidget(m_prevButton);
    controlLayout->addWidget(m_playButton);
    controlLayout->addWidget(m_nextButton);
    controlLayout->addSpacing(8);
    controlLayout->addWidget(m_volume);

    auto *bottomLayout = new QVBoxLayout;
    bottomLayout->setSpacing(12);
    bottomLayout->addLayout(progressLayout);
    bottomLayout->addLayout(controlLayout);

    rootLayout->addLayout(headerLayout);
    rootLayout->addWidget(listArea, 1);
    rootLayout->addWidget(divider);
    rootLayout->addLayout(bottomLayout);

    connect(addFilesButton, &QPushButton::clicked, this, &Widget::importFiles);
    connect(addFolderButton, &QPushButton::clicked, this, &Widget::importFolder);
    connect(m_playButton, &QPushButton::clicked, this, &Widget::togglePlayPause);
    connect(m_prevButton, &QPushButton::clicked, this, &Widget::playPrevious);
    connect(m_nextButton, &QPushButton::clicked, this, &Widget::playNext);
    connect(m_playlist, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { playRow(m_playlist->row(item)); });
    connect(m_playlist, &QListWidget::customContextMenuRequested, this, &Widget::showPlaylistMenu);
    connect(m_progress, &QSlider::sliderMoved, m_player, &QMediaPlayer::setPosition);
    connect(m_volume, &QSlider::valueChanged, this,
            [this](int value) { m_audio->setVolume(value / 100.0); });

    connect(m_player, &QMediaPlayer::positionChanged, this, &Widget::updateProgress);
    connect(m_player, &QMediaPlayer::durationChanged, this, &Widget::updateProgress);
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &Widget::updateTrackInfo);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState) { updatePlayButton(); });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                // 一首播完自动切下一首
                if (status == QMediaPlayer::EndOfMedia)
                    playNext();
            });
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &message) {
                if (!message.isEmpty())
                    QMessageBox::warning(this, QStringLiteral("播放失败"), message);
            });

    auto *spaceShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(spaceShortcut, &QShortcut::activated, this, &Widget::togglePlayPause);

    // Ctrl+O 打开文件
    auto *openShortcut = new QShortcut(QKeySequence::Open, this);
    connect(openShortcut, &QShortcut::activated, this, &Widget::importFiles);
}

void Widget::importFiles()
{
    // 文件选择框，支持一次添加多个文件
    const QString startDir = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("选择音乐文件"), startDir,
        QStringLiteral("音频文件 (*.mp3 *.wav *.flac *.aac *.m4a *.ogg *.opus *.wma *.aiff *.ape)"));
    if (!files.isEmpty())
        addFiles(files);
}

void Widget::importFolder()
{
    // 选择目录后递归扫描其中的音频文件
    const QString startDir = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择音乐文件夹"), startDir);
    if (dir.isEmpty())
        return;

    const QStringList files = collectAudioFiles(dir);
    if (files.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有找到音乐"),
                                 QStringLiteral("该文件夹中没有支持的音频文件。"));
        return;
    }
    addFiles(files);
}

void Widget::addFiles(const QStringList &files)
{
    // 按绝对路径去重后追加到列表；列表原本为空时自动播放第一首
    QSet<QString> existing;
    for (int i = 0; i < m_playlist->count(); ++i)
        existing.insert(m_playlist->item(i)->data(Qt::UserRole).toString());

    const bool wasEmpty = m_playlist->count() == 0;

    for (const QString &file : files) {
        const QFileInfo info(file);
        if (!info.exists() || !isAudioFile(file))
            continue;
        const QString absolutePath = info.absoluteFilePath();
        if (existing.contains(absolutePath))
            continue;
        existing.insert(absolutePath);

        auto *item = new QListWidgetItem(info.completeBaseName());
        item->setData(Qt::UserRole, absolutePath);
        item->setToolTip(absolutePath);
        m_playlist->addItem(item);
    }

    updateEmptyState();
    if (wasEmpty && m_playlist->count() > 0)
        playRow(0);
}

void Widget::playRow(int row)
{
    // 切换音源并开始播放，标题/艺术家/封面随后由 metaDataChanged 补充
    if (row < 0 || row >= m_playlist->count())
        return;

    const QString path = m_playlist->item(row)->data(Qt::UserRole).toString();
    m_playlist->setCurrentRow(row);
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->play();

    m_title->setText(QFileInfo(path).completeBaseName());
    m_artist->setText(QStringLiteral("正在加载…"));
    selectCoverPlaceholder();
}

void Widget::togglePlayPause()
{
    // 还没有音源时按当前选中行开始播放；列表为空则先打开文件选择框
    if (m_player->source().isEmpty()) {
        if (m_playlist->count() == 0) {
            importFiles();
            return;
        }
        playRow(m_playlist->currentRow() >= 0 ? m_playlist->currentRow() : 0);
        return;
    }

    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
        m_player->pause();
    } else {
        if (m_player->playbackState() == QMediaPlayer::StoppedState
            && m_player->position() >= m_player->duration())
            m_player->setPosition(0);
        m_player->play();
    }
}

void Widget::playPrevious()
{
    // 已经是第一首时从头重播
    const int row = m_playlist->currentRow();
    if (row > 0)
        playRow(row - 1);
    else if (row == 0)
        playFromStart();
}

void Widget::playNext()
{
    // 顺序播放，最后一首播完即停止
    const int row = m_playlist->currentRow();
    if (row >= 0 && row + 1 < m_playlist->count())
        playRow(row + 1);
}

void Widget::playFromStart()
{
    m_player->setPosition(0);
    m_player->play();
}

void Widget::updateProgress()
{
    // 同步进度条与时间文本；用户正在拖动滑块时不让播放位置回写滑块
    const qint64 duration = m_player->duration();
    const qint64 position = m_player->position();
    const qint64 maxRange = std::numeric_limits<int>::max();
    const int range = int(qBound<qint64>(0, duration, maxRange));

    if (m_progress->maximum() != range)
        m_progress->setMaximum(range);
    if (!m_progress->isSliderDown())
        m_progress->setValue(int(qBound<qint64>(0, position, qint64(range))));

    m_positionLabel->setText(formatTime(position));
    m_durationLabel->setText(formatTime(duration));
}

void Widget::updateTrackInfo()
{
    // 读取标签补全标题/艺术家/封面，缺失时回退为文件名与占位封面
    const QMediaMetaData data = m_player->metaData();

    QString title = data.stringValue(QMediaMetaData::Title).trimmed();
    if (title.isEmpty()) {
        if (QListWidgetItem *item = m_playlist->currentItem())
            title = QFileInfo(item->data(Qt::UserRole).toString()).completeBaseName();
    }
    if (!title.isEmpty())
        m_title->setText(title);

    QString artist = metaText(data, QMediaMetaData::ContributingArtist);
    if (artist.isEmpty())
        artist = metaText(data, QMediaMetaData::AlbumArtist);
    if (artist.isEmpty())
        artist = metaText(data, QMediaMetaData::Author);
    m_artist->setText(artist.isEmpty() ? QStringLiteral("未知艺术家") : artist);

    QImage cover = data.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (cover.isNull())
        cover = data.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    setCover(cover);
}

void Widget::updatePlayButton()
{
    // 按播放状态切换 ▶ / ❚❚
    const bool playing = m_player->playbackState() == QMediaPlayer::PlayingState;
    m_playButton->setText(playing ? QStringLiteral("❚❚") : QStringLiteral("▶"));
    m_playButton->setToolTip(playing ? QStringLiteral("暂停") : QStringLiteral("播放"));
}

void Widget::updateEmptyState()
{
    // 列表为空时显示提示文案，否则显示列表与计数
    const int count = m_playlist->count();
    m_hint->setVisible(count == 0);
    m_playlist->setVisible(count > 0);
    m_countLabel->setText(QStringLiteral("%1 首").arg(count));
}

void Widget::setCover(const QImage &image)
{
    // 按设备像素比绘制圆角封面；没有封面时画一个带 ♪ 的占位块
    const int side = m_cover->width();
    const qreal ratio = devicePixelRatioF();
    QPixmap pixmap(qRound(side * ratio), qRound(side * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, side, side), 8, 8);
    painter.setClipPath(clip);

    if (image.isNull()) {
        painter.fillRect(QRectF(0, 0, side, side), QColor(0xef, 0xef, 0xf2));
        QFont glyphFont = font();
        glyphFont.setPointSize(14);
        painter.setFont(glyphFont);
        painter.setPen(QColor(0xa8, 0xa8, 0xb0));
        painter.drawText(QRectF(0, 0, side, side), Qt::AlignCenter, QStringLiteral("♪"));
    } else {
        const QImage scaled = image.scaled(pixmap.size(), Qt::KeepAspectRatioByExpanding,
                                           Qt::SmoothTransformation);
        const QSizeF logical = QSizeF(scaled.size()) / ratio;
        painter.drawImage(QRectF((side - logical.width()) / 2.0,
                                 (side - logical.height()) / 2.0,
                                 logical.width(), logical.height()), scaled);
    }

    m_cover->setPixmap(pixmap);
}

void Widget::selectCoverPlaceholder()
{
    setCover(QImage());
}

void Widget::showPlaylistMenu(const QPoint &pos)
{
    // 列表右键菜单：在条目上提供播放/移除，始终提供清空
    QListWidgetItem *item = m_playlist->itemAt(pos);
    QMenu menu(this);

    if (item) {
        const int row = m_playlist->row(item);
        menu.addAction(QStringLiteral("播放"), this, [this, row] { playRow(row); });
        menu.addAction(QStringLiteral("从列表移除"), this, [this, row] { removeRow(row); });
        menu.addSeparator();
    }
    if (m_playlist->count() > 0)
        menu.addAction(QStringLiteral("清空列表"), this, [this] { removeRow(-1); });

    if (!menu.isEmpty())
        menu.exec(m_playlist->viewport()->mapToGlobal(pos));
}

void Widget::removeRow(int row)
{
    // row 为 -1 表示清空列表；移除正在播放的条目时一并重置播放器与界面
    if (row >= m_playlist->count())
        return;

    const bool clearing = row < 0;
    const bool removingCurrent = clearing || row == m_playlist->currentRow();

    if (clearing)
        m_playlist->clear();
    else
        delete m_playlist->takeItem(row);

    if (removingCurrent) {
        m_player->stop();
        m_player->setSource(QUrl());
        m_progress->setMaximum(0);
        m_progress->setValue(0);
        m_positionLabel->setText(QStringLiteral("00:00"));
        m_durationLabel->setText(QStringLiteral("00:00"));
        m_title->setText(QStringLiteral("未在播放"));
        m_artist->setText(QStringLiteral("添加本地音乐开始"));
        selectCoverPlaceholder();
    }

    updateEmptyState();
}

void Widget::dragEnterEvent(QDragEnterEvent *event)
{
    // 只接受带本地路径的拖放
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void Widget::dropEvent(QDropEvent *event)
{
    // 文件直接加入列表，文件夹则递归收集其中的音频
    QStringList files;
    for (const QUrl &url : event->mimeData()->urls()) {
        if (!url.isLocalFile())
            continue;
        const QString path = url.toLocalFile();
        if (QFileInfo(path).isDir())
            files << collectAudioFiles(path);
        else
            files << path;
    }

    if (!files.isEmpty()) {
        addFiles(files);
        event->acceptProposedAction();
    }
}
