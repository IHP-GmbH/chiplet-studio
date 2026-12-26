// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * OneLine.h - Text from a file, as a message or a panel shows it
 *
 * For display only: what is stored and saved is never changed.
 */
#ifndef CHIPLET_CORE_ONELINE_H
#define CHIPLET_CORE_ONELINE_H

#include <cstddef>
#include <string>

namespace chiplet {

// UTF-8 `text` on one line: an ASCII control character and each Unicode line
// break (U+0085, U+2028, U+2029) reads as a space.
inline std::string one_line(const std::string& text)
{
    std::string line;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0x20 || c == 0x7f) {
            line += ' ';
        } else if (text.compare(i, 2, "\xc2\x85") == 0) {
            line += ' ';
            i += 1;
        } else if (text.compare(i, 3, "\xe2\x80\xa8") == 0
                   || text.compare(i, 3, "\xe2\x80\xa9") == 0) {
            line += ' ';
            i += 2;
        } else {
            line += text[i];
        }
    }
    return line;
}

// UTF-8 `text`, cut at 200 bytes, never inside a character, and ending "...".
inline std::string cut_short(const std::string& text)
{
    constexpr std::size_t kMax = 200;
    if (text.size() <= kMax) return text;
    std::size_t cut = kMax;
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) --cut;
    return text.substr(0, cut) + "...";
}

// A component type as the file wrote it, on one line. An empty one reads as "".
inline std::string type_on_one_line(const std::string& type)
{
    return type.empty() ? "\"\"" : one_line(type);
}

} // namespace chiplet

#endif // CHIPLET_CORE_ONELINE_H
