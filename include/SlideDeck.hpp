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
 * @file SlideDeck.hpp
 * @brief Presentación en PDF y su diapositiva actual.
 */

#ifndef SLIDEDECK_HPP
#define SLIDEDECK_HPP

// qt
#include <QImage>
#include <QList>
#include <QObject>
#include <QPdfDocument>
#include <QRectF>
#include <QUrl>

/**
 * @brief Enlace de una diapositiva: una zona de la página que lleva a una URL o a otra diapositiva.
 */
struct SlideLink
{
    QRectF rect; ///< Zona del enlace, normalizada (de 0 a 1) respecto de la página.
    QUrl url;    ///< URL de destino; vacía si el enlace es interno.
    int page;    ///< Diapositiva de destino, desde 0; -1 si el enlace es una URL.
};

/**
 * @brief Lleva una zona normalizada de la página al rectángulo donde se dibuja la imagen.
 *
 * @param normalized Zona normalizada, de 0 a 1.
 * @param imageRect Rectángulo donde se dibuja la diapositiva.
 * @return La zona en las coordenadas del widget.
 */
QRectF mapLinkRect(const QRectF &normalized, const QRectF &imageRect);

/**
 * @brief Presentación en PDF y diapositiva actual.
 *
 * Es la única fuente de verdad del índice: el panel del presentador y la ventana de
 * presentación leen de aquí y reaccionan a currentChanged().
 */
class SlideDeck : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Crea una presentación vacía.
     *
     * @param parent Objeto padre.
     */
    explicit SlideDeck(QObject *parent = nullptr);

    /**
     * @brief Número de diapositivas.
     *
     * @return El número de páginas del PDF, o 0 si no hay ninguno abierto.
     */
    int count() const;

    /**
     * @brief Índice de la diapositiva actual, desde 0.
     *
     * @return El índice de la diapositiva actual.
     */
    int currentIndex() const;

    /**
     * @brief Abre un PDF y vuelve a la primera diapositiva, emitiendo currentChanged().
     *
     * @param path Ruta del PDF.
     * @return false si no se pudo abrir o no tiene páginas; en ese caso deja un aviso en el registro.
     */
    bool load(const QString &path);

    /**
     * @brief Dibuja una diapositiva dentro de un tamaño, conservando la proporción de la página.
     *
     * @param index Índice de la diapositiva, desde 0.
     * @param size Tamaño máximo de la imagen, en píxeles.
     * @return La imagen, o una imagen nula si el índice o el tamaño no son válidos.
     */
    QImage render(int index, const QSize &size) const;

    /**
     * @brief Enlaces de la diapositiva actual.
     *
     * @return Los enlaces, en el orden de lectura de la página.
     */
    const QList<SlideLink> &links() const;

    /**
     * @brief Índice del enlace seleccionado con el teclado entre los de la diapositiva actual.
     *
     * @return El índice, o -1 si no hay ninguno seleccionado.
     */
    int focusedLink() const;

public slots:
    /**
     * @brief Activa un enlace: va a su diapositiva o, si es una URL web, emite urlRequested().
     *
     * Los demás esquemas (`mailto:`, `file:`...) se ignoran con un aviso en el registro.
     *
     * @param link Enlace de la diapositiva actual.
     */
    void activateLink(const SlideLink &link);

    /**
     * @brief Activa el enlace seleccionado; no hace nada si no hay ninguno.
     */
    void activateFocusedLink();

    /**
     * @brief Quita la selección del enlace.
     */
    void clearLinkFocus();

    /**
     * @brief Selecciona el enlace siguiente o el anterior, de forma cíclica.
     *
     * @param backwards Va hacia atrás.
     */
    void focusNextLink(bool backwards);

    /**
     * @brief Pasa a la diapositiva siguiente; no hace nada en la última.
     */
    void next();

    /**
     * @brief Pasa a la diapositiva anterior; no hace nada en la primera.
     */
    void previous();

    /**
     * @brief Cambia la diapositiva actual; ignora un índice fuera de rango o el mismo.
     *
     * @param index Índice de la diapositiva, desde 0.
     */
    void setCurrent(int index);

signals:
    /**
     * @brief Se emite cuando cambia el enlace seleccionado.
     *
     * @param index Índice del enlace seleccionado, o -1 si no hay ninguno.
     */
    void focusedLinkChanged(int index);

    /**
     * @brief Se emite al activar un enlace a una página web.
     *
     * @param url URL `http` o `https` que se debe abrir.
     */
    void urlRequested(const QUrl &url);

    /**
     * @brief Se emite cuando cambia la diapositiva actual y al abrir un PDF.
     *
     * @param index Índice de la diapositiva actual.
     */
    void currentChanged(int index);

private:
    int current_ = 0;           ///< Índice de la diapositiva actual.
    QPdfDocument *document_;    ///< Documento PDF.
    int focusedLink_ = -1;      ///< Índice del enlace seleccionado; -1 si no hay ninguno.
    QList<SlideLink> links_;    ///< Enlaces de la diapositiva actual.

    /**
     * @brief Lee los enlaces de una diapositiva.
     *
     * @param index Índice de la diapositiva, desde 0.
     * @return Los enlaces ordenados de arriba abajo y de izquierda a derecha.
     */
    QList<SlideLink> readLinks(int index) const;

    /**
     * @brief Vuelve a leer los enlaces de la diapositiva actual y quita la selección.
     */
    void refreshLinks();
};

#endif
