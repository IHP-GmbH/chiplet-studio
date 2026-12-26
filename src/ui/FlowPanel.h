// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * FlowPanel.h - The steps an assembly's flow: block names
 *
 * A list to read. Studio starts no program a .chiplet names.
 */

#ifndef CHIPLET_UI_FLOWPANEL_H
#define CHIPLET_UI_FLOWPANEL_H

#include <QWidget>
#include <vector>

class QListWidget;
class QStackedWidget;

namespace chiplet {

struct FlowStep;

class FlowPanel : public QWidget {
    Q_OBJECT

public:
    explicit FlowPanel(QWidget* parent = nullptr);

    // Lists the steps in the order the file gives them. With none, the panel
    // says that the assembly defines no flow.
    void set_steps(const std::vector<FlowStep>& steps);

    // Test accessors
    QListWidget* list() const { return m_list; }
    QStackedWidget* stack() const { return m_stack; }

private:
    QStackedWidget* m_stack = nullptr;
    QListWidget* m_list = nullptr;
};

} // namespace chiplet

#endif // CHIPLET_UI_FLOWPANEL_H
