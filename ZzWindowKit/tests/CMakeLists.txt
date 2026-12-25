add_executable(ZzWindowAgentTest
    ZzWindowAgentTest.cpp
    private/ZzFakeWindowBackend.cpp
)
target_include_directories(ZzWindowAgentTest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/private
)
target_link_libraries(ZzWindowAgentTest PRIVATE
    Qt6::Test
    Qt6::Widgets
    Zz::WindowKit
)
set_target_properties(ZzWindowAgentTest PROPERTIES AUTOMOC ON)
zz_enable_project_warnings(ZzWindowAgentTest)
zz_enable_sanitizers(ZzWindowAgentTest)
add_test(NAME windowkit.agent COMMAND ZzWindowAgentTest)
set_tests_properties(windowkit.agent PROPERTIES
    LABELS "unit;windowkit"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(ZzSoftwareBackdropTest
    ZzSoftwareBackdropTest.cpp
    ../src/private/ZzSoftwareBackdrop.cpp
    ../src/private/ZzSoftwareBackdropPrivate.cpp
)
target_include_directories(ZzSoftwareBackdropTest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/private
)
target_link_libraries(ZzSoftwareBackdropTest PRIVATE
    Qt6::Test
    Qt6::Widgets
)
set_target_properties(ZzSoftwareBackdropTest PROPERTIES AUTOMOC ON)
zz_enable_project_warnings(ZzSoftwareBackdropTest)
zz_enable_sanitizers(ZzSoftwareBackdropTest)
add_test(NAME windowkit.software-backdrop COMMAND ZzSoftwareBackdropTest)
set_tests_properties(windowkit.software-backdrop PROPERTIES
    LABELS "unit;windowkit"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(ZzWindowKitBootstrapTest
    ZzWindowKitBootstrapTest.cpp
)
target_link_libraries(ZzWindowKitBootstrapTest PRIVATE
    Qt6::Core
    Zz::WindowKit
)
zz_enable_project_warnings(ZzWindowKitBootstrapTest)
zz_enable_sanitizers(ZzWindowKitBootstrapTest)
add_test(NAME windowkit.bootstrap COMMAND ZzWindowKitBootstrapTest)
set_tests_properties(windowkit.bootstrap PROPERTIES
    LABELS "unit;windowkit"
)

add_executable(ZzWindowKitLifecycleTest
    ZzWindowKitLifecycleTest.cpp
)
target_include_directories(ZzWindowKitLifecycleTest PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/support")
target_link_libraries(ZzWindowKitLifecycleTest PRIVATE
    Qt6::Test
    Qt6::Widgets
    Zz::WindowKit
)
set_target_properties(ZzWindowKitLifecycleTest PROPERTIES AUTOMOC ON)
zz_enable_project_warnings(ZzWindowKitLifecycleTest)
zz_enable_sanitizers(ZzWindowKitLifecycleTest)
add_test(NAME windowkit.lifecycle COMMAND ZzWindowKitLifecycleTest)
set(zz_windowkit_lifecycle_environment "QT_QPA_PLATFORM=offscreen")
if(APPLE)
    set(zz_windowkit_lifecycle_environment "QT_QPA_PLATFORM=cocoa")
endif()
set_tests_properties(windowkit.lifecycle PROPERTIES
    LABELS "platform;windowkit"
    ENVIRONMENT "${zz_windowkit_lifecycle_environment}"
)
if(WIN32)
    # Offscreen cannot observe HWND styles or the non-client frame calculation.
    add_test(NAME windowkit.windows-topmost
        COMMAND ZzWindowKitLifecycleTest
            alwaysOnTopPreservesWindowPlacement alwaysOnTopAllowsReentrantMaximize)
    set_tests_properties(windowkit.windows-topmost PROPERTIES
        LABELS "platform;windowkit"
        ENVIRONMENT "QT_QPA_PLATFORM=windows"
        RUN_SERIAL TRUE
        TIMEOUT 60
    )
endif()
if(APPLE AND NOT ZZ_WINDOWKIT_FORCE_QT_CONTEXT)
    add_test(
        NAME windowkit.offscreen-rejected
        COMMAND ZzWindowKitLifecycleTest
            rejectsOffscreenBeforeCreatingNativeBackend
    )
    set_tests_properties(windowkit.offscreen-rejected PROPERTIES
        LABELS "platform;windowkit;contract"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()

add_executable(ZzWindowKitChromeIntegrationTest
    ZzWindowKitChromeIntegrationTest.cpp
)
target_link_libraries(ZzWindowKitChromeIntegrationTest PRIVATE
    Qt6::Test
    Qt6::Widgets
    Zz::WindowKit
)
set_target_properties(ZzWindowKitChromeIntegrationTest PROPERTIES AUTOMOC ON)
zz_enable_project_warnings(ZzWindowKitChromeIntegrationTest)
zz_enable_sanitizers(ZzWindowKitChromeIntegrationTest)
add_test(NAME windowkit.chrome-integration COMMAND ZzWindowKitChromeIntegrationTest)
set(zz_windowkit_chrome_platform offscreen)
if(APPLE AND NOT ZZ_WINDOWKIT_FORCE_QT_CONTEXT)
    set(zz_windowkit_chrome_platform cocoa)
endif()
set_tests_properties(windowkit.chrome-integration PROPERTIES
    LABELS "platform;windowkit"
    ENVIRONMENT "QT_QPA_PLATFORM=${zz_windowkit_chrome_platform}"
)
