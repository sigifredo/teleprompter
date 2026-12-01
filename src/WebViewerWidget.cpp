/*
 * Teleprompter: A bionic reading and time control application.
 * Copyright (C) 2024 Sigifredo Escobar Gómez
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// own
#include <WebViewerWidget.hpp>

// qt
#include <QBoxLayout>
#include <QEvent>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QWebEngineHistory>
#include <QWebEnginePage>
#include <QWebEngineView>

namespace
{
    // Tiempo que el visor queda a la vista al prepararse, para que Qt termine de recrear la ventana.
    constexpr int WarmUpMilliseconds = 400;

    // La página que pide una ventana nueva (target=_blank, window.open) se abre en el mismo visor.
    class InlineWebView : public QWebEngineView
    {
    public:
        using QWebEngineView::QWebEngineView;

    protected:
        QWebEngineView *createWindow(QWebEnginePage::WebWindowType) override
        {
            return this;
        }
    };
} // namespace

WebViewerWidget::WebViewerWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QBoxLayout(QBoxLayout::TopToBottom, this);
    auto *bar = new QWidget(this);
    auto *barLayout = new QBoxLayout(QBoxLayout::LeftToRight, bar);

    backButton_ = new QPushButton(QStringLiteral("←"), bar);
    forwardButton_ = new QPushButton(QStringLiteral("→"), bar);
    titleLabel_ = new QLabel(bar);
    auto *closeButton = new QPushButton(QStringLiteral("✕"), bar);
    view_ = new InlineWebView(this);

    setAutoFillBackground(true);
    setObjectName("web-viewer");
    hide();

    bar->setProperty("role", "toolbar");
    for (QPushButton *button : {backButton_, forwardButton_, closeButton})
        button->setProperty("variant", "ghost");

    backButton_->setToolTip(tr("Back"));
    forwardButton_->setToolTip(tr("Forward"));
    closeButton->setToolTip(tr("Close the web page (Esc / q)"));
    backButton_->setEnabled(false);
    forwardButton_->setEnabled(false);

    // Los botones no quitan el teclado a la página ni a las diapositivas.
    for (QPushButton *button : {backButton_, forwardButton_, closeButton})
        button->setFocusPolicy(Qt::TabFocus);

    barLayout->setContentsMargins(8, 8, 8, 8);
    barLayout->addWidget(backButton_);
    barLayout->addWidget(forwardButton_);
    barLayout->addWidget(titleLabel_, 1);
    barLayout->addWidget(closeButton);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(bar);
    layout->addWidget(view_, 1);

    connect(backButton_, &QPushButton::clicked, view_, &QWebEngineView::back);
    connect(forwardButton_, &QPushButton::clicked, view_, &QWebEngineView::forward);
    connect(closeButton, &QPushButton::clicked, this, &WebViewerWidget::close);
    connect(view_, &QWebEngineView::titleChanged, titleLabel_, &QLabel::setText);
    connect(view_, &QWebEngineView::urlChanged, this, [this](const QUrl &url)
            {
                backButton_->setEnabled(view_->history()->canGoBack());
                forwardButton_->setEnabled(view_->history()->canGoForward());

                if (view_->title().isEmpty())
                    titleLabel_->setText(url.toString()); });

    parent->installEventFilter(this);
}

bool WebViewerWidget::hasWebFocus() const
{
    return isVisible() && view_->focusProxy() != nullptr && view_->focusProxy()->hasFocus();
}

bool WebViewerWidget::isOpen() const
{
    return isVisible() && !warmingUp_;
}

void WebViewerWidget::warmUp()
{
    if (isVisible())
        return;

    warmingUp_ = true;
    setGeometry(0, 0, 1, 1);
    view_->load(QUrl(QStringLiteral("about:blank")));
    show();

    QTimer::singleShot(WarmUpMilliseconds, this, [this]()
                       {
                           if (!warmingUp_)
                               return;

                           warmingUp_ = false;
                           hide(); });
}

void WebViewerWidget::close()
{
    if (warmingUp_)
    {
        warmingUp_ = false;
        hide();
        return;
    }

    if (!isVisible())
        return;

    hide();
    view_->load(QUrl(QStringLiteral("about:blank")));
    view_->history()->clear();
    emit closed();
}

void WebViewerWidget::open(const QUrl &url)
{
    warmingUp_ = false;
    setGeometry(parentWidget()->rect());
    titleLabel_->setText(url.toString());
    view_->load(url);
    show();
    raise();
    view_->setFocus();
}

bool WebViewerWidget::eventFilter(QObject *object, QEvent *event)
{
    if (object == parentWidget() && event->type() == QEvent::Resize && isOpen())
        setGeometry(parentWidget()->rect());

    return QWidget::eventFilter(object, event);
}
