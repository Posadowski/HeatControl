cmake_minimum_required(VERSION 3.21)

project(HeatControl
    VERSION 0.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Network)

if(BUILD_TESTING)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
endif()

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(HeatControl
    src/main.cpp
)

set_target_properties(HeatControl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

qt_add_qml_module(HeatControl
    URI HeatControl
    VERSION 1.0
    QML_FILES
        qml/Main.qml
    SOURCES
        src/app/AppController.h
        src/app/AppController.cpp
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
)

target_link_libraries(HeatControl
    PRIVATE
        Qt6::Quick
        Qt6::Network
)

if(BUILD_TESTING)
    qt_add_executable(HeatControlTests
        tests/tst_appcontroller.cpp
        tests/tst_appcontroller.h
        src/app/AppController.h
        src/app/AppController.cpp
        src/network/DeviceStatus.h
        src/network/IDeviceClient.h
        tests/FakeEsp32Client.h
        tests/FakeEsp32Client.cpp
    )

    target_include_directories(HeatControlTests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    target_link_libraries(HeatControlTests
        PRIVATE
            Qt6::Test
            Qt6::Network
            Qt6::Gui
    )

    add_test(NAME HeatControlTests COMMAND HeatControlTests)

    qt_add_executable(Esp32ClientTests
        tests/tst_esp32client.cpp
        tests/tst_esp32client.h
        src/network/DeviceStatus.h
        src/network/Esp32Client.h
        src/network/Esp32Client.cpp
        src/network/IDeviceClient.h
    )

    target_include_directories(Esp32ClientTests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    target_link_libraries(Esp32ClientTests
        PRIVATE
            Qt6::Test
            Qt6::Network
            Qt6::Gui
    )

    add_test(NAME Esp32ClientTests COMMAND Esp32ClientTests)
endif()
