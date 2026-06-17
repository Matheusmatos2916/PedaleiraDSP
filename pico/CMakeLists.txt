cmake_minimum_required(VERSION 3.13)

project(pedaleira_pico_mock C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

add_executable(pedaleira_pico_mock
    main.c
    ../src/dsp.c
    ../src/distortion.c
    ../src/overdrive.c
    ../src/fuzz.c
    ../src/delay.c
    ../src/bitcrusher.c
    ../src/wav.c
)

target_include_directories(pedaleira_pico_mock PRIVATE
    ../include
    ${CMAKE_CURRENT_SOURCE_DIR}/mock_sdk/include
)

if (NOT MSVC)
    target_link_libraries(pedaleira_pico_mock PRIVATE m)
endif()
