#ifndef CUSTOM_TITLE_BAR_H
#define CUSTOM_TITLE_BAR_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QIcon>

class CustomTitleBar : public QWidget {
    Q_OBJECT
public:
    explicit CustomTitleBar(QWidget *parent = nullptr);
    void setTitle(const QString& title);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

signals:
    void minimizeClicked();
    void maximizeClicked();
    void closeClicked();

private:
    QLabel *m_iconLabel;
    QLabel *m_titleLabel;
    QPushButton *m_minBtn;
    QPushButton *m_maxBtn;
    QPushButton *m_closeBtn;
    QPoint m_dragPosition;
    bool m_isPressed;
};

#endif
