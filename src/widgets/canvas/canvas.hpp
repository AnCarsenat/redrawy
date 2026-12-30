// SPDX-FileCopyrightText: 2025 Prayag Jain <prayagjain2@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "libdrawywidgets_private_export.h"
#include <QColor>
#include <QNativeGestureEvent>
#include <QPixmap>
#include <QTransform>
#include <QWidget>
#include <functional>
#include <memory>
class QPainter;

class LIBDRAWYWIDGETS_TESTS_EXPORT Canvas : public QWidget
{
    Q_OBJECT

public:
    explicit Canvas(QWidget *parent = nullptr);
    ~Canvas() override;

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize dimensions() const;

    // The part of the view covered by the pixmaps, in device pixels. It's the same as
    // dimensions() unless the canvas is rotated, where it also covers the corners.
    [[nodiscard]] QRect viewRect() const;

    // Clockwise rotation in degrees, in the range [-180, 180]. Everything is painted in
    // the unrotated "view", which is rotated around its center when it's shown.
    [[nodiscard]] qreal rotation() const;
    void setRotation(qreal degrees);

    // Convert between positions in the widget and in the unrotated view (both in logical pixels)
    [[nodiscard]] QTransform viewToWidgetTransform() const;
    [[nodiscard]] QPoint mapToView(const QPoint &widgetPos) const;
    [[nodiscard]] QPointF mapToView(const QPointF &widgetPos) const;
    // Same, but for distances
    [[nodiscard]] QPoint mapDeltaToView(const QPoint &widgetDelta) const;

    // Shows the canvas scaled until it's rendered at the new zoom level. The offset is
    // the point of the view that ends up at its origin, in device pixels.
    void setZoomPreview(qreal factor, const QPointF &offset);
    void resetZoomPreview();

    [[nodiscard]] QColor canvasBg() const;
    [[nodiscard]] QColor overlayBg() const;
    void setCanvasBg(const QColor &color);
    void setOverlayBg(const QColor &color);

    [[nodiscard]] qreal scale() const;
    void setScale(const qreal scale);

    void paintCanvas(const std::function<void(QPainter &)> &paintFunc);
    void paintOverlay(const std::function<void(QPainter &)> &paintFunc);

    [[nodiscard]] QPixmap canvasPixmap() const;
    [[nodiscard]] QPixmap overlayPixmap() const;

    [[nodiscard]] bool overlayDirty() const;

    [[nodiscard]] QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

Q_SIGNALS:
    void mousePressed(QMouseEvent *event);
    void mouseMoved(QMouseEvent *event);
    void mouseReleased(QMouseEvent *event);
    void keyPressed(QKeyEvent *event);
    void keyReleased(QKeyEvent *event);
    void inputMethodInvoked(QInputMethodEvent *event);
    void inputMethodQueryInvoked(Qt::InputMethodQuery query, QVariant *value) const;
    void tablet(QTabletEvent *event);
    void wheel(QWheelEvent *event);
    void nativeGesture(QNativeGestureEvent *event);
    void resizeEventCalled();
    void leave(QEvent *event);
    void dragEnter(QDragEnterEvent *event);
    void dragMove(QDragMoveEvent *event);
    void dragLeave(QDragLeaveEvent *event);
    void drop(QDropEvent *event);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    void tabletEvent(QTabletEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool event(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    qreal m_scale{1.0}; // default scale is 1
    std::unique_ptr<QPixmap> m_canvas;
    std::unique_ptr<QPixmap> m_overlay;

    QColor m_canvasBg{};
    QColor m_overlayBg{};

    QSize m_sizeHint{500, 500};
    QSize m_maxSize;

    qreal m_rotation{0.0};
    QPoint m_viewMargin{}; // position of the view's origin in the pixmaps

    qreal m_zoomPreviewFactor{1.0};
    QPointF m_zoomPreviewOffset{};

    bool m_isOverlayDirty{false};

    void resize();
};
