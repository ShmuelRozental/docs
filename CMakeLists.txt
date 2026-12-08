# Phoenix (.phx) GDAL driver as an out-of-tree plugin: gdal_Phoenix.so in <prefix>/lib/gdalplugins.
# Needs an installed GDAL (CMake package) and the Phoenix libraries (libPhoenix, libPhoenixReader).
cmake_minimum_required(VERSION 3.16)
project(gdal_phoenix_plugin CXX)

find_package(GDAL CONFIG REQUIRED)
find_library(PHOENIX_READER_LIB PhoenixReader REQUIRED)
find_library(PHOENIX_LIB Phoenix REQUIRED)

add_library(gdal_Phoenix MODULE phoenixdataset.cpp)
set_target_properties(gdal_Phoenix PROPERTIES PREFIX "" CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_link_libraries(gdal_Phoenix PRIVATE GDAL::GDAL ${PHOENIX_READER_LIB} ${PHOENIX_LIB})

install(TARGETS gdal_Phoenix LIBRARY DESTINATION lib/gdalplugins)
