#ifndef H_VIDEO_TOOLBAR_H
#define H_VIDEO_TOOLBAR_H

#include "qtheaders.h"

class HVideoToolbar : public QFrame
{
    Q_OBJECT
public:
    explicit HVideoToolbar(QWidget *parent = nullptr);

    void setVisionStates(bool enable, bool motion_alarm, bool scene_alarm, bool object_box, bool face, bool people);
    bool visionEnable() const;
    bool visionMotionAlarm() const;
    bool visionSceneAlarm() const;
    bool visionObjectBox() const;
    bool visionFace() const;
    bool visionPeople() const;

signals:
    void sigStart();
    void sigPause();
    void sigStop();
    void sigVisionChanged();

public slots:

protected:
    void initUI();
    void initConnect();

public:
    QPushButton *btnStart;
    QPushButton *btnPause;

    QPushButton *btnPrev;
    QPushButton *btnStop;
    QPushButton *btnNext;

    QSlider     *sldProgress;
    QLabel      *lblDuration;

    QToolButton *btnVision;
    QAction     *actVisionEnable;
    QAction     *actVisionMotion;
    QAction     *actVisionScene;
    QAction     *actVisionObject;
    QAction     *actVisionFace;
    QAction     *actVisionPeople;
};

#endif // H_VIDEO_TOOLBAR_H
