# Eden Editor

A mission editor inside the game for Arma Reforger, inspired by the Arma 3 Eden Editor. Build a mission, press START and play it with friends.

**Features**

- Units, groups, vehicles, objects, waypoints, triggers, effects and markers.
- Search with previews, favourites and a filter by mod. Objects of other loaded mods appear too.
- Vehicle crews that stay inside or get out, by order or by trigger.
- Custom soldiers: choose their equipment and offer them to players in a box.
- Live editing while the mission runs. STOP returns to how it was at the start.
- Several editors at the same time.
- PLAY AS: try any unit you placed.
- Save, load and share missions. Sample mission included.
- English and Spanish.

**How to start**

1. Start the "Eden Editor" scenario.
2. Place a spawn point (SYSTEMS tab) and build your mission.
3. Press START to play and STOP to edit again.

**Multiplayer**

- Hosted game: the host edits and chooses who else can (EDITORS button).
- Dedicated server: logged in admins edit.

**License:** [Arma Public License (APL)](https://www.bohemia.net/community/licenses/arma-public-license). You may modify and share this mod if you credit the author. Selling it or any other commercial use is not allowed. See [LICENSE](LICENSE).

Unofficial fan project, not affiliated with Bohemia Interactive.

# Quick guide

In-game mission editor for Arma Reforger. Players download the mod from the Workshop, host the scenario **Eden Editor**, and the host edits, tests and plays the mission from inside the game. The Workbench is only needed by the author, once, to publish the mod.

## 1. Publish (once, by the mod author)

1. Open `EdenEditor.gproj` in the Arma Reforger Workbench.
2. Use **Publish Project**, sign in, fill in name, summary, preview image, tags and version, then publish.
3. To update: raise the version number and publish again. Players get the update automatically.

## 2. Edit a mission (host)

1. In the game, open **Workshop**, download and enable "Eden Editor".
2. Go to **Scenarios**, pick **Eden Editor**, and choose **Host** (set player count and password if you want).
3. You are the admin: only the host, and the players he allows (section 11), see the editor. Place units, vehicles, objects, triggers, effects and markers from the right panel.
   - Place at least one **spawn point** (SYSTEMS tab), otherwise players cannot join.
4. **SAVE** stores the mission under a name; **MISSIONS** loads, overwrites or deletes saves; **NEW** starts an empty one. **EXIT** (left end of the top bar) leaves the game.
   - Missions are stored in the host's profile folder (`EdenScenarios`), so they stay on your PC.
   - **Import a mission file:** copy the `.edn` file to `Documents/My Games/ArmaReforger/profile/EdenScenarios` (when you play from Workbench, `ArmaReforgerWorkbench` instead of `ArmaReforger`), open MISSIONS and press REFRESH. The file name can have letters without accents, digits, spaces, `_` and `-`, 32 at most.
   - **COPY MISSION** and **PASTE MISSION** do the same with the clipboard.
   - **SAMPLE MISSION** loads "Operation Red Smoke", a complete mission on Arland to play and to look at.
5. **LANG** switches the interface between English and Spanish.

## 3. Test it yourself: PLAY AS

1. Click a unit (or its group) in the viewport or in the ENTITIES list.
2. Press **PLAY AS**: the mission starts for you only and you take control of that unit. Friends keep waiting.
3. Press **Backspace** (or Esc) to return to the editor. Everything is restored as you placed it.

## 4. Play it with friends

1. Friends join the hosted server (Server Browser / friends list / direct IP). The mod downloads automatically. They wait until you start.
2. Press **START**. Everyone deploys on the mission's spawn points.
3. To play yourself as a normal soldier, press **JOIN**. Double-press **Backspace** to look around with the editor camera: the mission goes on, and your soldier stays where you left him, standing still (he can be hit). The first button of the bar is then **BACK TO SOLDIER** and puts you back in him. If he died, you appear on a spawn point again.
4. PLAY AS is switched off while the mission runs. **STOP** ends the mission for everybody: the players go back to the waiting screen, and appear again at the next START. It restores the editor state so you can keep editing. A trigger set to END MISSION also ends it.
5. While the mission runs, the admin can leave his soldier, go back to the editor and **keep editing**: add, move, change and delete anything. The players see it at once.
   - What you change is only for that run: STOP goes back to the mission as it was at START. REDO after STOP brings the changes back, and SAVE during the mission stores them.
   - LOAD, NEW, UNDO, REDO, PLAY AS and CLEAN MAP wait until STOP.
   - Artillery and explosions that you add during the mission wait for FIRE NOW or a trigger.
- A **Spawn Point (any faction)** puts the players on the side of the nearest soldiers (within 200 m, as placed in the editor). Without soldiers around it is BLUFOR. To choose the side yourself, right-click the spawn point, FACTION.
- **Right-click an object in the list on the left** to take the camera to it.

## 5. Ambushes and equipment

- **Hidden units:** place a trigger and open its window (EDIT...). Under **REVEAL UNITS** press PICK IN VIEW and click the units or groups that must stay hidden. They vanish when the mission starts and appear where you placed them when the trigger fires. Picking one unit of a group takes the whole group.
- **Equipment in props:** select a prop (crate, box) and press EQUIPMENT... (or right-click, EQUIPMENT...). Search the catalog, click an item to add it (once; X removes it). Arsenal boxes offer exactly the listed items, unlimited and free of supplies, for every player; other props get one of each item in their inventory when the mission starts. COPY LIST / PASTE LIST move the list through the clipboard or profile/EdenEquipment.txt (one prefab per line). Props without an inventory ignore the list.

### Triggers that change the map, the spawn points and the hour

The button at the top of the trigger window opens its second page:

- **AT THE START**: a trigger that is OFF does nothing until another trigger switches it on. That is how triggers run in order. Spawn points and map markers have the same setting in their own windows.
- **SWITCH ON / SHOW** and **SWITCH OFF / HIDE**: spawn points, map markers and other triggers.
- **OBJECTIVE DONE**: the marker stays on the map, grey and with [OK].
- **HOUR** and **SPEED OF TIME**: set an hour, move it forward, stop the clock or make it run up to 60 times faster. STOP brings the hour of the mission back.
- A trigger of the type DESTROYED OBJECTS can also fire when less than 50, 30, 20 or 10 % of its list is left (MATCH).
- The title of a marker is always on the map. Its description is shown with the mouse over it.

### Spawn points

- With several spawn points switched on, the player chooses where to appear. Spawn points with the same name are one place. Who does not answer in 90 seconds appears on any of them.
- **APPEARS AS**, in the window of the spawn point: mark configured soldiers. With one, everybody appears with his equipment. With several, each player chooses. With none, they get the character of the spawn point.
- **AFTER DYING** (tab SYSTEMS): the player keeps the last equipment he took from a box, complete again. It goes before the equipment of the spawn point.
- **DIFFICULTY** (tab SYSTEMS): EASY, NORMAL, HARD or EXPERT. It changes how well the AI soldiers aim and how fast they notice somebody they can see, allies too. Right-click a unit or a group to give it its own difficulty.

### Before you start, and NEW

- START first lists what will probably not work, such as a trigger that nothing switches on. Click one to go there, or start anyway.
- A mission made on another map gives a warning when you paste or load it.
- NEW asks before it removes the mission.

### Effects and waypoints with a time

- An effect starts with the mission, unless a trigger launches it. In its window, STARTS can be changed to "only by hand or a trigger".
- Smoke lasts until the mission ends, or one grenade (about a minute): SMOKE LASTS in its window.
- Right click a waypoint, STAYS THERE: how long the group stays at Wait, Defend, Scout, Search and Destroy, Suppress, Observation Post, Smoke cover and Heal.
- **Smoke cover**: up to three soldiers throw smoke grenades at the point. They get one if they have none.
- **Heal**: the group treats the wounded of its side within 25 m, one every few seconds.
- **Attack**: the route goes on when no enemy is left within 80 m.

## 6. Finding objects, and objects of other mods

- The CREATE panel lists everything that can be placed: the objects of the game and those of **every other mod that is loaded**. Load the mods together with Eden Editor (in the game's mod list, or as dependencies of the project in Workbench). They are found automatically, whatever folders they use.
- **Show only some kinds:** the buttons above the ENTITIES list (UNITS, VEHICLES, TRIGGERS, SYSTEMS...) leave only those kinds in the list and as dots in the view. Press more than one to combine them, SHOW ALL to see everything again. The models stay on the map, and everything can be clicked while you pick something for a trigger.
- The search looks in every category and mod at once, also in file names. Several words narrow it down.
- **MOD** shows only one mod. **FAVOUR.** and **RECENT** show your favourites and what you placed last. They are kept between sessions.
- Point at an entry to see it in 3D below the list, with its name, mod and file. The mouse wheel over the picture zooms.
- Hold **Shift** while placing to place several copies.
- A mission that uses a mod needs that mod to be loaded, on the PC of every player and on the server too. When it is missing, its objects are kept in the save and marked "mod not loaded".

- **Spanish names:** with LANG: ES the names of the objects are shown in Spanish, also those of the mods, and the search finds them in both languages. The editor puts them together from a word list (`EDN_WordsData.c`), so a word that is not in it stays in English.

## 7. Crews and passengers

- Drop a unit **or a whole group** on a vehicle to seat it. They stay in their seats when you move, turn, copy or save the vehicle.
- Select a vehicle to add driver and gunners, or fill all its seats. **CREW** says what they do in combat:

| Setting | In combat |
| --- | --- |
| STAY INSIDE (normal) | They stop and fight from the vehicle. They leave it only when it burns or cannot move |
| NEVER LEAVE | Nobody gets out, and the driver keeps following his waypoints under fire |
| ONLY SOLDIERS GET OUT | The vehicle stops, the passengers get out, and driver and gunners drive on along their waypoints |
| AI DECIDES | What the game does without this mod |

- A gunner only fires at what he can see: end the route of an armoured vehicle where it has a clear view of the enemy. At night he notices enemies who do not shoot only from close by. For an assault use NEVER LEAVE, which drives on while the gunner fires; STAY INSIDE stops at the first contact.
- Select a soldier or group to choose the **SEAT** and to override the vehicle: STAY INSIDE or GET OUT IN COMBAT.
- **With a trigger:** open the trigger window and press PICK VEHICLES IN VIEW under **SOLDIERS GET OUT**. When it fires, the passengers of those vehicles get out, whatever their settings say. Driver and gunners stay. Change **WHO: THE PASSENGERS** to **EVERYBODY** and driver and gunners get out too: the vehicle stays there, and its crew forgets the route and fights on foot.
- Soldiers who got out are a group of their own from then on, and fight on foot. They do not follow the waypoints of the vehicle.

### Units that get in when a trigger fires

1. Place a trigger, open its window (EDIT...) and, under **UNITS GET IN**, press PICK UNITS AND VEHICLE.
2. Click the vehicle, and the units or groups that must get into it. Click empty ground when done.
3. When the trigger fires, the vehicle stops and waits for them. When all are inside, it goes on with its waypoints. Soldiers without a free seat stay outside.
4. A whole group keeps its waypoints: it gets in first and then drives, if one of them is the driver.

## 8. Configured soldiers

1. Press **SOLDIERS** in the top bar, then NEW. Choose the character, and then what he wears, his weapons and the extra things he carries. The picture shows the result. A new weapon brings its own magazines.
2. **PLACE ON THE MAP** places him as a unit. Right-click a unit already placed: CONFIGURED SOLDIER changes it into one of the list, and CHANGE HIS EQUIPMENT... makes a new configured soldier from it.
3. **PLACE THIS BOX ON THE MAP** (green bar of the window) puts a box that offers every configured soldier. Press **BOX** to choose its type: arsenal boxes, wooden crates, plastic crates in several colours, or the boxes of a mod. For a box that is already placed, the same button changes its type and keeps what it offers.
   To set it by hand:
3. **For the players:** right-click a box (any object works) and choose SOLDIERS IN THE BOX. Mark which ones the box offers and what can be done with them: TAKE THE EQUIPMENT, SOLDIER JOINS THE PLAYER, or both.
4. In the game the player goes to the box and uses **Configured soldiers**. The soldiers who join follow him (12 at most).
   - The button next to the search shows only the things of one mod. Drag the picture with the mouse to turn the soldier.
   - SOLDIER JOINS THE PLAYER is off for a new box. Switch it on in the green bar of the box if the players may take the soldier with them.
5. The soldiers are saved with the mission, 22 at most. **EXPORT / IMPORT** also keeps them in files of their own, to use them in other missions or to send them to somebody:
   - EXPORT ALL and EXPORT THE CHOSEN ONE write `profile/EdenSoldiers/<name>.txt` on the PC of the one who edits. Copy a file into that folder and it appears in the list.
   - COPY ALL AS TEXT and PASTE SOLDIERS do the same with the clipboard.
   - Importing adds soldiers and never changes the ones there are. One that is already there is not repeated.

### Your own groups

1. Press **SOLDIERS**, then the tab **GROUPS**, then NEW. Give the group a name.
2. Click soldiers in the list on the right: MY SOLDIERS has the configured ones, ALL CHARACTERS the ones of the game and the mods. The first one is the leader. UP moves a soldier forward, **+** adds another one like him, **-** takes him out. Up to 16 soldiers. EQUIPMENT opens the equipment of that soldier. A plain character becomes a configured soldier of the group first. Changes to a configured soldier count wherever he is used.
3. Place it with PLACE ON THE MAP, or from **CREATE > GROUPS > MY GROUPS**. Its units are placed as one group: give a waypoint to one of them and all of them go.
4. A group that is already placed does not change when you change the list, and the window warns about it: delete it and place it again. Its soldiers do show the changes of their equipment.
5. Groups are saved with the mission. EXPORT / IMPORT takes them along with their soldiers.

## 9. Keys

Ctrl+Z undo, Ctrl+Y redo, Ctrl+D copy, F go to the selection, Tab / Shift+Tab next / previous linked object, L lines, Delete remove. Every one of them is also on a button.

**Linked objects.** Selecting an object moves the ENTITIES list to it. LINKED TO, at the bottom left, shows its waypoints, triggers, vehicle, crew and group mates, which also have an orange mark in the list. Click one to go there, or walk through all of them with Tab. The LINES button above the list shows all the lines between linked objects, only those of the selection, or none.

**Waypoints of a vehicle.** Select the vehicle and place the waypoint, or click the vehicle with LINK WP: its driver gets the order. A vehicle without a driver needs one first (DRIVER + GUNNERS).

## 10. Dedicated server

1. Add the mod and the scenario `{26EA74B740C039F1}Missions/EdenMission.conf` to the server config.
2. Join the server and log in as an admin (`#login <password>`, or list your id under `admins` in the config). The editor opens on your screen; everyone else waits.
3. You edit on your own PC. START, JOIN, PLAY AS and STOP send the mission to the server, which builds and runs it. Saved missions stay on your PC.
4. While the mission runs, the units you see are the server's; your own preview is put away until STOP.
5. **CLEAN MAP** (top bar) removes what old runs left on the server's map (units, groups, waypoints, effects, vehicles). The server also does it once, 20 seconds after it starts, because it saves and reloads the world.

## 11. Hour of the mission

- Tab **SYSTEMS**, at the top: MAP, DAWN, DAY, DUSK, NIGHT, and steps of 1 hour and 15 minutes. MAP leaves the hour of the map as it is.
- The hour is the same while you edit and while the mission runs. START and STOP do not change it. It stays until an editor sets another one, also during the mission.
- **CLOCK RUNS** decides if time passes. It is off at first. **SPEED OF TIME** makes it pass faster.
- The hour is saved with the mission, goes through UNDO, and is the same for every editor and player.

## 12. Editing with several people

- **Dedicated server:** every logged in admin edits the same mission. The server keeps it, so who comes in later gets it, and it is still there after a lost connection. It is lost when the server restarts: SAVE it.
- **Hosted game:** press **EDITORS** in the top bar and switch **CAN EDIT** on for the players that may edit with you.
- Everybody sees the changes of the others, while editing and during the mission. The name and the camera of the others are drawn in the world, and GO TO in the EDITORS window takes you there.
- What somebody has selected has a ring with his name. The others cannot select, move or delete it until he lets go, or does nothing for two minutes. Who needs it anyway clicks it a second time and takes it.
- UNDO and REDO only touch your own changes. What somebody else changed after you stays as it is.
- START, STOP, NEW and LOAD count for everybody. NEW and LOAD ask first when somebody else is editing. JOIN and PLAY AS are only for you.
- SAVE writes the file on your own computer.

## Verified and not verified

- Several editors, 2026-12-27: tested as host, with a dedicated server and as a guest, with one real client at a time and a simulated second editor. Two real computers at the same time were not tested.
- Verified in Workbench (single player host): editor opens, SAVE/MISSIONS/START/STOP buttons, JOIN spawns the host as a soldier on the spawn point.
- Verified on 2026-12-26 with automatic tests in the game (single player host): crews when moving, saving, loading and in combat, the four CREW settings, the trigger that lets soldiers out, a squad of nine in a truck, the list with the Rally DLC and with a test mod, undo and redo, and the interface in both languages.
- Verified on 2026-12-26 on one PC with the official dedicated server program and one player at a time: editing as an admin, START, JOIN and STOP, all 195 vehicles of the list at once, crews, soldiers that get out and units that get in by trigger, boxes with configured soldiers (equipment and joining), and a normal player who joins a mission that is already running.
- Not tested: two or more players at the same time (the local test server only lets one in), helicopters that drop or pick up soldiers, the keys of section 9, big mods from the Workshop, and effects and markers with several players.
- Not tested: publishing to the Workshop, the scenario appearing in the in-game Scenarios list, and a listen server hosted by a player.
