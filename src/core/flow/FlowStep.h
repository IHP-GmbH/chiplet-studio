// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * FlowStep.h - Data types for flow pipeline steps
 *
 * A FlowStep represents a single tool invocation in a flow pipeline.
 * Studio reads, lists and writes steps; it runs none of them.
 */

#ifndef CHIPLET_CORE_FLOW_FLOWSTEP_H
#define CHIPLET_CORE_FLOW_FLOWSTEP_H

#include <optional>
#include <string>
#include <vector>

namespace chiplet {

/**
 * FlowStep describes a single tool invocation in a flow pipeline.
 *
 * YAML keys: id, name, tool, script, args, input_files, output_files, depends_on
 */
struct FlowStep {
    std::string id;                         // Unique step identifier
    std::string name;                       // Human-readable display name
    std::string tool_path;                  // Script or binary path
    std::string interpreter;                // e.g. "python3" (empty for native binaries)

    // The `tool:` and `script:` keys exactly as the document declared them,
    // present only when the author wrote that key. tool_path and interpreter
    // above are the DERIVED view; these two are what a save writes,
    // the same rule IOPad follows for io_class and layer: optionals with no
    // default, emit only what was declared.
    //
    // They exist because `tool:` and `script:` are not two spellings of one
    // field, and collapsing them into interpreter + tool_path has no inverse
    // for one of the three shapes an author can write:
    //   tool: X, script: Y  ->  interpreter=X, tool_path=Y     round-trips
    //   tool: X             ->  interpreter="", tool_path=X    round-trips
    //   script: Y           ->  both empty, and the key is gone
    // The third shape used to be dropped at parse (script: was read only
    // inside `if (node["tool"])`) and the writer then emitted neither key, so
    // the step came back as a bare id.
    std::optional<std::string> declared_tool;
    std::optional<std::string> declared_script;

    std::vector<std::string> args;          // Command-line arguments
    std::vector<std::string> input_files;   // Expected input files
    std::vector<std::string> output_files;  // Expected output files
    std::vector<std::string> depends_on;    // IDs of prerequisite steps
};

} // namespace chiplet

#endif // CHIPLET_CORE_FLOW_FLOWSTEP_H
