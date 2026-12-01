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

/**
 * @file WebViewerWidget.hpp
 * @brief Visor de páginas web que se superpone a otro widget.
 */

#ifndef WEBVIEWERWIDGET_HPP
#define WEBVIEWERWIDGET_HPP

// qt
#include <QUrl>
#include <QWidget>

class QLabel;
class QPushButton;
class QWebEngineView;

/**
 * @brief Visor web que cubre a su widget padre, con botones de atrás, adelante y cierre.
 *
 * Todas las páginas se abren en el propio visor, también las que piden una ventana nueva.
 */
class WebViewerWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Crea el visor, oculto.
     *
     * @param parent Widget al que se superpone; el visor sigue su tamaño.
     */
    explicit WebViewerWidget(QWidget *parent);

    /**
     * @brief Indica si el teclado está dentro de la página, por ejemplo escribiendo en un formulario.
     *
     * @return true si el foco está en la página.
     */
    bool hasWebFocus() const;

public slots:
    /**
     * @brief Cierra el visor y detiene la página; emite closed() si estaba a la vista.
     */
    void close();

    /**
     * @brief Carga una página y muestra el visor sobre el widget padre.
     *
     * @param url Página que se abre.
     */
    void open(const QUrl &url);

signals:
    /**
     * @brief Se emite cuando el visor se cierra.
     */
    void closed();

protected:
    /**
     * @brief Sigue el tamaño del widget padre.
     *
     * @param object Objeto observado.
     * @param event Evento recibido.
     * @return false: nunca consume el evento.
     */
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    QPushButton *backButton_;    ///< Vuelve a la página anterior.
    QPushButton *forwardButton_; ///< Va a la página siguiente.
    QLabel *titleLabel_;         ///< Título de la página, o su URL mientras no lo tiene.
    QWebEngineView *view_;       ///< Página mostrada.
};

#endif
