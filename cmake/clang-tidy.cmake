# clang-tidy configuration
find_program(CLANG_TIDY_EXE NAMES "clang-tidy" REQUIRED)

# Create a target that runs clang-tidy
add_custom_target(
    clang-tidy
    COMMAND ${CLANG_TIDY_EXE}
    ${CMAKE_SOURCE_DIR}/include/*.hpp
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/tools/*.cpp
    ${CMAKE_SOURCE_DIR}/examples/*.cpp
    ${CMAKE_SOURCE_DIR}/bindings/*.cpp
    -p ${CMAKE_BINARY_DIR}
    --config-file=${CMAKE_SOURCE_DIR}/.clang-tidy
    COMMENT "Running clang-tidy"
    VERBATIM
)
