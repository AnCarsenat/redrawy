/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "tools/tool.hpp"
#include <QEvent>
#include <QObject>
#include <QPoint>
#include <memory>

class Canvas;
class Page;
class QPointingDevice;

class ControllerTest : public QObject
{
    Q_OBJECT
public:
    explicit ControllerTest(QObject *parent = nullptr);
    ~ControllerTest() override;

private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();
    void shouldZoomOneStepPerWheelNotch();
    void shouldZoomProportionallyToWheelDelta();
    void shouldIgnoreHorizontalWheelWhenZooming();
    void shouldKeepPointUnderCursor();
    void shouldAcceptInputAfterZoomingBackToStart();
    void shouldRespectZoomLimits();
    void shouldNotLoseZoomStartedBeforeRendering();
    void shouldZoomWhenDraggingWithCtrlSpace();
    void shouldPanWhenDraggingWithSpaceOnly();
    void shouldLeaveMoveToolWhenSpaceIsReleasedDuringZoom();
    void shouldActivateMoveToolWhenSpaceIsPressedDuringZoom();
    void shouldNotChangeAnythingWithoutRotation();
    void shouldMapPositionsWhileRotated_data();
    void shouldMapPositionsWhileRotated();
    void shouldRotateWithActions();
    void shouldHaveUniqueRotationShortcuts();
    void shouldRotateWhenDraggingWithShiftSpace();
    void shouldPanAndScrollInScreenDirectionWhileRotated();
    void shouldKeepPointUnderCursorWhileRotated();
    void shouldDrawUnderCursorWhileRotated();
    void shouldMapCursorRectangleWhileRotated();
    void shouldEraseWhileSecondaryPenButtonIsHeld();
    void shouldNotChangeToolInTheMiddleOfAStroke();
    void shouldStopErasingWhenPenLeaves();
    void shouldOnlyIgnoreContextMenuOfPenWhenErasing();
    void shouldSwitchBetweenSelectionAndLasso();
    void shouldSelectItemsInsideLasso();
    void shouldDiscardLassoWhenToolChanges();

private:
    struct Fixture;

    [[nodiscard]] Page *page() const;
    void wheel(const QPoint &angleDelta, Qt::KeyboardModifiers modifiers = Qt::ControlModifier);

    void mouse(QEvent::Type type, const QPointF &pos, Qt::KeyboardModifiers modifiers);
    void space(QEvent::Type type, Qt::KeyboardModifiers modifiers);
    void pen(QEvent::Type type, Qt::MouseButton button, Qt::MouseButtons buttons);
    [[nodiscard]] bool opensContextMenu(const QPointingDevice *device);
    void drag(const QList<QPointF> &points, Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    [[nodiscard]] Tool::Type currentTool() const;
    [[nodiscard]] Canvas *canvas() const;
    // where a position in the canvas widget is in the world
    [[nodiscard]] QPointF worldAt(const QPointF &widgetPos) const;

    std::unique_ptr<Fixture> m_fixture;
};
