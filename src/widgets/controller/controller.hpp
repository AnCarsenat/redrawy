// SPDX-FileCopyrightText: 2025 Prayag Jain <prayagjain2@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "libdrawywidgets_private_export.h"
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QPointF>
#include <memory>

#include "tools/tool.hpp"
class ApplicationContext;
class Item;
class QDragEnterEvent;
class QDragMoveEvent;
class QInputMethodEvent;
class QKeyEvent;
class QMouseEvent;
class QNativeGestureEvent;
class QTabletEvent;
class QTimer;
class QWheelEvent;

class LIBDRAWYWIDGETS_TESTS_EXPORT Controller : public QObject
{
    Q_OBJECT

public:
    explicit Controller(ApplicationContext *context, QObject *parent = nullptr);
    ~Controller() override;

    bool eventFilter(QObject *watched, QEvent *event) override;

    void mousePressed(QMouseEvent *event);
    void mouseMoved(QMouseEvent *event);
    void mouseReleased(QMouseEvent *event);
    void mouseDoubleClick(QMouseEvent *event);
    void mouseTripleClick(QMouseEvent *event);
    void keyPressed(QKeyEvent *event);
    void keyReleased(QKeyEvent *event);
    void inputMethodInvoked(QInputMethodEvent *event);
    void inputMethodQueryInvoked(Qt::InputMethodQuery query, QVariant *value);
    void tablet(QTabletEvent *event);
    void wheel(QWheelEvent *event);
    void nativeGesture(QNativeGestureEvent *event);
    void leave(QEvent *event);
    void dragEnter(QDragEnterEvent *event);
    void dragMove(QDragMoveEvent *event);
    void dragLeave();
    void drop();
    void applicationStateChanged(Qt::ApplicationState state);

private:
    void renderZoom();
    void handleSecondaryPenButton(const QTabletEvent *event);
    void setErasingWithPenButton(bool erasing);
    // pos is relative to the canvas widget
    void zoomAt(const QPoint &pos, qreal steps);
    void rotateDragTo(const QPointF &pos);
    ApplicationContext *const m_context;
    qint64 m_lastClickTime{};
    int m_clickCount{}; // for double/triple clicks

    QTimer *const m_zoomTimer;
    QPixmap m_zoomPixmap{};
    QPointF m_zoomPixmapOffsetPos{};
    QPoint m_zoomPixmapOrigin{}; // position of the pixmap in the view
    qreal m_zoomDelta{0.0};

    QList<std::shared_ptr<Item>> m_droppedItems;

    bool m_mouseMoved{false};
    bool m_movingWithMiddleClick{false};
    bool m_spacePanActive{false};
    Tool::Type m_spacePanPreviousTool{Tool::Type::Selection};

    bool m_usingStylusEraser{false};
    Tool::Type m_stashedTool{Tool::Type::Eraser};

    // temporarily erasing while the secondary pen button is held
    bool m_erasingWithPenButton{false};
    bool m_ignoreContextMenu{false};
    Tool::Type m_penButtonPreviousTool{Tool::Type::Freeform};

    bool m_zoomInProgress{false};

    // zooming by dragging while Ctrl+Space is held
    bool m_zoomDragActive{false};
    QPoint m_zoomDragAnchor{};
    qreal m_zoomDragLastY{0.0};

    // rotating the view by dragging while Shift+Space is held
    bool m_rotateDragActive{false};
    QPointF m_rotateDragLastPos{};
};
