if(WIN32)
  # The manifest makes UTF-8 the program's code page (file names, argv).
  set(cli_win_sources cuneiform.rc)
endif()
add_executable(cuneiform-cli cuneiform-cli.cpp ${cli_win_sources})
set_target_properties(cuneiform-cli PROPERTIES OUTPUT_NAME cuneiform)
find_package(Threads REQUIRED)
target_link_libraries(cuneiform-cli cuneiform rdoc ${cli_ext_libs} ${DL_LIB} Threads::Threads)
install_exe(cuneiform-cli)
