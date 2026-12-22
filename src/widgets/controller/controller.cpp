// SPDX-FileCopyrightText: 2025 Prayag Jain <prayagjain2@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "controller.hpp"

#include <QContextMenuEvent>
#include <QDateTime>
#include <QLineF>
#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPointingDevice>
#include <QTimer>
#include <QWheelEvent>

#include "canvas/canvas.hpp"
#include "command/commandhistory.hpp"
#include "command/insertitemcommand.hpp"
#include "common/constants.hpp"
#include "components/toolbar.hpp"
#include "context/applicationcontext.hpp"
#include "context/coordinatetransformer.hpp"
#include "context/renderingcontext.hpp"
#include "context/selectioncontext.hpp"
#include "context/spatialcontext.hpp"
#include "context/uicontext.hpp"
#include "data-structures/cachegrid.hpp"
#include "drawy_debug.h"
#include "drawyglobalconfig.h"
#include "event/event.hpp"
#include "item/item.hpp"
#include "item/itemcache/itemcache.hpp"
#include "mime/mimemanager.hpp"
#include "tools/texttool.hpp"

namespace
{
bool secondaryPenButtonErases(const QPointerEvent *event)
{
    return event->pointerType() == QPointingDevice::PointerType::Pen
        && DrawyGlobalConfig::secondaryPenButton() == DrawyGlobalConfig::EnumSecondaryPenButton::Erase;
}
}

Controller::Controller(ApplicationContext *context, QObject *parent)
    : QObject{parent}
    , m_context{context}
    , m_zoomTimer{new QTimer{this}}
{
    connect(m_zoomTimer, &QTimer::timeout, this, &Controller::renderZoom);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, &Controller::applicationStateChanged);

    // TabletLeaveProximity is only sent to the application
    qApp->installEventFilter(this);
}

Controller::~Controller()
{
    qCDebug(DRAWY_LOG) << "Object deleted: Controller";
}

void Controller::mousePressed(QMouseEvent *event)
{
    // Qt turns the secondary pen button into a right click. Accepting the tablet event
    // would prevent that, but then Qt also drops the mouse events of the pen's tip.
    if (event->button() == Qt::RightButton) {
        m_ignoreContextMenu = secondaryPenButtonErases(event);
        if (m_ignoreContextMenu) {
            return;
        }
    }

    // No on really clicks in this corner (0, 0) and this solves a
    // bug on Hyprland where it would register a mouse press in this corner
    if (event->pos() == QPoint{0, 0}) {
        return;
    }

    if (m_zoomDragActive || m_rotateDragActive) {
        return;
    }

    if (m_spacePanActive && !m_movingWithMiddleClick && event->button() == Qt::LeftButton && (event->modifiers() & Qt::ControlModifier)) {
        m_zoomDragActive = true;
        m_zoomDragAnchor = event->position().toPoint();
        m_zoomDragLastY = event->position().y();
        return;
    }

    if (m_spacePanActive && !m_movingWithMiddleClick && event->button() == Qt::LeftButton && (event->modifiers() & Qt::ShiftModifier)) {
        renderZoom(); // finish a pending zoom, rotating redraws the canvas
        m_rotateDragActive = true;
        m_rotateDragLastPos = event->position();
        return;
    }

    if (m_zoomInProgress) {
        return;
    }

    const qint64 lastTime{m_lastClickTime};
    m_lastClickTime = QDateTime::currentMSecsSinceEpoch();
    if (m_lastClickTime - lastTime <= Common::doubleClickInterval && !m_mouseMoved) {
        m_clickCount++;

        if (m_clickCount == 2) {
            mouseDoubleClick(event);
        } else if (m_clickCount == 3) {
            mouseTripleClick(event);
        }
        return;
    } else {
        m_clickCount = 1;
        m_mouseMoved = false;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};
    auto canvas{m_context->renderingContext()->canvas()};
    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setButton(event->button());
    contextEvent->setModifiers(event->modifiers());

    if (event->button() == Qt::MiddleButton) {
        m_movingWithMiddleClick = true;
        toolBar->curTool().cleanup();
        toolBar->tool(Tool::Type::Move).mousePressed(m_context);
        return;
    }

    toolBar->curTool().mousePressed(m_context);

    if (event->type() != QEvent::TabletPress) {
        contextEvent->setPressure(1.0);
    }
}

void Controller::mouseDoubleClick(QMouseEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};
    auto canvas{m_context->renderingContext()->canvas()};

    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setButton(event->button());
    contextEvent->setModifiers(event->modifiers());

    toolBar->curTool().mouseDoubleClick(m_context);
}

void Controller::mouseTripleClick(QMouseEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};
    auto canvas{m_context->renderingContext()->canvas()};

    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setButton(event->button());
    contextEvent->setModifiers(event->modifiers());

    toolBar->curTool().mouseTripleClick(m_context);
}

void Controller::mouseMoved(QMouseEvent *event)
{
    // in case we never got the release event
    if (!(event->buttons() & Qt::LeftButton)) {
        m_zoomDragActive = false;
        m_rotateDragActive = false;
    }

    if (m_zoomDragActive) {
        // dragging up zooms in, dragging down zooms out
        const qreal curY{event->position().y()};
        zoomAt(m_zoomDragAnchor, (m_zoomDragLastY - curY) / Common::zoomDragPixelsPerStep);
        m_zoomDragLastY = curY;
        return;
    }

    if (m_rotateDragActive) {
        rotateDragTo(event->position());
        return;
    }

    if (m_zoomInProgress) {
        return;
    }

    m_mouseMoved = true;

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};
    auto canvas{m_context->renderingContext()->canvas()};

    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setButton(event->button());
    contextEvent->setModifiers(event->modifiers());

    if (m_movingWithMiddleClick) {
        toolBar->tool(Tool::Type::Move).mouseMoved(m_context);
        return;
    }

    toolBar->curTool().mouseMoved(m_context);
}

void Controller::mouseReleased(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton && secondaryPenButtonErases(event)) {
        return;
    }

    if (m_zoomDragActive) {
        if (event->button() == Qt::LeftButton) {
            m_zoomDragActive = false;
        }
        return;
    }

    if (m_rotateDragActive) {
        if (event->button() == Qt::LeftButton) {
            m_rotateDragActive = false;
        }
        return;
    }

    if (m_zoomInProgress) {
        return;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};
    auto canvas{m_context->renderingContext()->canvas()};

    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setButton(event->button());
    contextEvent->setModifiers(event->modifiers());

    if (event->button() == Qt::MiddleButton) {
        m_movingWithMiddleClick = false;
        toolBar->tool(Tool::Type::Move).mouseReleased(m_context);
        canvas->setCursor(toolBar->curTool().cursor());
        return;
    }

    toolBar->curTool().mouseReleased(m_context);
}

bool Controller::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::TabletLeaveProximity && !m_spacePanActive) {
        setErasingWithPenButton(false);
    }

    if (event->type() == QEvent::ContextMenu && m_ignoreContextMenu && watched == m_context->renderingContext()->canvas()) {
        return static_cast<QContextMenuEvent *>(event)->reason() == QContextMenuEvent::Mouse;
    }

    return QObject::eventFilter(watched, event);
}

void Controller::handleSecondaryPenButton(const QTabletEvent *event)
{
    const bool shouldErase{secondaryPenButtonErases(event)};

    // Never change the tool in the middle of a stroke. The tip still counts as up when
    // it's just being pressed, and still counts as down when it's just being released.
    const bool tipChanged{event->button() == Qt::LeftButton};
    const bool tipPressed{event->buttons().testFlag(Qt::LeftButton)};
    if (tipChanged != tipPressed || m_spacePanActive) {
        return;
    }

    setErasingWithPenButton(shouldErase && event->buttons().testFlag(Qt::RightButton));
}

void Controller::setErasingWithPenButton(const bool erasing)
{
    if (erasing == m_erasingWithPenButton) {
        return;
    }

    auto toolBar{m_context->uiContext()->toolBar()};
    const Tool::Type curType{toolBar->curTool().type()};

    // there's nothing to do if the eraser was already selected, or if the user
    // picked another tool in the meantime
    if ((curType == Tool::Type::Eraser) == erasing) {
        m_erasingWithPenButton = false;
        return;
    }

    renderZoom(); // changing the tool redraws the canvas
    toolBar->curTool().cleanup();

    if (erasing) {
        m_penButtonPreviousTool = curType;
    }
    m_erasingWithPenButton = erasing;
    toolBar->changeTool(erasing ? Tool::Type::Eraser : m_penButtonPreviousTool);
}

void Controller::tablet(QTabletEvent *event)
{
    handleSecondaryPenButton(event);

    if (m_zoomInProgress) {
        return;
    }

    auto ev{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};

    if (!m_usingStylusEraser && event->pointerType() == QPointingDevice::PointerType::Eraser) {
        m_usingStylusEraser = true;
        toolBar->curTool().cleanup();

        const Tool::Type oldTool = toolBar->curTool().type();
        toolBar->changeTool(m_stashedTool);
        m_stashedTool = oldTool;
    }

    if (m_usingStylusEraser && event->pointerType() != QPointingDevice::PointerType::Eraser) {
        m_usingStylusEraser = false;
        toolBar->curTool().cleanup();

        const Tool::Type oldTool = toolBar->curTool().type();
        toolBar->changeTool(m_stashedTool);
        m_stashedTool = oldTool;
    }

    constexpr qreal targetRangeStart{0};
    constexpr qreal targetRangeEnd{1.0};

    // transform the pressure to fit within this range
    ev->setPressure(event->pressure() * (targetRangeEnd - targetRangeStart) + targetRangeStart);

    toolBar->curTool().tablet(m_context);
}

void Controller::keyPressed(QKeyEvent *event)
{
    auto toolBar{m_context->uiContext()->toolBar()};

    // like in keyReleased(), this has to work during a zoom as well
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat() && !m_spacePanActive) {
        bool shouldActivateSpacePan{true};
        Tool &curTool{toolBar->curTool()};
        if (curTool.type() == Tool::Type::Text) {
            auto *textTool{dynamic_cast<TextTool *>(&curTool)};
            const std::shared_ptr<TextItem> curItem{textTool == nullptr ? nullptr : textTool->curItem()};

            // we don't want to handle it in case the user is editing text
            if (curItem && curItem->mode() == TextItem::Mode::Edit) {
                shouldActivateSpacePan = false;
            }
        }

        if (shouldActivateSpacePan) {
            m_spacePanPreviousTool = curTool.type();
            m_spacePanActive = true;
            renderZoom(); // changing the tool redraws the canvas
            toolBar->changeTool(Tool::Type::Move);
            return;
        }
    }

    if (m_zoomInProgress) {
        return;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};

    contextEvent->setKey(event->key());
    contextEvent->setModifiers(event->modifiers());
    contextEvent->setText(event->text());

    toolBar->curTool().keyPressed(m_context);
}

void Controller::keyReleased(QKeyEvent *event)
{
    // This has to work during a zoom as well, otherwise we'd get stuck in the
    // Move tool when Space is released right after zooming.
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat() && m_spacePanActive) {
        m_spacePanActive = false;
        renderZoom(); // changing the tool redraws the canvas
        m_context->uiContext()->toolBar()->changeTool(m_spacePanPreviousTool);
        return;
    }

    if (m_zoomInProgress) {
        return;
    }

    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};

    contextEvent->setKey(event->key());
    contextEvent->setModifiers(event->modifiers());
    contextEvent->setText(event->text());

    toolBar->curTool().keyReleased(m_context);
}

void Controller::inputMethodInvoked(QInputMethodEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }
    auto contextEvent{m_context->uiContext()->appEvent()};
    auto toolBar{m_context->uiContext()->toolBar()};

    contextEvent->setPreeditString(event->preeditString(), event->attributes());
    contextEvent->setCommitString(event->commitString(), event->replacementStart(), event->replacementLength());

    toolBar->curTool().inputMethodInvoked(m_context);
}

void Controller::inputMethodQueryInvoked(Qt::InputMethodQuery query, QVariant *value)
{
    if (m_zoomInProgress) {
        return;
    }
    auto toolBar{m_context->uiContext()->toolBar()};
    *value = toolBar->curTool().inputMethodQueryInvoked(m_context, query);

    const auto *canvas{m_context->renderingContext()->canvas()};
    if (query == Qt::ImCursorRectangle && value->isValid() && canvas->rotation() != 0.0) {
        const auto viewToWidget{QTransform{canvas->viewToWidgetTransform()}.scale(1.0 / canvas->scale(), 1.0 / canvas->scale())};
        *value = viewToWidget.mapRect(value->toRectF()).toAlignedRect();
    }
}

void Controller::leave([[maybe_unused]] QEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }

    auto toolBar{m_context->uiContext()->toolBar()};

    toolBar->curTool().leave(m_context);
}

void Controller::dragEnter(QDragEnterEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }

    m_droppedItems = m_context->mimeManager()->readData(*event->mimeData());

    if (m_droppedItems.isEmpty()) {
        return;
    }

    event->acceptProposedAction();

    m_context->renderingContext()->canvas()->setOverlayBg(Qt::transparent);
    dragMove(event);
}

void Controller::dragMove(QDragMoveEvent *event)
{
    if (m_zoomInProgress) {
        return;
    }

    auto *canvas{m_context->renderingContext()->canvas()};

    auto contextEvent{m_context->uiContext()->appEvent()};
    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setModifiers(event->modifiers());

    const QPointF offsetPos{m_context->spatialContext()->offsetPos()};
    const qreal zoom{m_context->renderingContext()->zoomFactor()};

    canvas->paintOverlay([&](QPainter &painter) -> void {
        painter.scale(zoom, zoom);

        for (const auto &item : std::as_const(m_droppedItems)) {
            item->erase(painter, offsetPos);
        }
    });

    QRectF boundingBox;

    for (const auto &item : std::as_const(m_droppedItems)) {
        boundingBox |= item->boundingBox();
    }

    auto transformer{m_context->spatialContext()->coordinateTransformer()};

    for (const auto &item : std::as_const(m_droppedItems)) {
        const auto transform{item->transformObj().inverted()};

        const auto localInitialPos{transform.map(boundingBox.center())};
        const auto localFinalPos{transform.map(transformer.viewToWorld(contextEvent->pos()))};

        const auto localDelta{localFinalPos - localInitialPos};

        item->translate(localDelta);
    }

    canvas->paintOverlay([&](QPainter &painter) -> void {
        painter.scale(zoom, zoom);

        painter.translate(-offsetPos);

        for (const auto &item : std::as_const(m_droppedItems)) {
            painter.save();
            painter.setTransform(item->transformObj(), true);
            item->draw(painter, QPointF{0, 0});
            painter.restore();
        }
    });

    m_context->renderingContext()->markForUpdate();
}

void Controller::dragLeave()
{
    if (m_zoomInProgress) {
        return;
    }

    auto *canvas{m_context->renderingContext()->canvas()};

    const QPointF offsetPos{m_context->spatialContext()->offsetPos()};
    const qreal zoom{m_context->renderingContext()->zoomFactor()};

    canvas->paintOverlay([&](QPainter &painter) -> void {
        painter.scale(zoom, zoom);

        for (const auto &item : std::as_const(m_droppedItems)) {
            item->erase(painter, offsetPos);
        }
    });

    m_droppedItems = {};

    m_context->renderingContext()->markForUpdate();
}

void Controller::drop()
{
    if (m_zoomInProgress) {
        return;
    }

    auto commandHistory{m_context->spatialContext()->commandHistory()};
    commandHistory->push(std::make_shared<InsertItemCommand>(m_droppedItems));

    m_context->selectionContext()->setSelectedItems(m_droppedItems.begin(), m_droppedItems.end());

    dragLeave();

    m_context->renderingContext()->markForRender();
    m_context->renderingContext()->markForUpdate();
}

void Controller::applicationStateChanged(const Qt::ApplicationState state)
{
    if (state == Qt::ApplicationInactive || state == Qt::ApplicationSuspended) {
        QGuiApplication::inputMethod()->reset();

        const QList<QInputMethodEvent::Attribute> attributes;
        QInputMethodEvent event(QString(), attributes);
        inputMethodInvoked(&event);
    }
}

void Controller::renderZoom()
{
    // m_zoomDelta can be 0 here if the user zoomed in and back out again. We still
    // have to finish the zoom in that case, otherwise input would stay blocked.
    if (!m_zoomInProgress) {
        return;
    }

    auto renderingContext{m_context->renderingContext()};
    auto spatialContext{m_context->spatialContext()};

    const qreal oldZoomFactor{renderingContext->zoomFactor()};
    const qreal relFactor{std::pow(Common::zoomMultiplier, m_zoomDelta)};
    const qreal newZoomFactor{oldZoomFactor * relFactor};

    renderingContext->setZoomFactor(newZoomFactor);
    spatialContext->setOffsetPos(m_zoomPixmapOffsetPos / oldZoomFactor + spatialContext->offsetPos());

    renderingContext->cacheGrid().markAllDirty();
    renderingContext->itemCache().clear();
    renderingContext->markForRender();
    renderingContext->markForUpdate();

    connect(
        renderingContext,
        &RenderingContext::canvasRendered,
        this,
        [this]() -> void {
            // don't end a newer zoom that started before this one was rendered
            if (m_zoomPixmap.isNull()) {
                m_zoomInProgress = false;
            }
        },
        Qt::SingleShotConnection);

    m_zoomDelta = 0;
    m_zoomPixmap = QPixmap{};
    m_zoomPixmapOffsetPos = QPointF{0, 0};
}

void Controller::zoomAt(const QPoint &pos, const qreal steps)
{
    if (qFuzzyIsNull(steps)) {
        return;
    }

    auto canvas{m_context->renderingContext()->canvas()};
    auto contextEvent{m_context->uiContext()->appEvent()};

    contextEvent->setPos(canvas->mapToView(pos), canvas->scale());

    if (canvas->overlayDirty()) {
        canvas->setOverlayBg(canvas->overlayBg());
    }

    const qreal baseZoomFactor{m_context->renderingContext()->zoomFactor()};
    const qreal oldZoomFactor{std::pow(Common::zoomMultiplier, m_zoomDelta)};
    const qreal targetZoomFactor{baseZoomFactor * std::pow(Common::zoomMultiplier, m_zoomDelta + steps)};
    const qreal newZoomFactor{qBound(Common::zoomOutLimit, targetZoomFactor, Common::zoomInLimit) / baseZoomFactor};

    if (qFuzzyCompare(oldZoomFactor, newZoomFactor)) {
        return;
    }

    if (m_zoomPixmap.isNull()) {
        m_zoomPixmap = canvas->canvasPixmap();
        m_zoomPixmapOrigin = canvas->viewRect().topLeft();
    }

    m_zoomDelta = std::log(newZoomFactor) / std::log(Common::zoomMultiplier);
    const QPointF cursor{QPointF{contextEvent->pos()} / oldZoomFactor + m_zoomPixmapOffsetPos}; // converting to pixmap coordinates

    // calculate new offset position based on cursor position
    m_zoomPixmapOffsetPos.setX(cursor.x() - (cursor.x() - m_zoomPixmapOffsetPos.x()) * oldZoomFactor / newZoomFactor);
    m_zoomPixmapOffsetPos.setY(cursor.y() - (cursor.y() - m_zoomPixmapOffsetPos.y()) * oldZoomFactor / newZoomFactor);

    canvas->setCanvasBg(canvas->canvasBg());
    canvas->paintCanvas([&](QPainter &painter) -> void {
        painter.scale(newZoomFactor, newZoomFactor);
        painter.drawPixmap(m_zoomPixmapOrigin - m_zoomPixmapOffsetPos, m_zoomPixmap);
    });

    m_context->renderingContext()->markForUpdate();

    m_zoomInProgress = true;
    m_zoomTimer->start(Common::zoomRenderWaitTime);
}

void Controller::rotateDragTo(const QPointF &pos)
{
    auto renderingContext{m_context->renderingContext()};
    auto canvas{renderingContext->canvas()};

    const QPointF center{QRectF{canvas->rect()}.center()};
    const QLineF lastLine{center, m_rotateDragLastPos};
    const QLineF curLine{center, pos};
    m_rotateDragLastPos = pos;

    if (lastLine.length() < Common::rotateDragDeadZone || curLine.length() < Common::rotateDragDeadZone) {
        return;
    }

    // QLineF measures angles counterclockwise
    renderingContext->setCanvasRotation(canvas->rotation() + curLine.angleTo(lastLine));
    m_context->uiContext()->appEvent()->setPos(canvas->mapToView(pos.toPoint()), canvas->scale());
}

void Controller::wheel(QWheelEvent *event)
{
    const QPointF &offsetPos{m_context->spatialContext()->offsetPos()};
    auto canvas{m_context->renderingContext()->canvas()};
    auto contextEvent{m_context->uiContext()->appEvent()};
    const qreal zoomFactor{m_context->renderingContext()->zoomFactor()};

    contextEvent->setPos(canvas->mapToView(event->position()), canvas->scale());
    contextEvent->setModifiers(event->modifiers());

    if (event->modifiers() & Qt::ControlModifier) {
        // touchpads and high resolution wheels report fractions of a wheel step
        const qreal steps{event->angleDelta().y() / static_cast<qreal>(QWheelEvent::DefaultDeltasPerStep)};
        zoomAt(event->position().toPoint(), steps);
        return;
    }

    if (m_zoomInProgress) {
        return;
    }

    if (canvas->overlayDirty()) {
        canvas->setOverlayBg(canvas->overlayBg());
    }

    // temporary fix for adding shift modifier as horizontal modifier until shift as the horizontal modifier is not added as kde's defaults
    if (event->modifiers() & Qt::ShiftModifier) {
        const QPoint &angleDelta{event->angleDelta()};
        const QPointF scrollDelta{canvas->mapDeltaToView(angleDelta.y() != 0 ? QPoint{angleDelta.y(), 0} : angleDelta)};

        m_context->spatialContext()->setOffsetPos(offsetPos - scrollDelta / zoomFactor);
        m_context->renderingContext()->markForRender();
        m_context->renderingContext()->markForUpdate();

        QGuiApplication::inputMethod()->update(Qt::ImQueryInput);
        return;
    }

    m_context->spatialContext()->setOffsetPos(offsetPos - canvas->mapDeltaToView(event->angleDelta()) / zoomFactor);

    m_context->renderingContext()->markForRender();
    m_context->renderingContext()->markForUpdate();

    QGuiApplication::inputMethod()->update(Qt::ImQueryInput);
}

void Controller::nativeGesture(QNativeGestureEvent *event)
{
    if (event->gestureType() != Qt::ZoomNativeGesture) {
        return;
    }

    constexpr qreal pinchValuePerStep{0.05};
    zoomAt(event->position().toPoint(), event->value() / pinchValuePerStep);
}

#include "moc_controller.cpp"
