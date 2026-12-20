// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/UnfinishedDesignBanner.h"

#include "core/DocumentPersistence.h"

namespace chiplet {

UnfinishedDesignBanner::UnfinishedDesignBanner(QWidget* parent)
    : QLabel(parent)
{
    setWordWrap(true);
    setTextFormat(Qt::PlainText);
    setTextInteractionFlags(Qt::TextSelectableByMouse);  // the command can be copied
    setFrameShape(QFrame::StyledPanel);
    setContentsMargins(8, 4, 8, 4);
    hide();
}

QString UnfinishedDesignBanner::textFor(const QString& finalizer)
{
    return tr("This design is not finished: the flow wrote it before its last step, so "
              "positions and connections may still change. It is opened read-only; editing "
              "and saving are off. To get the final design, run %1 and open its result.")
        .arg(finalizer);
}

QString UnfinishedDesignBanner::unmodelledTypesText(const QString& types)
{
    return tr("This design has components of a type this version of Studio does not handle "
              "(%1); they are drawn as dies. It is opened read-only; editing and saving are "
              "off, so a save cannot change them.")
        .arg(types);
}

QString UnfinishedDesignBanner::viewOnlyText()
{
    return tr("This design was made by a run from its source file, and is opened view only; "
              "editing and saving are off. To change the design, change its source file and "
              "run again.");
}

void UnfinishedDesignBanner::showFor(const DocumentPersistence& document)
{
    if (!document.read_only()) {
        clear();
        hide();
        return;
    }
    // Unfinished says the most: it names what finishes the design. Then the
    // types this Studio does not handle, which nothing done here removes, then
    // view only.
    if (document.finalizer().empty()) {
        setText(document.unmodelled_types().empty()
            ? viewOnlyText()
            : unmodelledTypesText(QString::fromStdString(document.unmodelled_types_listed())));
        show();
        return;
    }
    // The command comes from the file: one line, and not so long that the
    // banner pushes the views away.
    QString finalizer = QString::fromStdString(document.finalizer()).simplified();
    constexpr int kMaxFinalizer = 200;
    if (finalizer.size() > kMaxFinalizer) finalizer = finalizer.left(kMaxFinalizer) + "...";
    setText(textFor(finalizer));
    show();
}

} // namespace chiplet
