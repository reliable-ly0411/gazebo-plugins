cmake_minimum_required(VERSION 3.22)
project(JettyTailOrbit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(gz-gui 10.2.0 EXACT REQUIRED CONFIG)
find_package(gz-rendering REQUIRED CONFIG)
find_package(gz-sim-gui 10.7.0 EXACT REQUIRED CONFIG)
find_package(gz-transport REQUIRED CONFIG)
find_package(Qt6 REQUIRED COMPONENTS Core Qml Quick)

# The original QML module name is shared by the entity tree and the 3D view.
add_library(EntityContextMenu MODULE
  EntityContextMenu.cc
  EntityContextMenu.hh
  EntityContextMenu.qrc
  TailOrbit.cc
  TailOrbit.hh
)
target_link_libraries(EntityContextMenu PRIVATE
  gz-gui::gz-gui gz-rendering::gz-rendering gz-sim::gz-sim-gui gz-transport::gz-transport
  Qt6::Core Qt6::Qml Qt6::Quick
)

set_target_properties(EntityContextMenu PROPERTIES
  INSTALL_RPATH "$ORIGIN/../../../.."
)
install(TARGETS EntityContextMenu LIBRARY DESTINATION tail-orbit)
