/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once
#include "dialog/configgroupinterface.hpp"

class QComboBox;

class PenSettingsWidget : public ConfigGroupInterface
{
    Q_OBJECT
public:
    explicit PenSettingsWidget(QWidget *parent = nullptr);
    ~PenSettingsWidget() override = default;

    void save() override;
    void load() override;

private:
    QComboBox *const m_secondaryButton;
};
