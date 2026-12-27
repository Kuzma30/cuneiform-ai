
set(RELATIVE_DATADIR "share/cuneiform")
set(INSTALL_DATADIR "${CMAKE_INSTALL_PREFIX}/${RELATIVE_DATADIR}")

# The libraries go where the system looks for them: lib64 on Fedora and
# openSUSE, lib (or lib/<multiarch> under /usr) on Debian and Ubuntu.
include(GNUInstallDirs)
set(LIBDIR "${CMAKE_INSTALL_LIBDIR}")

# Outside the system's own folders (/usr/local, /opt, a home folder) the
# program and the libraries find each other by a relative RPATH, without
# ldconfig or LD_LIBRARY_PATH.
list(FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_FULL_LIBDIR}" _cf_system_libdir)
if(_cf_system_libdir EQUAL -1 AND NOT APPLE AND NOT WIN32)
    file(RELATIVE_PATH _cf_bin_to_lib "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_LIBDIR}")
    set(CMAKE_INSTALL_RPATH "$ORIGIN/${_cf_bin_to_lib}" "$ORIGIN")
endif()

# Library versioning done as instructed in
# http://techbase.kde.org/index.php?title=Development/Tutorials/Creating_Libraries

macro(library_hook name)
  set_target_properties(${name} PROPERTIES VERSION ${CF_VERSION} SOVERSION ${ABI_VERSION})
  install(
    TARGETS "${name}"
    ARCHIVE DESTINATION ${LIBDIR}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION ${LIBDIR}
  )
endmacro()

macro(install_exe name)
  install(
    TARGETS "${name}"
    RUNTIME DESTINATION bin
  )
endmacro()
