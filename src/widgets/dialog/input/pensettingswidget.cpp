/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pensettingswidget.hpp"
#include "drawyglobalconfig.h"
#include <KLocalizedString>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
using namespace Qt::Literals::StringLiterals;

PenSettingsWidget::PenSettingsWidget(QWidget *parent)
    : ConfigGroupInterface{parent, i18n("Pen Settings")}
    , m_secondaryButton{new QComboBox(this)}
{
    m_secondaryButton->setObjectName(u"m_secondaryButton"_s);
    m_secondaryButton->addItem(i18nc("@item:inlistbox action of a pen button", "Right Click"), DrawyGlobalConfig::EnumSecondaryPenButton::RightClick);
    m_secondaryButton->addItem(i18nc("@item:inlistbox action of a pen button", "Erase While Held"), DrawyGlobalConfig::EnumSecondaryPenButton::Erase);

    auto label{new QLabel{i18nc("@label:listbox", "Secondary pen button:"), this}};
    label->setBuddy(m_secondaryButton);

    auto rowLayout{new QHBoxLayout};
    rowLayout->addWidget(label);
    rowLayout->addWidget(m_secondaryButton, 1);
    m_layout->addLayout(rowLayout);
}

void PenSettingsWidget::save()
{
    DrawyGlobalConfig::self()->setSecondaryPenButton(m_secondaryButton->currentData().toInt());
    DrawyGlobalConfig::self()->save();
}

void PenSettingsWidget::load()
{
    m_secondaryButton->setCurrentIndex(m_secondaryButton->findData(DrawyGlobalConfig::self()->secondaryPenButton()));
}

#include "moc_pensettingswidget.cpp"
