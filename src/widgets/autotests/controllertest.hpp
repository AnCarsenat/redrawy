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

class Page;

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

private:
    struct Fixture;

    [[nodiscard]] Page *page() const;
    void wheel(const QPoint &angleDelta, Qt::KeyboardModifiers modifiers = Qt::ControlModifier);

    void mouse(QEvent::Type type, const QPointF &pos, Qt::KeyboardModifiers modifiers);
    void space(QEvent::Type type, Qt::KeyboardModifiers modifiers);
    [[nodiscard]] Tool::Type currentTool() const;

    std::unique_ptr<Fixture> m_fixture;
};
