# Tests CMakeLists.txt

include(FetchContent)

# Fetch Google Test
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG f8d7d77c06936315286eb55f8de22cd23c188571 # v1.14.0
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Enable testing
enable_testing()

# Test executable with custom main for early Python init
add_executable(chiplet_tests
    test_main.cpp  # Custom main with early Python initialization
    test_chiplet_format.cpp
    test_unfinished_design.cpp
    test_view_only_open.cpp
    test_unmodelled_type_open.cpp
    test_document_preservation.cpp
    test_recovery_checkpoint.cpp
    test_recovery_dialog.cpp
    test_chiplet_format_io_pads.cpp
    test_interfaces.cpp
    test_netlist.cpp
    test_validation.cpp
    test_klayout_bridge.cpp
    test_gds_loading.cpp
    test_layer_properties.cpp
    test_component_style.cpp
    test_hierarchy_panel.cpp
    test_properties_panel.cpp
    test_klayout_2dview.cpp
    test_drilldown_panel.cpp
    test_command_processor.cpp
    test_bvh.cpp
    test_file_loading_crash.cpp
    test_visualization.cpp
    test_async.cpp
    test_gds3d_linkage.cpp
    test_stackup_rendering.cpp
    test_scripting.cpp
    test_tessellation.cpp
    test_via_cut_rendering.cpp
    test_overview_navigator.cpp
    test_scene_minimap.cpp
    test_integration_final.cpp
    test_layer_stackup_blendergds.cpp
    test_flow_engine.cpp
    test_flow_config.cpp
    test_render_mode.cpp
    test_flow_panel.cpp
    test_assembly_2d_view.cpp
    test_shape_filter.cpp
    test_net_graph.cpp
    test_coord_frame_contract.cpp
    test_blackbox_stackup.cpp
    test_path_contract.cpp
    test_chiplet_synth.cpp
    test_stackup_order_golden.cpp
    test_assembly_const.cpp
    test_flow_fidelity.cpp
    test_gds_placement.cpp
    test_2d_hierarchy_palette.cpp
    test_mesh_lifecycle.cpp
    test_camera_fit.cpp
    test_shortcut_policy.cpp
    test_dock_width_policy.cpp
    test_tech_resolve.cpp
    test_assembly_sheet.cpp
    test_fill_and_notes.cpp
    test_shape_counts.cpp
    test_shape_tiles.cpp
    test_scene_load.cpp
    test_panel_wiring.cpp
    test_box_mesh.cpp
    test_box_placement.cpp
)

target_compile_options(chiplet_tests PRIVATE ${CHIPLET_SWITCH_GUARD})

target_include_directories(chiplet_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/view3d
    ${CMAKE_SOURCE_DIR}/extern/GDS3D/libgdsto3d
    ${CMAKE_SOURCE_DIR}/extern/GDS3D/math
)

# Find Qt6 (needed for LayerProperties XML parsing, HierarchyPanel, and KLayout2DView)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Core5Compat Test Concurrent)

# Base libraries (using GTest::gtest, not gtest_main - we provide our own main for early Python init)
target_link_libraries(chiplet_tests
    GTest::gtest
    yaml-cpp
    nlohmann_json::nlohmann_json
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::Core5Compat
    Qt6::Test
    Qt6::Concurrent
    chiplet_gds3d
)

# Link core sources (we need them for testing)
target_sources(chiplet_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/view3d/Camera.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/SceneManager.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Logger.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Assembly.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Component.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Interface.cpp
    ${CMAKE_SOURCE_DIR}/src/core/IOPad.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Netlist.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Technology.cpp
    ${CMAKE_SOURCE_DIR}/src/core/LayerStackup.cpp
    ${CMAKE_SOURCE_DIR}/src/core/TechResolve.cpp
    ${CMAKE_SOURCE_DIR}/src/core/CommandProcessor.cpp
    ${CMAKE_SOURCE_DIR}/src/core/CommandJournal.cpp
    ${CMAKE_SOURCE_DIR}/src/core/RecoveryCheckpoint.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/CrashRecoveryDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ImportGdsDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/core/CommandFactory.cpp
    ${CMAKE_SOURCE_DIR}/src/core/commands/CmdMoveComponent.cpp
    ${CMAKE_SOURCE_DIR}/src/core/commands/CmdRenameComponent.cpp
    ${CMAKE_SOURCE_DIR}/src/core/commands/CmdSetRenderMode.cpp
    ${CMAKE_SOURCE_DIR}/src/formats/ChipletFormat.cpp
    ${CMAKE_SOURCE_DIR}/src/formats/ChipletSynth.cpp
    ${CMAKE_SOURCE_DIR}/src/formats/chiplet_format_io/src/chiplet_format_io.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/KLayoutBridge.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/LayerProperties.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/KLayout2DView.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/AssemblySheet.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/OverviewNavigator.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/EmbeddedDispatcher.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/VECTOR3D.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/VECTOR4D.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/MATRIX4X4.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/PLANE.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/FRUSTUM.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/AA_BOUNDING_BOX.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/math/BVH.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ComponentStyle.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/HierarchyPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/UnitConverter.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/PropertiesPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/DrillDownPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ViewingNotesBar.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/UnfinishedDesignBanner.cpp
    ${CMAKE_SOURCE_DIR}/src/scripting/ScriptEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/LayerMeshBuilder.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/GDSLayerExtractor.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/ComponentMesh.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/MeshBuilder.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/ShapeFilter.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/SceneLoad.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/ShapeTiles.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/TileChoice.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/ViewCount.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/ShaderProgram.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/FastShapesGL.cpp
    ${CMAKE_SOURCE_DIR}/src/view3d/AssemblyView.cpp
    ${CMAKE_SOURCE_DIR}/src/core/flow/FlowEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/core/flow/FlowConfig.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/FlowPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/NetGraphPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/view2d/CellComponentMapper.cpp
)

# KLayout integration for tests (if available)
if(HAVE_KLAYOUT)
    target_compile_definitions(chiplet_tests PRIVATE HAVE_KLAYOUT HAVE_QT)
    target_include_directories(chiplet_tests PRIVATE
        ${KLAYOUT_SRC_DIR}
        ${KLAYOUT_SRC_DIR}/db/db
        ${KLAYOUT_SRC_DIR}/tl/tl
        ${KLAYOUT_SRC_DIR}/gsi/gsi
        # KLayout 2D view libraries
        ${KLAYOUT_SRC_DIR}/layview/layview
        ${KLAYOUT_SRC_DIR}/laybasic/laybasic
        ${KLAYOUT_SRC_DIR}/lay/lay
        ${KLAYOUT_SRC_DIR}/layui/layui
        ${KLAYOUT_SRC_DIR}/ant/ant
        ${KLAYOUT_SRC_DIR}/img/img
        ${KLAYOUT_SRC_DIR}/edt/edt
        ${KLAYOUT_SRC_DIR}/rdb/rdb
    )
    target_link_directories(chiplet_tests PRIVATE
        ${KLAYOUT_BUILD_DIR}
        ${KLAYOUT_BUILD_DIR}/db_plugins
    )
    # Force loading of format plugins (they register via static constructors)
    target_link_libraries(chiplet_tests
        # Core libraries
        klayout_tl
        klayout_gsi
        klayout_db
        # 2D view libraries
        klayout_laybasic
        klayout_lay
        klayout_layui
        klayout_layview
        klayout_ant
        klayout_img
        klayout_edt
        klayout_rdb
        # Format plugins
        -Wl,--no-as-needed  # Prevent linker from dropping unused libraries
        gds2  # Format plugin for GDS files
        -Wl,--as-needed
    )
    # Set RPATH so runtime can find KLayout libraries and plugins
    set_target_properties(chiplet_tests PROPERTIES
        BUILD_RPATH "${KLAYOUT_BUILD_DIR};${KLAYOUT_BUILD_DIR}/db_plugins"
        INSTALL_RPATH "${KLAYOUT_BUILD_DIR};${KLAYOUT_BUILD_DIR}/db_plugins"
    )
endif()

# Python scripting support for tests (if available)
if(HAVE_PYTHON)
    target_compile_definitions(chiplet_tests PRIVATE HAVE_PYTHON
        PYTHON_MODULE_DIR="${CMAKE_BINARY_DIR}/python")
    target_link_libraries(chiplet_tests pybind11::embed)
endif()

# Fixture path for tests (absolute path, works regardless of CWD)
target_compile_definitions(chiplet_tests PRIVATE
    FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
    CONFIGS_DIR="${CMAKE_SOURCE_DIR}/configs"
    STACKUP_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden/stackup_order")

# Copy test fixtures to build directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/fixtures
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# Register tests with CTest
include(GoogleTest)
# Use PRE_TEST discovery mode to avoid running binary at configure time
# (needed because KLayout libs are found via RPATH at runtime)
# Set WORKING_DIRECTORY so tests can find fixtures at relative path
# DISCOVERY_TIMEOUT: enumerating the suite runs the binary once, which links
# KLayout and initializes Qt offscreen. On a loaded machine that takes longer
# than CMake's 5 s default, and the timeout surfaces as "Error running test
# executable", indistinguishable from a real build break. The suite itself
# keeps its own per-test timeouts; this bound only covers enumeration.
gtest_discover_tests(chiplet_tests
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 120
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# The pybind11 module has its own suite, which lived outside ctest and so ran
# only when someone remembered to invoke it by hand. Registering it here is what
# puts the Python bindings behind the same `ctest` every gate already calls.
if(HAVE_PYTHON)
    add_test(NAME chiplet_python_bindings
             COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run_python_tests.sh)
    set_tests_properties(chiplet_python_bindings PROPERTIES
        ENVIRONMENT "CHIPLET_PYTHON_MODULE_DIR=${CMAKE_BINARY_DIR}/python"
        TIMEOUT 300)
endif()

# The cross-reader check, registered UNCONDITIONALLY and deliberately not behind
# an if(). It is the only test here that reads the writer's output with a YAML
# implementation other than the writer's own, so it is precisely the test whose
# silent absence would matter, and a guard would let a stale image delete it
# while the gate stayed green. Missing interpreter, missing PyYAML, wrong PyYAML
# version or missing bindings are all red, each with a message saying which.
add_test(NAME chiplet_cross_reader
         COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run_cross_reader_check.sh)
set_tests_properties(chiplet_cross_reader PROPERTIES
    ENVIRONMENT "CHIPLET_PYTHON_MODULE_DIR=${CMAKE_BINARY_DIR}/python"
    TIMEOUT 300)
