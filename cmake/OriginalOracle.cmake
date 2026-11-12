include_guard(GLOBAL)

function(oda_add_original_oracle name probe script originals)
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    execute_process(COMMAND "${Python3_EXECUTABLE}" -c
        "import unicorn; assert unicorn.__version__ == '2.1.4'"
        RESULT_VARIABLE dependency_status ERROR_VARIABLE dependency_error)
    if(NOT dependency_status STREQUAL "0")
        message(FATAL_ERROR "Original-code oracle needs optional tests/requirements-original.txt in ${Python3_EXECUTABLE}: ${dependency_error}")
    endif()
    add_test(NAME "${name}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/${script}"
        --original-folder "${originals}" --manifest "${CMAKE_CURRENT_SOURCE_DIR}/assets/known-files.tsv"
        --probe "$<TARGET_FILE:${probe}>")
    set_tests_properties("${name}" PROPERTIES TIMEOUT 90)
endfunction()
