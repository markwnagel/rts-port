# Replacements for proprietary libraries and for the original TASM routines.
file(GLOB COMPAT_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
if(COMPAT_SOURCES)
  add_library(compat_impl STATIC ${COMPAT_SOURCES})
  target_link_libraries(compat_impl PUBLIC port_compat)
  target_link_libraries(port_compat INTERFACE compat_impl)
endif()
