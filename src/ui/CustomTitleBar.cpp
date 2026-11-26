#include "CustomTitleBar.h"
#include <QHBoxLayout>
#include <QStyle>

CustomTitleBar::CustomTitleBar(QWidget *parent) : QWidget(parent), m_isPressed(false) {
    setFixedHeight(50);
    setAutoFillBackground(true);

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(15, 0, 15, 0);
    layout->setSpacing(5);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setFixedSize(24, 24);
    // Use new SVG icon
    m_iconLabel->setPixmap(QIcon(":/image/icon.svg").pixmap(24, 24));
    m_iconLabel->setScaledContents(true);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName("TitleLabel");
    // Removed inline style to use QSS completely

    m_minBtn = new QPushButton(this);
    m_minBtn->setFixedSize(32, 32);
    m_minBtn->setObjectName("btnMenu_Min");
    m_minBtn->setFlat(true);
    m_minBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarMinButton));

    m_maxBtn = new QPushButton(this);
    m_maxBtn->setFixedSize(32, 32);
    m_maxBtn->setObjectName("btnMenu_Max");
    m_maxBtn->setFlat(true);
    m_maxBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarMaxButton));

    m_closeBtn = new QPushButton(this);
    m_closeBtn->setFixedSize(32, 32);
    m_closeBtn->setObjectName("btnMenu_Close");
    m_closeBtn->setFlat(true);
    m_closeBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));

    layout->addWidget(m_iconLabel);
    layout->addWidget(m_titleLabel);
    layout->addStretch();
    layout->addWidget(m_minBtn);
    layout->addWidget(m_maxBtn);
    layout->addWidget(m_closeBtn);

    connect(m_minBtn, &QPushButton::clicked, this, &CustomTitleBar::minimizeClicked);
    connect(m_maxBtn, &QPushButton::clicked, this, &CustomTitleBar::maximizeClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &CustomTitleBar::closeClicked);
}

void CustomTitleBar::setTitle(const QString& title) {
    m_titleLabel->setText(title);
}

void CustomTitleBar::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isPressed = true;
        m_dragPosition = event->globalPos() - window()->frameGeometry().topLeft();
        event->accept();
    }
}

void CustomTitleBar::mouseMoveEvent(QMouseEvent *event) {
    if (m_isPressed && (event->buttons() & Qt::LeftButton)) {
        window()->move(event->globalPos() - m_dragPosition);
        event->accept();
    }
}

void CustomTitleBar::mouseDoubleClickEvent(QMouseEvent *event) {
    emit maximizeClicked();
}
