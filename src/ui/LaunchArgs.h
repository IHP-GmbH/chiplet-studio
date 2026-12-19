// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * LaunchArgs.h - What Studio's command line asks it to open
 *
 * Out of main() so that a test can call it.
 */
#ifndef CHIPLET_UI_LAUNCHARGS_H
#define CHIPLET_UI_LAUNCHARGS_H

#include <optional>
#include <string>
#include <vector>

namespace chiplet {

struct LaunchArgs {
    std::optional<std::string> file;  // the .chiplet to open, if any
    bool view_only = false;           // open it view only (--view-only)
    std::string problem;              // why nothing is opened, for the log
};

// `args` are the arguments after the program name.
inline LaunchArgs parse_launch_args(const std::vector<std::string>& args)
{
    LaunchArgs launch;
    if (!args.empty()) launch.file = args.front();
    return launch;
}

} // namespace chiplet

#endif // CHIPLET_UI_LAUNCHARGS_H
