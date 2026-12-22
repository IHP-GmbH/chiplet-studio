// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * FlowPanel.cpp - Implementation
 */

#include "FlowPanel.h"
#include "core/flow/FlowStep.h"

#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace chiplet {

FlowPanel::FlowPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    // Stacked widget: index 0 = empty, index 1 = the steps
    m_stack = new QStackedWidget(this);

    auto* emptyLabel = new QLabel("No flow defined in this assembly", m_stack);
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setStyleSheet("color: #888; font-style: italic;");
    m_stack->addWidget(emptyLabel);

    m_list = new QListWidget(m_stack);
    m_list->setAlternatingRowColors(true);
    m_stack->addWidget(m_list);

    layout->addWidget(m_stack);
}

void FlowPanel::set_steps(const std::vector<FlowStep>& steps)
{
    m_list->clear();
    int number = 0;
    for (const auto& step : steps) {
        // Joined, not QString::arg: a step's name is the file's text and may
        // hold a '%1' of its own.
        m_list->addItem(QString::number(++number) + ". " +
                        QString::fromStdString(step.name));
    }
    m_stack->setCurrentIndex(steps.empty() ? 0 : 1);
}

} // namespace chiplet
