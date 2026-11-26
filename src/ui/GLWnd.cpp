#include "GLWnd.h"

GLWnd::GLWnd(QWidget* parent) : HVideoWnd(parent), HGLWidget(parent)
{

}

void GLWnd::drawTime() {
    char szTime[12];
    duration_fmt(last_frame.ts / 1000, szTime);
    // Left Top
    QPoint pt(10, 40);
    drawText(pt, szTime, 14, Qt::white);
}

void GLWnd::drawFPS() {
    char szFPS[16];
    sprintf(szFPS, "FPS:%d", fps);
    // Right Top
    QPoint pt(width()-100, 40);
    drawText(pt, szFPS, 14, Qt::blue);
}

void GLWnd::drawResolution() {
    char szResolution[16];
    sprintf(szResolution, "%d X %d", last_frame.w, last_frame.h);
    // Left Bottom
    QPoint pt(10, height() - 10);
    drawText(pt, szResolution, 14, Qt::blue);
}

void GLWnd::paintGL() {
    calcFPS();
    HGLWidget::paintGL();

    if (last_frame.isNull()) {
        /*
        QPoint pt = rect().center() - QPoint(80, -10);
        drawText(pt, "NO VIDEO", 16, Qt::white);

        QPainter painter(this);
        QPixmap pixmap(":/image/media_bk.png");
        int w = pixmap.width();
        int h = pixmap.height();
        QRect rc((width()-w)/2, (height()-h)/2, w, h);
        painter.drawPixmap(rc, pixmap);
        */
    }
    else {
        drawFrame(&last_frame);
        if (draw_time) {
            drawTime();
        }
        if (draw_fps) {
            drawFPS();
        }
        if (draw_resolution) {
            drawResolution();
        }

        if (vision_alarm) {
            drawRect(HRect(1, 1, width() - 2, height() - 2), 0xFFFF0000, 3, false);
        }

        if (!vision_motion_rects.empty() || !vision_people_rects.empty() || !vision_face_rects.empty()) {
            double sx = last_frame.w > 0 ? (double)width() / (double)last_frame.w : 1.0;
            double sy = last_frame.h > 0 ? (double)height() / (double)last_frame.h : 1.0;

            HColor motion_clr = vision_alarm ? 0xFFFF0000 : 0xFFFFFF00;
            for (const auto& r : vision_motion_rects) {
                HRect s((int)(r.x * sx), (int)(r.y * sy), (int)(r.w * sx), (int)(r.h * sy));
                drawRect(s, motion_clr, 2, false);
            }

            HColor people_clr = 0xFF00FF00;
            for (const auto& r : vision_people_rects) {
                HRect s((int)(r.x * sx), (int)(r.y * sy), (int)(r.w * sx), (int)(r.h * sy));
                drawRect(s, people_clr, 2, false);
            }

            HColor face_clr = 0xFF00A0FF;
            for (const auto& r : vision_face_rects) {
                HRect s((int)(r.x * sx), (int)(r.y * sy), (int)(r.w * sx), (int)(r.h * sy));
                drawRect(s, face_clr, 2, false);
            }
        }

        if (!vision_text.isEmpty()) {
            QByteArray ba = vision_text.toLocal8Bit();
            drawText(QPoint(10, 20), ba.constData(), 14, vision_alarm ? Qt::red : Qt::yellow);
        }
    }
}
