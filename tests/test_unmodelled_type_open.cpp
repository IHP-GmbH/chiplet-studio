// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * A design whose components include a type this Studio does not handle (a
 * device on the carrier, for one) opens read-only, however it is opened:
 * Save and Save As are off, it does not auto-save, every save and every edit
 * of it is refused, and it stays read-only through a recovery checkpoint. The
 * type is kept as the file wrote it, so nothing ever writes it as a die. A
 * design of the types Studio handles is editable as before.
 */

#include <gtest/gtest.h>

#include "core/Assembly.h"
#include "core/DocumentPersistence.h"
#include "core/EditGuard.h"
#include "core/Netlist.h"
#include "formats/ChipletFormat.h"
#include "ui/HierarchyPanel.h"
#include "ui/NetGraphPanel.h"
#include "ui/PropertiesPanel.h"
#include "ui/ReadOnlyWiring.h"
#include "ui/UnfinishedDesignBanner.h"

#include <QAction>
#include <QByteArray>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QTimer>
#include <QTreeWidget>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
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

void writeFile(const fs::path& path, const std::string& text)
{
    std::ofstream out(path, std::ios::binary);
    out << text;
}

std::size_t filesIn(const fs::path& dir)
{
    return static_cast<std::size_t>(
        std::distance(fs::directory_iterator(dir), fs::directory_iterator()));
}

// The YAML block of one component in a written design, from its id line to
// the next one.
std::string componentBlock(const std::string& text, const std::string& id)
{
    const auto start = text.find("id: \"" + id + "\"");
    if (start == std::string::npos) return {};
    const auto end = text.find("- id:", start);
    return text.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

template <typename F>
std::string refusalOf(F&& action)
{
    try {
        action();
    } catch (const std::exception& e) {
        return e.what();
    }
    return {};
}

// The type each component's row of the hierarchy shows.
std::map<std::string, std::string> hierarchyTypes(Assembly& assembly)
{
    HierarchyPanel panel;
    panel.setAssembly(&assembly);
    std::map<std::string, std::string> shown;
    const auto* tree = panel.findChild<QTreeWidget*>();
    if (!tree || tree->topLevelItemCount() == 0) return shown;
    const auto* root = tree->topLevelItem(0);
    for (int row = 0; row < root->childCount(); ++row)
        shown[root->child(row)->text(0).toStdString()] = root->child(row)->text(1).toStdString();
    return shown;
}

const std::vector<std::string> kUnhandled = {"carrier_macro", "quantum_widget"};

// A fresh directory per test holding a copy of the design.
class OpenUnmodelledType : public ::testing::Test {
protected:
    void SetUp() override
    {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() / ("chiplet-unmodelled-" + std::string(info->name()));
        fs::remove_all(dir);
        fs::create_directories(dir);
        design = dir / "design.chiplet";
        fs::copy_file(fs::path(FIXTURES_DIR) / "unmodelled_component_type.chiplet", design);
    }
    void TearDown() override { fs::remove_all(dir); }

    fs::path dir;
    fs::path design;
};

} // namespace

// Opened plainly, without --view-only, and what MainWindow turns off for it.
TEST_F(OpenUnmodelledType, OpensReadOnlyWithSaveSaveAsAndAutosaveOff)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    ASSERT_NE(assembly, nullptr);
    EXPECT_EQ(assembly->components().size(), 4u);  // the file was read
    const auto& document = assembly->document_persistence();
    EXPECT_EQ(document.unmodelled_types(), kUnhandled);
    EXPECT_TRUE(document.read_only());
    EXPECT_FALSE(document.view_only());
    EXPECT_TRUE(document.finalizer().empty());

    QAction save(nullptr), saveAs(nullptr);
    QTimer autosave;
    autosave.start(60000);
    UnfinishedDesignBanner banner;
    applyDocumentReadOnly(&document, &banner, &save, &saveAs, &autosave);
    EXPECT_FALSE(save.isEnabled());
    EXPECT_FALSE(saveAs.isEnabled());
    EXPECT_FALSE(autosave.isActive());
    EXPECT_FALSE(banner.isHidden());
}

TEST_F(OpenUnmodelledType, EverySaveIsRefusedAndNoFileIsWritten)
{
    const std::string before = readFile(design);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const fs::path elsewhere = dir / "saved_as.chiplet";

    const auto expectRefused = [&](auto&& save, const char* what) {
        try {
            save();
            ADD_FAILURE() << what << " was not refused";
        } catch (const ChipletFormatException&) {
        }
    };
    expectRefused([&] { format.save(*assembly, design.string()); }, "Save");
    expectRefused([&] { format.save(*assembly, elsewhere.string()); }, "Save As");
    expectRefused([&] { format.save(*assembly, (dir / "design.autosave.x.chiplet").string(),
                                    SavePurpose::Autosave); }, "Autosave");
    const Assembly& constAssembly = *assembly;
    expectRefused([&] { (void)format.save(constAssembly, elsewhere.string()); }, "const save");

    EXPECT_EQ(readFile(design), before);
    EXPECT_EQ(filesIn(dir), 1u) << "a save or a sidecar wrote a file";
}

// A recovery checkpoint holds the design as Studio's writer writes it, so
// that writer must keep the type.
TEST_F(OpenUnmodelledType, ItsTypesAreNeverWrittenAsDie)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const std::string checkpoint = format.encode_recovery(*assembly);
    const auto object = QJsonDocument::fromJson(
        QByteArray(checkpoint.data(), static_cast<int>(checkpoint.size()))).object();
    const QByteArray current = QByteArray::fromBase64(object.value("current").toString().toLatin1());
    const std::string written(current.constData(), static_cast<std::size_t>(current.size()));
    ASSERT_FALSE(written.empty());
    for (const auto& [id, type] : std::vector<std::pair<std::string, std::string>>{
             {"C1", "carrier_macro"}, {"Q1", "quantum_widget"}}) {
        const auto block = componentBlock(written, id);
        ASSERT_FALSE(block.empty()) << id << " not in\n" << written;
        EXPECT_NE(block.find("type: \"" + type + "\""), std::string::npos) << block;
        EXPECT_EQ(block.find("type: \"die\""), std::string::npos) << block;
    }
}

TEST_F(OpenUnmodelledType, ARecoveryCheckpointOfItRecoversReadOnly)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    auto recovered = format.decode_recovery(format.encode_recovery(*assembly));
    ASSERT_NE(recovered, nullptr);
    adoptInSession(*recovered, false);
    EXPECT_EQ(recovered->document_persistence().unmodelled_types(), kUnhandled);
    EXPECT_TRUE(recovered->document_persistence().read_only());
    EXPECT_FALSE(recovered->document_persistence().view_only());
}

TEST_F(OpenUnmodelledType, ItRefusesEveryEdit)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    EXPECT_THROW(require_editable(*assembly), std::runtime_error);
}

// It is shown, not refused: even a caller that refuses an unfinished design,
// as the Python load_assembly does, opens it read-only.
TEST_F(OpenUnmodelledType, ItOpensWhereAnUnfinishedDesignIsRefused)
{
    ChipletFormat format;
    std::unique_ptr<Assembly> assembly;
    ASSERT_NO_THROW(assembly = format.load(design.string(), UnfinishedDesign::Refuse));
    EXPECT_TRUE(assembly->document_persistence().read_only());
}

// The control: a design of the types Studio handles is editable and saves.
TEST_F(OpenUnmodelledType, ADesignOfHandledTypesIsEditableAndSaves)
{
    const fs::path handled = dir / "handled.chiplet";
    fs::copy_file(fs::path(FIXTURES_DIR) / "flip_chip_render_mode.chiplet", handled);
    ChipletFormat format;
    auto assembly = format.load(handled.string());
    EXPECT_TRUE(assembly->document_persistence().unmodelled_types().empty());
    EXPECT_FALSE(assembly->document_persistence().read_only());
    EXPECT_NO_THROW(require_editable(*assembly));
    EXPECT_NO_THROW((void)format.save(*assembly, handled.string()));
    EXPECT_NE(componentBlock(readFile(handled), "interposer").find("type: \"interposer\""),
              std::string::npos);
}

// The guard is the format's open-set rule, not a list of names: no source
// file names the carrier's type.
TEST(UnmodelledTypeGuard, TheCodeNamesNoType)
{
    const fs::path src = fs::path(CONFIGS_DIR).parent_path() / "src";
    ASSERT_TRUE(fs::is_directory(src)) << src;
    std::vector<std::string> naming;
    for (const auto& entry : fs::recursive_directory_iterator(src)) {
        if (!entry.is_regular_file()) continue;
        const auto ext = entry.path().extension();
        if (ext != ".cpp" && ext != ".h") continue;
        if (readFile(entry.path()).find("carrier_macro") != std::string::npos)
            naming.push_back(entry.path().string());
    }
    std::string listed;
    for (const auto& path : naming) listed += path + "\n";
    EXPECT_TRUE(naming.empty()) << listed;
}

// The words a person reads, with the types listed in order.
TEST_F(OpenUnmodelledType, TheRefusalsAndTheBannerSayWhy)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const std::string types = "carrier_macro, quantum_widget";

    EXPECT_EQ(refusalOf([&] { format.save(*assembly, design.string()); }),
              design.string() + ": this design has components of a type this version of "
              "Studio does not handle (" + types + "), so it is not saved.");
    EXPECT_EQ(refusalOf([&] { require_editable(*assembly); }),
              "Unmodelled Component Types: this design has components of a type this "
              "version of Studio does not handle (" + types + "), so it cannot be edited.");

    UnfinishedDesignBanner banner;
    banner.showFor(assembly->document_persistence());
    EXPECT_EQ(banner.text().toStdString(),
              "This design has components of a type this version of Studio does not handle ("
              + types + "); they are drawn as dies. It is opened read-only; editing and "
              "saving are off, so a save cannot change them.");
}

// A long list is cut at 200 characters, as the banner cuts the finalizer.
TEST_F(OpenUnmodelledType, ALongListOfTypesIsCutAt200Characters)
{
    const std::string longType(250, 't');
    std::string text = readFile(design);
    const std::string from = "type: carrier_macro";
    text.replace(text.find(from), from.size(), "type: " + longType);
    writeFile(design, text);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const std::string listed = ("quantum_widget, " + longType).substr(0, 200) + "...";
    EXPECT_NE(refusalOf([&] { require_editable(*assembly); }).find("(" + listed + ")"),
              std::string::npos);
}

// The cut counts bytes and never splits a character.
TEST_F(OpenUnmodelledType, TheCutNeverSplitsACharacter)
{
    // "quantum_widget, " is 16 bytes, so the two bytes of the e-acute are bytes
    // 199 and 200 of the list.
    const std::string longType = std::string(183, 't') + "\xc3\xa9" + "tail";
    std::string text = readFile(design);
    const std::string from = "type: carrier_macro";
    text.replace(text.find(from), from.size(), "type: \"" + longType + "\"");
    writeFile(design, text);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    EXPECT_EQ(assembly->document_persistence().unmodelled_types_listed(),
              "quantum_widget, " + std::string(183, 't') + "...");
}

// A type is a scalar from the file. In a message it is one line, and an empty
// one is still seen.
TEST_F(OpenUnmodelledType, TheListIsOneLineAndShowsAnEmptyType)
{
    std::string text = readFile(design);
    const std::string from = "type: carrier_macro";
    text.replace(text.find(from), from.size(), "type: \"\"");
    const std::string other = "type: quantum_widget";
    text.replace(text.find(other), other.size(), "type: \"two\\nlines\"");
    writeFile(design, text);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    EXPECT_EQ(assembly->document_persistence().unmodelled_types_listed(), "\"\", two lines");
}

// An empty type is a type Studio does not handle too, and is never written as
// a die, so a checkpoint of it recovers read-only.
TEST_F(OpenUnmodelledType, AnEmptyTypeIsKeptThroughACheckpoint)
{
    std::string text = readFile(design);
    const std::string from = "type: carrier_macro";
    text.replace(text.find(from), from.size(), "type: \"\"");
    writeFile(design, text);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const std::vector<std::string> types = {"", "quantum_widget"};
    EXPECT_EQ(assembly->document_persistence().unmodelled_types(), types);
    auto recovered = format.decode_recovery(format.encode_recovery(*assembly));
    ASSERT_NE(recovered, nullptr);
    EXPECT_EQ(recovered->document_persistence().unmodelled_types(), types);
    EXPECT_TRUE(recovered->document_persistence().read_only());
}

// Unfinished comes first, then the unhandled type, then view only.
TEST_F(OpenUnmodelledType, TheReasonsAreToldUnfinishedThenTypeThenViewOnly)
{
    ChipletFormat format;
    auto viewOnly = format.load(design.string(), UnfinishedDesign::OpenReadOnly,
                                OpenAs::ViewOnly);
    const std::string types = "carrier_macro, quantum_widget";
    EXPECT_EQ(refusalOf([&] { require_editable(*viewOnly); }),
              "Unmodelled Component Types: this design has components of a type this "
              "version of Studio does not handle (" + types + "), so it cannot be edited.");
    EXPECT_EQ(refusalOf([&] { format.save(*viewOnly, design.string()); }),
              design.string() + ": this design has components of a type this version of "
              "Studio does not handle (" + types + "), so it is not saved.");
    UnfinishedDesignBanner banner;
    banner.showFor(viewOnly->document_persistence());
    EXPECT_EQ(banner.text(), UnfinishedDesignBanner::unmodelledTypesText(
                                 QString::fromStdString(types)));

    std::string text = readFile(design);
    const std::string anchor = "assembly:";
    text.insert(text.find(anchor), "_metadata:\n  finalize_required: true\n"
                                   "  finalizer: finish-it --now\n\n");
    const fs::path unfinishedPath = dir / "unfinished.chiplet";
    writeFile(unfinishedPath, text);
    auto unfinished = format.load(unfinishedPath.string(), UnfinishedDesign::OpenReadOnly);
    EXPECT_NE(refusalOf([&] { require_editable(*unfinished); }).find("finish-it --now"),
              std::string::npos);
    EXPECT_NE(refusalOf([&] { format.save(*unfinished, unfinishedPath.string()); })
                  .find("finish-it --now"),
              std::string::npos);
    banner.showFor(unfinished->document_persistence());
    EXPECT_EQ(banner.text(), UnfinishedDesignBanner::textFor(QString("finish-it --now")));
}

// A type Studio does not handle is drawn as a die, but it is not called one:
// each panel shows the type as the file wrote it.
TEST_F(OpenUnmodelledType, TheHierarchyShowsTheTypeAsTheFileWroteIt)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    const std::map<std::string, std::string> expected = {
        {"interposer", "Interposer"}, {"U1", "Die"},
        {"C1", "carrier_macro"}, {"Q1", "quantum_widget"}};
    EXPECT_EQ(hierarchyTypes(*assembly), expected);
}

TEST_F(OpenUnmodelledType, ThePropertiesShowTheTypeAsTheFileWroteIt)
{
    // Markup in a type is shown, not rendered.
    std::string text = readFile(design);
    const std::string from = "type: quantum_widget";
    text.replace(text.find(from), from.size(), "type: \"<b>widget</b>\"");
    writeFile(design, text);
    ChipletFormat format;
    auto assembly = format.load(design.string());
    PropertiesPanel panel;
    const auto labelWith = [&](const QString& shown) -> const QLabel* {
        for (const auto* label : panel.findChildren<QLabel*>())
            if (label->text() == shown) return label;
        return nullptr;
    };
    panel.setComponent("U1", assembly.get());
    EXPECT_NE(labelWith("Die"), nullptr);
    panel.setComponent("C1", assembly.get());
    EXPECT_NE(labelWith("carrier_macro"), nullptr);
    EXPECT_EQ(labelWith("Die"), nullptr);
    panel.setComponent("Q1", assembly.get());
    const auto* markup = labelWith("<b>widget</b>");
    ASSERT_NE(markup, nullptr);
    EXPECT_EQ(markup->textFormat(), Qt::PlainText);
}

TEST_F(OpenUnmodelledType, TheNetGraphShowsTheTypeAsTheFileWroteIt)
{
    ChipletFormat format;
    auto assembly = format.load(design.string());
    Net net("N1", NetClass::Signal);
    net.add_connection("U1", "a");
    net.add_connection("C1", "b");
    Netlist netlist;
    netlist.add_net(std::move(net));
    assembly->set_netlist(std::move(netlist));
    NetGraphPanel panel;
    panel.setAssembly(assembly.get());
    std::map<std::string, std::string> shown;
    for (const auto* item : panel.graphicsScene()->items())
        if (item->data(NetGraphPanel::ROLE_ITEM_TYPE).toInt() == NetGraphPanel::TYPE_NODE)
            shown[item->data(NetGraphPanel::ROLE_COMPONENT_ID).toString().toStdString()] =
                item->data(NetGraphPanel::ROLE_TYPE_LABEL).toString().toStdString();
    const std::map<std::string, std::string> expected = {{"U1", "Die"}, {"C1", "carrier_macro"}};
    EXPECT_EQ(shown, expected);
}

// A panel shows a type as the messages list it: on one line, an empty one still
// seen, and a long one cut.
TEST_F(OpenUnmodelledType, APanelShowsATypeOnOneShortLine)
{
    const std::string original = readFile(design);
    const std::string from = "type: carrier_macro";
    for (const auto& [written, shown] : std::vector<std::pair<std::string, std::string>>{
             {"\"\"", "\"\""},
             {"\"two\\nlines\"", "two lines"},
             {std::string(250, 't'), std::string(200, 't') + "..."}}) {
        std::string text = original;
        text.replace(text.find(from), from.size(), "type: " + written);
        writeFile(design, text);
        ChipletFormat format;
        auto assembly = format.load(design.string());
        EXPECT_EQ(hierarchyTypes(*assembly)["C1"], shown);
    }
}

// Unicode has line breaks of its own, and a label breaks its line at them. A
// file can hold one only as an escape. The list shows each as a space; the type
// itself is kept, also through a checkpoint.
TEST_F(OpenUnmodelledType, AUnicodeLineBreakInATypeReadsAsASpace)
{
    const std::string original = readFile(design);
    const std::string from = "type: carrier_macro";
    for (const auto& [escape, lineBreak] : std::vector<std::pair<std::string, std::string>>{
             {"\\u0085", "\xc2\x85"},
             {"\\u2028", "\xe2\x80\xa8"},
             {"\\u2029", "\xe2\x80\xa9"}}) {
        const std::string type = "two" + lineBreak + "lines";
        std::string text = original;
        text.replace(text.find(from), from.size(), "type: \"two" + escape + "lines\"");
        writeFile(design, text);
        ChipletFormat format;
        auto assembly = format.load(design.string());
        const std::vector<std::string> types = {"quantum_widget", type};
        ASSERT_EQ(assembly->document_persistence().unmodelled_types(), types);
        EXPECT_EQ(assembly->document_persistence().unmodelled_types_listed(),
                  "quantum_widget, two lines");
        auto recovered = format.decode_recovery(format.encode_recovery(*assembly));
        ASSERT_NE(recovered, nullptr);
        EXPECT_EQ(recovered->document_persistence().unmodelled_types(), types);
    }
}
