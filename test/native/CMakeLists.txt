cmake_minimum_required(VERSION 3.16)
project(router_dash_native_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../include)

enable_testing()

add_executable(test_signal_processing test_signal_processing.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/dsp/signal_processing.c)
target_link_libraries(test_signal_processing PRIVATE m)
add_test(NAME signal_processing COMMAND test_signal_processing)

add_executable(test_mikrotik_data test_mikrotik_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/data/mikrotik_data.c)
add_test(NAME mikrotik_data COMMAND test_mikrotik_data)

add_executable(test_mock_data test_mock_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/data/mock_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/data/mikrotik_data.c)
target_link_libraries(test_mock_data PRIVATE m)
add_test(NAME mock_data COMMAND test_mock_data)

add_executable(test_tls_policy test_tls_policy.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/net/tls_policy.c)
add_test(NAME tls_policy COMMAND test_tls_policy)

add_executable(test_api_codec test_api_codec.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/net/api_codec.c)
add_test(NAME api_codec COMMAND test_api_codec)
