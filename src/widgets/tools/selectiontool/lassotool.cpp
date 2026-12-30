// SPDX-FileCopyrightText: 2026 Redrawy contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "lassotool.hpp"

#include <QDateTime>
#include <QPainterPath>

#include "canvas/canvas.hpp"
#include "command/commandhistory.hpp"
#include "command/deselectcommand.hpp"
#include "command/selectcommand.hpp"
#include "common/constants.hpp"
#include "context/applicationcontext.hpp"
#include "context/coordinatetransformer.hpp"
#include "context/renderingcontext.hpp"
#include "context/selectioncontext.hpp"
#include "context/spatialcontext.hpp"
#include "context/uicontext.hpp"
#include "data-structures/quadtree.hpp"
#include "event/event.hpp"
#include "item/item.hpp"

using namespace Qt::Literals::StringLiterals;

namespace
{
// a smaller lasso is treated as a click
constexpr qreal minLassoSize{6.0};
// items are divided into this many rows and columns to see how much of them is in the lasso
constexpr int itemGridSize{8};

bool isMostlyInside(const std::shared_ptr<Item> &item, const QPainterPath &lasso)
{
    // straight lines can have an empty bounding box
    constexpr qreal margin{0.5};
    const QRectF box{item->boundingBox().adjusted(-margin, -margin, margin, margin)};

    if (lasso.contains(box)) {
        return true;
    }

    const QSizeF cellSize{box.size() / itemGridSize};
    int drawnCells{0};
    int cellsInside{0};

    for (int row{0}; row < itemGridSize; row++) {
        for (int column{0}; column < itemGridSize; column++) {
            const QRectF cell{box.topLeft() + QPointF{column * cellSize.width(), row * cellSize.height()}, cellSize};

            // the empty parts of an item don't count
            if (item->intersects(cell)) {
                drawnCells++;
                cellsInside += lasso.contains(cell.center()) ? 1 : 0;
            }
        }
    }

    return cellsInside * 2 > drawnCells;
}
}

LassoTool::LassoTool(ApplicationContext *context)
    : SelectionTool(context)
{
    m_cursor = QCursor(Qt::CrossCursor);
}

void LassoTool::mousePressed(ApplicationContext *context)
{
    updateCurrentHandler(context);

    auto event{context->uiContext()->appEvent()};
    if (m_curHandler || event->button() != Qt::LeftButton) {
        SelectionTool::mousePressed(context);
        return;
    }

    const auto &selectedItems{context->selectionContext()->selectedItems()};
    if (!(event->modifiers() & Qt::ShiftModifier) && !selectedItems.empty()) {
        QList<std::shared_ptr<Item>> items{selectedItems.begin(), selectedItems.end()};
        context->spatialContext()->commandHistory()->push(std::make_shared<DeselectCommand>(std::move(items)));
    }

    // unlike the selection tool, a lasso can also be started on top of an item
    m_isDrawingLasso = true;
    m_lasso = QPolygonF{{event->pos().toPointF()}};
    m_curHandlerState = TransformHandler::State::Locked;

    context->renderingContext()->markForRender();
    context->renderingContext()->markForUpdate();
}

void LassoTool::mouseMoved(ApplicationContext *context)
{
    if (!m_isDrawingLasso) {
        SelectionTool::mouseMoved(context);
        return;
    }

    m_lasso.append(context->uiContext()->appEvent()->pos().toPointF());

    // pens send more events than can be shown
    const auto curTime{QDateTime::currentMSecsSinceEpoch()};
    if (curTime - m_lastMouseMoveTime < 1000 / context->renderingContext()->fps()) {
        return;
    }
    m_lastMouseMoveTime = curTime;

    paintLasso(context);
}

void LassoTool::mouseReleased(ApplicationContext *context)
{
    if (!m_isDrawingLasso) {
        SelectionTool::mouseReleased(context);
        return;
    }

    m_lasso.append(context->uiContext()->appEvent()->pos().toPointF());

    const QSizeF lassoSize{m_lasso.boundingRect().size()};
    const bool isClick{std::max(lassoSize.width(), lassoSize.height()) < minLassoSize};

    QList<std::shared_ptr<Item>> items;
    if (isClick) {
        const auto clickedItems{getItemsUnderCursor(context)};
        if (!clickedItems.empty()) {
            items.push_back(clickedItems.back());
        }
    } else {
        items = itemsInLasso(context);
    }

    const auto &selectedItems{context->selectionContext()->selectedItems()};
    items.removeIf([&selectedItems](const std::shared_ptr<Item> &item) {
        return item->locked() || selectedItems.contains(item);
    });

    resetLasso(context);

    if (!items.empty()) {
        context->spatialContext()->commandHistory()->push(std::make_shared<SelectCommand>(std::move(items)));
    }

    context->selectionContext()->setShouldRenderHandles(true);
    context->renderingContext()->markForRender();
    context->renderingContext()->markForUpdate();
}

void LassoTool::cleanup()
{
    if (m_isDrawingLasso) {
        resetLasso(m_context);
    }

    SelectionTool::cleanup();
}

void LassoTool::paintLasso(ApplicationContext *context) const
{
    auto canvas{context->renderingContext()->canvas()};

    canvas->setOverlayBg(Qt::transparent);
    canvas->paintOverlay([this](QPainter &painter) -> void {
        QPen pen{Common::selectionBorderColor};
        pen.setStyle(Qt::DashLine);

        painter.setPen(pen);
        painter.setBrush(Common::selectionBackgroundColor);
        painter.drawPolygon(m_lasso, Qt::WindingFill);
    });

    context->renderingContext()->markForUpdate();
}

QList<std::shared_ptr<Item>> LassoTool::itemsInLasso(ApplicationContext *context) const
{
    auto spatialContext{context->spatialContext()};

    QPainterPath path;
    path.setFillRule(Qt::WindingFill); // a loop that crosses itself has no holes
    path.addPolygon(spatialContext->coordinateTransformer().viewToWorld(m_lasso));
    path.closeSubpath();

    return spatialContext->quadtree().queryItems(path.boundingRect(), [&path](const std::shared_ptr<Item> &item, const QRectF &) {
        return !item->locked() && isMostlyInside(item, path);
    });
}

void LassoTool::resetLasso(ApplicationContext *context)
{
    m_isDrawingLasso = false;
    m_lasso.clear();
    m_curHandlerState = TransformHandler::State::Unlocked;

    context->renderingContext()->canvas()->setOverlayBg(Qt::transparent);
    context->renderingContext()->markForUpdate();
}

Tool::Type LassoTool::type() const
{
    return Tool::Type::Lasso;
}

QString LassoTool::icon() const
{
    return u"edit-select-lasso"_s;
}
