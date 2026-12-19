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
    bool view_only = false;           // open it view only (--view-only)
    std::string problem;              // why nothing is opened, for the log
};

// `args` are the arguments after the program name. The first is the file, or
// --view-only followed by the file. Any other argument starting with "--" opens
// nothing: an option this Studio does not know may be one that asks for less
// than editing, and guessing would open the design editable.
inline LaunchArgs parse_launch_args(const std::vector<std::string>& args)
{
    LaunchArgs launch;
    if (args.empty()) return launch;
    if (args.front() == "--view-only") {
        if (args.size() < 2) {
            launch.problem = "--view-only names no file to open";
            return launch;
        }
        launch.view_only = true;
        launch.file = args[1];
        return launch;
    }
    if (args.front().rfind("--", 0) == 0) {
        launch.problem = "unknown option " + args.front() + "; no file opened";
        return launch;
    }
    launch.file = args.front();
    // Asked for after the path, it is still honoured: it asks for less.
    launch.view_only =
        std::find(args.begin() + 1, args.end(), "--view-only") != args.end();
    return launch;
}

} // namespace chiplet

#endif // CHIPLET_UI_LAUNCHARGS_H
