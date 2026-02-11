# Fake Boost Config for header-only Boost 1.87.0
set(Boost_FOUND TRUE)
set(Boost_VERSION "108700")
set(Boost_VERSION_STRING "1.87.0")
set(Boost_MAJOR_VERSION 1)
set(Boost_MINOR_VERSION 87)
set(Boost_SUBMINOR_VERSION 0)
set(Boost_VERSION_MAJOR 1)
set(Boost_VERSION_MINOR 87)
set(Boost_VERSION_PATCH 0)
set(Boost_VERSION_COUNT 3)
set(Boost_INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}")
set(Boost_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(Boost_LIBRARY_DIRS "")
set(Boost_LIBRARIES "")

# Create Boost::boost target
if(NOT TARGET Boost::boost)
    add_library(Boost::boost INTERFACE IMPORTED)
    set_target_properties(Boost::boost PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}"
    )
endif()

message(STATUS "Using fake Boost config: version ${Boost_VERSION_STRING}")
