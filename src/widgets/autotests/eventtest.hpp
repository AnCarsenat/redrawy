/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QObject>

class EventTest : public QObject
{
    Q_OBJECT
public:
    explicit EventTest(QObject *parent = nullptr);
    ~EventTest() override = default;

private Q_SLOTS:
    void shouldKeepSubpixelPosition();
    void shouldScalePositionWithoutRounding();
};
