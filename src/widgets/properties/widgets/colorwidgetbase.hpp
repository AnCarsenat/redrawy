// SPDX-FileCopyrightText: 2025 Prayag Jain <prayagjain2@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "libdrawywidgets_private_export.h"
#include "propertywidget.hpp"
#include <QList>
class QButtonGroup;
class QToolButton;

class LIBDRAWYWIDGETS_TESTS_EXPORT ColorWidgetBase : public PropertyWidget
{
    Q_OBJECT
public:
    explicit ColorWidgetBase(QWidget *parent = nullptr);

    [[nodiscard]] QString name() const override;
    void setValue(const QVariant &val) override;
    void updateWidget() override;

protected:
    void initialize();
    QButtonGroup *m_group = nullptr;
    QToolButton *m_currentColorButton = nullptr;

private:
    void assignCurrentColor(const QColor &col);
    void addRecentColor(const QColor &col);
    void updateRecentColors();

    QWidget *m_recentColorsWidget = nullptr;
    QList<QToolButton *> m_recentColorButtons;
};
