

// own
#include <SlideDeck.hpp>

// qt
#include <QDebug>
#include <QPdfLink>
#include <QPdfLinkModel>
#include <algorithm>

#define CLASS_NAME "SlideDeck"
#define TELEPROMPTER_WARNING() qWarning() << "[" CLASS_NAME "]"

QRectF mapLinkRect(const QRectF &normalized, const QRectF &imageRect)
{
    return QRectF(imageRect.x() + normalized.x() * imageRect.width(),
                  imageRect.y() + normalized.y() * imageRect.height(),
                  normalized.width() * imageRect.width(),
                  normalized.height() * imageRect.height());
}

SlideDeck::SlideDeck(QObject *parent)
    : QObject(parent)
{
    document_ = new QPdfDocument(this);
}

int SlideDeck::count() const
{
    return document_->pageCount();
}

int SlideDeck::currentIndex() const
{
    return current_;
}

bool SlideDeck::load(const QString &path)
{
    const QPdfDocument::Error error = document_->load(path);

    if (error != QPdfDocument::Error::None || document_->pageCount() == 0)
    {
        TELEPROMPTER_WARNING() << "No se pudo abrir" << path << "(error" << static_cast<int>(error) << ")";
        return false;
    }

    current_ = 0;
    refreshLinks();
    emit currentChanged(current_);

    return true;
}

QImage SlideDeck::render(int index, const QSize &size) const
{
    if (index < 0 || index >= count() || size.isEmpty())
        return {};

    // Se conserva la proporción de la página dentro del tamaño pedido.
    const QSize page = document_->pagePointSize(index).toSize();

    return document_->render(index, page.scaled(size, Qt::KeepAspectRatio));
}

const QList<SlideLink> &SlideDeck::links() const
{
    return links_;
}

int SlideDeck::focusedLink() const
{
    return focusedLink_;
}

QList<SlideLink> SlideDeck::readLinks(int index) const
{
    QList<SlideLink> result;

    if (index < 0 || index >= count())
        return result;

    const QSizeF page = document_->pagePointSize(index);

    if (page.isEmpty())
        return result;

    QPdfLinkModel model;

    model.setDocument(document_);
    model.setPage(index);

    for (int row = 0; row < model.rowCount({}); ++row)
    {
        const QPdfLink link = model.data(model.index(row, 0), static_cast<int>(QPdfLinkModel::Role::Link)).value<QPdfLink>();
        const QRectF rect = link.rectangles().isEmpty() ? QRectF() : link.rectangles().constFirst();

        if (rect.isEmpty() || (!link.url().isValid() && link.page() < 0))
            continue;

        // QtPdf da el rectángulo en puntos, con el origen arriba a la izquierda.
        result.append({.rect = QRectF(rect.x() / page.width(), rect.y() / page.height(), rect.width() / page.width(), rect.height() / page.height()),
                       .url = link.url(),
                       .page = link.url().isValid() ? -1 : link.page()});
    }

    std::ranges::sort(result, [](const SlideLink &a, const SlideLink &b)
                      { return a.rect.y() != b.rect.y() ? a.rect.y() < b.rect.y() : a.rect.x() < b.rect.x(); });

    return result;
}

void SlideDeck::refreshLinks()
{
    links_ = readLinks(current_);
    focusedLink_ = -1;
}

void SlideDeck::activateLink(const SlideLink &link)
{
    if (link.page >= 0)
    {
        setCurrent(link.page);
        return;
    }

    if (link.url.scheme() == "http" || link.url.scheme() == "https")
    {
        emit urlRequested(link.url);
        return;
    }

    TELEPROMPTER_WARNING() << "Enlace ignorado:" << link.url.toString();
}

void SlideDeck::activateFocusedLink()
{
    if (focusedLink_ >= 0 && focusedLink_ < links_.size())
        activateLink(links_.at(focusedLink_));
}

void SlideDeck::clearLinkFocus()
{
    if (focusedLink_ == -1)
        return;

    focusedLink_ = -1;
    emit focusedLinkChanged(focusedLink_);
}

void SlideDeck::focusNextLink(bool backwards)
{
    if (links_.isEmpty())
        return;

    const int size = links_.size();

    if (focusedLink_ < 0)
        focusedLink_ = backwards ? size - 1 : 0;
    else
        focusedLink_ = (focusedLink_ + (backwards ? size - 1 : 1)) % size;

    emit focusedLinkChanged(focusedLink_);
}

void SlideDeck::next()
{
    setCurrent(current_ + 1);
}

void SlideDeck::previous()
{
    setCurrent(current_ - 1);
}

void SlideDeck::setCurrent(int index)
{
    if (index < 0 || index >= count() || index == current_)
        return;

    current_ = index;
    refreshLinks();
    emit currentChanged(current_);
}
