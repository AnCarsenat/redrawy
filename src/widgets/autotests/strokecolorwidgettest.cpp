/*
 * SPDX-FileCopyrightText: 2026 Drawy contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "strokecolorwidgettest.hpp"
#include "drawyglobalconfig.h"
#include "properties/widgets/strokecolorwidget.hpp"
#include <QColorDialog>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>
#include <QToolButton>
using namespace Qt::Literals::StringLiterals;
QTEST_MAIN(StrokeColorWidgetTest)

namespace
{
QWidget *recentColorsWidget(const StrokeColorWidget &w)
{
    return w.widget()->findChild<QWidget *>(u"m_recentColorsWidget"_s);
}

QList<QColor> shownRecentColors(const StrokeColorWidget &w)
{
    QList<QColor> colors;
    const auto buttons{recentColorsWidget(w)->findChildren<QToolButton *>()};
    for (const auto button : buttons) {
        if (!button->isHidden()) {
            colors.append(button->property("color-value").value<QColor>());
        }
    }
    return colors;
}

void pickCustomColor(const StrokeColorWidget &w, const QColor &color)
{
    // QColorDialog::getColor() blocks, so answer it from the event loop
    QTimer::singleShot(0, [color]() {
        auto dialog{qobject_cast<QColorDialog *>(QApplication::activeModalWidget())};
        QVERIFY(dialog);
        dialog->setCurrentColor(color);
        dialog->accept();
    });
    w.widget()->findChild<QToolButton *>(u"m_currentColorButton"_s)->click();
}
}

StrokeColorWidgetTest::StrokeColorWidgetTest(QObject *parent)
    : QObject{parent}
{
}

void StrokeColorWidgetTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
}

void StrokeColorWidgetTest::init()
{
    DrawyGlobalConfig::self()->setRecentColors({});
}

void StrokeColorWidgetTest::shouldHideRecentColorsByDefault()
{
    QWidget parent;
    const StrokeColorWidget w(&parent);
    QVERIFY(recentColorsWidget(w));
    QVERIFY(recentColorsWidget(w)->isHidden());
}

void StrokeColorWidgetTest::shouldAddCustomColorToRecentColors()
{
    QWidget parent;
    const StrokeColorWidget w(&parent);
    const StrokeColorWidget other(&parent);

    pickCustomColor(w, QColor{u"#010203"_s});
    pickCustomColor(w, QColor{u"#040506"_s});
    pickCustomColor(w, QColor{u"#010203"_s});

    const QList<QColor> expected{QColor{u"#010203"_s}, QColor{u"#040506"_s}};
    QCOMPARE(shownRecentColors(w), expected);
    QCOMPARE(shownRecentColors(other), expected);
    QVERIFY(!recentColorsWidget(w)->isHidden());
}

void StrokeColorWidgetTest::shouldApplyRecentColor()
{
    DrawyGlobalConfig::self()->setRecentColors({u"#010203"_s});
    QWidget parent;
    const StrokeColorWidget w(&parent);
    const QSignalSpy spy(&w, &PropertyWidget::changed);

    recentColorsWidget(w)->findChildren<QToolButton *>().constFirst()->click();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(w.value().value<QColor>(), QColor{u"#010203"_s});
}

void StrokeColorWidgetTest::shouldLimitRecentColors()
{
    QWidget parent;
    const StrokeColorWidget w(&parent);
    for (int i = 1; i <= 7; i++) {
        pickCustomColor(w, QColor{i, i, i});
    }

    const QList<QColor> colors{shownRecentColors(w)};
    QCOMPARE(colors.size(), 5);
    QCOMPARE(colors.constFirst(), QColor(7, 7, 7));
    QCOMPARE(colors.constLast(), QColor(3, 3, 3));
}

#include "moc_strokecolorwidgettest.cpp"
