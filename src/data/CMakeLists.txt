# SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-2-Clause
install(PROGRAMS io.github.ancarsenat.redrawy.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES io.github.ancarsenat.redrawy.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
install(FILES application-x-drawy.xml DESTINATION ${KDE_INSTALL_MIMEDIR})
update_xdg_mimetypes(${KDE_INSTALL_MIMEDIR})
