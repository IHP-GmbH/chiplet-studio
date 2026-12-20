// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 IHP GmbH
#pragma once

#include <optional>
#include <memory>
#include <string>
#include <vector>
#include <utility>

namespace chiplet {
enum class SavePurpose { Primary, Autosave };

// Exact bytes, not timestamps: chmod alone is not an external content edit.
class SaveReceipt {
public:
    SaveReceipt(const SaveReceipt&) = default;
    SaveReceipt& operator=(const SaveReceipt&) = default;
    const std::string& canonical_path() const { return m_path; }
    const std::string& bytes() const { return m_bytes; }
private:
    friend class ChipletFormat;
    SaveReceipt(std::shared_ptr<const int> identity, std::string path, std::string bytes)
        : m_identity(std::move(identity)), m_path(std::move(path)), m_bytes(std::move(bytes)) {}
    std::shared_ptr<const int> m_identity;
    std::string m_path;
    std::string m_bytes;
};
// What a refused save does with the text it was about to write.
//
// Preserve is the default and is the behaviour every existing caller wants: a
// refusal writes the rejected text to <path>.rejected so that work which lives
// only in RAM is not lost with the refusal. The name is chosen so no *.chiplet
// glob in this ecosystem picks it up.
//
// Suppress exists for one shape: a save whose entire content was just derived
// from a file the user still has. An import of a GDS is the case. Nothing is
// rescued by writing a sidecar there, because nothing would be lost; what it
// does instead is leave debris at a destination the user chose, from a document
// they never authored, named after a file that does not exist. A typed choice
// rather than an empty rescue path, because the empty path already means "there
// is nowhere to put it" and those are different statements: one is an absent
// destination, the other is a deliberate policy, and reading the second out of
// the first is how a caller ends up suppressing by accident.
enum class RejectedOutput { Preserve, Suppress };

struct SaveRequest {
    std::optional<SaveReceipt> expected;
    RejectedOutput rejected_output = RejectedOutput::Preserve;
};
struct PreservedRoot {
    std::string key;
    std::string raw;
};
struct DocumentPersistence {
    std::string source_path;
    std::string source_bytes;
    bool capture_safe = true; // A fresh in-memory model has no source to lose.
    std::string capture_reason;
    std::string preamble;
    std::vector<PreservedRoot> roots; // Unsupported roots and source flow, in order.
    std::optional<SaveReceipt> primary;
    std::optional<SaveReceipt> autosave;
    // A read-only design is unfinished, has components of a type this Studio
    // does not handle, or is view only. Every save of it is refused, and so is
    // every edit through the Python bindings' handles. An unfinished design is
    // one the file says the flow wrote before its last step
    // (_metadata.finalize_required). Set only by ChipletFormat.
    bool read_only() const
    {
        return m_finalizer.has_value() || !m_unmodelled_types.empty() || m_view_only;
    }
    // The command that finishes it: the file's _metadata.finalizer, or the
    // format's default. Empty for a finished design.
    std::string finalizer() const { return m_finalizer.value_or(std::string()); }
    // It is view only: loaded with OpenAs::ViewOnly, or made so by
    // ChipletFormat::make_view_only (Studio's --view-only argument). Nothing
    // clears it. Set only by ChipletFormat.
    bool view_only() const { return m_view_only; }
    // The component types the file names that this Studio does not handle,
    // sorted and each once. Nothing clears them. Set only by ChipletFormat.
    const std::vector<std::string>& unmodelled_types() const { return m_unmodelled_types; }
    // The same, joined with ", " for a message, on one line: a control
    // character reads as a space, and an empty type as "". Past 200 bytes it
    // is cut there, never inside a character, and ends "...".
    std::string unmodelled_types_listed() const
    {
        constexpr std::size_t kMax = 200;
        std::string listed;
        for (const auto& type : m_unmodelled_types) {
            if (!listed.empty()) listed += ", ";
            if (type.empty()) listed += "\"\"";
            for (const char c : type)
                listed += (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) ? ' ' : c;
        }
        if (listed.size() <= kMax) return listed;
        std::size_t cut = kMax;
        while (cut > 0 && (static_cast<unsigned char>(listed[cut]) & 0xC0) == 0x80) --cut;
        return listed.substr(0, cut) + "...";
    }
private:
    friend class ChipletFormat;
    std::optional<std::string> m_finalizer;
    bool m_view_only = false;
    std::vector<std::string> m_unmodelled_types;
    // Process-local document capability, not serialized or a cryptographic key.
    std::shared_ptr<const int> m_identity = std::make_shared<const int>(0);
};
} // namespace chiplet
