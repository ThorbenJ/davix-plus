


file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/build/html/")

if(ENABLE_HTML_DOCS)
  addDoxyGeneration("Doxyfile.in")
  add_custom_target(doc DEPENDS)
  add_dependencies(doc doxygen)

  SET( l_doc "${CMAKE_CURRENT_BINARY_DIR}/build/html/")
  install(DIRECTORY ${l_doc} DESTINATION ${DOC_INSTALL_DIR}/html)
endif(ENABLE_HTML_DOCS)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-get.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-get.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-put.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-put.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-ls.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-ls.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-http.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-http.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-mkdir.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-mkdir.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-rm.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-rm.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/davix-mv.1
        DESTINATION ${MAN_INSTALL_DIR}/man1/ RENAME davix+-mv.1)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/man/libdavix.3
        DESTINATION ${MAN_INSTALL_DIR}/man3/ RENAME libdavix+.3)


