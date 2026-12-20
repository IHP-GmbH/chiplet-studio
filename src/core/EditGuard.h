// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * EditGuard.h - A read-only design is not edited
 *
 * A design whose DocumentPersistence::read_only() holds (unfinished, or
 * opened view only) is not edited, only looked at. The Python bindings'
 * handles call this before each change to the design.
 */
#ifndef CHIPLET_CORE_EDITGUARD_H
#define CHIPLET_CORE_EDITGUARD_H

#include "core/Assembly.h"

#include <stdexcept>
#include <string>

namespace chiplet {

// Throws std::runtime_error when the design is read-only.
inline void require_editable(const Assembly& assembly)
{
    const auto& document = assembly.document_persistence();
    if (!document.read_only()) return;
    const std::string prefix = assembly.name().empty() ? std::string() : assembly.name() + ": ";
    if (!document.finalizer().empty())
        throw std::runtime_error(prefix + "this design is not finished and was opened "
            "read-only, so it cannot be edited. To get the final design, run "
            + document.finalizer() + " and open its result.");
    throw std::runtime_error(prefix + "this design was opened view only, so it cannot be edited.");
}

} // namespace chiplet

#endif // CHIPLET_CORE_EDITGUARD_H
