# The referee of mixed jieqi (docs/rules.md): mixed_referee, and mixed_rules for tools/jieqi/mixed.py.
add_library(mixed_referee STATIC mixed/position.cpp mixed/chase.cpp mixed/game.cpp)
target_compile_features(mixed_referee PUBLIC cxx_std_20)
target_include_directories(mixed_referee PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(mixed_referee PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
add_library(mixed_rules SHARED mixed/c_api.cpp)
target_link_libraries(mixed_rules PRIVATE mixed_referee)
target_compile_definitions(mixed_rules PRIVATE MIXED_BUILD_DLL)
set_target_properties(mixed_rules PROPERTIES
    CXX_EXTENSIONS OFF
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(target mixed_referee mixed_rules)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(MIXED_REFEREE_SANITIZE AND NOT MSVC)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endif()
endforeach()
