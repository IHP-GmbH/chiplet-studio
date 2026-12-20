// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * LaunchArgs.h - What Studio's command line asks it to open
 *
 * Out of main() so that a test can call it.
 */
#ifndef CHIPLET_UI_LAUNCHARGS_H
#define CHIPLET_UI_LAUNCHARGS_H

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace chiplet {

struct LaunchArgs {
    std::optional<std::string> file;  // the .chiplet to open, if any
    // Every design this Studio opens, reloads or recovers is view only.
    bool view_only = false;
    std::string problem;              // why nothing is opened, for the log
};

// `args` are the arguments after the program name. The first is the file, or
// --view-only followed by the file. Any other argument starting with "--" opens
// nothing: an option this Studio does not know may be one that asks for less
// than editing, and guessing would open the design editable.
// --view-only anywhere makes every design this Studio opens, reloads or
// recovers view only, even when no file is opened at start: it asks for
// less, so it is always honoured.
inline LaunchArgs parse_launch_args(const std::vector<std::string>& args)
{
    LaunchArgs launch;
    launch.view_only = std::find(args.begin(), args.end(), "--view-only") != args.end();
    if (args.empty()) return launch;
    if (args.front() == "--view-only") {
        if (args.size() < 2) {
            launch.problem = "--view-only names no file to open";
            return launch;
        }
        launch.file = args[1];
        return launch;
    }
    if (args.front().rfind("--", 0) == 0) {
        launch.problem = "unknown option " + args.front() + "; no file opened";
        return launch;
    }
    launch.file = args.front();
    return launch;
}

} // namespace chiplet

#endif // CHIPLET_UI_LAUNCHARGS_H
