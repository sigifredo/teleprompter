

// own
#include <SlidePreviewWidget.hpp>
#include <SlideDeck.hpp>
#include <Theme.hpp>

// qt
#include <QMouseEvent>
#include <QPainter>

namespace
{
    // Alto del título y tamaño mínimo que debe tener el área de la diapositiva.
    constexpr int CaptionHeight = 22;
    constexpr int MinSlideWidth = 200;
    constexpr int MinSlideHeight = 112;
    constexpr int BorderRadius = 6;
} // namespace

SlidePreviewWidget::SlidePreviewWidget(SlideDeck *deck, int offset, const QString &caption, QWidget *parent)
    : QWidget(parent), caption_(caption), deck_(deck), offset_(offset)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);

    connect(deck_, &SlideDeck::currentChanged, this, &SlidePreviewWidget::deckCurrentChanged);
    connect(deck_, &SlideDeck::focusedLinkChanged, this, qOverload<>(&SlidePreviewWidget::update));
}

QSize SlidePreviewWidget::minimumSizeHint() const
{
    return QSize(MinSlideWidth, MinSlideHeight + CaptionHeight);
}

void SlidePreviewWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QRect area = slideArea();

    QFont captionFont = font();

    captionFont.setBold(true);
    painter.setFont(captionFont);
    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(QRect(0, 0, width(), CaptionHeight), Qt::AlignLeft | Qt::AlignVCenter, caption_);
    painter.setFont(font());

    if (image_.isNull())
    {
        painter.setPen(QPen(palette().color(QPalette::Mid), 1, Qt::DashLine));
        painter.drawRoundedRect(area.adjusted(0, 0, -1, -1), BorderRadius, BorderRadius);
        painter.setPen(palette().color(QPalette::PlaceholderText));
        painter.drawText(area, Qt::AlignCenter, deck_->count() == 0 ? tr("No slides") : tr("End of slides"));

        return;
    }

    const QRectF imageArea = imageRect();

    painter.drawImage(imageArea.topLeft(), image_);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(imageArea.adjusted(-0.5, -0.5, 0.5, 0.5));

    const int focused = deck_->focusedLink();

    if (offset_ == 0 && focused >= 0 && focused < deck_->links().size())
    {
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Theme::instance().color("accent"), 2));
        painter.drawRoundedRect(mapLinkRect(deck_->links().at(focused).rect, imageArea).adjusted(-2, -2, 2, 2), 3, 3);
    }
}

void SlidePreviewWidget::mouseMoveEvent(QMouseEvent *event)
{
    setCursor(linkAt(event->position()) != nullptr ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void SlidePreviewWidget::mousePressEvent(QMouseEvent *event)
{
    if (const SlideLink *link = linkAt(event->position()))
        deck_->activateLink(*link);
}

const SlideLink *SlidePreviewWidget::linkAt(const QPointF &point) const
{
    if (offset_ != 0 || image_.isNull())
        return nullptr;

    const QRectF imageArea = imageRect();

    for (const SlideLink &link : deck_->links())
    {
        if (mapLinkRect(link.rect, imageArea).contains(point))
            return &link;
    }

    return nullptr;
}

QRectF SlidePreviewWidget::imageRect() const
{
    if (image_.isNull())
        return {};

    const QRect area = slideArea();
    const QSizeF logical = QSizeF(image_.size()) / image_.devicePixelRatio();

    return QRectF(QPointF(area.x() + (area.width() - logical.width()) / 2, area.y() + (area.height() - logical.height()) / 2), logical);
}

void SlidePreviewWidget::resizeEvent(QResizeEvent *)
{
    updateImage();
}

QRect SlidePreviewWidget::slideArea() const
{
    return QRect(0, CaptionHeight, width(), height() - CaptionHeight);
}

void SlidePreviewWidget::updateImage()
{
    const qreal ratio = devicePixelRatioF();

    image_ = deck_->render(deck_->currentIndex() + offset_, slideArea().size() * ratio);

    if (!image_.isNull())
        image_.setDevicePixelRatio(ratio);

    update();
}

void SlidePreviewWidget::deckCurrentChanged(int)
{
    updateImage();
}
