# Add another map

Every map is a small project of its own. It only has the world and the scenario, and takes the editor from the mod Eden Editor. `EdenEditorEveron` is the example to copy. No script has to be changed.

This guide uses Kolguyev, which the files of the game call `Cain`.

## 1. Copy the example

Copy the folder `EdenEditorEveron` to `EdenEditorKolguyev`, next to the others. Delete `resourceDatabase.rdb` in the copy: the Workbench writes it again. Then rename:

| From | To |
| --- | --- |
| `EdenEditorEveron.gproj` | `EdenEditorKolguyev.gproj` |
| `edeneveron.ent` | `edenkolguyev.ent` |
| `edeneveron.ent.meta` | `edenkolguyev.ent.meta` |
| `edeneveron_Layers` | `edenkolguyev_Layers` |
| `Missions/EdenEveronMission.conf` | `Missions/EdenKolguyevMission.conf` |
| `Missions/EdenEveronMission.conf.meta` | `Missions/EdenKolguyevMission.conf.meta` |

To keep the project in this repository, add its folder to the `.gitignore` of the root too.

The folder of the layers must have the name of the world plus `_Layers`.

## 2. Give it its own ids

Two projects with the same id cannot be loaded together. Make three new ids of 16 characters in PowerShell:

```powershell
1..3 | ForEach-Object { [guid]::NewGuid().ToString('N').Substring(0,16).ToUpper() }
```

Close the Workbench and open the files with a text editor. Replace each old id **everywhere** in the new folder:

| Id of | Old id | Where it is |
| --- | --- | --- |
| The project | `89276E9C29F94792` | `.gproj` |
| The world | `048B5ADE0FC041FB` | `edenkolguyev.ent.meta` and the mission `.conf` |
| The scenario | `AC3ABF6ED63D4E88` | the mission `.conf.meta` |

In the same files, change the names too: `ID` and `TITLE` in the `.gproj`, the file names after each id, and `m_sName` in the mission. Leave the two ids under `Dependencies` as they are: they are the game and Eden Editor.

## 3. Choose the map

Three files of the game change: the terrain, the settings of the AI and its two navigation files. Without the right navigation files, soldiers and vehicles do not find their way.

| Map | Terrain (`.ent` of the new project) |
| --- | --- |
| Arland | `{A9806AF617972E97}worlds/Arland/Arland.ent` |
| Everon | `{853E92315D1D9EFE}worlds/Eden/Eden.ent` |
| Kolguyev | `{1EA95DAE3230BEB0}worlds/Cain/Cain.ent` |

| Map | Prefab of `AIWorld1` (`default.layer`) |
| --- | --- |
| Arland | `{01DC74137CFDDB6A}Prefabs/AI/SCR_AIWorld_Arland.et` |
| Everon | `{70CCCF16487C927F}Prefabs/AI/SCR_AIWorld_Eden.et` |
| Kolguyev | `{672531FAC0834C06}Prefabs/AI/SCR_AIWorld_Cain.et` |

| Map | The two `NavmeshFile` lines (`default.layer`), soldiers first and vehicles second |
| --- | --- |
| Arland | `{D8EF7131FB31AF97}worlds/GameMaster/Navmeshes/GM_Arland.nmn`<br>`{A0AEEB1E7EF474FA}worlds/GameMaster/Navmeshes/GM_Arland_vehicles.nmn` |
| Everon | `{AD5F99CD7C59D5E0}worlds/GameMaster/Navmeshes/GM_Eden.nmn`<br>`{C35ECF3276824654}worlds/GameMaster/Navmeshes/GM_Eden_vehicles.nmn` |
| Kolguyev | `{ACBE49C3E71A9E65}worlds/GameMaster/Navmeshes/GM_Cain.nmn`<br>`{27D8B11BF4E78009}worlds/GameMaster/Navmeshes/GM_Cain_vehicles.nmn` |

**A map of another mod:** add the id of that mod under `Dependencies` in the `.gproj`. In the Resource Browser of the Workbench, find its terrain world, its AI world prefab and its `.nmn` files, right-click each one and copy its Resource GUID. A map without `.nmn` files loads, but the AI does not move well on it.

## 4. Set the start

At the top of `default.layer`:

| Line | Meaning |
| --- | --- |
| `m_vCameraStart 4800 0 11700` | Where the camera starts: x, height (not used) and z. Place any object in the World Editor to read the coordinates of a spot |
| `m_sMapName "Everon"` | Name of the map, without spaces. Its missions are saved in `profile/EdenScenarios_<name>` |
| `coords 6400 0 6400` | Place of the game mode. The middle of the map is fine |

Keep `Streamable Disabled` under `RplComponent`. Without it, on a large map the editor does not open for the admins of a dedicated server.

Do not leave `m_sMapName` empty: the missions would be mixed with those of Arland.

## 5. Check it

1. Add the new `.gproj` to the list of projects of the Workbench. Eden Editor must be there too.
2. Open the world, press Play and look at the camera and the ground.
3. Place a spawn point, a soldier and a vehicle with a driver. Give both a waypoint and press START: both must get there.
4. Try it on a dedicated server if you use one.

## 6. Publish

Publish Eden Editor first, then the project of the map.
