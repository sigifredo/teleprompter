

// own
#include <PresentationWindow.hpp>
#include <SlideDeck.hpp>
#include <Theme.hpp>
#include <WebViewerWidget.hpp>

// qt
#include <QCloseEvent>
#include <QCursor>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

PresentationWindow::PresentationWindow(SlideDeck *deck, QWidget *parent)
    : QWidget(parent, Qt::Window), deck_(deck)
{
    setObjectName("presentation");
    setAttribute(Qt::WA_OpaquePaintEvent);
    setWindowTitle(tr("Presentation"));
    setCursor(Qt::BlankCursor);

    web_ = new WebViewerWidget(this);

    connect(deck_, &SlideDeck::currentChanged, this, &PresentationWindow::deckCurrentChanged);
    connect(deck_, &SlideDeck::focusedLinkChanged, this, qOverload<>(&PresentationWindow::update));
    connect(web_, &WebViewerWidget::closed, this, [this]()
            { setCursor(Qt::BlankCursor); });
}

bool PresentationWindow::isWebPageOpen() const
{
    return web_->isOpen();
}

bool PresentationWindow::hasWebFocus() const
{
    return web_->hasWebFocus();
}

void PresentationWindow::closeWebPage()
{
    web_->close();
}

void PresentationWindow::showWebPage(const QUrl &url)
{
    unsetCursor();
    QCursor::setPos(mapToGlobal(rect().center()));
    web_->open(url);
}

void PresentationWindow::toggleBlackout()
{
    blackout_ = !blackout_;
    update();
}

void PresentationWindow::showEvent(QShowEvent *)
{
    // Se hace al abrir la presentación, antes de que se comparta la ventana.
    QTimer::singleShot(0, web_, &WebViewerWidget::warmUp);
}

void PresentationWindow::closeEvent(QCloseEvent *event)
{
    event->accept();
    emit closed();
}

void PresentationWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);

    painter.fillRect(rect(), Qt::black);

    if (blackout_ || slide_.isNull())
        return;

    const QRectF area = imageRect();

    painter.drawImage(area.topLeft(), slide_);

    const int focused = deck_->focusedLink();

    if (focused >= 0 && focused < deck_->links().size())
    {
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Theme::instance().color("accent"), 3));
        painter.drawRoundedRect(mapLinkRect(deck_->links().at(focused).rect, area).adjusted(-3, -3, 3, 3), 4, 4);
    }
}

void PresentationWindow::mousePressEvent(QMouseEvent *event)
{
    if (blackout_ || slide_.isNull())
        return;

    const QRectF area = imageRect();

    for (const SlideLink &link : deck_->links())
    {
        if (mapLinkRect(link.rect, area).contains(event->position()))
        {
            deck_->activateLink(link);
            return;
        }
    }
}

QRectF PresentationWindow::imageRect() const
{
    const QSizeF logical = QSizeF(slide_.size()) / slide_.devicePixelRatio();

    return QRectF(QPointF((width() - logical.width()) / 2, (height() - logical.height()) / 2), logical);
}

void PresentationWindow::resizeEvent(QResizeEvent *)
{
    updateSlide();
}

void PresentationWindow::updateSlide()
{
    const qreal ratio = devicePixelRatioF();

    slide_ = deck_->render(deck_->currentIndex(), size() * ratio);
    slide_.setDevicePixelRatio(ratio);
    update();
}

void PresentationWindow::deckCurrentChanged(int)
{
    updateSlide();
}
