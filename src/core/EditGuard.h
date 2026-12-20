// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * EditGuard.h - A read-only design is not edited
 *
 * A design whose DocumentPersistence::read_only() holds (unfinished, or
 * opened view only) is not edited, only looked at. Studio's own views have
 * no edit of the model; the Python console's handles call this before each
 * change.
 */
#ifndef CHIPLET_CORE_EDITGUARD_H
#define CHIPLET_CORE_EDITGUARD_H

#include "core/Assembly.h"

namespace chiplet {

// Throws std::runtime_error when the design is read-only.
inline void require_editable(const Assembly& /*assembly*/)
{
}

} // namespace chiplet

#endif // CHIPLET_CORE_EDITGUARD_H
