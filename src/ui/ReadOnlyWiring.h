// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * ReadOnlyWiring.h - What MainWindow does for a read-only design and a view-only Studio
 *
 * Out of MainWindow so that a test can call it with real actions and a real
 * timer: no test can build MainWindow itself.
 */
#ifndef CHIPLET_UI_READONLYWIRING_H
#define CHIPLET_UI_READONLYWIRING_H

#include "core/DocumentPersistence.h"
#include "formats/ChipletFormat.h"
#include "ui/UnfinishedDesignBanner.h"

#include <QAction>
#include <QTimer>

namespace chiplet {

// `document` is null when no design is open. A read-only design shows the
// banner, has Save and Save As off and stops the autosave timer.
inline void applyDocumentReadOnly(const DocumentPersistence* document,
                                  UnfinishedDesignBanner* banner,
                                  QAction* save, QAction* saveAs, QTimer* autosave)
{
    const bool readOnly = document && document->read_only();
    if (banner) {
        if (document) banner->showFor(*document);
        else banner->hide();
    }
    if (save) save->setEnabled(!readOnly);
    if (saveAs) saveAs->setEnabled(!readOnly);
    if (readOnly && autosave) autosave->stop();
}

// How a file is opened. A Studio started with --view-only opens every file view
// only for as long as it runs, so File > Open on the same path does not make it
// editable. A reload opens the file as the open document was opened.
inline OpenAs openAsFor(OpenAs asked, bool viewOnlySession,
                        const DocumentPersistence* reloading = nullptr)
{
    if (viewOnlySession || (reloading && reloading->view_only())) return OpenAs::ViewOnly;
    return asked;
}

// A recovered design installed in a Studio started with --view-only is view
// only, as every open in it is.
inline void adoptInSession(Assembly& assembly, bool viewOnlySession)
{
    if (viewOnlySession) ChipletFormat::make_view_only(assembly);
}

} // namespace chiplet

#endif // CHIPLET_UI_READONLYWIRING_H
