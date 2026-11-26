#include "HVideoWidget.h"

#include "confile.h"
#include "qtstyles.h"

#include "HOpenMediaDlg.h"

#include <algorithm>

#define DEFAULT_RETRY_INTERVAL  10000  // ms
#define DEFAULT_RETRY_MAXCNT    6

#ifdef LU
#undef LU
#endif

#ifdef HPLAYER_WITH_OPENCV
#include <opencv2/opencv.hpp>
#else
#define HPLAYER_WITH_OPENCV 0
#endif

#include "CustomEventType.h"
static int hplayer_event_callback(hplayer_event_e e, void* userdata) {
    HVideoWidget* wdg = (HVideoWidget*)userdata;
    int custom_event_type = QCustomEvent::User;
    switch (e) {
    case HPLAYER_OPENED:
        custom_event_type = QCustomEvent::OpenMediaSucceed;
        break;
    case HPLAYER_OPEN_FAILED:
        custom_event_type = QCustomEvent::OpenMediaFailed;
        break;
    case HPLAYER_EOF:
        custom_event_type = QCustomEvent::PlayerEOF;
        break;
    case HPLAYER_ERROR:
        custom_event_type = QCustomEvent::PlayerError;
        break;
    default:
        return 0;
    }
    hlogi("postEvent %d", custom_event_type);
    QApplication::postEvent(wdg, new QEvent((QEvent::Type)custom_event_type));
    return 0;
}

static renderer_type_e renderer_type_enum(const char* str) {
    if (stricmp(str, "opengl") == 0) {
        return RENDERER_TYPE_OPENGL;
    }
    else if (stricmp(str, "sdl") == 0 || stricmp(str, "sdl2") == 0) {
        return RENDERER_TYPE_SDL2;
    }
    /*
    else if (stricmp(str, "d3d") == 0) {
        return RENDERER_TYPE_D3D;
    }
    */
    return DEFAULT_RENDERER_TYPE;
}

class VisionState {
public:
    std::vector<uint8_t> prev_small;
    int prev_w;
    int prev_h;
    int alarm_streak;
    int frame_index;
    int face_hold;
    int people_hold;
    std::vector<HRect> face_rects_cache;
    std::vector<HRect> people_rects_cache;
#if HPLAYER_WITH_OPENCV
    cv::HOGDescriptor hog;
    bool hog_ready;
    cv::CascadeClassifier face_cascade;
    bool face_ready;
#endif

    VisionState()
        : prev_w(0)
        , prev_h(0)
        , alarm_streak(0)
        , frame_index(0)
        , face_hold(0)
        , people_hold(0)
#if HPLAYER_WITH_OPENCV
        , hog_ready(false)
        , face_ready(false)
#endif
    {}
};

static inline uint8_t rgb_to_gray(uint8_t r, uint8_t g, uint8_t b) {
    return (uint8_t)((77u * (unsigned)r + 150u * (unsigned)g + 29u * (unsigned)b) >> 8);
}

static bool build_gray_small(const HFrame& frame, int ds, std::vector<uint8_t>& out, int& sw, int& sh) {
    if (frame.w <= 0 || frame.h <= 0 || frame.buf.isNull()) return false;
    if (ds < 1) ds = 1;

    sw = frame.w / ds;
    sh = frame.h / ds;
    if (sw <= 0 || sh <= 0) return false;

    out.assign((size_t)sw * (size_t)sh, 0);

    const uint8_t* base = (const uint8_t*)frame.buf.base;
    if (frame.type == PIX_FMT_IYUV || frame.type == PIX_FMT_YV12 || frame.type == PIX_FMT_NV12 || frame.type == PIX_FMT_NV21 || frame.type == PIX_FMT_GRAY) {
        for (int y = 0; y < sh; ++y) {
            const uint8_t* src_row = base + (size_t)(y * ds) * (size_t)frame.w;
            uint8_t* dst_row = out.data() + (size_t)y * (size_t)sw;
            for (int x = 0; x < sw; ++x) {
                dst_row[x] = src_row[x * ds];
            }
        }
        return true;
    }

    if (frame.type == PIX_FMT_BGR) {
        for (int y = 0; y < sh; ++y) {
            const uint8_t* src_row = base + (size_t)(y * ds) * (size_t)frame.w * 3u;
            uint8_t* dst_row = out.data() + (size_t)y * (size_t)sw;
            for (int x = 0; x < sw; ++x) {
                const uint8_t* p = src_row + (size_t)(x * ds) * 3u;
                dst_row[x] = rgb_to_gray(p[2], p[1], p[0]);
            }
        }
        return true;
    }

    if (frame.type == PIX_FMT_RGB) {
        for (int y = 0; y < sh; ++y) {
            const uint8_t* src_row = base + (size_t)(y * ds) * (size_t)frame.w * 3u;
            uint8_t* dst_row = out.data() + (size_t)y * (size_t)sw;
            for (int x = 0; x < sw; ++x) {
                const uint8_t* p = src_row + (size_t)(x * ds) * 3u;
                dst_row[x] = rgb_to_gray(p[0], p[1], p[2]);
            }
        }
        return true;
    }

    return false;
}

static void find_motion_rects(
    const std::vector<uint8_t>& mask,
    int sw,
    int sh,
    int ds,
    int min_area_pixels,
    int max_rects,
    std::vector<HRect>& out_rects) {
    out_rects.clear();
    if (sw <= 0 || sh <= 0) return;
    if ((int)mask.size() != sw * sh) return;
    if (ds < 1) ds = 1;
    if (max_rects <= 0) return;

    struct RectInfo {
        int x;
        int y;
        int w;
        int h;
        int area_small;
    };
    std::vector<RectInfo> rects;
    rects.reserve(64);

    std::vector<uint8_t> visited((size_t)sw * (size_t)sh, 0);
    std::vector<int> stack;
    stack.reserve(1024);

    const int min_area_small = (int)((int64_t)min_area_pixels / ((int64_t)ds * (int64_t)ds));
    const int min_area_small_clamped = min_area_small > 1 ? min_area_small : 1;

    for (int y = 0; y < sh; ++y) {
        for (int x = 0; x < sw; ++x) {
            int idx = y * sw + x;
            if (mask[idx] == 0 || visited[idx]) continue;

            visited[idx] = 1;
            stack.clear();
            stack.push_back(idx);

            int minx = x, maxx = x, miny = y, maxy = y;
            int area = 0;

            while (!stack.empty()) {
                int cur = stack.back();
                stack.pop_back();
                ++area;
                int cx = cur % sw;
                int cy = cur / sw;
                if (cx < minx) minx = cx;
                if (cx > maxx) maxx = cx;
                if (cy < miny) miny = cy;
                if (cy > maxy) maxy = cy;

                for (int oy = -1; oy <= 1; ++oy) {
                    for (int ox = -1; ox <= 1; ++ox) {
                        if (ox == 0 && oy == 0) continue;
                        int nx = cx + ox;
                        int ny = cy + oy;
                        if ((unsigned)nx >= (unsigned)sw || (unsigned)ny >= (unsigned)sh) continue;
                        int nidx = ny * sw + nx;
                        if (mask[nidx] == 0 || visited[nidx]) continue;
                        visited[nidx] = 1;
                        stack.push_back(nidx);
                    }
                }
            }

            if (area < min_area_small_clamped) continue;

            int rx = minx * ds;
            int ry = miny * ds;
            int rw = (maxx - minx + 1) * ds;
            int rh = (maxy - miny + 1) * ds;
            rects.push_back(RectInfo{rx, ry, rw, rh, area});
        }
    }

    if (rects.empty()) return;

    std::sort(rects.begin(), rects.end(), [](const RectInfo& a, const RectInfo& b) {
        return a.area_small > b.area_small;
    });

    const int fw = sw * ds;
    const int fh = sh * ds;
    const int64_t frame_area = (int64_t)fw * (int64_t)fh;

    for (const auto& ri : rects) {
        int64_t box_area = (int64_t)ri.w * (int64_t)ri.h;
        if (frame_area > 0 && box_area * 100 >= frame_area * 80) {
            continue;
        }

        HRect cand(ri.x, ri.y, ri.w, ri.h);
        bool merged = false;
        for (auto& ex : out_rects) {
            int ix0 = std::max(ex.x, cand.x);
            int iy0 = std::max(ex.y, cand.y);
            int ix1 = std::min(ex.x + ex.w, cand.x + cand.w);
            int iy1 = std::min(ex.y + ex.h, cand.y + cand.h);
            int iw = ix1 - ix0;
            int ih = iy1 - iy0;
            if (iw <= 0 || ih <= 0) continue;
            int64_t inter = (int64_t)iw * (int64_t)ih;
            int64_t uni = (int64_t)ex.w * (int64_t)ex.h + (int64_t)cand.w * (int64_t)cand.h - inter;
            double iou = uni > 0 ? (double)inter / (double)uni : 0.0;
            if (iou >= 0.15) {
                int nx0 = std::min(ex.x, cand.x);
                int ny0 = std::min(ex.y, cand.y);
                int nx1 = std::max(ex.x + ex.w, cand.x + cand.w);
                int ny1 = std::max(ex.y + ex.h, cand.y + cand.h);
                ex = HRect(nx0, ny0, nx1 - nx0, ny1 - ny0);
                merged = true;
                break;
            }
        }
        if (!merged) {
            out_rects.push_back(cand);
            if ((int)out_rects.size() >= max_rects) break;
        }
    }
}

#if HPLAYER_WITH_OPENCV
static bool get_gray_mat(const HFrame& frame, cv::Mat& gray) {
    if (frame.type == PIX_FMT_IYUV || frame.type == PIX_FMT_YV12 || frame.type == PIX_FMT_NV12 || frame.type == PIX_FMT_NV21 || frame.type == PIX_FMT_GRAY) {
        gray = cv::Mat(frame.h, frame.w, CV_8UC1, (void*)frame.buf.base);
        return true;
    }
    if (frame.type == PIX_FMT_BGR) {
        cv::Mat bgr(frame.h, frame.w, CV_8UC3, (void*)frame.buf.base);
        cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);
        return true;
    }
    if (frame.type == PIX_FMT_RGB) {
        cv::Mat rgb(frame.h, frame.w, CV_8UC3, (void*)frame.buf.base);
        cv::cvtColor(rgb, gray, cv::COLOR_RGB2GRAY);
        return true;
    }
    return false;
}

static bool get_bgr_mat(const HFrame& frame, cv::Mat& bgr) {
    if (frame.type == PIX_FMT_BGR) {
        bgr = cv::Mat(frame.h, frame.w, CV_8UC3, (void*)frame.buf.base);
        return true;
    }
    if (frame.type == PIX_FMT_RGB) {
        cv::Mat rgb(frame.h, frame.w, CV_8UC3, (void*)frame.buf.base);
        cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
        return true;
    }
    if (frame.type == PIX_FMT_GRAY) {
        cv::Mat gray(frame.h, frame.w, CV_8UC1, (void*)frame.buf.base);
        cv::cvtColor(gray, bgr, cv::COLOR_GRAY2BGR);
        return true;
    }
    if (frame.type == PIX_FMT_IYUV) {
        cv::Mat yuv(frame.h * 3 / 2, frame.w, CV_8UC1, (void*)frame.buf.base);
        cv::cvtColor(yuv, bgr, cv::COLOR_YUV2BGR_I420);
        return true;
    }
    if (frame.type == PIX_FMT_YV12) {
        cv::Mat yuv(frame.h * 3 / 2, frame.w, CV_8UC1, (void*)frame.buf.base);
        cv::cvtColor(yuv, bgr, cv::COLOR_YUV2BGR_YV12);
        return true;
    }
    if (frame.type == PIX_FMT_NV12) {
        cv::Mat yuv(frame.h * 3 / 2, frame.w, CV_8UC1, (void*)frame.buf.base);
        cv::cvtColor(yuv, bgr, cv::COLOR_YUV2BGR_NV12);
        return true;
    }
    if (frame.type == PIX_FMT_NV21) {
        cv::Mat yuv(frame.h * 3 / 2, frame.w, CV_8UC1, (void*)frame.buf.base);
        cv::cvtColor(yuv, bgr, cv::COLOR_YUV2BGR_NV21);
        return true;
    }
    return false;
}
#endif

HVideoWidget::HVideoWidget(QWidget *parent) : QFrame(parent)
{
    playerid = 0;
    status = STOP;
    pImpl_player = NULL;
    vision_state = NULL;
    fps = g_confile->Get<int>("fps", "video");
    // aspect_ratio
    string str = g_confile->GetValue("aspect_ratio", "video");
    const char* c_str = str.c_str();
    aspect_ratio.type = ASPECT_FULL;
    if (str.empty() || strcmp(c_str, "100%") == 0) {
        aspect_ratio.type = ASPECT_FULL;
    }
    else if (stricmp(c_str, "w:h") == 0) {
        aspect_ratio.type = ASPECT_ORIGINAL_RATIO;
    }
    else if (stricmp(c_str, "wxh") == 0 || stricmp(c_str, "w*h") == 0) {
        aspect_ratio.type = ASPECT_ORIGINAL_SIZE;
    }
    else if (strchr(c_str, '%')) {
        int percent = 0;
        sscanf(c_str, "%d%%", &percent);
        if (percent) {
            aspect_ratio.type = ASPECT_PERCENT;
            aspect_ratio.w = percent;
            aspect_ratio.h = percent;
        }
    }
    else if (strchr(c_str, ':')) {
        int w = 0;
        int h = 0;
        sscanf(c_str, "%d:%d", &w, &h);
        if (w && h) {
            aspect_ratio.type = ASPECT_CUSTOM_RATIO;
            aspect_ratio.w = w;
            aspect_ratio.h = h;
        }
    }
    else if (strchr(c_str, 'x')) {
        int w = 0;
        int h = 0;
        sscanf(c_str, "%dx%d", &w, &h);
        if (w && h) {
            aspect_ratio.type = ASPECT_CUSTOM_SIZE;
            aspect_ratio.w = w;
            aspect_ratio.h = h;
        }
    }
    else if (strchr(c_str, 'X')) {
        int w = 0;
        int h = 0;
        sscanf(c_str, "%dX%d", &w, &h);
        if (w && h) {
            aspect_ratio.type = ASPECT_CUSTOM_SIZE;
            aspect_ratio.w = w;
            aspect_ratio.h = h;
        }
    }
    else if (strchr(c_str, '*')) {
        int w = 0;
        int h = 0;
        sscanf(c_str, "%d*%d", &w, &h);
        if (w && h) {
            aspect_ratio.type = ASPECT_CUSTOM_SIZE;
            aspect_ratio.w = w;
            aspect_ratio.h = h;
        }
    }
    else {
        aspect_ratio.type = ASPECT_FULL;
    }
    hlogd("aspect_ratio type=%d w=%d h=%d", aspect_ratio.type, aspect_ratio.w, aspect_ratio.h);
    // renderer
    str = g_confile->GetValue("renderer", "video");
    if (str.empty()) {
        renderer_type = RENDERER_TYPE_OPENGL;
    }
    else {
        renderer_type = renderer_type_enum(str.c_str());
    }
    // retry
    retry_interval = g_confile->Get<int>("retry_interval", "video", DEFAULT_RETRY_INTERVAL);
    retry_maxcnt = g_confile->Get<int>("retry_maxcnt", "video", DEFAULT_RETRY_MAXCNT);
    last_retry_time = 0;
    retry_cnt = 0;

    vision_enable = g_confile->Get<bool>("vision_enable", "video", true);
    vision_motion_enable = g_confile->Get<bool>("vision_motion_enable", "video", true);
    vision_scene_enable = g_confile->Get<bool>("vision_scene_enable", "video", true);
    vision_object_enable = g_confile->Get<bool>("vision_object_enable", "video", false);
    vision_people_enable = g_confile->Get<bool>("vision_people_enable", "video", false);
    vision_face_enable = g_confile->Get<bool>("vision_face_enable", "video", false);
    vision_motion_diff_thresh = g_confile->Get<int>("vision_motion_diff_thresh", "video", 30);
    vision_scene_diff_thresh = g_confile->Get<int>("vision_scene_diff_thresh", "video", 45);
    vision_min_blob_area = g_confile->Get<int>("vision_min_blob_area", "video", 2500);
    vision_face_min_blob_area = g_confile->Get<int>("vision_face_min_blob_area", "video", 3600);
    vision_alarm_consecutive = g_confile->Get<int>("vision_alarm_consecutive", "video", 3);
    vision_overlay_maxrects = g_confile->Get<int>("vision_overlay_maxrects", "video", 3);
    vision_downsample = g_confile->Get<int>("vision_downsample", "video", 6);

    vision_state = new VisionState();

    initUI();
    initConnect();
}

HVideoWidget::~HVideoWidget() {
    hlogd("~HVideoWidget");
    close();

    if (vision_state) {
        delete (VisionState*)vision_state;
        vision_state = NULL;
    }
}

void HVideoWidget::initUI() {
    setFocusPolicy(Qt::ClickFocus);
    setAcceptDrops(true);

    videownd = HVideoWndFactory::create(renderer_type, this);
    titlebar = new HVideoTitlebar(this);
    toolbar  = new HVideoToolbar(this);
    // Use the modern SVG icon for the button
    btnMedia = genPushButton(QIcon(":/image/media_bk.svg").pixmap(64, 64), tr("Open media"), QSize(64, 64));
    
    // Use HTML for hint text only
    lblHint = new QLabel(this);
    lblHint->setText(
        "<div style='text-align: center; color: #999999; font-size: 12px;'>"
        "Drop File Here<br>or click icon to open"
        "</div>"
    );
    lblHint->setAlignment(Qt::AlignCenter);
    lblHint->setStyleSheet("background-color: transparent;");
    
    QVBoxLayout *vbox = genVBoxLayout();
    
    vbox->addWidget(titlebar, 0, Qt::AlignTop);
    vbox->addStretch();
    // Show the button in the center
    vbox->addWidget(btnMedia, 0, Qt::AlignCenter);
    vbox->addSpacing(8);
    vbox->addWidget(lblHint, 0, Qt::AlignCenter);
    vbox->addStretch();
    vbox->addWidget(toolbar, 0, Qt::AlignBottom);

    setLayout(vbox);

    titlebar->hide();
    toolbar->hide();
    // Button visibility is managed by updateUI, but ensure it starts correct if needed
    // btnMedia->hide(); // Let updateUI handle it
}

void HVideoWidget::initConnect() {
    connect( btnMedia, &QPushButton::clicked, [this] {
        HOpenMediaDlg dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            open(dlg.media);
        }
    });
    connect( titlebar->btnClose, SIGNAL(clicked(bool)), this, SLOT(close()) );

    connect( toolbar, SIGNAL(sigStart()), this, SLOT(start()) );
    connect( toolbar, SIGNAL(sigPause()), this, SLOT(pause()) );
    connect( toolbar, SIGNAL(sigStop()),  this, SLOT(stop())  );
    connect( toolbar->sldProgress, &QSlider::sliderReleased, [this]() {
        if (pImpl_player) {
            pImpl_player->seek(toolbar->sldProgress->value()*1000);
        }
    });

    toolbar->setVisionStates(
        vision_enable,
        vision_motion_enable,
        vision_scene_enable,
        vision_object_enable,
        vision_face_enable,
        vision_people_enable);

#if !HPLAYER_WITH_OPENCV
    if (toolbar->actVisionFace) {
        toolbar->actVisionFace->setChecked(false);
        toolbar->actVisionFace->setEnabled(false);
    }
    if (toolbar->actVisionPeople) {
        toolbar->actVisionPeople->setChecked(false);
        toolbar->actVisionPeople->setEnabled(false);
    }
    vision_face_enable = false;
    vision_people_enable = false;
#endif
    connect(toolbar, &HVideoToolbar::sigVisionChanged, this, [this]() {
        vision_enable = toolbar->visionEnable();
        vision_motion_enable = toolbar->visionMotionAlarm();
        vision_scene_enable = toolbar->visionSceneAlarm();
        vision_object_enable = toolbar->visionObjectBox();
        vision_face_enable = toolbar->visionFace();
        vision_people_enable = toolbar->visionPeople();

        g_confile->Set<bool>("vision_enable", vision_enable, "video");
        g_confile->Set<bool>("vision_motion_enable", vision_motion_enable, "video");
        g_confile->Set<bool>("vision_scene_enable", vision_scene_enable, "video");
        g_confile->Set<bool>("vision_object_enable", vision_object_enable, "video");
        g_confile->Set<bool>("vision_face_enable", vision_face_enable, "video");
        g_confile->Set<bool>("vision_people_enable", vision_people_enable, "video");

        if (vision_state) {
            VisionState* st = (VisionState*)vision_state;
            st->prev_small.clear();
            st->prev_w = 0;
            st->prev_h = 0;
            st->alarm_streak = 0;
            st->face_hold = 0;
            st->people_hold = 0;
            st->face_rects_cache.clear();
            st->people_rects_cache.clear();
        }
        videownd->update();
    });

    timer = new QTimer(this);
    timer->setTimerType(Qt::PreciseTimer);
    connect(timer, SIGNAL(timeout()), this, SLOT(onTimerUpdate()));
}

void HVideoWidget::updateUI() {
    titlebar->labTitle->setText(QString::asprintf("%02d ", playerid) + title);

    toolbar->btnStart->setVisible(status != PLAY);
    toolbar->btnPause->setVisible(status == PLAY);

    btnMedia->setVisible(status == STOP);
    lblHint->setVisible(status == STOP);

    if (status == STOP) {
        toolbar->sldProgress->hide();
        toolbar->lblDuration->hide();
    }
}

void HVideoWidget::resizeEvent(QResizeEvent *e) {
    setAspectRatio(aspect_ratio);
}

void HVideoWidget::enterEvent(QEvent *e) {
    updateUI();

    titlebar->show();
    toolbar->show();
}

void HVideoWidget::leaveEvent(QEvent *e) {
    titlebar->hide();
    toolbar->hide();
}

void HVideoWidget::mousePressEvent(QMouseEvent *e) {
    ptMousePress = e->pos();
#if WITH_MV_STYLE
    e->ignore();
#endif
}

void HVideoWidget::mouseReleaseEvent(QMouseEvent *e) {
#if WITH_MV_STYLE
    e->ignore();
#endif
}

void HVideoWidget::mouseMoveEvent(QMouseEvent *e) {
#if WITH_MV_STYLE
    e->ignore();
#endif
}

void HVideoWidget::dragEnterEvent(QDragEnterEvent *e) {
    if (e->mimeData()->hasUrls()) {
        e->acceptProposedAction();
    } else {
        e->ignore();
    }
}

void HVideoWidget::dropEvent(QDropEvent *e) {
    if (!e->mimeData()->hasUrls()) {
        e->ignore();
        return;
    }
    QList<QUrl> urls = e->mimeData()->urls();
    if (urls.isEmpty()) {
        e->ignore();
        return;
    }
    QString path = urls.first().toLocalFile();
    if (path.isEmpty()) {
        e->ignore();
        return;
    }
    HMedia m;
    m.type = MEDIA_TYPE_FILE;
    m.src = path.toLocal8Bit().data();
    open(m);
    e->acceptProposedAction();
}

void HVideoWidget::customEvent(QEvent* e) {
    switch(e->type()) {
    case QCustomEvent::OpenMediaSucceed:
        onOpenSucceed();
        break;
    case QCustomEvent::OpenMediaFailed:
        onOpenFailed();
        break;
    case QCustomEvent::PlayerEOF:
        onPlayerEOF();
        break;
    case QCustomEvent::PlayerError:
        onPlayerError();
        break;
    default:
        break;
    }
}

void HVideoWidget::open(HMedia& media) {
    this->media = media;
    start();
}

void HVideoWidget::close() {
    stop();
    this->media.type = MEDIA_TYPE_NONE;
    title = "";
    updateUI();
}

void HVideoWidget::start() {
    if (media.type == MEDIA_TYPE_NONE) {
        QMessageBox::information(this, tr("Info"), tr("Please first set media source, then start."));
        updateUI();
        return;
    }

    if (!pImpl_player) {
        pImpl_player = HVideoPlayerFactory::create(media.type);
        pImpl_player->set_media(media);
        pImpl_player->set_event_callback(hplayer_event_callback, this);
        title = media.src.c_str();
        int ret = pImpl_player->start();
        if (ret != 0) {
            onOpenFailed();
        }
        else {
            onOpenSucceed();
        }
        updateUI();
    }
    else {
        if (status == PAUSE) {
            resume();
        }
    }
}

void HVideoWidget::stop() {
    timer->stop();

    if (pImpl_player) {
        pImpl_player->stop();
        SAFE_DELETE(pImpl_player);
    }

    videownd->last_frame.buf.cleanup();
    videownd->vision_alarm = false;
    videownd->vision_text.clear();
    videownd->vision_motion_rects.clear();
    videownd->vision_people_rects.clear();
    videownd->vision_face_rects.clear();
    if (vision_state) {
        VisionState* st = (VisionState*)vision_state;
        st->prev_small.clear();
        st->prev_w = 0;
        st->prev_h = 0;
        ((VisionState*)vision_state)->alarm_streak = 0;
        ((VisionState*)vision_state)->frame_index = 0;
#if HPLAYER_WITH_OPENCV
        ((VisionState*)vision_state)->hog_ready = false;
#endif
    }
    videownd->update();
    status = STOP;

    last_retry_time = 0;
    retry_cnt = 0;

    updateUI();
}

void HVideoWidget::pause() {
    if (pImpl_player) {
        pImpl_player->pause();
    }
    timer->stop();
    status = PAUSE;

    updateUI();
}

void HVideoWidget::resume() {
    if (status == PAUSE && pImpl_player) {
        pImpl_player->resume();
        timer->start(1000 / (fps ? fps : pImpl_player->fps));
        status = PLAY;

        updateUI();
    }
}

void HVideoWidget::restart() {
    hlogi("restart...");
    if (pImpl_player) {
        pImpl_player->stop();
        pImpl_player->start();
    }
    else {
        start();
    }
}

void HVideoWidget::retry() {
    if (retry_maxcnt < 0 || retry_cnt < retry_maxcnt) {
        ++retry_cnt;
        int64_t cur_time = gettimeofday_ms();
        int64_t timespan = cur_time - last_retry_time;
        if (timespan >= retry_interval) {
            last_retry_time = cur_time;
            restart();
        }
        else {
            last_retry_time += retry_interval;
            if (pImpl_player) {
                pImpl_player->stop();
            }
            int retry_after = retry_interval - timespan;
            hlogi("retry after %dms", retry_after);
            QTimer::singleShot(retry_after, this, SLOT(restart()));
        }
    }
    else {
        stop();
    }
}

void HVideoWidget::onOpenSucceed() {
    timer->start(1000 / (fps ? fps : pImpl_player->fps));
    status = PLAY;
    setAspectRatio(aspect_ratio);
    if (pImpl_player->duration > 0) {
        int duration_sec = pImpl_player->duration / 1000;
        char szTime[16];
        duration_fmt(duration_sec, szTime);
        toolbar->lblDuration->setText(szTime);
        toolbar->sldProgress->setRange(0, duration_sec);
        toolbar->lblDuration->show();
        toolbar->sldProgress->show();
    }

    if (retry_cnt != 0) {
        hlogi("retry succeed: cnt=%d media.src=%s", retry_cnt, media.src.c_str());
    }
}

void HVideoWidget::onOpenFailed() {
    if (retry_cnt == 0) {
        QMessageBox::critical(this, tr("ERROR"),
                              tr("Could not open media: \n")
                              + QString::fromUtf8(media.src.c_str())
                              + QString::asprintf("\nerrcode=%d", pImpl_player ? pImpl_player->error : 0));
        stop();
    }
    else {
        hlogw("retry failed: cnt=%d media.src=%s", retry_cnt, media.src.c_str());
        retry();
    }
}

void HVideoWidget::onPlayerEOF() {
    switch (media.type) {
    case MEDIA_TYPE_NETWORK:
        retry();
        break;
    case MEDIA_TYPE_FILE:
        if (g_confile->Get<bool>("loop_playback", "video")) {
            restart();
        }
        else {
            stop();
        }
        break;
    default:
        stop();
        break;
    }
}

void HVideoWidget::onPlayerError() {
    switch (media.type) {
    case MEDIA_TYPE_NETWORK:
        retry();
        break;
    default:
        stop();
        break;
    }
}

void HVideoWidget::onTimerUpdate() {
    if (pImpl_player == NULL)   return;

    if (pImpl_player->pop_frame(&videownd->last_frame) == 0) {
        // update progress bar
        if (toolbar->sldProgress->isVisible()) {
            int progress = (videownd->last_frame.ts - pImpl_player->start_time) / 1000;
            if (toolbar->sldProgress->value() != progress &&
                !toolbar->sldProgress->isSliderDown()) {
                toolbar->sldProgress->setValue(progress);
            }
        }
        videownd->vision_alarm = false;
        videownd->vision_text.clear();
        videownd->vision_motion_rects.clear();
        videownd->vision_people_rects.clear();
        videownd->vision_face_rects.clear();

        VisionState* st = vision_state ? (VisionState*)vision_state : NULL;
        if (st) {
            if (vision_people_enable && st->people_hold > 0 && !st->people_rects_cache.empty()) {
                videownd->vision_people_rects = st->people_rects_cache;
                st->people_hold--;
            } else {
                st->people_hold = 0;
                st->people_rects_cache.clear();
            }
            if (vision_face_enable && st->face_hold > 0 && !st->face_rects_cache.empty()) {
                videownd->vision_face_rects = st->face_rects_cache;
                st->face_hold--;
            } else {
                st->face_hold = 0;
                st->face_rects_cache.clear();
            }
        }

        if (vision_enable && vision_state) {
            int ds = vision_downsample > 0 ? vision_downsample : 1;
            std::vector<uint8_t> cur_small;
            int sw = 0, sh = 0;
            if (build_gray_small(videownd->last_frame, ds, cur_small, sw, sh)) {
                st->frame_index++;
                if (st->prev_small.empty() || st->prev_w != sw || st->prev_h != sh) {
                    st->prev_small.swap(cur_small);
                    st->prev_w = sw;
                    st->prev_h = sh;
                    st->alarm_streak = 0;
                }
                else {
                    const int count = sw * sh;
                    std::vector<uint8_t> mask((size_t)count, 0);
                    int64_t sum_diff = 0;
                    for (int i = 0; i < count; ++i) {
                        int d = (int)cur_small[(size_t)i] - (int)st->prev_small[(size_t)i];
                        if (d < 0) d = -d;
                        sum_diff += d;
                        if (d >= vision_motion_diff_thresh) {
                            mask[(size_t)i] = 255;
                        }
                    }

                    double mean_diff = count > 0 ? (double)sum_diff / (double)count : 0.0;
                    bool scene_alarm = vision_scene_enable && (mean_diff >= (double)vision_scene_diff_thresh);

                    bool motion_alarm = false;
                    if (vision_motion_enable || vision_object_enable) {
                        std::vector<HRect> rects;
                        find_motion_rects(mask, sw, sh, ds, vision_min_blob_area, vision_overlay_maxrects, rects);
                        motion_alarm = vision_motion_enable && !rects.empty();
                        if (vision_object_enable) {
                            videownd->vision_motion_rects.swap(rects);
                        }
                    }

#if HPLAYER_WITH_OPENCV
                    const int hold_frames = 12;
                    if (vision_people_enable && (st->frame_index % 2) == 0) {
                        if (!st->hog_ready) {
                            st->hog.setSVMDetector(cv::HOGDescriptor::getDefaultPeopleDetector());
                            st->hog_ready = true;
                        }
                        cv::Mat gray;
                        if (get_gray_mat(videownd->last_frame, gray) && !gray.empty()) {
                            double scale = 1.0;
                            cv::Mat small = gray;
                            if (gray.cols > 640) {
                                scale = 640.0 / (double)gray.cols;
                                cv::resize(gray, small, cv::Size(), scale, scale, cv::INTER_LINEAR);
                            }
                            std::vector<cv::Rect> found;
                            std::vector<double> weights;
                            st->hog.detectMultiScale(small, found, weights, 0, cv::Size(8, 8), cv::Size(32, 32), 1.05, 2.0, false);
                            st->people_rects_cache.clear();
                            int kept = 0;
                            for (const auto& r : found) {
                                int x = (int)(r.x / scale);
                                int y = (int)(r.y / scale);
                                int w = (int)(r.width / scale);
                                int h = (int)(r.height / scale);
                                if (w <= 0 || h <= 0) continue;
                                if (w * h < vision_min_blob_area) continue;
                                st->people_rects_cache.push_back(HRect(x, y, w, h));
                                if (++kept >= vision_overlay_maxrects) break;
                            }
                            if (!st->people_rects_cache.empty()) {
                                st->people_hold = hold_frames;
                                videownd->vision_people_rects = st->people_rects_cache;
                            } else {
                                st->people_hold = 0;
                            }
                        }
                    }

                    if (vision_face_enable && (st->frame_index % 3) == 0) {
                        cv::Mat bgr;
                        if (get_bgr_mat(videownd->last_frame, bgr) && !bgr.empty()) {
                            if (!st->face_ready) {
                                QString exeDir = QCoreApplication::applicationDirPath();
                                QString p1 = exeDir + "/haarcascade_frontalface_default.xml";
                                QString p2 = exeDir + "/opencv/haarcascade_frontalface_default.xml";
                                QString p3 = exeDir + "/../opencv4.10/build/etc/haarcascades/haarcascade_frontalface_default.xml";
                                QString cascadePath = QFileInfo::exists(p1) ? p1 : (QFileInfo::exists(p2) ? p2 : p3);
                                st->face_ready = QFileInfo::exists(cascadePath) && st->face_cascade.load(cascadePath.toLocal8Bit().constData());
                            }

                            double scale = 1.0;
                            cv::Mat small = bgr;
                            if (bgr.cols > 320) {
                                scale = 320.0 / (double)bgr.cols;
                                cv::resize(bgr, small, cv::Size(), scale, scale, cv::INTER_LINEAR);
                            }

                            st->face_rects_cache.clear();
                            int kept = 0;
                            if (st->face_ready) {
                                cv::Mat gray;
                                cv::cvtColor(small, gray, cv::COLOR_BGR2GRAY);
                                cv::equalizeHist(gray, gray);
                                std::vector<cv::Rect> faces;
                                st->face_cascade.detectMultiScale(gray, faces, 1.1, 3, 0 | cv::CASCADE_SCALE_IMAGE, cv::Size(30, 30));
                                for (const auto& r : faces) {
                                    int x = (int)(r.x / scale);
                                    int y = (int)(r.y / scale);
                                    int w = (int)(r.width / scale);
                                    int h = (int)(r.height / scale);
                                    if (w <= 0 || h <= 0) continue;
                                    if (w * h < vision_face_min_blob_area) continue;
                                    st->face_rects_cache.push_back(HRect(x, y, w, h));
                                    if (++kept >= vision_overlay_maxrects) break;
                                }
                            } else {
                                cv::Mat ycrcb;
                                cv::cvtColor(small, ycrcb, cv::COLOR_BGR2YCrCb);

                                cv::Mat skin;
                                cv::inRange(ycrcb, cv::Scalar(0, 130, 70), cv::Scalar(255, 180, 135), skin);
                                cv::erode(skin, skin, cv::Mat(), cv::Point(-1, -1), 1);
                                cv::dilate(skin, skin, cv::Mat(), cv::Point(-1, -1), 2);

                                std::vector<std::vector<cv::Point>> contours;
                                cv::findContours(skin, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
                                for (const auto& c : contours) {
                                    cv::Rect r = cv::boundingRect(c);
                                    int x = (int)(r.x / scale);
                                    int y = (int)(r.y / scale);
                                    int w = (int)(r.width / scale);
                                    int h = (int)(r.height / scale);
                                    if (w <= 0 || h <= 0) continue;
                                    if (w * h < vision_face_min_blob_area) continue;
                                    double ar = (double)w / (double)h;
                                    if (ar < 0.60 || ar > 2.0) continue;
                                    st->face_rects_cache.push_back(HRect(x, y, w, h));
                                    if (++kept >= vision_overlay_maxrects) break;
                                }
                            }

                            if (!st->face_rects_cache.empty()) {
                                st->face_hold = hold_frames;
                                videownd->vision_face_rects = st->face_rects_cache;
                            }
                        }
                    }
#endif

                    bool alarm_now = scene_alarm || motion_alarm;
                    if (alarm_now) {
                        st->alarm_streak++;
                    }
                    else {
                        st->alarm_streak = 0;
                    }
                    videownd->vision_alarm = st->alarm_streak >= vision_alarm_consecutive;

                    int obj_cnt = (int)videownd->vision_motion_rects.size();
                    int people_cnt = (int)videownd->vision_people_rects.size();
                    int face_cnt = (int)videownd->vision_face_rects.size();
                    int haar_ok = 0;
#if HPLAYER_WITH_OPENCV
                    haar_ok = (int)st->face_ready;
#endif
                    videownd->vision_text = QString::asprintf("diff=%.1f obj=%d people=%d face=%d opencv=%d haar=%d", mean_diff, obj_cnt, people_cnt, face_cnt, (int)HPLAYER_WITH_OPENCV, haar_ok);

                    st->prev_small.swap(cur_small);
                }
            }
            else {
                st->prev_small.clear();
                st->prev_w = 0;
                st->prev_h = 0;
                st->alarm_streak = 0;
            }
        }
        // update video frame
        videownd->update();
    }
}

void HVideoWidget::setAspectRatio(aspect_ratio_t ar) {
    aspect_ratio = ar;
    int border = 1;
    int scr_w = width() - border * 2;
    int scr_h = height() - border * 2;
    if (scr_w <= 0 || scr_h <= 0) return;
    int pic_w = 0;
    int pic_h = 0;
    if (pImpl_player && status != STOP) {
        pic_w = pImpl_player->width;
        pic_h = pImpl_player->height;
    }
    if (pic_w == 0) pic_w = scr_w;
    if (pic_h == 0) pic_h = scr_h;
    // calc videownd rect
    int dst_w, dst_h;
    switch (ar.type) {
    case ASPECT_FULL:
        dst_w = scr_w;
        dst_h = scr_h;
        break;
    case ASPECT_PERCENT:
        dst_w = pic_w * ar.w / 100;
        dst_h = pic_h * ar.h / 100;
        break;
    case ASPECT_ORIGINAL_SIZE:
        dst_w = pic_w;
        dst_h = pic_h;
        break;
    case ASPECT_CUSTOM_SIZE:
        dst_w = ar.w;
        dst_h = ar.h;
        break;
    case ASPECT_ORIGINAL_RATIO:
    case ASPECT_CUSTOM_RATIO:
    {
        double scr_ratio = (double)scr_w / (double)scr_h;
        double dst_ratio = 1.0;
        if (ar.type == ASPECT_CUSTOM_RATIO) {
            dst_ratio = (double)ar.w / (double)ar.h;
        }
        else {
            dst_ratio = (double)pic_w / (double)pic_h;
        }
        if (dst_ratio > scr_ratio) {
            dst_w = scr_w;
            dst_h = scr_w / dst_ratio;
        }
        else {
            dst_h = scr_h;
            dst_w = scr_h * dst_ratio;
        }
    }
        break;
    }
    dst_w = MIN(dst_w, scr_w);
    dst_h = MIN(dst_h, scr_h);
    // align 4
    dst_w = dst_w >> 2 << 2;
    dst_h = dst_h >> 2 << 2;

    int x = border + (scr_w - dst_w) / 2;
    int y = border + (scr_h - dst_h) / 2;
    videownd->setGeometry(QRect(x, y, dst_w, dst_h));
}
