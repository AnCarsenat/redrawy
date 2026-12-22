/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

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

private:
    struct Fixture;

    [[nodiscard]] Page *page() const;
    void wheel(const QPoint &angleDelta, Qt::KeyboardModifiers modifiers = Qt::ControlModifier);

    std::unique_ptr<Fixture> m_fixture;
};
