cmake_minimum_required(VERSION 3.21)

project(HeatControl
    VERSION 0.1.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Quick
    Network
    QuickControls2
    LinguistTools
)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(HeatControl
    src/main.cpp
)

if(IOS)
    set_target_properties(HeatControl PROPERTIES
        MACOSX_BUNDLE TRUE
    )
endif()

set_target_properties(HeatControl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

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
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
        src/app/TranslationManager.h
        src/app/TranslationManager.cpp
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

    find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

    function(add_heatcontrol_test target)
        qt_add_executable(${target}
            ${ARGN}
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

    add_heatcontrol_test(HeatControlTests
        tests/tst_appcontroller.cpp
        tests/tst_appcontroller.h
        src/app/AppController.h
        src/app/AppController.cpp
        src/network/DeviceStatus.h
        src/network/IDeviceClient.h
        tests/FakeEsp32Client.h
        tests/FakeEsp32Client.cpp
    )

    add_heatcontrol_test(Esp32ClientTests
        tests/tst_esp32client.cpp
        tests/tst_esp32client.h
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
    )

    add_heatcontrol_test(AppSettingsTests
        tests/tst_appsettings.cpp
        tests/tst_appsettings.h
        src/app/AppSettings.h
        src/app/AppSettings.cpp
    )

    add_heatcontrol_test(TranslationManagerTests
        tests/tst_translationmanager.cpp
        tests/tst_translationmanager.h
        src/app/TranslationManager.cpp
        src/app/TranslationManager.h
    )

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
