# The referee of mixed jieqi (docs/rules.md): clownfish_referee, and clownfish_rules for tools/jieqi/clownfish.py.
add_library(clownfish_referee STATIC clownfish/position.cpp clownfish/chase.cpp clownfish/game.cpp)
target_compile_features(clownfish_referee PUBLIC cxx_std_20)
target_include_directories(clownfish_referee PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(clownfish_referee PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
add_library(clownfish_rules SHARED clownfish/c_api.cpp)
target_link_libraries(clownfish_rules PRIVATE clownfish_referee)
target_compile_definitions(clownfish_rules PRIVATE CLOWNFISH_BUILD_DLL)
set_target_properties(clownfish_rules PROPERTIES
    CXX_EXTENSIONS OFF
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(target clownfish_referee clownfish_rules)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(CLOWNFISH_REFEREE_SANITIZE AND NOT MSVC)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endif()
endforeach()
