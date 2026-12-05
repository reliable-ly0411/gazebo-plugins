/*
 * Copyright (C) 2019 Open Source Robotics Foundation
 * Modified for Gazebo Plugins: Tail Orbit menu entry and translatable menu labels.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
*/
import QtQuick 2.0
import QtQuick.Controls 2.0
import GzSim 1.0 as GzSim

Item {
  Menu {
    id: menu
    transformOrigin: Menu.TopRight
    MenuItem {
      id: moveToMenu
      text: qsTr("Move To")
      onTriggered: context.OnRequest("move_to", context.entity)
    }
    MenuItem {
      id: followOptionsSubmenu
      text: qsTr("Follow Options >")
      MouseArea {
        id: followOptionsSubMouseArea
        anchors.fill: parent
        hoverEnabled: true
        onEntered: secondMenu.open()
      }
    }
    MenuItem {
      id: trackMenu
      text: qsTr("Track")
      onTriggered: context.OnRequest("track", context.entity)
    }
    MenuItem {
      id: removeMenu
      text: qsTr("Remove")
      onTriggered: context.OnRemove(context.entity, context.type)
    }
    MenuItem {
      id: copyMenu
      text: qsTr("Copy")
      onTriggered: context.OnRequest("copy", context.entity)
    }
    MenuItem {
      id: pasteMenu
      text: qsTr("Paste")
      // no data needs to be passed along to the paste request, so an empty
      // string is sent
      onTriggered: context.OnRequest("paste", "")
    }
    //   // cascading submenu only works in Qt 5.10+ on focal
    //   Menu {
    //     id: viewSubmenu
    //     title: "View"
    //     MenuItem {
    //       id: viewCollisionsMenu
    //       text: "Collisions"
    //       onTriggered: context.OnRequest("view_collisions", context.entity)
    //     }
    //   }
    // workaround for getting submenu's to work on bionic (< Qt 5.10)
    MenuItem {
      id: viewSubmenu
      text: qsTr("View >")
      MouseArea {
        id: viewSubMouseArea
        anchors.fill: parent
        hoverEnabled: true
        onEntered: thirdMenu.open()
      }
    }
  }
  Menu {
    id: secondMenu
    x: menu.x + menu.width
    y: menu.y + followOptionsSubmenu.y
    MenuItem {
      id: followMenu
      text: qsTr("Follow")
      onTriggered: {
        menu.close()
        context.OnRequest("follow", context.entity)
      }
    }
    MenuItem {
      id: followFreeLookMenu
      text: qsTr("Free Look")
      onTriggered: {
        menu.close()
        context.OnRequest("free_look", context.entity)
      }
    }
    MenuItem {
      id: followLookAtMenu
      text: qsTr("Look At")
      onTriggered: {
        menu.close()
        context.OnRequest("look_at", context.entity)
      }
    }
    MenuItem {
      text: qsTr("Tail Orbit")
      enabled: context.type === "model"
      onTriggered: {
        menu.close()
        context.OnRequest("tail_orbit", context.entity)
      }
    }
  }
  Menu {
    id: thirdMenu
    x: menu.x + menu.width
    y: menu.y + viewSubmenu.y
    MenuItem {
      id: viewCOMMenu
      text: qsTr("Center of Mass")
      onTriggered: {
        menu.close()
        context.OnRequest("view_com", context.entity)
      }
    }
    MenuItem {
      id: viewCollisionsMenu
      text: qsTr("Collisions")
      onTriggered: {
        menu.close()
        context.OnRequest("view_collisions", context.entity)
      }
    }
    MenuItem {
      id: viewInertiaMenu
      text: qsTr("Inertia")
      onTriggered: {
        menu.close()
        context.OnRequest("view_inertia", context.entity)
      }
    }
    MenuItem {
      id: viewJointsMenu
      text: qsTr("Joints")
      onTriggered: {
        menu.close()
        context.OnRequest("view_joints", context.entity)
      }
    }
    MenuItem {
      id: viewFramesMenu
      text: qsTr("Frames")
      onTriggered: {
        menu.close()
        context.OnRequest("view_frames", context.entity)
      }
    }
    MenuItem {
      id: viewTransparentMenu
      text: qsTr("Transparent")
      onTriggered: {
        menu.close()
        context.OnRequest("view_transparent", context.entity)
      }
    }
    MenuItem {
      id: viewWireframesMenu
      text: qsTr("Wireframe")
      onTriggered: {
        menu.close()
        context.OnRequest("view_wireframes", context.entity)
      }
    }
  }

  function open(_entity, _type) {
    context.entity = _entity
    context.type = _type
    moveToMenu.enabled = false
    followMenu.enabled = false
    followFreeLookMenu.enabled = false
    followLookAtMenu.enabled = false
    trackMenu.enabled = false
    removeMenu.enabled = false
    viewTransparentMenu.enabled = false;
    viewCOMMenu.enabled = false;
    viewInertiaMenu.enabled = false;
    viewJointsMenu.enabled = false;
    viewWireframesMenu.enabled = false;
    viewCollisionsMenu.enabled = false;
    viewFramesMenu.enabled = false;

    // enable / disable menu items
    if (context.type == "model" || context.type == "link" ||
        context.type == "visual" || context.type == "light" ||
        context.type == "performer")
    {
      moveToMenu.enabled = true
      followMenu.enabled = true
      followFreeLookMenu.enabled = true
      if (context.followingTarget)
      {
        followLookAtMenu.enabled = true
      }
      trackMenu.enabled = true
    }

    if (context.type == "model" || context.type == "light")
    {
      removeMenu.enabled = true
    }

    if (context.type == "model" || context.type == "link")
    {
      viewTransparentMenu.enabled = true;
      viewCOMMenu.enabled = true;
      viewInertiaMenu.enabled = true;
      viewWireframesMenu.enabled = true;
      viewCollisionsMenu.enabled = true;
    }

    if (context.type == "model")
    {
      viewJointsMenu.enabled = true;
    }

    // TODO(chapulina) Support collision, sensor, etc.
    if (context.type == "model" || context.type == "link" ||
        context.type == "visual")
    {
      viewFramesMenu.enabled = true
    }

    menu.popup()
  }

  GzSim.EntityContextMenuItem {
    id: context
    property string entity
    property string type
  }
}
