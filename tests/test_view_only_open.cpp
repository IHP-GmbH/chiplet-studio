// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * A design opened with --view-only (a run hands Studio a design it derived
 * from a source file this way) is read-only: Save and Save As are off, it
 * does not auto-save, every save of it is refused, and it stays view only
 * through a recovery checkpoint. The same file opened without the argument
 * is editable as before.
 */

#include <gtest/gtest.h>

#include "core/Assembly.h"
#include "core/DocumentPersistence.h"
#include "core/EditGuard.h"
#include "formats/ChipletFormat.h"
#include "ui/LaunchArgs.h"
#include "ui/ReadOnlyWiring.h"
#include "ui/UnfinishedDesignBanner.h"

#include <QAction>
#include <QTimer>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

using namespace chiplet;
namespace fs = std::filesystem;

namespace {

std::string readFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

std::size_t filesIn(const fs::path& dir)
{
    return static_cast<std::size_t>(
        std::distance(fs::directory_iterator(dir), fs::directory_iterator()));
}

// A fresh directory per test holding a copy of a finished design.
class OpenViewOnly : public ::testing::Test {
protected:
    void SetUp() override
    {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() / ("chiplet-view-only-" + std::string(info->name()));
        fs::remove_all(dir);
        fs::create_directories(dir);
        design = dir / "design.chiplet";
        fs::copy_file(fs::path(FIXTURES_DIR) / "minimal.chiplet", design);
    }
    void TearDown() override { fs::remove_all(dir); }

    fs::path dir;
    fs::path design;
};

} // namespace

// The document, and what MainWindow turns off for it.
TEST_F(OpenViewOnly, OpensViewOnlyWithSaveSaveAsAndAutosaveOff)
{
    ChipletFormat format;
    auto assembly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    ASSERT_NE(assembly, nullptr);
    EXPECT_EQ(assembly->name(), "Test Assembly");  // the file was read
    EXPECT_TRUE(assembly->document_persistence().view_only());
    EXPECT_TRUE(assembly->document_persistence().read_only());

    QAction save(nullptr), saveAs(nullptr);
    QTimer autosave;
    autosave.start(60000);
    UnfinishedDesignBanner banner;
    applyDocumentReadOnly(&assembly->document_persistence(), &banner, &save, &saveAs, &autosave);
    EXPECT_FALSE(save.isEnabled());
    EXPECT_FALSE(saveAs.isEnabled());
    EXPECT_FALSE(autosave.isActive());
    // A banner says so. Its words are not checked here.
    EXPECT_FALSE(banner.isHidden());
    EXPECT_FALSE(banner.text().isEmpty());
}

TEST_F(OpenViewOnly, EverySaveIsRefusedAndNoFileIsWritten)
{
    const std::string before = readFile(design);
    ChipletFormat format;
    auto assembly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    const fs::path elsewhere = dir / "saved_as.chiplet";

    const auto expectRefused = [&](auto&& save, const char* what) {
        try {
            save();
            ADD_FAILURE() << what << " was not refused";
        } catch (const ChipletFormatException& e) {
            EXPECT_NE(std::string(e.what()).find("view only"), std::string::npos)
                << what << ": " << e.what();
        }
    };
    expectRefused([&] { format.save(*assembly, design.string()); }, "Save");
    expectRefused([&] { format.save(*assembly, elsewhere.string()); }, "Save As");
    expectRefused([&] { format.save(*assembly, (dir / "design.autosave.x.chiplet").string(),
                                    SavePurpose::Autosave); }, "Autosave");
    // A caller holding a const document reaches the save through this overload.
    // The Python save_assembly passes a non-const one, as the Save case above.
    const Assembly& constAssembly = *assembly;
    expectRefused([&] { (void)format.save(constAssembly, elsewhere.string()); }, "const save");

    EXPECT_EQ(readFile(design), before);
    EXPECT_EQ(filesIn(dir), 1u) << "a save or a sidecar wrote a file";
    EXPECT_TRUE(assembly->document_persistence().view_only());
}

TEST_F(OpenViewOnly, ARecoveryCheckpointOfItRecoversViewOnly)
{
    ChipletFormat format;
    auto assembly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    auto recovered = format.decode_recovery(format.encode_recovery(*assembly));
    ASSERT_NE(recovered, nullptr);
    EXPECT_TRUE(recovered->document_persistence().view_only());
    EXPECT_TRUE(recovered->document_persistence().read_only());
}

// A Studio that does not know the argument reads it as a file that
// does not exist and opens nothing, which is why it comes first.
TEST(LaunchArgsViewOnly, TheArgumentBeforeThePathOpensItViewOnly)
{
    const auto launch = parse_launch_args({"--view-only", "run/design.chiplet"});
    ASSERT_TRUE(launch.file.has_value());
    EXPECT_EQ(*launch.file, "run/design.chiplet");
    EXPECT_TRUE(launch.view_only);
    EXPECT_TRUE(launch.problem.empty()) << launch.problem;
}

TEST(LaunchArgsViewOnly, TheArgumentAfterThePathStillOpensItViewOnly)
{
    const auto launch = parse_launch_args({"run/design.chiplet", "--view-only"});
    ASSERT_TRUE(launch.file.has_value());
    EXPECT_TRUE(launch.view_only);
}

TEST(LaunchArgsViewOnly, AnUnknownArgumentFirstOpensNoFile)
{
    const auto launch = parse_launch_args({"--edit-anyway", "run/design.chiplet"});
    EXPECT_FALSE(launch.file.has_value());
    EXPECT_FALSE(launch.view_only);
    EXPECT_NE(launch.problem.find("--edit-anyway"), std::string::npos) << launch.problem;
}

// With no file to open, the Studio still starts view only: a design opened
// later in it, or a recovery picked in it, is view only.
TEST(LaunchArgsViewOnly, TheArgumentWithNoPathOpensNoFile)
{
    const auto launch = parse_launch_args({"--view-only"});
    EXPECT_FALSE(launch.file.has_value());
    EXPECT_FALSE(launch.problem.empty());
    EXPECT_TRUE(launch.view_only);
}

// An unknown option first opens no file, and --view-only after it is still
// honoured: it asks for less.
TEST(LaunchArgsViewOnly, AnUnknownArgumentFirstStillHonoursTheArgument)
{
    const auto launch = parse_launch_args({"--edit-anyway", "--view-only", "run/design.chiplet"});
    EXPECT_FALSE(launch.file.has_value());
    EXPECT_NE(launch.problem.find("--edit-anyway"), std::string::npos) << launch.problem;
    EXPECT_TRUE(launch.view_only);
}

// Opening the same file again, or
// reloading it, does not make it editable.
TEST(ViewOnlySession, EveryOpenOfAViewOnlySessionIsViewOnly)
{
    EXPECT_EQ(openAsFor(OpenAs::Editable, true), OpenAs::ViewOnly);
    EXPECT_EQ(openAsFor(OpenAs::Editable, false), OpenAs::Editable);
    EXPECT_EQ(openAsFor(OpenAs::ViewOnly, false), OpenAs::ViewOnly);
}

TEST(ViewOnlySession, AReloadOfAViewOnlyDesignIsViewOnly)
{
    const auto design = fs::path(FIXTURES_DIR) / "minimal.chiplet";
    ChipletFormat format;
    auto viewOnly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    auto editable = format.load(design.string(), UnfinishedDesign::OpenReadOnly);
    EXPECT_EQ(openAsFor(OpenAs::Editable, false, &viewOnly->document_persistence()),
              OpenAs::ViewOnly);
    EXPECT_EQ(openAsFor(OpenAs::Editable, false, &editable->document_persistence()),
              OpenAs::Editable);
}

// The control: passes before the change and after it.
TEST_F(OpenViewOnly, WithoutTheArgumentTheSameFileIsEditableAndSaves)
{
    ChipletFormat format;
    auto assembly = format.load(design.string(), UnfinishedDesign::OpenReadOnly);
    EXPECT_FALSE(assembly->document_persistence().view_only());
    EXPECT_FALSE(assembly->document_persistence().read_only());

    QAction save(nullptr), saveAs(nullptr);
    QTimer autosave;
    autosave.start(60000);
    UnfinishedDesignBanner banner;
    applyDocumentReadOnly(&assembly->document_persistence(), &banner, &save, &saveAs, &autosave);
    EXPECT_TRUE(save.isEnabled());
    EXPECT_TRUE(saveAs.isEnabled());
    EXPECT_TRUE(autosave.isActive());
    EXPECT_TRUE(banner.isHidden());

    const fs::path elsewhere = dir / "saved_as.chiplet";
    format.save(*assembly, elsewhere.string());
    EXPECT_TRUE(fs::exists(elsewhere));

    const auto launch = parse_launch_args({"run/design.chiplet"});
    ASSERT_TRUE(launch.file.has_value());
    EXPECT_EQ(*launch.file, "run/design.chiplet");
    EXPECT_FALSE(launch.view_only);
}

// An unfinished design opened view only is both, and the banner
// names what finishes it.
TEST_F(OpenViewOnly, AnUnfinishedDesignOpenedViewOnlyIsBothAndTheBannerNamesTheFinalizer)
{
    const auto unfinished = fs::path(FIXTURES_DIR) / "intermediate_kicad.chiplet";
    ChipletFormat format;
    auto assembly = format.load(unfinished.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    const auto& document = assembly->document_persistence();
    EXPECT_TRUE(document.view_only());
    EXPECT_TRUE(document.read_only());
    EXPECT_FALSE(document.finalizer().empty());

    UnfinishedDesignBanner banner;
    banner.showFor(document);
    EXPECT_FALSE(banner.isHidden());
    EXPECT_TRUE(banner.text().contains(QString::fromStdString(document.finalizer())))
        << banner.text().toStdString();

    auto recovered = format.decode_recovery(format.encode_recovery(*assembly));
    EXPECT_TRUE(recovered->document_persistence().view_only());
    EXPECT_EQ(recovered->document_persistence().finalizer(), document.finalizer());
}

// A checkpoint of an editable design, adopted by a Studio started with
// --view-only (the step every recovery goes through, at start or from
// File > Recovery), is view only, as every open in that Studio is.
TEST_F(OpenViewOnly, ARecoveryPickedInAViewOnlySessionIsViewOnly)
{
    ChipletFormat format;
    auto editable = format.load(design.string(), UnfinishedDesign::OpenReadOnly);
    const std::string before = readFile(design);
    const std::string checkpoint = format.encode_recovery(*editable);

    auto recovered = format.decode_recovery(checkpoint);
    ASSERT_NE(recovered, nullptr);
    ASSERT_FALSE(recovered->document_persistence().read_only());
    adoptInSession(*recovered, true);
    EXPECT_TRUE(recovered->document_persistence().view_only());
    EXPECT_TRUE(recovered->document_persistence().read_only());

    QAction save(nullptr), saveAs(nullptr);
    QTimer autosave;
    autosave.start(60000);
    UnfinishedDesignBanner banner;
    applyDocumentReadOnly(&recovered->document_persistence(), &banner, &save, &saveAs, &autosave);
    EXPECT_FALSE(save.isEnabled());
    EXPECT_FALSE(saveAs.isEnabled());
    EXPECT_FALSE(autosave.isActive());

    EXPECT_ANY_THROW(format.save(*recovered, design.string()));
    EXPECT_EQ(readFile(design), before);
    EXPECT_EQ(filesIn(dir), 1u) << "a save or a sidecar wrote a file";

    auto again = format.decode_recovery(checkpoint);
    adoptInSession(*again, false);
    EXPECT_FALSE(again->document_persistence().read_only());
}

// Editing is off for a read-only design, for either reason, and on for an
// editable one.
TEST_F(OpenViewOnly, AReadOnlyDesignRefusesEveryEdit)
{
    ChipletFormat format;
    auto viewOnly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    EXPECT_THROW(require_editable(*viewOnly), std::runtime_error);

    const auto unfinishedPath = fs::path(FIXTURES_DIR) / "intermediate_kicad.chiplet";
    auto unfinished = format.load(unfinishedPath.string(), UnfinishedDesign::OpenReadOnly);
    ASSERT_TRUE(unfinished->document_persistence().read_only());
    EXPECT_THROW(require_editable(*unfinished), std::runtime_error);

    auto editable = format.load(design.string(), UnfinishedDesign::OpenReadOnly);
    EXPECT_NO_THROW(require_editable(*editable));
}

// The refusal says why the design cannot be edited: opened view only, or
// not finished, with what finishes it.
TEST_F(OpenViewOnly, AnEditRefusalSaysWhyTheDesignCannotBeEdited)
{
    const auto refusal = [](const Assembly& assembly) {
        try {
            require_editable(assembly);
        } catch (const std::runtime_error& e) {
            return std::string(e.what());
        }
        return std::string();
    };

    ChipletFormat format;
    auto viewOnly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    EXPECT_EQ(refusal(*viewOnly),
              "Test Assembly: this design was opened view only, so it cannot be edited.");

    const auto unfinishedPath = fs::path(FIXTURES_DIR) / "intermediate_kicad.chiplet";
    auto unfinished = format.load(unfinishedPath.string(), UnfinishedDesign::OpenReadOnly);
    const std::string finalizer = unfinished->document_persistence().finalizer();
    ASSERT_FALSE(finalizer.empty());
    const std::string prefix = unfinished->name().empty() ? std::string()
                                                         : unfinished->name() + ": ";
    EXPECT_EQ(refusal(*unfinished),
              prefix + "this design is not finished and was opened read-only, so it cannot "
                       "be edited. To get the final design, run " + finalizer
                       + " and open its result.");
}
