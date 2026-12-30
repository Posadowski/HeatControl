cmake_minimum_required(VERSION 3.21)

project(HeatControl
    VERSION 0.2.2
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

find_package(Qt6 6.9 REQUIRED COMPONENTS
    Quick
    Network
    QuickControls2
    LinguistTools
)

qt_standard_project_setup(REQUIRES 6.9)

qt_add_executable(HeatControl
    src/main.cpp
)

target_compile_definitions(HeatControl
    PRIVATE
        HEATCONTROL_VERSION="${PROJECT_VERSION}"
)

if(IOS)
    set_target_properties(HeatControl PROPERTIES
        MACOSX_BUNDLE TRUE
    )
endif()

if(ANDROID)
    include(FetchContent)
    FetchContent_Declare(
        android_openssl
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        URL https://github.com/KDAB/android_openssl/archive/refs/heads/master.zip
    )

    FetchContent_MakeAvailable(android_openssl)

    include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
    string(REPLACE "." "" ANDROID_VERSION_CODE "${PROJECT_VERSION}")
    set_target_properties(HeatControl PROPERTIES
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE "${ANDROID_VERSION_CODE}"
    )

    qt_add_android_permission(HeatControl
        NAME android.permission.REQUEST_INSTALL_PACKAGES
    )
    add_android_openssl_libraries(HeatControl)
endif()

set_target_properties(HeatControl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(WIN32)
    add_library(miniz STATIC
        third_party/miniz/miniz.c
        third_party/miniz/miniz.h
    )

    target_include_directories(miniz
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
    )

    qt_add_executable(HeatControlUpdater
        src/installer/WindowsInstaller/main.cpp
        src/installer/WindowsInstaller/WindowsInstaller.h
        src/installer/WindowsInstaller/WindowsInstaller.cpp
        src/installer/common/UpdateTransaction.h
        src/installer/common/UpdateTransaction.cpp
    )

    target_link_libraries(HeatControlUpdater
        PRIVATE
            Qt6::Core
            miniz
    )

    set_target_properties(HeatControlUpdater PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QT_QMAKE_EXECUTABLE}" DIRECTORY)

    find_program(WINDEPLOYQT_EXECUTABLE
        windeployqt
        HINTS "${QT_BIN_DIR}"
        REQUIRED
    )

    install(TARGETS HeatControlUpdater
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(CODE "
        execute_process(
            COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/HeatControlUpdater.exe\"
            RESULT_VARIABLE DEPLOY_RESULT
        )

        if(NOT DEPLOY_RESULT EQUAL 0)
            message(FATAL_ERROR \"windeployqt failed with code: \${DEPLOY_RESULT}\")
        endif()
    ")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    qt_add_executable(HeatControlLinuxUpdater
        src/installer/LinuxInstaller/main.cpp
        src/installer/LinuxInstaller/LinuxInstaller.h
        src/installer/LinuxInstaller/LinuxInstaller.cpp
        src/installer/common/UpdateTransaction.h
        src/installer/common/UpdateTransaction.cpp
    )

    target_link_libraries(HeatControlLinuxUpdater
        PRIVATE
            Qt6::Core
    )

    set_target_properties(HeatControlLinuxUpdater PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    install(TARGETS HeatControlLinuxUpdater
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()


qt_add_qml_module(HeatControl
    URI HeatControl
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/pages/DashboardPage.qml
        qml/pages/SettingsPage.qml
    SOURCES
        src/app/AppController.h
        src/app/AppController.cpp
        src/app/AppSettings.h
        src/app/AppSettings.cpp
        src/app/TranslationManager.h
        src/app/TranslationManager.cpp
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
        src/update/UpdateManager.h
        src/update/UpdateManager.cpp
)

file(GLOB TRANSLATION_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/HeatControl_*.ts"
)

qt_add_translations(HeatControl
    TS_FILES
        ${TRANSLATION_FILES}
    RESOURCE_PREFIX "/i18n"
)

target_link_libraries(HeatControl
    PRIVATE
        Qt6::Quick
        Qt6::Network
        Qt6::QuickControls2
)

if(NOT ANDROID AND NOT IOS)
    install(TARGETS HeatControl
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    qt_generate_deploy_qml_app_script(
        TARGET HeatControl
        OUTPUT_SCRIPT deploy_script
    )

    install(SCRIPT ${deploy_script})
endif()

if(BUILD_TESTING)

    find_package(Qt6 6.9 REQUIRED COMPONENTS
        Test
        QuickTest
    )

    function(add_heatcontrol_test target)
        qt_add_executable(${target}
            ${ARGN}
        )

        target_compile_definitions(${target}
            PRIVATE
                HEATCONTROL_VERSION="${PROJECT_VERSION}"
        )

        if(IOS)
            set_target_properties(${target} PROPERTIES
                MACOSX_BUNDLE TRUE
            )
        endif()

        target_include_directories(${target}
            PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}
        )

        target_link_libraries(${target}
            PRIVATE
                Qt6::Test
                Qt6::Network
                Qt6::Gui
        )

        add_test(
            NAME ${target}
            COMMAND ${target}
        )

        set_property(
            GLOBAL APPEND
            PROPERTY HEATCONTROL_TEST_TARGETS ${target}
        )
    endfunction()

    add_heatcontrol_test(TestsHeatControl
        tests/tst_appcontroller.cpp
        tests/tst_appcontroller.h
        src/app/AppController.h
        src/app/AppController.cpp
        src/network/DeviceStatus.h
        src/network/IDeviceClient.h
        tests/FakeEsp32Client.h
        tests/FakeEsp32Client.cpp
    )

    add_heatcontrol_test(TestsEsp32Client
        tests/tst_esp32client.cpp
        tests/tst_esp32client.h
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
    )

    add_heatcontrol_test(TestsAppSettings
        tests/tst_appsettings.cpp
        tests/tst_appsettings.h
        src/app/AppSettings.h
        src/app/AppSettings.cpp
    )

    add_heatcontrol_test(TestsTranslationManager
        tests/tst_translationmanager.cpp
        tests/tst_translationmanager.h
        src/app/TranslationManager.cpp
        src/app/TranslationManager.h
    )

    add_heatcontrol_test(TestsUpdateManager
        tests/tst_updatemanager.cpp
        tests/tst_updatemanager.h
        src/update/UpdateManager.cpp
        src/update/UpdateManager.h
    )

    add_heatcontrol_test(TestsUpdateTransaction
        tests/tst_updatetransaction.cpp
        tests/tst_updatetransaction.h
        src/installer/common/UpdateTransaction.h
        src/installer/common/UpdateTransaction.cpp
    )

    add_heatcontrol_test(TestsDashboardPage
        tests/quicktest_main.cpp
        tests/QuickTestSetup.h
        tests/QuickTestSetup.cpp
        tests/FakeEsp32Client.h
        tests/FakeEsp32Client.cpp
        src/app/AppController.h
        src/app/AppController.cpp
        src/network/DeviceStatus.h
        src/network/IDeviceClient.h
    )

    target_link_libraries(TestsDashboardPage
        PRIVATE
            Qt6::QuickTest
            Qt6::Quick
            Qt6::QuickControls2
    )

    if(ANDROID)
        qt_add_resources(TestsDashboardPage dashboard_qml_tests
            PREFIX "/tests/qml"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}/tests/qml"
            FILES
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/qml/tst_dashboardpage.qml"
        )

        qt_add_resources(TestsDashboardPage dashboard_qml_files
            PREFIX "/"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}"
            FILES
                "${CMAKE_CURRENT_SOURCE_DIR}/qml/Theme.qml"
                "${CMAKE_CURRENT_SOURCE_DIR}/qml/pages/DashboardPage.qml"
        )

        target_compile_definitions(TestsDashboardPage
            PRIVATE
                QUICK_TEST_SOURCE_DIR=":/tests/qml/tst_dashboardpage.qml"
        )
    else()
        target_compile_definitions(TestsDashboardPage
            PRIVATE
                QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/qml"
        )
    endif()

    if(WIN32)
        add_heatcontrol_test(TestsWindowsInstaller
            tests/tst_windowsinstaller.cpp
            tests/tst_windowsinstaller.h
            src/installer/WindowsInstaller/WindowsInstaller.h
            src/installer/WindowsInstaller/WindowsInstaller.cpp
            src/installer/common/UpdateTransaction.h
            src/installer/common/UpdateTransaction.cpp
        )

        target_link_libraries(TestsWindowsInstaller
            PRIVATE
                miniz
        )

        add_heatcontrol_test(TestsWindowsInstallerIntegration
            tests/tst_windowsinstallerintegration.cpp
            tests/tst_windowsinstallerintegration.h
            src/installer/WindowsInstaller/WindowsInstaller.h
            src/installer/WindowsInstaller/WindowsInstaller.cpp
            src/installer/common/UpdateTransaction.h
            src/installer/common/UpdateTransaction.cpp
        )

        target_include_directories(TestsWindowsInstallerIntegration PRIVATE
            src/installer/WindowsInstaller
        )

        target_link_libraries(TestsWindowsInstallerIntegration
            PRIVATE
                miniz
        )
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_heatcontrol_test(TestsLinuxInstaller
            tests/tst_linuxinstaller.cpp
            tests/tst_linuxinstaller.h
            src/installer/LinuxInstaller/LinuxInstaller.h
            src/installer/LinuxInstaller/LinuxInstaller.cpp
            src/installer/common/UpdateTransaction.h
            src/installer/common/UpdateTransaction.cpp
        )

        add_heatcontrol_test(TestsLinuxUpdateIntegration
            tests/tst_linuxupdateintegration.cpp
            tests/tst_linuxupdateintegration.h
            src/installer/LinuxInstaller/LinuxInstaller.h
            src/installer/LinuxInstaller/LinuxInstaller.cpp
            src/installer/common/UpdateTransaction.h
            src/installer/common/UpdateTransaction.cpp
        )
    endif()
	get_property(
		TEST_TARGETS
		GLOBAL
		PROPERTY HEATCONTROL_TEST_TARGETS
		)

	string(REPLACE ";" "\n" TEST_TARGETS_FILE_CONTENT "${TEST_TARGETS}")

	file(WRITE
		"${CMAKE_BINARY_DIR}/test-targets.txt"
		"${TEST_TARGETS_FILE_CONTENT}\n"
	)

    if(ANDROID)
        set(TEST_APK_TARGETS)

        foreach(test_target IN LISTS TEST_TARGETS)
            list(APPEND TEST_APK_TARGETS
                "${test_target}_make_apk"
            )
        endforeach()

		add_custom_target(HeatControlTestApks
			DEPENDS ${TEST_APK_TARGETS}
		)
    endif()
endif()
