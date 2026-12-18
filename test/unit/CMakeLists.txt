#-------------------------------------------------------------------------------
# Make gtest / gmock available for all targets that need it
#-------------------------------------------------------------------------------
set(BUILD_SHARED_LIBS OFF)

add_definitions( -DTEST_VALID_CERT="${TEST_CRED_PATH}" -DTEST_VALID_CERT_PASS="${TEST_CRED_PASS}")

add_executable(davix-unit-tests
  ../drunk-server/DrunkServer.cpp

  auto-retry.cpp
  cache.cpp
  chrono.cpp
  config-parser.cpp
  content-provider.cpp
  context.cpp
  datetime.cpp
  errno-map.cpp
  iobuffmap-stage.cpp
  digest-extractor.cpp
  gcloud.cpp
  metalink-replica.cpp
  neon.cpp
  nextcloud-params.cpp
  nextcloud-stat.cpp
  nextcloud-utils.cpp
  posix-stat.cpp
  parser.cpp
  response-buffer.cpp
  session-factory.cpp
  session.cpp
  status.cpp
  testcert.cpp
  typeconv.cpp
  utils.cpp
  xml-parser.cpp
)

target_include_directories(davix-unit-tests PRIVATE
  ${PROJECT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${GTEST_INCLUDE_DIRS}
)

target_link_libraries(davix-unit-tests
  davix_tool_lib
  libdavix
  GTest::GTest
  GTest::Main
  ${CMAKE_THREAD_LIBS_INIT}
  ${LIBSSL_PKG_LIBRARIES}
)

add_test(unit-tests davix-unit-tests)

add_executable(davix-c-abi-test c-abi.c)
set_target_properties(davix-c-abi-test PROPERTIES
  LINKER_LANGUAGE CXX
  C_STANDARD 99
)
target_include_directories(davix-c-abi-test PRIVATE
  ${PROJECT_SOURCE_DIR}/include/davix
)
target_link_libraries(davix-c-abi-test
  libdavix
  ${CMAKE_THREAD_LIBS_INIT}
)
add_test(c-abi-test davix-c-abi-test)
