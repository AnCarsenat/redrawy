/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "controllertest.hpp"
#include "canvas/canvas.hpp"
#include "common/constants.hpp"
#include "components/toolbar.hpp"
#include "context/applicationcontext.hpp"
#include "context/renderingcontext.hpp"
#include "context/selectioncontext.hpp"
#include "context/spatialcontext.hpp"
#include "context/uicontext.hpp"
#include "controller/controller.hpp"
#include "data-structures/quadtree.hpp"
#include "drawyglobalconfig.h"
#include "item/item.hpp"
#include "keybindings/actionmanager.hpp"
#include "page/page.hpp"
#include "page/pagemanager.hpp"
#include <KLocalizedString>
#include <QAction>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QStandardPaths>
#include <QTabletEvent>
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
constexpr QSize canvasSize{640, 480};

// positions of input events are rounded to whole pixels in the view
constexpr qreal maxRoundingError{0.75};

bool isClose(const QPointF &a, const QPointF &b, const qreal tolerance = maxRoundingError)
{
    return std::hypot(a.x() - b.x(), a.y() - b.y()) <= tolerance;
}

const QPointingDevice &penDevice()
{
    static const QPointingDevice device{u"pen"_s,
                                        1,
                                        QInputDevice::DeviceType::Stylus,
                                        QPointingDevice::PointerType::Pen,
                                        QInputDevice::Capability::Position | QInputDevice::Capability::Pressure,
                                        1,
                                        3};
    return device;
}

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
    canvas()->setGeometry(QRect{{0, 0}, canvasSize});
    m_fixture->context.renderingContext()->setCanvasRotation(0.0);
    DrawyGlobalConfig::self()->setSecondaryPenButton(DrawyGlobalConfig::EnumSecondaryPenButton::Erase);
    m_fixture->context.uiContext()->toolBar()->changeTool(Tool::Type::Freeform);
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

void ControllerTest::pen(QEvent::Type type, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QTabletEvent event{type, &penDevice(), cursorPos, cursorPos, 0.5, 0, 0, 0, 0, 0, Qt::NoModifier, button, buttons};
    m_fixture->controller.tablet(&event);
}

bool ControllerTest::opensContextMenu(const QPointingDevice *device)
{
    QMouseEvent press{QEvent::MouseButtonPress, cursorPos, cursorPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier, device};
    m_fixture->controller.mousePressed(&press);

    QContextMenuEvent menu{QContextMenuEvent::Mouse, cursorPos.toPoint(), cursorPos.toPoint()};
    return !m_fixture->controller.eventFilter(m_fixture->context.renderingContext()->canvas(), &menu);
}

Tool::Type ControllerTest::currentTool() const
{
    return m_fixture->context.uiContext()->toolBar()->curTool().type();
}

Canvas *ControllerTest::canvas() const
{
    return m_fixture->context.renderingContext()->canvas();
}

QPointF ControllerTest::worldAt(const QPointF &widgetPos) const
{
    const QPointF viewPos{canvas()->viewToWidgetTransform().inverted().map(widgetPos)};
    return viewPos * canvas()->scale() / page()->zoomFactor() + page()->offsetPos();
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

void ControllerTest::shouldNotChangeAnythingWithoutRotation()
{
    QCOMPARE(canvas()->rotation(), 0.0);
    QVERIFY(canvas()->viewToWidgetTransform().isIdentity());
    QCOMPARE(canvas()->viewRect(), QRect(QPoint{0, 0}, canvas()->dimensions()));
    QCOMPARE(canvas()->mapToView(QPoint{123, 45}), QPoint(123, 45));
    QCOMPARE(canvas()->mapDeltaToView(QPoint{-7, 120}), QPoint(-7, 120));

    // the larger pixmaps are only needed while the canvas is rotated
    const QSize oldPixmapSize{canvas()->canvasPixmap().size()};
    canvas()->setRotation(30.0);
    QVERIFY(canvas()->canvasPixmap().width() > oldPixmapSize.width());
    canvas()->setRotation(0.0);
    QCOMPARE(canvas()->canvasPixmap().size(), oldPixmapSize);
    QCOMPARE(canvas()->viewRect(), QRect(QPoint{0, 0}, canvas()->dimensions()));
}

void ControllerTest::shouldMapPositionsWhileRotated_data()
{
    QTest::addColumn<qreal>("rotation");

    for (const qreal rotation : {15.0, 37.5, 90.0, 135.0, 180.0, -90.0, -15.0}) {
        QTest::addRow("%.1f degrees", rotation) << rotation;
    }
}

void ControllerTest::shouldMapPositionsWhileRotated()
{
    QFETCH(qreal, rotation);
    canvas()->setRotation(rotation);
    QCOMPARE(canvas()->rotation(), rotation);

    const QTransform viewToWidget{canvas()->viewToWidgetTransform()};
    const QPoint center{canvas()->rect().width() / 2, canvas()->rect().height() / 2};
    QCOMPARE(canvas()->mapToView(center), center);

    const QRect widgetRect{canvas()->rect()};
    for (const QPoint pos : {widgetRect.topLeft(), widgetRect.topRight(), widgetRect.bottomLeft(), widgetRect.bottomRight(), cursorPos.toPoint()}) {
        const QPoint viewPos{canvas()->mapToView(pos)};
        QVERIFY(isClose(viewToWidget.map(QPointF{viewPos}), pos));

        // everything that's visible has to be rendered
        QVERIFY(canvas()->viewRect().contains((QPointF{viewPos} * canvas()->scale()).toPoint()));
    }
}

void ControllerTest::shouldRotateWithActions()
{
    const auto *actionManager{m_fixture->context.uiContext()->actionManager()};
    auto *left{actionManager->action(ActionManager::Action::RotateCanvasLeft)};
    auto *right{actionManager->action(ActionManager::Action::RotateCanvasRight)};
    auto *reset{actionManager->action(ActionManager::Action::ResetCanvasRotation)};

    right->trigger();
    QCOMPARE(canvas()->rotation(), Common::canvasRotationStep);
    right->trigger();
    QCOMPARE(canvas()->rotation(), Common::canvasRotationStep * 2);
    left->trigger();
    left->trigger();
    left->trigger();
    QCOMPARE(canvas()->rotation(), -Common::canvasRotationStep);

    reset->trigger();
    QCOMPARE(canvas()->rotation(), 0.0);

    // a full turn ends where it started
    const int stepsPerTurn{static_cast<int>(360.0 / Common::canvasRotationStep)};
    for (int i{0}; i < stepsPerTurn; ++i) {
        right->trigger();
    }
    QCOMPARE(canvas()->rotation(), 0.0);

    // the view is part of the page and must not be affected
    QCOMPARE(page()->offsetPos(), QPointF(0, 0));
    QCOMPARE(page()->zoomFactor(), 1.0);
}

void ControllerTest::shouldHaveUniqueRotationShortcuts()
{
    const auto *uiContext{m_fixture->context.uiContext()};

    for (const auto type : {ActionManager::Action::RotateCanvasLeft, ActionManager::Action::RotateCanvasRight, ActionManager::Action::ResetCanvasRotation}) {
        const auto *action{uiContext->actionManager()->action(type)};
        QVERIFY(!action->shortcuts().isEmpty());

        const auto actions{action->parent()->findChildren<QAction *>()};
        QVERIFY(actions.size() > 1);
        for (const auto *other : actions) {
            if (other != action) {
                QVERIFY2(!other->shortcuts().contains(action->shortcut()), qPrintable(other->objectName()));
            }
        }
    }
}

void ControllerTest::shouldRotateWhenDraggingWithShiftSpace()
{
    const Tool::Type oldTool{currentTool()};
    const QPointF center{QRectF{canvas()->rect()}.center()};

    // a quarter turn clockwise, from the right of the center to below it
    space(QEvent::KeyPress, Qt::ShiftModifier);
    mouse(QEvent::MouseButtonPress, center + QPointF{100, 0}, Qt::ShiftModifier);
    mouse(QEvent::MouseMove, center + QPointF{100, 100}, Qt::ShiftModifier);
    QVERIFY(qAbs(canvas()->rotation() - 45.0) < 1e-6);
    mouse(QEvent::MouseMove, center, Qt::ShiftModifier); // has no direction
    QVERIFY(qAbs(canvas()->rotation() - 45.0) < 1e-6);
    mouse(QEvent::MouseMove, center + QPointF{100, 100}, Qt::ShiftModifier);
    mouse(QEvent::MouseMove, center + QPointF{0, 100}, Qt::ShiftModifier);
    mouse(QEvent::MouseButtonRelease, center + QPointF{0, 100}, Qt::ShiftModifier);
    space(QEvent::KeyRelease, Qt::ShiftModifier);

    QVERIFY(qAbs(canvas()->rotation() - 90.0) < 1e-6);
    QCOMPARE(currentTool(), oldTool);
    QCOMPARE(page()->offsetPos(), QPointF(0, 0));
    QCOMPARE(page()->zoomFactor(), 1.0);

    // the drag is over
    mouse(QEvent::MouseMove, center + QPointF{100, 0}, Qt::NoModifier);
    QVERIFY(qAbs(canvas()->rotation() - 90.0) < 1e-6);
}

void ControllerTest::shouldPanAndScrollInScreenDirectionWhileRotated()
{
    canvas()->setRotation(90.0);
    const QPointF delta{10, 20};

    const QPointF grabbedPos{worldAt(cursorPos)};
    space(QEvent::KeyPress, Qt::NoModifier);
    mouse(QEvent::MouseButtonPress, cursorPos, Qt::NoModifier);
    mouse(QEvent::MouseMove, cursorPos + delta, Qt::NoModifier);
    mouse(QEvent::MouseButtonRelease, cursorPos + delta, Qt::NoModifier);
    space(QEvent::KeyRelease, Qt::NoModifier);
    QVERIFY(isClose(worldAt(cursorPos + delta), grabbedPos));

    const QPointF scrolledPos{worldAt(cursorPos)};
    wheel({0, notch}, Qt::NoModifier);
    QVERIFY(isClose(worldAt(cursorPos + QPointF{0, notch} / canvas()->scale()), scrolledPos));

    const QPointF shiftScrolledPos{worldAt(cursorPos)};
    wheel({0, notch}, Qt::ShiftModifier);
    QVERIFY(isClose(worldAt(cursorPos + QPointF{notch, 0} / canvas()->scale()), shiftScrolledPos));
}

void ControllerTest::shouldKeepPointUnderCursorWhileRotated()
{
    canvas()->setRotation(30.0);
    const QPointF worldPos{worldAt(cursorPos)};

    wheel({0, notch * 3});
    QTRY_COMPARE(page()->zoomFactor(), std::pow(Common::zoomMultiplier, 3));
    QVERIFY(isClose(worldAt(cursorPos), worldPos));
}

void ControllerTest::shouldDrawUnderCursorWhileRotated()
{
    canvas()->setRotation(-60.0);
    // in the corner, which is outside of the unrotated view
    const QPointF start{5, 5};
    const QPointF end{60, 90};

    auto *toolBar{m_fixture->context.uiContext()->toolBar()};
    const Tool::Type oldTool{currentTool()};
    toolBar->changeTool(Tool::Type::Line);
    mouse(QEvent::MouseButtonPress, start, Qt::NoModifier);
    mouse(QEvent::MouseMove, end, Qt::NoModifier);
    mouse(QEvent::MouseButtonRelease, end, Qt::NoModifier);
    toolBar->changeTool(oldTool);

    const auto items{m_fixture->context.spatialContext()->quadtree().getAllItems()};
    QCOMPARE(items.size(), 1);

    const QRectF expected{QRectF{worldAt(start), worldAt(end)}.normalized()};
    constexpr qreal maxStrokeMargin{20.0};
    const QRectF boundingBox{items.first()->boundingBox()};
    QVERIFY(isClose(boundingBox.center(), expected.center(), 1.0));
    QVERIFY(boundingBox.width() - expected.width() < maxStrokeMargin);
    QVERIFY(boundingBox.height() - expected.height() < maxStrokeMargin);
}

void ControllerTest::shouldMapCursorRectangleWhileRotated()
{
    canvas()->setRotation(90.0);
    auto *toolBar{m_fixture->context.uiContext()->toolBar()};
    const Tool::Type oldTool{currentTool()};
    QTest::qWait(Common::doubleClickInterval * 2); // don't continue the click of another test
    toolBar->changeTool(Tool::Type::Text);
    mouse(QEvent::MouseButtonPress, cursorPos, Qt::NoModifier);
    mouse(QEvent::MouseButtonRelease, cursorPos, Qt::NoModifier);

    QVariant value;
    m_fixture->controller.inputMethodQueryInvoked(Qt::ImCursorRectangle, &value);
    toolBar->changeTool(oldTool);

    QVERIFY(value.isValid());
    const QRect rect{value.toRect()};
    // the text cursor is a vertical line, so it's horizontal on the screen after a quarter turn
    QVERIFY(rect.width() > rect.height());
    constexpr int maxTextSize{60};
    QVERIFY(rect.adjusted(-maxTextSize, -maxTextSize, maxTextSize, maxTextSize).contains(cursorPos.toPoint()));
}

void ControllerTest::shouldEraseWhileSecondaryPenButtonIsHeld()
{
    pen(QEvent::TabletPress, Qt::RightButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Eraser);

    pen(QEvent::TabletPress, Qt::LeftButton, Qt::LeftButton | Qt::RightButton);
    pen(QEvent::TabletMove, Qt::NoButton, Qt::LeftButton | Qt::RightButton);
    pen(QEvent::TabletRelease, Qt::LeftButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Eraser);

    pen(QEvent::TabletRelease, Qt::RightButton, Qt::NoButton);
    QCOMPARE(currentTool(), Tool::Type::Freeform);
}

void ControllerTest::shouldNotChangeToolInTheMiddleOfAStroke()
{
    // button pressed during a stroke: finish the stroke first
    pen(QEvent::TabletPress, Qt::LeftButton, Qt::LeftButton);
    pen(QEvent::TabletPress, Qt::RightButton, Qt::LeftButton | Qt::RightButton);
    pen(QEvent::TabletMove, Qt::NoButton, Qt::LeftButton | Qt::RightButton);
    pen(QEvent::TabletRelease, Qt::LeftButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Freeform);
    pen(QEvent::TabletMove, Qt::NoButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Eraser);

    // button released while erasing: finish erasing first
    pen(QEvent::TabletPress, Qt::LeftButton, Qt::LeftButton | Qt::RightButton);
    pen(QEvent::TabletRelease, Qt::RightButton, Qt::LeftButton);
    pen(QEvent::TabletRelease, Qt::LeftButton, Qt::NoButton);
    QCOMPARE(currentTool(), Tool::Type::Eraser);
    pen(QEvent::TabletMove, Qt::NoButton, Qt::NoButton);
    QCOMPARE(currentTool(), Tool::Type::Freeform);
}

void ControllerTest::shouldStopErasingWhenPenLeaves()
{
    pen(QEvent::TabletPress, Qt::RightButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Eraser);

    QEvent leave{QEvent::TabletLeaveProximity};
    QCoreApplication::sendEvent(qApp, &leave);
    QCOMPARE(currentTool(), Tool::Type::Freeform);
}

void ControllerTest::shouldOnlyIgnoreContextMenuOfPenWhenErasing()
{
    QVERIFY(!opensContextMenu(&penDevice()));
    QVERIFY(opensContextMenu(QPointingDevice::primaryPointingDevice()));

    DrawyGlobalConfig::self()->setSecondaryPenButton(DrawyGlobalConfig::EnumSecondaryPenButton::RightClick);
    QVERIFY(opensContextMenu(&penDevice()));
    pen(QEvent::TabletPress, Qt::RightButton, Qt::RightButton);
    QCOMPARE(currentTool(), Tool::Type::Freeform);
}

void ControllerTest::drag(const QList<QPointF> &points, const Qt::KeyboardModifiers modifiers)
{
    QTest::qWait(Common::doubleClickInterval * 2); // don't continue the click of another test
    mouse(QEvent::MouseButtonPress, points.first(), modifiers);
    for (const QPointF &point : points) {
        mouse(QEvent::MouseMove, point, modifiers);
        QTest::qWait(20);
    }
    mouse(QEvent::MouseButtonRelease, points.last(), modifiers);
}

void ControllerTest::shouldSwitchBetweenSelectionAndLasso()
{
    auto *actions{m_fixture->context.uiContext()->actionManager()};
    auto *select{actions->action(ActionManager::Action::SwitchToSelectionTool)};
    auto *lasso{actions->action(ActionManager::Action::SwitchToLassoTool)};
    QCOMPARE(lasso->shortcut(), QKeySequence(Qt::SHIFT | Qt::Key_S));
    QVERIFY(!select->autoRepeat());

    select->trigger();
    QCOMPARE(currentTool(), Tool::Type::Selection);
    select->trigger();
    QCOMPARE(currentTool(), Tool::Type::Lasso);
    select->trigger();
    QCOMPARE(currentTool(), Tool::Type::Selection);

    lasso->trigger();
    QCOMPARE(currentTool(), Tool::Type::Lasso);
    lasso->trigger();
    QCOMPARE(currentTool(), Tool::Type::Lasso);
}

void ControllerTest::shouldSelectItemsInsideLasso()
{
    m_fixture->context.reset();
    auto *toolBar{m_fixture->context.uiContext()->toolBar()};
    const auto &selected{m_fixture->context.selectionContext()->selectedItems()};
    auto *actions{m_fixture->context.uiContext()->actionManager()};

    // two strokes inside of an L shape, and one in its corner
    toolBar->changeTool(Tool::Type::Freeform);
    drag({{60, 100}, {80, 140}});
    drag({{250, 340}, {300, 350}});
    drag({{250, 100}, {300, 140}});
    QCOMPARE(m_fixture->context.spatialContext()->quadtree().getAllItems().size(), 3);

    const QList<QPointF> lShape{{30, 60}, {120, 60}, {120, 300}, {350, 300}, {350, 400}, {30, 400}, {30, 70}};
    toolBar->changeTool(Tool::Type::Lasso);
    drag(lShape);
    QCOMPARE(selected.size(), 2U);

    // both selection tools share the selection
    actions->action(ActionManager::Action::SwitchToSelectionTool)->trigger();
    QCOMPARE(selected.size(), 2U);
    toolBar->changeTool(Tool::Type::Lasso);
    QCOMPARE(selected.size(), 2U);

    // only touching an item is not enough, and starting outside deselects
    drag({{500, 60}, {290, 60}, {290, 200}, {500, 200}});
    QCOMPARE(selected.size(), 0U);

    // a click selects the item below, shift adds to the selection
    drag({{70, 120}});
    QCOMPARE(selected.size(), 1U);
    drag({{230, 80}, {330, 80}, {330, 170}, {230, 170}}, Qt::ShiftModifier);
    QCOMPARE(selected.size(), 2U);
}

void ControllerTest::shouldDiscardLassoWhenToolChanges()
{
    m_fixture->context.reset();
    auto *toolBar{m_fixture->context.uiContext()->toolBar()};
    const auto &selected{m_fixture->context.selectionContext()->selectedItems()};

    toolBar->changeTool(Tool::Type::Freeform);
    drag({{60, 100}, {80, 140}});
    toolBar->changeTool(Tool::Type::Lasso);
    mouse(QEvent::MouseButtonPress, {30, 60}, Qt::NoModifier);
    for (const QPointF &point : QList<QPointF>{{120, 60}, {120, 200}, {30, 200}}) {
        mouse(QEvent::MouseMove, point, Qt::NoModifier);
    }
    toolBar->changeTool(Tool::Type::Freeform);
    QCOMPARE(selected.size(), 0U);
    mouse(QEvent::MouseButtonRelease, {30, 200}, Qt::NoModifier);
}

#include "moc_controllertest.cpp"
