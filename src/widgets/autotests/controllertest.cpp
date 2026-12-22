/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "controllertest.hpp"
#include "common/constants.hpp"
#include "components/toolbar.hpp"
#include "context/applicationcontext.hpp"
#include "context/renderingcontext.hpp"
#include "context/uicontext.hpp"
#include "controller/controller.hpp"
#include "page/page.hpp"
#include "page/pagemanager.hpp"
#include <KLocalizedString>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QStandardPaths>
#include <QTest>
#include <QWheelEvent>
#include <QWidget>
#include <cmath>
QTEST_MAIN(ControllerTest)
using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int notch{QWheelEvent::DefaultDeltasPerStep};
constexpr int zoomSettleTime{Common::zoomRenderWaitTime * 2};
const QPointF cursorPos{100, 60};

}

// IconManager is a singleton that keeps track of buttons, so there can only be
// one ApplicationContext per process.
struct ControllerTest::Fixture {
    QWidget parent;
    ApplicationContext context{&parent};
    Controller controller{&context};
};

ControllerTest::ControllerTest(QObject *parent)
    : QObject{parent}
{
}

ControllerTest::~ControllerTest() = default;

void ControllerTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("drawy"_ba);
    m_fixture = std::make_unique<Fixture>();
}

void ControllerTest::cleanupTestCase()
{
    m_fixture.reset();
}

void ControllerTest::init()
{
    page()->setZoomFactor(1.0);
    page()->setOffsetPos({0, 0});
}

void ControllerTest::cleanup()
{
    // let pending zooms finish
    QTest::qWait(zoomSettleTime);
}

Page *ControllerTest::page() const
{
    return m_fixture->context.pageManager()->currentPageObject();
}

void ControllerTest::wheel(const QPoint &angleDelta, Qt::KeyboardModifiers modifiers)
{
    QWheelEvent event{cursorPos, cursorPos, {}, angleDelta, Qt::NoButton, modifiers, Qt::NoScrollPhase, false};
    m_fixture->controller.wheel(&event);
}

void ControllerTest::mouse(QEvent::Type type, const QPointF &pos, Qt::KeyboardModifiers modifiers)
{
    const bool isMove{type == QEvent::MouseMove};
    const bool isRelease{type == QEvent::MouseButtonRelease};
    QMouseEvent event{type, pos, pos, isMove ? Qt::NoButton : Qt::LeftButton, isRelease ? Qt::NoButton : Qt::LeftButton, modifiers};

    if (isMove) {
        m_fixture->controller.mouseMoved(&event);
    } else if (isRelease) {
        m_fixture->controller.mouseReleased(&event);
    } else {
        m_fixture->controller.mousePressed(&event);
    }
}

void ControllerTest::space(QEvent::Type type, Qt::KeyboardModifiers modifiers)
{
    QKeyEvent event{type, Qt::Key_Space, modifiers, u" "_s};
    if (type == QEvent::KeyPress) {
        m_fixture->controller.keyPressed(&event);
    } else {
        m_fixture->controller.keyReleased(&event);
    }
}

Tool::Type ControllerTest::currentTool() const
{
    return m_fixture->context.uiContext()->toolBar()->curTool().type();
}

void ControllerTest::shouldZoomOneStepPerWheelNotch()
{
    wheel({0, notch});
    QTRY_COMPARE(page()->zoomFactor(), Common::zoomMultiplier);
}

void ControllerTest::shouldZoomProportionallyToWheelDelta()
{
    wheel({0, notch / 4});
    QTRY_COMPARE(page()->zoomFactor(), std::pow(Common::zoomMultiplier, 0.25));
}

void ControllerTest::shouldIgnoreHorizontalWheelWhenZooming()
{
    wheel({notch, 0});
    QTest::qWait(zoomSettleTime);
    QCOMPARE(page()->zoomFactor(), 1.0);
}

void ControllerTest::shouldKeepPointUnderCursor()
{
    wheel({0, notch * 3});
    wheel({0, notch / 2});
    QTRY_COMPARE(page()->zoomFactor(), std::pow(Common::zoomMultiplier, 3.5));

    const QPointF worldPos{cursorPos / page()->zoomFactor() + page()->offsetPos()};
    QVERIFY(std::abs(worldPos.x() - cursorPos.x()) < 1e-6);
    QVERIFY(std::abs(worldPos.y() - cursorPos.y()) < 1e-6);
}

void ControllerTest::shouldAcceptInputAfterZoomingBackToStart()
{
    wheel({0, notch});
    wheel({0, -notch});
    QTest::qWait(zoomSettleTime);
    QCOMPARE(page()->zoomFactor(), 1.0);

    // scrolling is ignored while a zoom is in progress
    const QPointF oldOffset{page()->offsetPos()};
    wheel({0, notch}, Qt::NoModifier);
    QCOMPARE_NE(page()->offsetPos(), oldOffset);
}

void ControllerTest::shouldRespectZoomLimits()
{
    wheel({0, notch * 1000});
    QTRY_COMPARE(page()->zoomFactor(), Common::zoomInLimit);
    QTest::qWait(zoomSettleTime);
    wheel({0, -notch * 1000});
    QTRY_COMPARE(page()->zoomFactor(), Common::zoomOutLimit);
}

void ControllerTest::shouldNotLoseZoomStartedBeforeRendering()
{
    // zoom again right after the first zoom was applied, but before it was rendered
    connect(
        m_fixture->context.renderingContext(),
        &RenderingContext::zoomFactorChanged,
        this,
        [this]() {
            QMetaObject::invokeMethod(
                this,
                [this]() {
                    wheel({0, notch});
                },
                Qt::QueuedConnection);
        },
        Qt::SingleShotConnection);

    wheel({0, notch});
    QTRY_COMPARE(page()->zoomFactor(), std::pow(Common::zoomMultiplier, 2));
}

void ControllerTest::shouldZoomWhenDraggingWithCtrlSpace()
{
    const Tool::Type oldTool{currentTool()};

    space(QEvent::KeyPress, Qt::ControlModifier);
    mouse(QEvent::MouseButtonPress, cursorPos, Qt::ControlModifier);
    mouse(QEvent::MouseMove, cursorPos - QPointF{0, Common::zoomDragPixelsPerStep}, Qt::ControlModifier);
    mouse(QEvent::MouseMove, cursorPos - QPointF{0, Common::zoomDragPixelsPerStep * 2}, Qt::ControlModifier);
    mouse(QEvent::MouseButtonRelease, cursorPos, Qt::ControlModifier);
    space(QEvent::KeyRelease, Qt::ControlModifier);

    QTRY_COMPARE(page()->zoomFactor(), std::pow(Common::zoomMultiplier, 2));
    QCOMPARE(currentTool(), oldTool);

    // the point where the drag started has to stay in place
    const QPointF worldPos{cursorPos / page()->zoomFactor() + page()->offsetPos()};
    QVERIFY(std::abs(worldPos.x() - cursorPos.x()) < 1e-6);
    QVERIFY(std::abs(worldPos.y() - cursorPos.y()) < 1e-6);
}

void ControllerTest::shouldPanWhenDraggingWithSpaceOnly()
{
    space(QEvent::KeyPress, Qt::NoModifier);
    mouse(QEvent::MouseButtonPress, cursorPos, Qt::NoModifier);
    mouse(QEvent::MouseMove, cursorPos + QPointF{10, 20}, Qt::NoModifier);
    mouse(QEvent::MouseButtonRelease, cursorPos + QPointF{10, 20}, Qt::NoModifier);
    space(QEvent::KeyRelease, Qt::NoModifier);

    QCOMPARE(page()->offsetPos(), QPointF(-10, -20));
    QCOMPARE(page()->zoomFactor(), 1.0);
}

void ControllerTest::shouldLeaveMoveToolWhenSpaceIsReleasedDuringZoom()
{
    const Tool::Type oldTool{currentTool()};

    space(QEvent::KeyPress, Qt::NoModifier);
    QCOMPARE(currentTool(), Tool::Type::Move);
    wheel({0, notch});
    space(QEvent::KeyRelease, Qt::NoModifier);
    QCOMPARE(currentTool(), oldTool);
}

void ControllerTest::shouldActivateMoveToolWhenSpaceIsPressedDuringZoom()
{
    const Tool::Type oldTool{currentTool()};

    wheel({0, notch});
    space(QEvent::KeyPress, Qt::ControlModifier);
    QCOMPARE(currentTool(), Tool::Type::Move);
    QCOMPARE(page()->zoomFactor(), Common::zoomMultiplier);
    space(QEvent::KeyRelease, Qt::ControlModifier);
    QCOMPARE(currentTool(), oldTool);
}

#include "moc_controllertest.cpp"
