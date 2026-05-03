add_executable(webserver_tests
    test_parser.cpp
    test_ring_buffer.cpp
)

target_link_libraries(webserver_tests PRIVATE webserver_lib)
add_test(NAME webserver_tests COMMAND webserver_tests)
