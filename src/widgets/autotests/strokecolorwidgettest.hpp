/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QObject>

class StrokeColorWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit StrokeColorWidgetTest(QObject *parent = nullptr);
    ~StrokeColorWidgetTest() override = default;

private Q_SLOTS:
    void initTestCase();
    void init();
    void shouldHideRecentColorsByDefault();
    void shouldAddCustomColorToRecentColors();
    void shouldApplyRecentColor();
    void shouldLimitRecentColors();
};
