// SPDX-FileCopyrightText: 2026 Redrawy contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "libdrawywidgets_private_export.h"
#include "selectiontool.hpp"
#include <QPolygonF>

// Selects items by drawing a loop around them. Everything else, like moving or
// resizing the selected items, works like in the selection tool.
class LIBDRAWYWIDGETS_TESTS_EXPORT LassoTool : public SelectionTool
{
public:
    explicit LassoTool(ApplicationContext *context);
    ~LassoTool() override = default;

    [[nodiscard]] QString icon() const override;
    [[nodiscard]] Tool::Type type() const override;

    void mousePressed(ApplicationContext *context) override;
    void mouseMoved(ApplicationContext *context) override;
    void mouseReleased(ApplicationContext *context) override;
    void cleanup() override;

private:
    LIBDRAWYWIDGETS_NO_EXPORT void paintLasso(ApplicationContext *context) const;
    [[nodiscard]] LIBDRAWYWIDGETS_NO_EXPORT QList<std::shared_ptr<Item>> itemsInLasso(ApplicationContext *context) const;
    // discards the lasso without selecting anything
    LIBDRAWYWIDGETS_NO_EXPORT void resetLasso(ApplicationContext *context);

    QPolygonF m_lasso{}; // in view coordinates
    bool m_isDrawingLasso{false};
};
