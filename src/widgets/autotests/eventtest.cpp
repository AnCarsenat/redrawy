/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "eventtest.hpp"
#include "event/event.hpp"
#include <QTest>
QTEST_GUILESS_MAIN(EventTest)

EventTest::EventTest(QObject *parent)
    : QObject{parent}
{
}

void EventTest::shouldKeepSubpixelPosition()
{
    Event event;
    event.setPos(QPointF{10.25, 20.75});
    QCOMPARE(event.precisePos(), QPointF(10.25, 20.75));
    QCOMPARE(event.pos(), QPoint(10, 21));
}

void EventTest::shouldScalePositionWithoutRounding()
{
    Event event;
    event.setPos(QPointF{10.5, 20.25}, 1.25);
    QCOMPARE(event.precisePos(), QPointF(13.125, 25.3125));
}

#include "moc_eventtest.cpp"
