// SPDX-FileCopyrightText: 2025 Prayag Jain <prayagjain2@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "canvas.hpp"

#include <QPainter>
#include <QResizeEvent>
#include <QScreen>
#include <QShowEvent>
#include <cmath>

Canvas::Canvas(QWidget *parent)
    : QWidget{parent}
    , m_scale{devicePixelRatioF()}
    , m_maxSize(m_sizeHint)
{
    m_sizeHint = screen()->size() * m_scale;

    m_canvas = std::make_unique<QPixmap>(m_sizeHint);
    m_overlay = std::make_unique<QPixmap>(m_sizeHint);

    setCanvasBg(QColor{18, 18, 18});
    setOverlayBg(Qt::transparent);

    setTabletTracking(true);
    setMouseTracking(true);
    setAttribute(Qt::WA_InputMethodEnabled);

    setFocusPolicy(Qt::ClickFocus);
    setContextMenuPolicy(Qt::CustomContextMenu);

    setAcceptDrops(true);
}

Canvas::~Canvas() = default;

QSize Canvas::sizeHint() const
{
    return m_sizeHint;
}

QColor Canvas::canvasBg() const
{
    return m_canvasBg;
}

QColor Canvas::overlayBg() const
{
    return m_overlayBg;
}

void Canvas::setCanvasBg(const QColor &color)
{
    m_canvasBg = color;
    m_canvas->fill(color);
}

void Canvas::setOverlayBg(const QColor &color)
{
    m_overlayBg = color;
    m_overlay->fill(color);

    m_isOverlayDirty = (color != Qt::transparent);
}

void Canvas::paintCanvas(const std::function<void(QPainter &)> &paintFunc)
{
    QPainter painter{m_canvas.get()};
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    painter.translate(m_viewMargin);

    paintFunc(painter);
}

void Canvas::paintOverlay(const std::function<void(QPainter &)> &paintFunc)
{
    QPainter painter{m_overlay.get()};
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    painter.translate(m_viewMargin);

    paintFunc(painter);

    // assumes something must have been drawn on the overlay if this
    // function was used
    m_isOverlayDirty = true;
}

qreal Canvas::scale() const
{
    return m_scale;
}

void Canvas::setScale(const qreal scale)
{
    if (scale == 0 || m_scale == 0) {
        return;
    }

    m_sizeHint = (m_sizeHint * scale) / m_scale;

    if (scale > m_scale) {
        m_maxSize = m_sizeHint;
    }
    m_scale = scale;
    resize();
}

QSize Canvas::dimensions() const
{
    return size() * m_scale;
}

QRect Canvas::viewRect() const
{
    return {-m_viewMargin, dimensions() + QSize{m_viewMargin.x(), m_viewMargin.y()} * 2};
}

qreal Canvas::rotation() const
{
    return m_rotation;
}

void Canvas::setRotation(const qreal degrees)
{
    constexpr qreal fullTurn{360.0};
    const qreal oldRotation{m_rotation};

    m_rotation = std::remainder(degrees, fullTurn);
    if (qFuzzyIsNull(m_rotation)) {
        m_rotation = 0.0;
    }

    // The margin doesn't depend on the angle, so nothing has to be rendered
    // again when only the angle changes
    if ((oldRotation == 0.0) != (m_rotation == 0.0)) {
        resize();
        Q_EMIT resizeEventCalled();
    }

    update();
}

QTransform Canvas::viewToWidgetTransform() const
{
    if (m_rotation == 0.0) {
        return {};
    }

    // use a whole device pixel as the center to keep quarter turns sharp
    const QSize viewSize{dimensions()};
    const QPointF center{QPointF{QPoint{viewSize.width() / 2, viewSize.height() / 2}} / m_scale};

    return QTransform::fromTranslate(center.x(), center.y()).rotate(m_rotation).translate(-center.x(), -center.y());
}

QPoint Canvas::mapToView(const QPoint &widgetPos) const
{
    return mapToView(QPointF{widgetPos}).toPoint();
}

QPointF Canvas::mapToView(const QPointF &widgetPos) const
{
    return viewToWidgetTransform().inverted().map(widgetPos);
}

QPoint Canvas::mapDeltaToView(const QPoint &widgetDelta) const
{
    return QTransform{}.rotate(-m_rotation).map(QPointF{widgetDelta}).toPoint();
}

void Canvas::setZoomPreview(const qreal factor, const QPointF &offset)
{
    m_zoomPreviewFactor = factor;
    m_zoomPreviewOffset = offset;
    update();
}

void Canvas::resetZoomPreview()
{
    setZoomPreview(1.0, {});
}

// PROTECTED
void Canvas::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    const bool isPreview{m_zoomPreviewFactor != 1.0 || !m_zoomPreviewOffset.isNull()};
    QPainter painter{this};

    if (m_rotation != 0.0) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setTransform(viewToWidgetTransform());
    }

    painter.scale(1.0 / m_scale, 1.0 / m_scale);

    if (m_canvas) {
        if (m_rotation == 0.0) {
            painter.setClipRegion(m_canvas->rect());
        }

        if (!isPreview) {
            painter.drawPixmap(-m_viewMargin, *m_canvas);
        } else {
            painter.save();
            painter.fillRect(viewRect(), canvasBg());
            // the preview is only visible for a moment, being fast is more important
            painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
            painter.scale(m_zoomPreviewFactor, m_zoomPreviewFactor);
            painter.drawPixmap(-m_viewMargin - m_zoomPreviewOffset, *m_canvas);
            painter.restore();
        }
    }
    // the overlay is empty while zooming
    if (m_overlay && !isPreview) {
        painter.drawPixmap(-m_viewMargin, *m_overlay);
    }
}

void Canvas::resizeEvent(QResizeEvent *event)
{
    setScale(devicePixelRatioF());
    resize();

    Q_EMIT resizeEventCalled();

    QWidget::resizeEvent(event);
}

void Canvas::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_scale != devicePixelRatioF()) {
        setScale(devicePixelRatioF());
        Q_EMIT resizeEventCalled();
    }
}

void Canvas::mousePressEvent(QMouseEvent *event)
{
    Q_EMIT mousePressed(event);
    QWidget::mousePressEvent(event);
}

void Canvas::mouseMoveEvent(QMouseEvent *event)
{
    Q_EMIT mouseMoved(event);
    QWidget::mouseMoveEvent(event);
}

void Canvas::mouseReleaseEvent(QMouseEvent *event)
{
    Q_EMIT mouseReleased(event);
    QWidget::mouseReleaseEvent(event);
}

void Canvas::keyPressEvent(QKeyEvent *event)
{
    Q_EMIT keyPressed(event);
    QWidget::keyPressEvent(event);
}

void Canvas::keyReleaseEvent(QKeyEvent *event)
{
    Q_EMIT keyReleased(event);
    QWidget::keyReleaseEvent(event);
}

void Canvas::inputMethodEvent(QInputMethodEvent *event)
{
    Q_EMIT inputMethodInvoked(event);
    QWidget::inputMethodEvent(event);
}

QVariant Canvas::inputMethodQuery(const Qt::InputMethodQuery query) const
{
    QVariant value;
    Q_EMIT inputMethodQueryInvoked(query, &value);
    if (value.isValid()) {
        return value;
    }
    return QWidget::inputMethodQuery(query);
}

void Canvas::tabletEvent(QTabletEvent *event)
{
    Q_EMIT tablet(event);
    QWidget::tabletEvent(event);
}

void Canvas::wheelEvent(QWheelEvent *event)
{
    Q_EMIT wheel(event);
    QWidget::wheelEvent(event);
}

void Canvas::leaveEvent(QEvent *event)
{
    Q_EMIT leave(event);
    QWidget::leaveEvent(event);
}

void Canvas::dragEnterEvent(QDragEnterEvent *event)
{
    Q_EMIT dragEnter(event);
    QWidget::dragEnterEvent(event);
}

void Canvas::dragMoveEvent(QDragMoveEvent *event)
{
    Q_EMIT dragMove(event);
    QWidget::dragMoveEvent(event);
}

void Canvas::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_EMIT dragLeave(event);
    QWidget::dragLeaveEvent(event);
}

void Canvas::dropEvent(QDropEvent *event)
{
    Q_EMIT drop(event);
    QWidget::dropEvent(event);
}

bool Canvas::event(QEvent *event)
{
    if (event->type() == QEvent::NativeGesture) {
        auto *gestureEvent = static_cast<QNativeGestureEvent *>(event);
        Q_EMIT nativeGesture(gestureEvent);
        return true;
    }

    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *ev = dynamic_cast<QKeyEvent *>(event);
        if (ev && ((ev->key() == Qt::Key_Tab) || (ev->key() == Qt::Key_Backtab))) {
            Q_EMIT keyPressed(ev);
            return true;
        }
    } else if (event->type() == QEvent::DevicePixelRatioChange || event->type() == QEvent::ScreenChangeInternal) {
        if (m_scale != devicePixelRatioF()) {
            setScale(devicePixelRatioF());
            Q_EMIT resizeEventCalled();
        }
    }
    return QWidget::event(event);
}

void Canvas::resize()
{
    if (m_canvas->paintingActive() || m_overlay->paintingActive()) {
        return;
    }

    const QPoint oldMargin{m_viewMargin};
    const QSize oldSize{m_canvas->size() - QSize{oldMargin.x(), oldMargin.y()} * 2};
    const QSize newSize{size() * m_scale};

    if (m_rotation == 0.0) {
        m_viewMargin = {};
    } else {
        // a square with the diagonal as its side covers the widget at every angle
        const qreal diagonal{std::hypot(newSize.width(), newSize.height())};
        m_viewMargin.setX(static_cast<int>(std::ceil((diagonal - newSize.width()) / 2)) + 1);
        m_viewMargin.setY(static_cast<int>(std::ceil((diagonal - newSize.height()) / 2)) + 1);
    }

    m_maxSize.setWidth(std::max(oldSize.width(), newSize.width()));
    m_maxSize.setHeight(std::max(oldSize.height(), newSize.height()));

    const QSize pixmapSize{m_maxSize + QSize{m_viewMargin.x(), m_viewMargin.y()} * 2};
    std::unique_ptr<QPixmap> canvas{new QPixmap(pixmapSize)};
    std::unique_ptr<QPixmap> overlay{new QPixmap(pixmapSize)};

    canvas->fill(canvasBg());
    overlay->fill(overlayBg());

    QPainter canvasPainter{canvas.get()};
    QPainter overlayPainter{overlay.get()};
    canvasPainter.drawPixmap(m_viewMargin - oldMargin, *m_canvas);
    overlayPainter.drawPixmap(m_viewMargin - oldMargin, *m_overlay);

    m_canvas = std::move(canvas);
    m_overlay = std::move(overlay);

    canvasPainter.end();
    overlayPainter.end();
}

bool Canvas::overlayDirty() const
{
    return m_isOverlayDirty;
}

// returns a copy of the content on the canvas
QPixmap Canvas::canvasPixmap() const
{
    return QPixmap{*m_canvas};
}

QPixmap Canvas::overlayPixmap() const
{
    return QPixmap{*m_overlay};
}

#include "moc_canvas.cpp"
