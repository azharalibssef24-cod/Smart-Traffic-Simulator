cmake_minimum_required(VERSION 3.21)
project(SmartTraffic LANGUAGES C CXX)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Build this project inside Ubuntu Linux.")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
find_package(Threads REQUIRED)
find_package(OpenMP REQUIRED COMPONENTS C)
add_executable(traffic_backend
    backend/src/main.c backend/src/engine.c backend/src/process_manager.c
    backend/src/ipc.c backend/src/thread_manager.c backend/src/synchronization.c
    backend/src/resource_manager.c backend/src/statistics.c backend/src/traffic_queue.c
    backend/src/traffic_signal.c backend/src/vehicle.c backend/src/vehicle_generator.c)
target_include_directories(traffic_backend PRIVATE backend/include)
target_compile_definitions(traffic_backend PRIVATE _POSIX_C_SOURCE=200809L)
target_link_libraries(traffic_backend PRIVATE Threads::Threads OpenMP::OpenMP_C)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(traffic_gui gui/main.cpp gui/mainwindow.cpp gui/intersection.cpp)
target_link_libraries(traffic_gui PRIVATE Qt6::Widgets)
add_dependencies(traffic_gui traffic_backend)
enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME backend_integration COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_backend.py $<TARGET_FILE:traffic_backend>)
add_test(NAME gui_smoke COMMAND traffic_gui --smoke-test)
set_tests_properties(gui_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
