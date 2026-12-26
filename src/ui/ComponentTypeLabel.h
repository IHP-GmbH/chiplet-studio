// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * ComponentTypeLabel.h - A component's type, as the panels show it
 */
#ifndef CHIPLET_UI_COMPONENTTYPELABEL_H
#define CHIPLET_UI_COMPONENTTYPELABEL_H

#include "core/Component.h"
#include "core/OneLine.h"

#include <QString>

namespace chiplet {

inline QString componentTypeLabel(ComponentType type)
{
    switch (type) {
        case ComponentType::Die: return "Die";
        case ComponentType::DieArray: return "Die Array";
        case ComponentType::Interposer: return "Interposer";
        case ComponentType::Substrate: return "Substrate";
    }
    return "Unknown";
}

// A type this Studio does not handle is drawn as a die, but shown as the file
// wrote it. It is text from the file: show it as plain text.
inline QString componentTypeLabel(const Component& component)
{
    if (const auto& type = component.unmodelled_type())
        return QString::fromStdString(cut_short(type_on_one_line(*type)));
    return componentTypeLabel(component.type());
}

} // namespace chiplet

#endif // CHIPLET_UI_COMPONENTTYPELABEL_H
