// SPDX-FileCopyrightText: 2026 IHP GmbH
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * Chiplet Studio - 3D Chiplet Assembly Design Tool
 *
 * Main entry point.
 */

// Include Python headers BEFORE Qt to avoid slots macro conflict
#ifdef HAVE_PYTHON
// Must undef Qt slots macro before Python headers to avoid conflict
// with PyType_Slot structure in Python.h
#ifdef slots
#undef slots
#endif
#include <pybind11/embed.h>
namespace py = pybind11;
#endif

#include <QApplication>
#include <QStandardPaths>
#include <QSurfaceFormat>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>
#include "ui/MainWindow.h"
#include "ui/CrashRecoveryDialog.h"
#include "core/CommandFactory.h"
#include "core/CommandJournal.h"
#include "ui/LaunchArgs.h"
#include "core/Assembly.h"
#include "core/LayerStackup.h"
#include "core/Logger.h"

#include <filesystem>
#include <memory>

#ifdef HAVE_PYTHON
// Global Python interpreter guard - must be created before Qt and
// destroyed after Qt to avoid segfault in Docker environments
static std::unique_ptr<py::scoped_interpreter> g_pythonInterpreter;

bool initPythonEarly()
{
    try {
        g_pythonInterpreter = std::make_unique<py::scoped_interpreter>();
        return true;
    } catch (const std::exception& e) {
        qWarning("Failed to initialize Python: %s", e.what());
        return false;
    }
}
#endif

int main(int argc, char *argv[])
{
    // Redirect this session's diagnostics to a timestamped log file in the
    // invocation directory before anything else can print, so launching from a
    // shell does not spam the terminal. See chiplet::Logger for the env knobs.
    chiplet::Logger::init(argc, argv, QStringLiteral(CHIPLET_STUDIO_VERSION));

#ifdef HAVE_PYTHON
    // Initialize Python BEFORE Qt to avoid initialization conflicts
    // The CHIPLET_NO_PYTHON env var can disable this for Docker environments
    // where the embedded interpreter crashes
    if (!qEnvironmentVariableIsSet("CHIPLET_NO_PYTHON")) {
        initPythonEarly();
    }
#endif

    // Request an OpenGL 3.3 Core context by default. The 3D view's shaders are
    // "#version 330 core"; without this, hosts whose default GL context is < 3.3
    // (old drivers, indirect GLX, or software GL not configured for 3.3) silently
    // fail shader compilation and render a blank 3D view. Requesting 3.3 makes Qt
    // negotiate a proper context instead of falling back to a 2.1 compatibility one.
    {
        QSurfaceFormat fmt;
        fmt.setVersion(3, 3);
        fmt.setProfile(QSurfaceFormat::CoreProfile);
        fmt.setDepthBufferSize(24);
        fmt.setStencilBufferSize(8);
        QSurfaceFormat::setDefaultFormat(fmt);
    }

    QApplication app(argc, argv);
    app.setApplicationName("Chiplet Studio");
    app.setApplicationVersion(CHIPLET_STUDIO_VERSION);

    // Resolve BlenderGDS configs directory at runtime.
    // CONFIGS_DIR is set at compile time (may point to Docker build path).
    // Try multiple candidate paths to find the actual configs directory.
    {
        QStringList candidates;
#ifdef CONFIGS_DIR
        candidates << QString::fromStdString(CONFIGS_DIR);
#endif
        // Relative to executable (installed layout or development build)
        QString appDir = QCoreApplication::applicationDirPath();
        candidates << appDir + "/../configs"
                   << appDir + "/../../configs"
                   << appDir + "/../share/chiplet-studio/configs";
        // Relative to source tree (for development when running from build dir)
        candidates << appDir + "/../../chiplet-studio/configs"
                   << appDir + "/../../../chiplet-studio/configs";

        for (const QString& candidate : candidates) {
            QDir dir(candidate);
            if (dir.exists() && dir.exists("stackups")) {
                chiplet::BlenderGDSConfigs::setConfigsDir(
                    dir.canonicalPath().toStdString());
                qDebug("BlenderGDS configs: %s",
                       qPrintable(dir.canonicalPath()));
                break;
            }
        }
    }

    // Register built-in command types for deserialization
    chiplet::CommandFactory::register_builtin_commands();

    // Check for crash recovery. Filesystem access here can throw
    // (std::filesystem_error on a missing/unwritable AppData location); a
    // throw out of main() would abort before the window is ever shown, so we
    // degrade gracefully to "no recovery" instead.
    std::unique_ptr<chiplet::Assembly> recoveredAssembly;

    try {
        std::filesystem::path appDataDir =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation).toStdString();

        // Create app data directory if it doesn't exist
        if (!std::filesystem::exists(appDataDir)) {
            std::filesystem::create_directories(appDataDir);
        }

        // Never replay a baseline-less command stream into an empty Assembly.
        recoveredAssembly = chiplet::CrashRecoveryDialog::check_and_recover(appDataDir);
    } catch (const std::exception& e) {
        qWarning("Crash-recovery check skipped: %s", e.what());
        recoveredAssembly.reset();
    }

    chiplet::MainWindow window;

    // The command line (./chiplet-studio [--view-only] file.chiplet): the file
    // to open, and whether the designs this Studio opens are view only. Read
    // before a recovery is installed, so a recovery in a view-only Studio is
    // view only too.
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    const chiplet::LaunchArgs launch = chiplet::parse_launch_args(args);
    if (!launch.problem.empty())
        qWarning("Chiplet Studio: %s", launch.problem.c_str());
    if (launch.view_only) window.setViewOnlySession();

    // If we recovered an assembly, set it in the window
    const bool openedRecovery = static_cast<bool>(recoveredAssembly);
    if (openedRecovery) {
        window.setRecoveredAssembly(std::move(recoveredAssembly));
    }

    window.show();

    if (launch.file && !openedRecovery) {
        QString filePath = QString::fromLocal8Bit(launch.file->c_str());
        if (QFile::exists(filePath)) {
            // Use a single-shot timer to open after the event loop starts
            const auto openAs = launch.view_only ? chiplet::OpenAs::ViewOnly
                                                 : chiplet::OpenAs::Editable;
            QTimer::singleShot(0, &window, [&window, filePath, openAs]() {
                window.openFile(filePath, openAs);
            });
        } else {
            // Diagnose instead of silently ignoring the positional path. The
            // GUI still launches and the exit code is unchanged, preserving the
            // documented argv[1] CLI contract.
            qWarning("Chiplet Studio: file not found: %s", qPrintable(filePath));
        }
    }

    if (launch.file && openedRecovery) {
        qWarning("Chiplet Studio: the command-line document was not opened over "
                 "the selected recovery. Use File > Open after reviewing it.");
        window.statusBar()->showMessage(QObject::tr(
            "Opened your selected recovery. The command-line document was not opened over it; "
            "use File > Open when ready."));
    }

    const int rc = app.exec();
    chiplet::Logger::shutdown();
    return rc;
}
