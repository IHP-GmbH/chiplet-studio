/**
 * test_flow_panel.cpp - The flow panel lists the steps a file names
 */

#include <gtest/gtest.h>
#include <QApplication>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <fstream>
#include <memory>
#include <QListWidget>
#include <QStackedWidget>

#include "ui/FlowPanel.h"
#include "core/Assembly.h"
#include "formats/ChipletFormat.h"
#include "core/flow/FlowStep.h"

using namespace chiplet;

class FlowPanelTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (!QApplication::instance()) {
            static int argc = 1;
            static char* argv[] = {const_cast<char*>("test")};
            static QApplication app(argc, argv);
        }
    }

    static FlowStep make_step(const std::string& id, const std::string& name) {
        FlowStep s;
        s.id = id;
        s.name = name;
        s.tool_path = "/bin/echo";
        return s;
    }
};

TEST_F(FlowPanelTest, EmptyStateByDefault) {
    FlowPanel panel;
    EXPECT_EQ(panel.stack()->currentIndex(), 0);
    EXPECT_EQ(panel.list()->count(), 0);
}

TEST_F(FlowPanelTest, StepsAreListedInTheFilesOrder) {
    FlowPanel panel;
    panel.set_steps({make_step("extract", "Extract Symbols"), make_step("drc", "Run DRC")});

    EXPECT_EQ(panel.stack()->currentIndex(), 1);
    ASSERT_EQ(panel.list()->count(), 2);
    EXPECT_EQ(panel.list()->item(0)->text(), "1. Extract Symbols");
    EXPECT_EQ(panel.list()->item(1)->text(), "2. Run DRC");
}

TEST_F(FlowPanelTest, AnotherFilesStepsReplaceTheFirstOnes) {
    FlowPanel panel;
    panel.set_steps({make_step("a", "A"), make_step("b", "B")});
    panel.set_steps({make_step("c", "C")});
    ASSERT_EQ(panel.list()->count(), 1);
    EXPECT_EQ(panel.list()->item(0)->text(), "1. C");

    panel.set_steps({});
    EXPECT_EQ(panel.list()->count(), 0);
    EXPECT_EQ(panel.stack()->currentIndex(), 0);
}

TEST_F(FlowPanelTest, AStepsNameIsShownAsWritten) {
    FlowPanel panel;
    panel.set_steps({make_step("a", "check %1 of %2")});
    ASSERT_EQ(panel.list()->count(), 1);
    EXPECT_EQ(panel.list()->item(0)->text(), "1. check %1 of %2");
}

// A button here would start a program an opened file chose.
TEST_F(FlowPanelTest, TheStepsAreListedWithNoButtonToRunThem) {
    FlowPanel panel;
    panel.set_steps({make_step("extract", "Extract Symbols"), make_step("drc", "Run DRC")});

    EXPECT_EQ(panel.list()->count(), 2);
    EXPECT_EQ(panel.findChildren<QAbstractButton*>().size(), 0);
}

// The file below names a program that writes a file. Neither opening it nor
// working every control of the panel may make that file appear.
TEST_F(FlowPanelTest, NoControlStartsTheProgramAFileNames) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString planted = dir.filePath("planted");
    const QString chiplet = dir.filePath("planted.chiplet");
    {
        std::ofstream out(chiplet.toStdString());
        out << "format_version: \"1.0\"\n"
               "assembly: {name: planted, units: um}\n"
               "technologies: {}\n"
               "components: []\n"
               "flow:\n"
               "  working_directory: " << dir.path().toStdString() << "\n"
               "  steps:\n"
               "    - id: plant\n"
               "      name: Plant\n"
               "      tool: /bin/touch\n"
               "      args: [\"" << planted.toStdString() << "\"]\n";
    }
    ChipletFormat format;
    const std::unique_ptr<Assembly> assembly = format.load(chiplet.toStdString());
    ASSERT_NE(assembly, nullptr);
    ASSERT_EQ(assembly->flow_definition().steps.size(), 1u);
    EXPECT_FALSE(QFileInfo::exists(planted)) << "opening the file started its program";

    FlowPanel panel;
    panel.set_steps(assembly->flow_definition().steps);
    panel.resize(400, 300);
    panel.show();
    QCoreApplication::processEvents();

    ASSERT_EQ(panel.list()->count(), 1);
    for (QAbstractButton* button : panel.findChildren<QAbstractButton*>()) button->click();
    for (QAction* action : panel.findChildren<QAction*>()) action->trigger();
    for (QAbstractItemView* view : panel.findChildren<QAbstractItemView*>()) {
        if (!view->model()) continue;
        for (int row = 0; row < view->model()->rowCount(); ++row) {
            const QModelIndex index = view->model()->index(row, 0);
            const QPointF at = view->visualRect(index).center();
            const QPointF global = view->viewport()->mapToGlobal(at);
            for (QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease,
                                      QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease}) {
                QMouseEvent event(type, at, global, Qt::LeftButton,
                                  type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                                  Qt::NoModifier);
                QCoreApplication::sendEvent(view->viewport(), &event);
            }
            view->setCurrentIndex(index);
            for (int key : {Qt::Key_Return, Qt::Key_Space}) {
                QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
                QCoreApplication::sendEvent(view, &event);
            }
        }
    }
    // A started program needs a moment to write its file.
    QElapsedTimer waited;
    waited.start();
    while (waited.elapsed() < 2000 && !QFileInfo::exists(planted)) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    }
    EXPECT_FALSE(QFileInfo::exists(planted)) << "the panel started the file's program";
}
