find_package(gz-gui 10.2.0 EXACT REQUIRED CONFIG)
find_package(gz-plugin REQUIRED CONFIG COMPONENTS register)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick LinguistTools)

set(catalog "${CMAKE_CURRENT_BINARY_DIR}/gazebo_zh_CN.qm")
add_custom_command(
  OUTPUT "${catalog}"
  COMMAND Qt6::lrelease "${CMAKE_CURRENT_SOURCE_DIR}/gazebo_zh_CN.ts" -qm "${catalog}"
  DEPENDS gazebo_zh_CN.ts Qt6::lrelease
  VERBATIM
)

add_library(GazeboZhCn SHARED GazeboZhCn.cc)
target_compile_features(GazeboZhCn PRIVATE cxx_std_17)
target_link_libraries(GazeboZhCn PRIVATE
  gz-gui::gz-gui gz-plugin::register Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick
)
qt_add_resources(GazeboZhCn "gazebo_zh_cn"
  PREFIX "/GazeboZhCn"
  BASE "${CMAKE_CURRENT_BINARY_DIR}"
  FILES "${catalog}"
)
qt_add_resources(GazeboZhCn "gazebo_zh_cn_plugin"
  PREFIX "/GazeboZhCn"
  FILES GazeboZhCn.qml ui_strings_zh_CN.json
)

set_target_properties(GazeboZhCn PROPERTIES
  AUTOMOC ON
  INSTALL_RPATH "$ORIGIN/../../lib"
)
install(TARGETS GazeboZhCn LIBRARY DESTINATION zh-cn)
