#include "HVideoToolbar.h"
#include "qtstyles.h"

HVideoToolbar::HVideoToolbar(QWidget *parent) : QFrame(parent)
{
    initUI();
    initConnect();
}

void HVideoToolbar::setVisionStates(bool enable, bool motion_alarm, bool scene_alarm, bool object_box, bool face, bool people) {
    if (actVisionEnable) actVisionEnable->setChecked(enable);
    if (actVisionMotion) actVisionMotion->setChecked(motion_alarm);
    if (actVisionScene) actVisionScene->setChecked(scene_alarm);
    if (actVisionObject) actVisionObject->setChecked(object_box);
    if (actVisionFace) actVisionFace->setChecked(face);
    if (actVisionPeople) actVisionPeople->setChecked(people);
}

bool HVideoToolbar::visionEnable() const { return actVisionEnable && actVisionEnable->isChecked(); }
bool HVideoToolbar::visionMotionAlarm() const { return actVisionMotion && actVisionMotion->isChecked(); }
bool HVideoToolbar::visionSceneAlarm() const { return actVisionScene && actVisionScene->isChecked(); }
bool HVideoToolbar::visionObjectBox() const { return actVisionObject && actVisionObject->isChecked(); }
bool HVideoToolbar::visionFace() const { return actVisionFace && actVisionFace->isChecked(); }
bool HVideoToolbar::visionPeople() const { return actVisionPeople && actVisionPeople->isChecked(); }

void HVideoToolbar::initUI() {
    setFixedHeight(VIDEO_TOOLBAR_HEIGHT);

    QSize sz(VIDEO_TOOLBAR_ICON_WIDTH, VIDEO_TOOLBAR_ICON_HEIGHT);
    btnStart = genPushButton(QPixmap(":/image/start.png"), tr("start"));
    btnPause = genPushButton(QPixmap(":/image/pause.png"), tr("pause"));
#if !WITH_MV_STYLE
    btnStart->setShortcut(Qt::Key_Space);
    btnPause->setShortcut(Qt::Key_Space);
#endif

    btnPrev  = genPushButton(QPixmap(":/image/prev.png"), tr("prev"));
    btnStop  = genPushButton(QPixmap(":/image/stop.png"), tr("stop"));
    btnStop->setAutoDefault(true);
    btnNext  = genPushButton(QPixmap(":/image/next.png"), tr("next"));

    sldProgress = new QSlider;
    sldProgress->setOrientation(Qt::Horizontal);
    lblDuration = new QLabel("00:00:00");

    btnVision = new QToolButton(this);
    btnVision->setText(tr("检测"));
    btnVision->setPopupMode(QToolButton::InstantPopup);
    btnVision->setToolButtonStyle(Qt::ToolButtonTextOnly);
    QMenu* menu = new QMenu(btnVision);
    actVisionEnable = menu->addAction(tr("启用检测"));
    actVisionEnable->setCheckable(true);
    menu->addSeparator();
    actVisionMotion = menu->addAction(tr("运动检测(告警)"));
    actVisionMotion->setCheckable(true);
    actVisionScene = menu->addAction(tr("画面变化(告警)"));
    actVisionScene->setCheckable(true);
    actVisionObject = menu->addAction(tr("通用目标框"));
    actVisionObject->setCheckable(true);
    actVisionFace = menu->addAction(tr("人脸"));
    actVisionFace->setCheckable(true);
    actVisionPeople = menu->addAction(tr("行人"));
    actVisionPeople->setCheckable(true);
    btnVision->setMenu(menu);

    QHBoxLayout *hbox = genHBoxLayout();
    hbox->setSpacing(5);
    hbox->addWidget(btnStart, 0, Qt::AlignLeft);
    hbox->addWidget(btnPause, 0, Qt::AlignLeft);
    btnPause->hide();

    hbox->addSpacing(5);
    hbox->addWidget(btnPrev, 0, Qt::AlignLeft);
    btnPrev->hide();
    hbox->addWidget(btnStop, 0, Qt::AlignLeft);
    btnStop->hide();
    hbox->addWidget(btnNext, 0, Qt::AlignLeft);
    btnNext->hide();

    hbox->addSpacing(5);
    hbox->addWidget(sldProgress);
    sldProgress->hide();
    hbox->addWidget(lblDuration);
    lblDuration->hide();

    hbox->addSpacing(5);
    hbox->addWidget(btnVision, 0, Qt::AlignRight);

    setLayout(hbox);
}

void HVideoToolbar::initConnect() {
    connectButtons(btnStart, btnPause);

    connect(btnStart, SIGNAL(clicked(bool)), this, SIGNAL(sigStart()));
    connect(btnPause, SIGNAL(clicked(bool)), this, SIGNAL(sigPause()));
    connect(btnStop, SIGNAL(clicked(bool)), this, SIGNAL(sigStop()));

    connect(btnStop, SIGNAL(clicked(bool)), btnStart, SLOT(show()));
    connect(btnStop, SIGNAL(clicked(bool)), btnPause, SLOT(hide()));

    auto relay = [this](bool) { emit sigVisionChanged(); };
    connect(actVisionEnable, &QAction::triggered, this, relay);
    connect(actVisionMotion, &QAction::triggered, this, relay);
    connect(actVisionScene, &QAction::triggered, this, relay);
    connect(actVisionObject, &QAction::triggered, this, relay);
    connect(actVisionFace, &QAction::triggered, this, relay);
    connect(actVisionPeople, &QAction::triggered, this, relay);
}
