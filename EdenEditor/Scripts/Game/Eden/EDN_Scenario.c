// Own entity model of the scenario being edited (no Game Master / editor dependency).
// Every placed object is an EDN_Item (prefab, position, yaw, live entity). The model is the source
// of truth: moving / rotating / STOP respawn the entity from it, SAVE / LOAD serialise it.
//
// EDIT: entities are spawned with their AI switched off (frozen) and drawn with a marker.
// PLAY: AI is switched on, editor groups become real AI groups, waypoints are handed to them.
// STOP: everything is respawned from the model, frozen again.

enum EDN_ECat
{
	UNIT,
	GROUP,
	VEHICLE,
	OBJECT,
	WAYPOINT,
	SYSTEM,
	TRIGGER,
	EFFECT,
	MARKER
}

class EDN_Item
{
	int m_iId;
	ResourceName m_sPrefab;
	string m_sLabel;
	int m_iCat;
	int m_iSide;		// 0 BLUFOR, 1 OPFOR, 2 INDFOR, 3 CIV, 4 none
	vector m_vPos;
	float m_fYaw;
	int m_iGroup;		// editor group (units only), 0 = ungrouped
	int m_iLink;		// waypoint: id of the unit / group it is assigned to; trigger: id of the waypoint it releases
	int m_iVehicle;		// units: id of the vehicle the unit sits in, 0 = on foot
	float m_fRadius = 25;	// triggers: radius in metres
	int m_iActivation;	// triggers: see EDN_Triggers.ActivationName; effects: 0 starts with the mission unless a trigger uses it, 1 only by a trigger or by hand
	int m_iEffect;		// triggers: see EDN_Triggers.EffectName
	int m_iMessage;		// triggers: index of the preset message
	bool m_bOnce = true;	// triggers: fire only once
	bool m_bFired;
	int m_iStance;		// units: 0 auto, 1 stand, 2 crouch, 3 prone
	int m_iSpeed;		// units: 0 auto, 1 walk, 2 run, 3 sprint
	int m_iBehavior;	// units: 0 fire at will, 1 return fire, 2 hold fire
	int m_iTarget;		// triggers: id of the watched object (activation "destroyed")
	string m_sLoadout;	// spawn points: character prefab the player spawns as, empty = random
	bool m_bDead;		// units: start the mission dead
	bool m_bLocked;		// vehicles: players cannot get in
	int m_iCrew;		// vehicles: when the AI crew may leave, see EDN_Crew (0 stays inside)
	int m_iSeat;		// units in a vehicle: wanted seat, see EDN_Crew (0 automatic)
	int m_iSkill;				// units, groups: how good they are, 0 = like the mission (see EDN_Skill)
	bool m_bDropAll;			// triggers: driver and gunners get out of them too
	ref array<int> m_aDrop = {};	// triggers: ids of the vehicles whose soldiers get out
	ref array<int> m_aBoard = {};	// triggers: ids of the units / groups that get into a vehicle
	int m_iBoardVehicle;	// triggers: and the vehicle
	int m_iClass;		// units: configured soldier it is (see EDN_Soldiers), 0 = as the prefab
	ref array<int> m_aOffer = {};	// props: configured soldiers the box offers to the players
	int m_iOfferUse = 1;	// props: 1 a player takes the equipment, 2 the soldier joins the player, 3 both
	bool m_bOff;			// spawn points, markers, triggers: switched off until a trigger switches them on (see EDN_State)
	ref array<int> m_aOn = {};		// triggers: what it switches on / shows
	ref array<int> m_aOff = {};		// triggers: what it switches off / removes
	ref array<int> m_aDone = {};	// triggers: markers of completed objectives
	int m_iHour;			// triggers: 0 leaves the hour alone, 1 sets it, 2 moves it on
	int m_iMinutes = 360;	// and the minutes, after midnight or to add
	int m_iClock;			// triggers: speed of time, 0 leaves it alone, -1 stops it
	int m_iLeft;			// "destroyed" triggers: fires when less than this percentage is left, 0 = see m_bAll
	int m_iMost;			// the most units of the list that were seen alive
	string m_sNote;			// markers: what is read with the mouse over it
	bool m_bMissing;	// its prefab could not be loaded (the mod is not active): kept so that saving does not lose it
	int m_iType;		// triggers: 0 area, 1 destruction of objects (no area)
	bool m_bAll;		// triggers: every watched unit / object must match, not just one
	float m_fDelay;		// triggers: seconds between the condition and the effects; waypoints: seconds they wait there (0 = as usual, -1 = for good); smoke: 0 lasts, 1 burns out
	string m_sText;		// triggers: custom message; markers: the text on the map
	int m_iFx;		// effects: kind (see EDN_Effects), markers: icon / colour
	int m_iCount;		// effects: number of shells
	ref array<int> m_aWatch = {};	// triggers: ids of the units / objects that trigger it
	ref array<int> m_aFx = {};		// triggers: ids of the effect items it launches
	ref array<int> m_aHide = {};	// triggers: ids of the units / groups hidden until it fires
	ref array<string> m_aLootPrefab = {};	// props: items put into the inventory when the mission starts
	ref array<int> m_aLootQty = {};
	bool m_bHeld;		// vehicles: the simulation is switched off while editing
	IEntity m_Entity;
	IEntity m_Running;	// the entity that already takes part in the running mission (another one was made since: it still has to join)
	vector m_vLive;		// editor client of a dedicated server: where the server says it is now
	bool m_bLive;
	bool m_bGone;		// the same: it is dead or destroyed
	AIGroup m_Route;	// waypoints: the group that got it for this run
	string m_sLootDone;	// props: the equipment that was put in when the mission started
	int m_iHoldTick;	// waypoints with a job of the editor: see EDN_Orders
	ref array<IEntity> m_aHeld = {};	// group items: members already frozen in edit mode
	ref array<vector> m_aHeldPos = {};	// and the place each one is held at
}

class EDN_Scenario
{
	protected static const string SAVE_DIR = "$profile:EdenScenarios";
	protected static const string LOOT_FILE = "$profile:EdenEquipment.txt";

	protected static ref array<ref EDN_Item> s_aItems = {};
	protected static ref array<int> s_aSel = {};
	protected static ref array<IEntity> s_aRuntime = {};
	protected static const int PARK_SIDE = 30;
	protected static const float PARK_STEP = 12;
	protected static int s_iParked;
	protected static ref map<IEntity, ref array<IEntity>> s_mPreview = new map<IEntity, ref array<IEntity>>();	// editor client of a dedicated server: members of a group preview
	protected static ref map<int, AIGroup> s_mGate = new map<int, AIGroup>();
	protected static ref map<int, ref array<int>> s_mFollow = new map<int, ref array<int>>();	// held waypoint -> later waypoints of the same route
	protected static ref map<string, string> s_mResolved = new map<string, string>();
	protected static bool s_bKeepIds;	// undo / redo: the objects keep their numbers
	protected static int s_iNextId = 1;
	protected static int s_iNextGroup = 1;
	protected static string s_sName;		// name the scenario was last saved / loaded under
	protected static bool s_bPlaying;
	protected static ref array<int> s_aHiddenOwner = {};
	protected static ref array<int> s_aRevealed = {};		// hidden items whose trigger already fired
	protected static ref array<EntityID> s_aUntracked = {};	// entities the server no longer saves
	protected static ref array<IEntity> s_aStale = {};
	protected static ref array<IEntity> s_aKeep = {};
	protected static ref array<IEntity> s_aHiddenEntity = {};
	protected static ref array<vector> s_aHiddenPos = {};
	protected static ref array<vector> s_aHiddenAngles = {};

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		return s_aItems.Count();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Item Get(int index)
	{
		return s_aItems[index];
	}

	//------------------------------------------------------------------------------------------------
	static bool IsPlaying()
	{
		return s_bPlaying;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Item Find(int id)
	{
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iId == id)
				return item;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Item FindByEntity(IEntity entity)
	{
		if (!entity)
			return null;

		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_Entity == entity)
				return item;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Item of a character: its own, or the group it belongs to.
	static EDN_Item FindUnit(IEntity unit)
	{
		EDN_Item own = FindByEntity(unit);
		if (own)
			return own;

		AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
		if (!control || !control.GetControlAIAgent())
			return null;
		return FindByEntity(control.GetControlAIAgent().GetParentGroup());
	}

	//------------------------------------------------------------------------------------------------
	static bool IsCycle(EDN_Item item)
	{
		if (!item || item.m_iCat != EDN_ECat.WAYPOINT)
			return false;

		string prefab = item.m_sPrefab;
		return prefab.Contains("Cycle");
	}

	//------------------------------------------------------------------------------------------------
	// Where the editor draws (and picks) the marker of an item. Crew of a vehicle all share its position,
	// so their markers are stacked above the vehicle where each one can be clicked.
	static vector MarkerPos(EDN_Item item)
	{
		if (item.m_iVehicle > 0)
		{
			EDN_Item vehicle = Find(item.m_iVehicle);
			if (vehicle)
			{
				int seat = 0;
				foreach (EDN_Item other : s_aItems)
				{
					if (other == item)
						break;
					if (other.m_iVehicle == item.m_iVehicle)
						seat++;
				}
				return At(vehicle) + Vector(0, 4.4 + seat * 0.65, 0);
			}
		}
		return At(item) + Vector(0, 2.4, 0);
	}

	//------------------------------------------------------------------------------------------------
	// Where an item is now: while the mission runs, units and vehicles are no longer where they were placed.
	static vector At(EDN_Item item)
	{
		if (!s_bPlaying || (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP && item.m_iCat != EDN_ECat.VEHICLE))
			return item.m_vPos;

		if (!Replication.IsServer())
		{
			if (item.m_bLive)
				return item.m_vLive;
			return item.m_vPos;
		}

		array<IEntity> units = {};
		GetUnits(item.m_Entity, units);
		if (units.IsEmpty() || s_aHiddenOwner.Find(item.m_iId) >= 0)
			return item.m_vPos;
		return units[0].GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDataOnly(EDN_Item item)
	{
		return item.m_iCat == EDN_ECat.TRIGGER || item.m_iCat == EDN_ECat.EFFECT || item.m_iCat == EDN_ECat.MARKER;
	}

	//------------------------------------------------------------------------------------------------
	static string StanceName(int value)
	{
		switch (value)
		{
			case 1: return "STAND";
			case 2: return "CROUCH";
			case 3: return "PRONE";
		}
		return "AUTO";
	}

	//------------------------------------------------------------------------------------------------
	static string SpeedName(int value)
	{
		switch (value)
		{
			case 1: return "WALK";
			case 2: return "RUN";
			case 3: return "SPRINT";
		}
		return "AUTO";
	}

	//------------------------------------------------------------------------------------------------
	static string BehaviorName(int value)
	{
		switch (value)
		{
			case 1: return "RETURN FIRE";
			case 2: return "HOLD FIRE";
		}
		return "FIRE AT WILL";
	}

	//------------------------------------------------------------------------------------------------
	static string FactionKeyOf(int side)
	{
		switch (side)
		{
			case 0: return "US";
			case 1: return "USSR";
			case 2: return "FIA";
			case 3: return "CIV";
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static string SideName(int side)
	{
		switch (side)
		{
			case 0: return "BLUFOR";
			case 1: return "OPFOR";
			case 2: return "INDFOR";
			case 3: return "CIVILIAN";
		}
		return "ANY FACTION";
	}

	//------------------------------------------------------------------------------------------------
	// Spawn point: which faction may deploy there (side 4 = any) and the live entity is updated.
	static void SetSpawnFaction(EDN_Item item, int side)
	{
		item.m_iSide = side;
		item.m_sLoadout = string.Empty;
		item.m_sLabel = "Spawn Point (" + SideName(side) + ")";
		ApplySpawnPoint(item);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ApplySpawnPoint(EDN_Item item)
	{
		SCR_SpawnPoint point = SCR_SpawnPoint.Cast(item.m_Entity);
		if (point)
			point.SetFactionKey(FactionKeyOf(item.m_iSide));
	}

	//------------------------------------------------------------------------------------------------
	// Unit / vehicle / object is dead or gone, or every member of a group is.
	static bool IsDestroyed(EDN_Item target)
	{
		if (!target)
			return false;
		if (!target.m_Entity)
			return true;

		array<IEntity> units = {};
		GetUnits(target.m_Entity, units);
		if (units.IsEmpty())
			return true;

		foreach (IEntity unit : units)
		{
			DamageManagerComponent damage = DamageManagerComponent.Cast(unit.FindComponent(DamageManagerComponent));
			if (!damage || damage.GetState() != EDamageState.DESTROYED)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Sections of the entity tree: 0-3 sides, 4 vehicles, 5 objects, 6 waypoints, 7 triggers, 8 systems.
	static int SectionOf(EDN_Item item)
	{
		if (item.m_iCat == EDN_ECat.UNIT || item.m_iCat == EDN_ECat.GROUP)
			return Math.ClampInt(item.m_iSide, 0, 3);
		if (item.m_iCat == EDN_ECat.VEHICLE)
			return 4;
		if (item.m_iCat == EDN_ECat.OBJECT)
			return 5;
		if (item.m_iCat == EDN_ECat.WAYPOINT)
			return 6;
		if (item.m_iCat == EDN_ECat.TRIGGER)
			return 7;
		if (item.m_iCat == EDN_ECat.EFFECT)
			return 8;
		if (item.m_iCat == EDN_ECat.MARKER)
			return 9;
		return 10;
	}

	//------------------------------------------------------------------------------------------------
	static string SectionName(int section)
	{
		switch (section)
		{
			case 0: return "BLUFOR";
			case 1: return "OPFOR";
			case 2: return "INDEPENDENT";
			case 3: return "CIVILIAN";
			case 4: return "VEHICLES";
			case 5: return "OBJECTS";
			case 6: return "WAYPOINTS";
			case 7: return "TRIGGERS";
			case 8: return "EFFECTS";
			case 9: return "MARKERS";
		}
		return "SYSTEMS";
	}

	//------------------------------------------------------------------------------------------------
	static int SectionColor(int section)
	{
		switch (section)
		{
			case 0: return ARGB(200, 70, 130, 255);
			case 1: return ARGB(200, 235, 70, 70);
			case 2: return ARGB(200, 70, 210, 100);
			case 3: return ARGB(200, 200, 100, 230);
			case 4: return ARGB(200, 200, 200, 200);
			case 5: return ARGB(200, 190, 140, 80);
			case 8: return ARGB(200, 255, 110, 20);
			case 9: return ARGB(200, 120, 255, 160);
			case 6: return ARGB(200, 255, 150, 30);
			case 7: return ARGB(200, 255, 235, 60);
		}
		return ARGB(200, 80, 220, 220);
	}

	//------------------------------------------------------------------------------------------------
	// Selection
	//------------------------------------------------------------------------------------------------
	static bool IsSelected(int id)
	{
		return s_aSel.Find(id) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	static int SelectedCount()
	{
		return s_aSel.Count();
	}

	//------------------------------------------------------------------------------------------------
	static void ClearSelection()
	{
		s_aSel.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void SelectOnly(int id)
	{
		s_aSel.Clear();
		if (id > 0 && EDN_Team.MayTake(id))
			s_aSel.Insert(id);
	}

	//------------------------------------------------------------------------------------------------
	static void Toggle(int id)
	{
		int index = s_aSel.Find(id);
		if (index >= 0)
			s_aSel.RemoveOrdered(index);
		else if (EDN_Team.MayTake(id))
			s_aSel.Insert(id);
	}

	//------------------------------------------------------------------------------------------------
	static void Deselect(int id)
	{
		int index = s_aSel.Find(id);
		if (index >= 0)
			s_aSel.RemoveOrdered(index);
	}

	//------------------------------------------------------------------------------------------------
	// The last selected object (the one the gizmo is drawn on).
	static EDN_Item GetPrimary()
	{
		if (s_aSel.IsEmpty())
			return null;

		return Find(s_aSel[s_aSel.Count() - 1]);
	}

	//------------------------------------------------------------------------------------------------
	static void GetSelectedItems(notnull array<EDN_Item> result)
	{
		foreach (int id : s_aSel)
		{
			EDN_Item item = Find(id);
			if (item)
				result.Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void SelectGroup(int group, bool add)
	{
		if (!add)
			s_aSel.Clear();

		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iGroup == group && s_aSel.Find(item.m_iId) < 0 && EDN_Team.MayTake(item.m_iId))
				s_aSel.Insert(item.m_iId);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Prefabs
	//------------------------------------------------------------------------------------------------
	// Plain "Prefabs/..." paths are turned into "{GUID}Prefabs/..." once.
	static ResourceName Resolve(string path)
	{
		string cached;
		if (s_mResolved.Find(path, cached))
			return cached;

		Resource res = EDN_Names.Load(path);
		if (!res || !res.IsValid())
		{
			Print("[EDEN] Resolve: cannot load prefab " + path, LogLevel.ERROR);
			return string.Empty;
		}

		string resolved = EDN_Names.Full(path);
		s_mResolved.Insert(path, resolved);
		return resolved;
	}

	//------------------------------------------------------------------------------------------------
	// Editor on a client of a hosted game: the host has the real objects and they are seen here, also while editing.
	static bool IsGuest()
	{
		if (Replication.IsServer())
			return false;

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		return mode && mode.IsSession() && !mode.IsDedicated();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Spawn(EDN_Item item)
	{
		// Triggers, effects and markers are pure data (drawn by the editor, evaluated while playing).
		if (IsDataOnly(item))
			return true;

		ResourceName prefab = item.m_sPrefab;
		if (item.m_iCat == EDN_ECat.WAYPOINT)
			prefab = EDN_Orders.EntityPrefab(item);

		Resource res = EDN_Names.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[EDEN] Spawn: cannot load prefab " + item.m_sPrefab, LogLevel.ERROR);
			return false;
		}

		// The mission runs on the server: it makes the real one, a preview here would be a second copy.
		if (!Replication.IsServer() && (s_bPlaying || IsGuest()))
			return true;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.AnglesToMatrix(Vector(item.m_fYaw, 0, 0), mat);
		mat[3] = item.m_vPos + Jitter();
		Math3D.MatrixCopy(mat, params.Transform);

		// An editor on a client of a dedicated server only previews the scenario: the server spawns the real one.
		if (Replication.IsServer())
			item.m_Entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		else
			item.m_Entity = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);

		if (!item.m_Entity)
		{
			Print("[EDEN] Spawn: failed for " + item.m_sPrefab, LogLevel.ERROR);
			return false;
		}

		item.m_bHeld = false;
		item.m_aHeld.Clear();
		item.m_aHeldPos.Clear();

		if (!Replication.IsServer() && item.m_iCat == EDN_ECat.GROUP)
			SpawnPreviewMembers(item);

		if (item.m_iCat == EDN_ECat.SYSTEM)
			ApplySpawnPoint(item);
		else if (item.m_iCat == EDN_ECat.WAYPOINT)
			EDN_Orders.Prepare(item);

		// Group members can appear a moment after the group itself, so freeze a little later.
		if (!s_bPlaying)
			GetGame().GetCallqueue().CallLater(Freeze, 400, false, item);

		if (item.m_iCat == EDN_ECat.VEHICLE && !s_bPlaying)
		{
			ApplyLive(item);
			HoldPhysics(item, true);
		}

		if (item.m_iClass > 0)
			EDN_Soldiers.QueueDress(item);

		if (item.m_iVehicle > 0)
			QueueSeat(item);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Seating starts in the next frame (the item has to be in the list) and is repeated until everybody sits:
	// the members of a group appear one after another.
	protected static void QueueSeat(EDN_Item item)
	{
		GetGame().GetCallqueue().CallLater(SeatNow, 0, false, item, 0);
	}

	//------------------------------------------------------------------------------------------------
	// Puts a unit, or every member of a group, into its vehicle.
	protected static void SeatNow(EDN_Item item, int attempt)
	{
		if (!item || !item.m_Entity || item.m_iVehicle <= 0 || s_aItems.Find(item) < 0)
			return;

		EDN_Item vehicle = Find(item.m_iVehicle);
		if (!vehicle)
		{
			item.m_iVehicle = 0;
			return;
		}

		array<IEntity> units = {};
		GetUnits(item.m_Entity, units);
		int waiting = 0;
		bool full = false;
		foreach (IEntity unit : units)
		{
			if (!vehicle.m_Entity || EDN_Crew.IsIn(unit, vehicle.m_Entity))
				continue;

			CompartmentAccessComponent access = EDN_Crew.AccessOf(unit);
			if (!access || access.IsGettingIn() || access.IsInCompartment() || EDN_Crew.IsOnItsWay(unit))
			{
				waiting++;
				continue;
			}

			BaseCompartmentSlot seat = EDN_Crew.FindSeat(vehicle.m_Entity, item.m_iSeat);
			if (!seat && item.m_iSeat != EDN_Crew.SEAT_AUTO)
				seat = EDN_Crew.FindSeat(vehicle.m_Entity, EDN_Crew.SEAT_AUTO);
			if (!seat)
			{
				full = true;
				continue;
			}

			// The seat can belong to a turret mounted on the vehicle: its owner is the one to enter.
			EDN_Crew.Claim(seat, unit);
			access.GetInVehicle(seat.GetOwner(), seat, true, -1, ECloseDoorAfterActions.INVALID, true);
			waiting++;
		}

		// The members of a group appear one by one during several seconds: wait for all of them.
		bool again = waiting > 0 || units.IsEmpty() || !vehicle.m_Entity;
		int limit = 40;
		if (item.m_iCat == EDN_ECat.GROUP)
		{
			limit = 200;
			array<ResourceName> members = {};
			EDN_Preview.GroupMembers(Resolve(item.m_sPrefab), members);
			if (units.Count() < members.Count() && !full)
				again = true;
		}
		// Seats can look taken for a moment, so a full vehicle is only believed after a while.
		if (full && waiting == 0 && limit > 40)
			limit = 40;
		if ((again || full) && attempt < limit)
		{
			GetGame().GetCallqueue().CallLater(SeatNow, 100, false, item, attempt + 1);
			return;
		}

		if (!full && waiting == 0)
		{
			Print(string.Format("[EDEN] Seated %1 in %2 (%3 tries)", item.m_iId, vehicle.m_iId, attempt + 1), LogLevel.NORMAL);
			return;
		}

		if (item.m_iCat == EDN_ECat.GROUP)
		{
			EDN_Interact.SetStatus(vehicle.m_sLabel + " has no seat for the whole group: the rest stays outside.");
			return;
		}

		item.m_iVehicle = 0;
		item.m_vPos = BesideVehicle(vehicle, 0);
		ApplyLive(item);
		EDN_Interact.SetStatus(vehicle.m_sLabel + " has no free seat.");
	}

	//------------------------------------------------------------------------------------------------
	// A place on the ground next to a vehicle.
	protected static vector BesideVehicle(EDN_Item vehicle, int index)
	{
		float rad = vehicle.m_fYaw / Math.RAD2DEG;
		vector right = Vector(Math.Cos(rad), 0, -Math.Sin(rad));
		vector back = Vector(-Math.Sin(rad), 0, -Math.Cos(rad));
		vector pos = At(vehicle) + right * 3.5 + back * (index * 1.2);
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	// Units of a vehicle step out next to it. With a vehicle selected, its whole crew does.
	static int GetOutSelected()
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);
		array<EDN_Item> leaving = {};
		foreach (EDN_Item item : items)
		{
			if (item.m_iVehicle > 0 && leaving.Find(item) < 0)
				leaving.Insert(item);

			if (item.m_iCat != EDN_ECat.VEHICLE)
				continue;

			foreach (EDN_Item crew : s_aItems)
			{
				if (crew.m_iVehicle == item.m_iId && leaving.Find(crew) < 0)
					leaving.Insert(crew);
			}
		}

		foreach (int i, EDN_Item unit : leaving)
		{
			EDN_Item vehicle = Find(unit.m_iVehicle);
			unit.m_iVehicle = 0;
			if (vehicle)
				unit.m_vPos = BesideVehicle(vehicle, i);
			Rebuild(unit);
		}
		return leaving.Count();
	}

	//------------------------------------------------------------------------------------------------
	// Puts units and groups into a vehicle.
	static int BoardVehicle(EDN_Item vehicle, notnull array<EDN_Item> units)
	{
		int count = 0;
		foreach (EDN_Item unit : units)
		{
			if (unit.m_iCat != EDN_ECat.UNIT && unit.m_iCat != EDN_ECat.GROUP)
				continue;

			bool inside = unit.m_iVehicle > 0;
			unit.m_iVehicle = vehicle.m_iId;
			unit.m_vPos = vehicle.m_vPos;
			unit.m_fYaw = vehicle.m_fYaw;
			if (inside || !unit.m_Entity)
				Respawn(unit);
			else
				QueueSeat(unit);
			count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	static int CrewCount(EDN_Item vehicle)
	{
		int count = 0;
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iVehicle != vehicle.m_iId)
				continue;

			array<IEntity> units = {};
			GetUnits(item.m_Entity, units);
			count += Math.Max(units.Count(), 1);
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	// Fills the free seats of a vehicle with soldiers of its side, all in one group.
	// everybody = false: only the driver and the gunners.
	static int FillCrew(EDN_Item vehicle, bool everybody)
	{
		if (!vehicle || vehicle.m_iCat != EDN_ECat.VEHICLE)
			return 0;

		// While the mission runs on a server there is no vehicle here: a copy far away tells which seats it has.
		IEntity car = vehicle.m_Entity;
		int taken = 0;
		if (!car && !Replication.IsServer() && (s_bPlaying || IsGuest()))
		{
			Resource carRes = EDN_Names.Load(vehicle.m_sPrefab);
			if (!carRes || !carRes.IsValid())
				return 0;

			EntitySpawnParams carParams = new EntitySpawnParams();
			carParams.TransformMode = ETransformMode.WORLD;
			vector carMat[4];
			Math3D.MatrixIdentity4(carMat);
			carMat[3] = ParkPosition() + Vector(12, 0, 12);
			Math3D.MatrixCopy(carMat, carParams.Transform);
			car = GetGame().SpawnEntityPrefabLocal(carRes, GetGame().GetWorld(), carParams);
			taken = CrewCount(vehicle);
		}
		if (!car)
			return 0;

		int side = vehicle.m_iSide;
		if (side < 0 || side > 3)
			side = SideOfEntity(car);

		int group = 0;
		foreach (EDN_Item mate : s_aItems)
		{
			if (mate.m_iVehicle == vehicle.m_iId && mate.m_iCat == EDN_ECat.UNIT)
			{
				group = mate.m_iGroup;
				if (group == 0)
				{
					group = s_iNextGroup++;
					mate.m_iGroup = group;
				}
				break;
			}
		}
		if (group == 0)
			group = s_iNextGroup++;

		array<BaseCompartmentSlot> seats = {};
		EDN_Crew.GetSeats(car, seats);
		int count = 0;
		foreach (BaseCompartmentSlot seat : seats)
		{
			int kind = EDN_Crew.KindOf(seat);
			if (!EDN_Crew.IsFree(seat) || (!everybody && kind == EDN_Crew.SEAT_CARGO))
				continue;
			if (taken > 0)
			{
				taken--;
				continue;
			}

			string label;
			string prefab;
			EDN_Palette.CrewPrefab(side, kind, vehicle.m_sPrefab, prefab, label);
			EDN_Item unit = new EDN_Item();
			unit.m_iId = s_iNextId++;
			unit.m_sPrefab = Resolve(prefab);
			unit.m_sLabel = label;
			unit.m_iCat = EDN_ECat.UNIT;
			unit.m_iSide = side;
			unit.m_vPos = vehicle.m_vPos;
			unit.m_fYaw = vehicle.m_fYaw;
			unit.m_iGroup = group;
			unit.m_iVehicle = vehicle.m_iId;
			unit.m_iSeat = kind;
			if (unit.m_sPrefab.IsEmpty() || !Spawn(unit))
				continue;

			s_aItems.Insert(unit);
			count++;
		}
		if (car != vehicle.m_Entity)
			DeleteEntity(car);
		CleanGroups();
		return count;
	}

	//------------------------------------------------------------------------------------------------
	// Side of an entity from its faction, BLUFOR when it has none.
	static int SideOfEntity(IEntity entity)
	{
		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(entity.FindComponent(FactionAffiliationComponent));
		if (!affiliation)
			return 0;

		Faction faction = affiliation.GetAffiliatedFaction();
		if (!faction)
			faction = affiliation.GetDefaultAffiliatedFaction();
		if (!faction)
			return 0;

		return Math.Max(SideOfKey(faction.GetFactionKey()), 0);
	}

	//------------------------------------------------------------------------------------------------
	// -1 = a faction that is none of the four sides.
	static int SideOfKey(string key)
	{
		for (int side = 0; side < 4; side++)
		{
			if (FactionKeyOf(side) == key)
				return side;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Edit mode: a vehicle keeps its collision but is not simulated, so it neither rolls away nor falls.
	protected static void HoldPhysics(EDN_Item item, bool hold)
	{
		if (!item.m_Entity)
			return;

		Physics physics = item.m_Entity.GetPhysics();
		if (!physics)
			return;

		physics.SetVelocity(vector.Zero);
		physics.SetAngularVelocity(vector.Zero);
		if (hold)
		{
			// Something that is fixed to the ground anyway stays as it is.
			if (physics.GetSimulationState() == SimulationState.SIMULATION)
			{
				item.m_bHeld = true;
				physics.ChangeSimulationState(SimulationState.COLLISION);
			}
			return;
		}

		if (!item.m_bHeld)
			return;

		item.m_bHeld = false;
		physics.ChangeSimulationState(SimulationState.SIMULATION);
		physics.SetActive(ActiveState.ACTIVE);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Despawn(EDN_Item item)
	{
		if (!item.m_Entity)
			return;

		// A group owns its members: delete them first.
		if (AIGroup.Cast(item.m_Entity))
		{
			array<IEntity> units = {};
			GetUnits(item.m_Entity, units);
			foreach (IEntity unit : units)
			{
				EDN_Crew.Eject(unit, ParkPosition());
				DeleteEntity(unit);
			}
		}

		// A seated soldier is part of his vehicle: he gets out first, or moving him away drags the vehicle along.
		if (item.m_iCat == EDN_ECat.UNIT)
			EDN_Crew.Eject(item.m_Entity, ParkPosition());

		DeleteEntity(item.m_Entity);
		s_mPreview.Remove(item.m_Entity);
		item.m_Entity = null;
	}

	//------------------------------------------------------------------------------------------------
	// A group copied on an editor client has no members (the server spawns them), so the preview creates them
	// from the group prefab's unit list, in a ring around the group.
	protected static void SpawnPreviewMembers(EDN_Item item)
	{
		Resource groupRes = EDN_Names.Load(item.m_sPrefab);
		if (!groupRes || !groupRes.IsValid())
			return;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(groupRes);
		if (!source)
			return;

		array<ResourceName> slots = {};
		source.Get("m_aUnitPrefabSlots", slots);

		array<IEntity> members = {};
		int count = slots.Count();
		for (int i = 0; i < count; i++)
		{
			Resource unitRes = EDN_Names.Load(slots[i]);
			if (!unitRes || !unitRes.IsValid())
				continue;

			float angle = Math.PI2 * i / Math.Max(count, 1);
			float px = item.m_vPos[0] + Math.Cos(angle) * 1.5;
			float pz = item.m_vPos[2] + Math.Sin(angle) * 1.5;

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			vector mat[4];
			Math3D.AnglesToMatrix(Vector(item.m_fYaw, 0, 0), mat);
			mat[3] = Vector(px, GetGame().GetWorld().GetSurfaceY(px, pz), pz);
			Math3D.MatrixCopy(mat, params.Transform);

			IEntity member = GetGame().SpawnEntityPrefabLocal(unitRes, GetGame().GetWorld(), params);
			if (member)
				members.Insert(member);
		}

		s_mPreview.Set(item.m_Entity, members);
		Print(string.Format("[EDEN] Group preview %1: %2 of %3 members", item.m_sLabel, members.Count(), count), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Entities are parked, not deleted, so a respawn at the same spot would get the same persistence id of its parked twin.
	protected static vector Jitter()
	{
		return Vector(Math.RandomFloat(-0.004, 0.004), 0, Math.RandomFloat(-0.004, 0.004));
	}

	//------------------------------------------------------------------------------------------------
	// The one place entities are removed. The game client and a hosted game park them far away at sea level (deleting
	// crashed them natively); a dedicated server deletes for real so that nothing piles up from stop to stop.
	static void DeleteEntity(IEntity entity)
	{
		if (!entity)
			return;

		Print(string.Format("[EDEN] remove %1", entity.ClassName()), LogLevel.NORMAL);

		// A parked spawn point must never be picked for a player.
		SCR_SpawnPoint point = SCR_SpawnPoint.Cast(entity);
		if (point && Replication.IsServer())
			point.SetSpawnPointEnabled_S(false);

		// A plain object that is only put away stays where it was on the machines of the other players.
		bool shared = entity.ClassName() == "GenericEntity" && Replication.IsServer() && Replication.IsRunning() && entity.FindComponent(RplComponent);
		if (shared || HasFixedSound(entity))
		{
			PersistenceSystem saves = PersistenceSystem.GetInstance();
			if (saves)
				saves.StopTracking(entity, true);
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			return;
		}
		Silence(entity);

		if (SCR_ChimeraCharacter.Cast(entity))
			SetAI(entity, false);
		TakeOwnership(entity);

		if (REAL_DELETE && System.IsConsoleApp())
		{
			RemoveForGood(entity);
			return;
		}

		// Moved first: an inactive entity is not moved on the other machines. Characters and vehicles stay active
		// (and harmless) so that their move reaches the players.
		ParkAt(entity);
		if (BaseGameEntity.Cast(entity))
		{
			SetDamage(entity, false);
			entity.ClearFlags(EntityFlags.VISIBLE, true);
			return;
		}

		entity.ClearFlags(EntityFlags.VISIBLE | EntityFlags.ACTIVE, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static ref map<string, bool> s_mFixedSound = new map<string, bool>();

	//------------------------------------------------------------------------------------------------
	// Generators, clocks, lamps...: their sound stays at the place where they were made, even when they are moved away.
	// Only deleting them ends it. Characters and vehicles do not have it.
	static bool HasFixedSound(IEntity entity)
	{
		if (!entity || BaseGameEntity.Cast(entity))
			return false;
		if (entity.GetPrefabData() && PrefabHasFixedSound(entity.GetPrefabData().GetPrefabName()))
			return true;

		IEntity child = entity.GetChildren();
		while (child)
		{
			if (HasFixedSound(child))
				return true;
			child = child.GetSibling();
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// The entity does not tell scripts about that component, its prefab does.
	protected static bool PrefabHasFixedSound(string prefab)
	{
		if (prefab.IsEmpty())
			return false;

		bool known;
		if (s_mFixedSound.Find(prefab, known))
			return known;

		Resource res = Resource.Load(prefab);
		IEntitySource source;
		if (res && res.IsValid())
			source = SCR_BaseContainerTools.FindEntitySource(res);
		for (int i = 0; source && i < source.GetComponentCount(); i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (component && component.GetClassName().Contains("StaticSoundComponent"))
				known = true;
		}
		s_mFixedSound.Insert(prefab, known);
		return known;
	}

	//------------------------------------------------------------------------------------------------
	static void Silence(IEntity entity)
	{
		array<Managed> sounds = {};
		entity.FindComponents(SndComponent, sounds);
		foreach (Managed found : sounds)
		{
			SndComponent sound = SndComponent.Cast(found);
			if (sound)
				sound.TerminateAll();
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			Silence(child);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	// DeleteRplEntity throws an unhandled exception on the dedicated server (player character), so it stays off.
	protected static const bool REAL_DELETE = false;

	//------------------------------------------------------------------------------------------------
	// Server: a player who controlled the entity still owns it, and on his machine it would neither move nor go away.
	static void TakeOwnership(IEntity entity)
	{
		if (!Replication.IsServer() || !entity)
			return;

		RplComponent rpl = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (rpl && !rpl.IsOwner())
			rpl.GiveExt(RplIdentity.Local(), false);
	}

	//------------------------------------------------------------------------------------------------
	// Dedicated server: the entity leaves the save and its group first, then it is deleted.
	protected static void RemoveForGood(IEntity entity)
	{
		PersistenceSystem system = PersistenceSystem.GetInstance();
		if (system)
			system.StopTracking(entity, true);

		LeaveGroup(entity);
		if (entity.FindComponent(RplComponent))
			RplComponent.DeleteRplEntity(entity, false);
		else
			delete entity;
	}

	//------------------------------------------------------------------------------------------------
	protected static void LeaveGroup(IEntity unit)
	{
		AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
		if (!control)
			return;

		AIAgent agent = control.GetControlAIAgent();
		if (!agent)
			return;

		AIGroup group = agent.GetParentGroup();
		if (group)
			group.RemoveAgent(agent);
	}

	//------------------------------------------------------------------------------------------------
	// Far away at sea level. SetOrigin does not move characters and vehicles on the other machines, Teleport does.
	// Everything gets a place of its own: a hundred soldiers and vehicles inside each other push all the time, and
	// that took the game from 60 to 10 pictures per second.
	protected static void ParkAt(IEntity entity)
	{
		if (s_iParked >= PARK_SIDE * PARK_SIDE)
			s_iParked = 0;
		int row = s_iParked / PARK_SIDE;
		float px = 5 + (s_iParked - row * PARK_SIDE) * PARK_STEP;
		float pz = 5 + row * PARK_STEP;
		s_iParked++;
		vector park = Vector(px, Math.Max(GetGame().GetWorld().GetSurfaceY(px, pz), 0) + 1, pz);
		BaseGameEntity body = BaseGameEntity.Cast(entity);
		if (body)
		{
			vector mat[4];
			Math3D.MatrixIdentity4(mat);
			mat[3] = park;
			body.Teleport(mat);
			return;
		}

		entity.SetOrigin(park);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Freeze(EDN_Item item)
	{
		if (s_bPlaying || !item || !item.m_Entity)
			return;

		SetAI(item.m_Entity, false);
		SetDamage(item.m_Entity, false);
	}

	//------------------------------------------------------------------------------------------------
	// Edit mode: units neither die from falling nor drift away from where they were put.
	static void SetDamage(IEntity entity, bool enabled)
	{
		array<IEntity> units = {};
		GetUnits(entity, units);
		foreach (IEntity unit : units)
		{
			DamageManagerComponent damage = DamageManagerComponent.Cast(unit.FindComponent(DamageManagerComponent));
			if (damage)
				damage.EnableDamageHandling(enabled);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void HoldUnits()
	{
		if (s_bPlaying)
			return;

		foreach (EDN_Item item : s_aItems)
		{
			if (!item.m_Entity)
				continue;

			if (AIGroup.Cast(item.m_Entity))
			{
				HoldGroupMembers(item);
				continue;
			}

			if (item.m_iCat == EDN_ECat.VEHICLE && vector.DistanceSq(item.m_Entity.GetOrigin(), item.m_vPos) > 0.01)
			{
				ApplyLive(item);
				HoldPhysics(item, true);
				continue;
			}

			if (item.m_iCat != EDN_ECat.UNIT || item.m_iVehicle > 0)
				continue;

			if (vector.DistanceSq(item.m_Entity.GetOrigin(), item.m_vPos) > 0.01)
				item.m_Entity.SetOrigin(item.m_vPos);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Members of a group prefab appear over several frames after the group. Every new member is frozen
	// the moment it exists and then kept where it was found.
	protected static void HoldGroupMembers(EDN_Item item)
	{
		array<IEntity> members = {};
		GetUnits(item.m_Entity, members);
		foreach (IEntity member : members)
		{
			int index = item.m_aHeld.Find(member);
			if (index < 0)
			{
				SetAI(member, false);
				SetDamage(member, false);
				item.m_aHeld.Insert(member);
				item.m_aHeldPos.Insert(member.GetOrigin());
				continue;
			}

			if (item.m_iVehicle > 0)
				continue;

			vector heldPos = item.m_aHeldPos[index];
			if (vector.DistanceSq(member.GetOrigin(), heldPos) > 0.01)
				member.SetOrigin(heldPos);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Characters of an item: the entity itself, or the members of a group.
	static void GetUnits(IEntity entity, notnull array<IEntity> units)
	{
		if (!entity)
			return;

		AIGroup group = AIGroup.Cast(entity);
		if (group)
		{
			array<AIAgent> agents = {};
			group.GetAgents(agents);
			foreach (AIAgent agent : agents)
			{
				IEntity unit = agent.GetControlledEntity();
				if (unit)
					units.Insert(unit);
			}

			array<IEntity> preview;
			if (units.IsEmpty() && s_mPreview.Find(entity, preview))
			{
				foreach (IEntity previewUnit : preview)
				{
					if (previewUnit)
						units.Insert(previewUnit);
				}
			}
			return;
		}

		units.Insert(entity);
	}

	//------------------------------------------------------------------------------------------------
	static void SetAI(IEntity entity, bool active)
	{
		array<IEntity> units = {};
		GetUnits(entity, units);
		foreach (IEntity unit : units)
		{
			AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
			if (!control)
				continue;

			if (active)
				control.ActivateAI();
			else
				control.DeactivateAI();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Another model for a prop: everything else about it stays.
	static bool SetModel(EDN_Item item, string prefab, string label)
	{
		ResourceName resolved = Resolve(prefab);
		if (!item || resolved.IsEmpty())
			return false;

		Despawn(item);
		item.m_sPrefab = resolved;
		item.m_sLabel = label;
		return Spawn(item);
	}

	//------------------------------------------------------------------------------------------------
	// Editing
	//------------------------------------------------------------------------------------------------
	static EDN_Item Place(string prefab, string label, int cat, int side, vector pos, float yaw)
	{
		ResourceName resolved = Resolve(prefab);
		if (resolved.IsEmpty())
			return null;

		EDN_Item item = new EDN_Item();
		item.m_iId = s_iNextId++;
		item.m_sPrefab = resolved;
		item.m_sLabel = label;
		item.m_iCat = cat;
		item.m_iSide = side;
		item.m_vPos = pos;
		item.m_fYaw = yaw;

		if (!Spawn(item))
			return null;

		s_aItems.Insert(item);
		Print(string.Format("[EDEN] Placed %1 %2 at %3 yaw %4", item.m_iId, label, pos, yaw), LogLevel.NORMAL);
		return item;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Item PlaceTrigger(string label, vector pos)
	{
		EDN_Item item = new EDN_Item();
		item.m_iId = s_iNextId++;
		item.m_sLabel = label;
		item.m_iCat = EDN_ECat.TRIGGER;
		item.m_iSide = 4;
		item.m_vPos = pos;
		item.m_iEffect = EDN_Triggers.EFFECT_MESSAGE;
		item.m_iMessage = 1;
		s_aItems.Insert(item);
		Print(string.Format("[EDEN] Placed trigger %1 at %2", item.m_iId, pos), LogLevel.NORMAL);
		return item;
	}

	//------------------------------------------------------------------------------------------------
	// Effect or marker item: kind = EDN_Effects kind / marker kind.
	static EDN_Item PlaceData(string label, int cat, int kind, vector pos)
	{
		if (cat == EDN_ECat.TRIGGER)
		{
			EDN_Item trigger = PlaceTrigger(label, pos);
			trigger.m_iType = kind;
			if (kind == 1)
				trigger.m_iActivation = 4;
			return trigger;
		}

		EDN_Item item = new EDN_Item();
		item.m_iId = s_iNextId++;
		item.m_sLabel = label;
		item.m_iCat = cat;
		item.m_iSide = 4;
		item.m_vPos = pos;
		item.m_iFx = kind;
		if (cat == EDN_ECat.EFFECT)
		{
			item.m_iCount = 6;
			item.m_fRadius = 40;
		}
		s_aItems.Insert(item);
		Print(string.Format("[EDEN] Placed %1 %2 at %3", cat, item.m_iId, pos), LogLevel.NORMAL);
		return item;
	}

	//------------------------------------------------------------------------------------------------
	// Moves the live entity to the place of the item (groups are only updated when the drag ends). The crew of a
	// vehicle is attached to it and moves along: nobody is respawned.
	static void ApplyLive(EDN_Item item)
	{
		if (!item || !item.m_Entity || AIGroup.Cast(item.m_Entity))
			return;

		// The place of a seated unit is its seat.
		if (item.m_iCat == EDN_ECat.UNIT && item.m_iVehicle > 0)
			return;

		// Characters and vehicles ignore SetAngles: they are moved with Teleport, like the game's own editor does.
		BaseGameEntity body = BaseGameEntity.Cast(item.m_Entity);
		if (body)
		{
			vector mat[4];
			GetTransform(item, mat);
			body.Teleport(mat);

			// Without this the vehicle keeps the speed it had and slides on after the move.
			Physics physics = body.GetPhysics();
			if (physics && item.m_iCat == EDN_ECat.VEHICLE)
			{
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}
			if (item.m_iCat == EDN_ECat.VEHICLE)
				SyncCrew(item);
			return;
		}

		item.m_Entity.SetAngles(Vector(0, item.m_fYaw, 0));
		item.m_Entity.SetOrigin(item.m_vPos);
	}

	//------------------------------------------------------------------------------------------------
	// Place and direction of an item. A vehicle on the ground follows the slope.
	protected static void GetTransform(EDN_Item item, out vector mat[4])
	{
		Math3D.AnglesToMatrix(Vector(item.m_fYaw, 0, 0), mat);
		mat[3] = item.m_vPos;
		if (item.m_iCat != EDN_ECat.VEHICLE)
			return;

		float ground = GetGame().GetWorld().GetSurfaceY(item.m_vPos[0], item.m_vPos[2]);
		if (Math.AbsFloat(item.m_vPos[1] - ground) < 0.3)
			SCR_TerrainHelper.OrientToTerrain(mat);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SyncCrew(EDN_Item vehicle)
	{
		foreach (EDN_Item crew : s_aItems)
		{
			if (crew.m_iVehicle != vehicle.m_iId)
				continue;

			crew.m_vPos = vehicle.m_vPos;
			crew.m_fYaw = vehicle.m_fYaw;
		}
	}

	//------------------------------------------------------------------------------------------------
	// After a drag only groups on foot and things with a fixed sound are made again; everything else is already where
	// it was dropped.
	static void Settle(EDN_Item item)
	{
		if (!item)
			return;

		if (item.m_iCat == EDN_ECat.GROUP && item.m_iVehicle <= 0)
			Rebuild(item);
		else if (item.m_iCat == EDN_ECat.OBJECT && HasFixedSound(item.m_Entity))
			Rebuild(item);
		else
			ApplyLive(item);
	}

	//------------------------------------------------------------------------------------------------
	// Name of a placed object in the language of the editor. A name that the user gave stays as it is.
	static string NameOf(EDN_Item item)
	{
		if (!item || item.m_iClass != 0 || item.m_iCat > EDN_ECat.OBJECT || !EDN_Lang.IsSpanish())
			return item.m_sLabel;

		int index = EDN_Palette.IndexOf(EDN_Palette.PathOf(item.m_sPrefab));
		if (index < 0 || EDN_Palette.GetLabel(index) != item.m_sLabel)
			return item.m_sLabel;
		return EDN_Palette.Shown(index);
	}

	//------------------------------------------------------------------------------------------------
	// Made again after a change of its settings. In a running mission it stays where it has got to.
	static void Respawn(EDN_Item item)
	{
		if (!item)
			return;

		vector placed = item.m_vPos;
		item.m_vPos = At(item);
		Rebuild(item);
		item.m_vPos = placed;
	}

	//------------------------------------------------------------------------------------------------
	static void Rebuild(EDN_Item item)
	{
		if (!item)
			return;
		if (s_bPlaying && item.m_iCat == EDN_ECat.WAYPOINT)
			TakeBack(item);

		// Occupants cannot survive their vehicle being deleted: respawn them with it.
		array<EDN_Item> occupants = {};
		if (item.m_iCat == EDN_ECat.VEHICLE)
		{
			foreach (EDN_Item other : s_aItems)
			{
				if (other.m_iVehicle == item.m_iId)
				{
					if (!s_bPlaying)
						other.m_vPos = item.m_vPos;
					occupants.Insert(other);
				}
			}
			foreach (EDN_Item occupant : occupants)
			{
				Despawn(occupant);
			}
		}

		Despawn(item);
		Spawn(item);

		foreach (EDN_Item seated : occupants)
		{
			Spawn(seated);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void RotateSelected(float deltaDeg)
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);
		foreach (EDN_Item item : items)
		{
			if (item.m_iVehicle > 0)
				continue;

			item.m_vPos = At(item);
			item.m_fYaw = Math.Repeat(item.m_fYaw + deltaDeg, 360);
			Settle(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemoveItem(EDN_Item item)
	{
		if (!item)
			return;

		int id = item.m_iId;
		int outside = 0;
		if (s_bPlaying)
			LeaveRun(item);
		ref EDN_Item keep = item;	// the list holds the only other reference

		// The crew leaves before the vehicle goes away.
		foreach (EDN_Item crew : s_aItems)
		{
			if (crew.m_iVehicle == id)
				Despawn(crew);
		}
		Despawn(item);
		s_aItems.RemoveItemOrdered(item);	// the order is the one of the waypoints

		foreach (EDN_Item other : s_aItems)
		{
			if (other.m_iLink == id)
				other.m_iLink = 0;
			if (other.m_iVehicle == id)
			{
				other.m_iVehicle = 0;
				other.m_vPos = BesideVehicle(item, outside);
				Rebuild(other);
				outside++;
			}
			if (other.m_iTarget == id)
				other.m_iTarget = 0;
			other.m_aWatch.RemoveItem(id);
			other.m_aFx.RemoveItem(id);
			other.m_aHide.RemoveItem(id);
			other.m_aDrop.RemoveItem(id);
			other.m_aBoard.RemoveItem(id);
			other.m_aOn.RemoveItem(id);
			other.m_aOff.RemoveItem(id);
			other.m_aDone.RemoveItem(id);
			if (other.m_iBoardVehicle == id)
				other.m_iBoardVehicle = 0;
		}
		int index = s_aSel.Find(id);
		if (index >= 0)
			s_aSel.RemoveOrdered(index);
	}

	//------------------------------------------------------------------------------------------------
	static int DeleteSelected()
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);
		foreach (EDN_Item item : items)
		{
			RemoveItem(item);
		}
		CleanGroups();
		return items.Count();
	}

	//------------------------------------------------------------------------------------------------
	static int DuplicateSelected()
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);

		map<int, int> groupMap = new map<int, int>();
		map<int, int> idMap = new map<int, int>();
		array<int> created = {};
		array<ref EDN_Item> copies = {};
		foreach (EDN_Item item : items)
		{
			EDN_Item copy = new EDN_Item();
			copy.m_iId = s_iNextId++;
			copy.m_sPrefab = item.m_sPrefab;
			copy.m_sLabel = item.m_sLabel;
			copy.m_iCat = item.m_iCat;
			copy.m_iSide = item.m_iSide;
			copy.m_vPos = item.m_vPos + Vector(3, 0, 3);
			copy.m_vPos[1] = GetGame().GetWorld().GetSurfaceY(copy.m_vPos[0], copy.m_vPos[2]);
			copy.m_fYaw = item.m_fYaw;
			copy.m_iLink = item.m_iLink;
			copy.m_iVehicle = item.m_iVehicle;
			copy.m_fRadius = item.m_fRadius;
			copy.m_iActivation = item.m_iActivation;
			copy.m_iEffect = item.m_iEffect;
			copy.m_iMessage = item.m_iMessage;
			copy.m_bOnce = item.m_bOnce;
			copy.m_iStance = item.m_iStance;
			copy.m_iSpeed = item.m_iSpeed;
			copy.m_iBehavior = item.m_iBehavior;
			copy.m_iTarget = item.m_iTarget;
			copy.m_sLoadout = item.m_sLoadout;
			copy.m_bDead = item.m_bDead;
			copy.m_bLocked = item.m_bLocked;
			copy.m_iCrew = item.m_iCrew;
			copy.m_iSeat = item.m_iSeat;
			copy.m_iType = item.m_iType;
			copy.m_bAll = item.m_bAll;
			copy.m_fDelay = item.m_fDelay;
			copy.m_sText = item.m_sText;
			copy.m_iFx = item.m_iFx;
			copy.m_iCount = item.m_iCount;
			copy.m_aWatch.Copy(item.m_aWatch);
			copy.m_aFx.Copy(item.m_aFx);
			copy.m_aHide.Copy(item.m_aHide);
			copy.m_aDrop.Copy(item.m_aDrop);
			copy.m_aBoard.Copy(item.m_aBoard);
			copy.m_iBoardVehicle = item.m_iBoardVehicle;
			copy.m_iClass = item.m_iClass;
			copy.m_aOffer.Copy(item.m_aOffer);
			copy.m_iOfferUse = item.m_iOfferUse;
			copy.m_bOff = item.m_bOff;
			copy.m_bDropAll = item.m_bDropAll;
			copy.m_iSkill = item.m_iSkill;
			copy.m_iHour = item.m_iHour;
			copy.m_iMinutes = item.m_iMinutes;
			copy.m_iClock = item.m_iClock;
			copy.m_iLeft = item.m_iLeft;
			copy.m_sNote = item.m_sNote;
			copy.m_aOn.Copy(item.m_aOn);
			copy.m_aOff.Copy(item.m_aOff);
			copy.m_aDone.Copy(item.m_aDone);
			copy.m_aLootPrefab.Copy(item.m_aLootPrefab);
			copy.m_aLootQty.Copy(item.m_aLootQty);
			idMap.Insert(item.m_iId, copy.m_iId);
			copies.Insert(copy);

			if (item.m_iGroup > 0)
			{
				int newGroup;
				if (!groupMap.Find(item.m_iGroup, newGroup))
				{
					newGroup = s_iNextGroup++;
					groupMap.Insert(item.m_iGroup, newGroup);
				}
				copy.m_iGroup = newGroup;
			}
		}

		// A copied unit only stays in a vehicle when the vehicle was copied with it.
		foreach (EDN_Item fixup : copies)
		{
			int mapped;
			if (fixup.m_iVehicle > 0)
			{
				if (idMap.Find(fixup.m_iVehicle, mapped))
					fixup.m_iVehicle = mapped;
				else
					fixup.m_iVehicle = 0;
			}
			if (fixup.m_iCat == EDN_ECat.UNIT && fixup.m_iLink > 0 && !idMap.Find(fixup.m_iLink, mapped))
				fixup.m_iLink = 0;
		}

		foreach (EDN_Item placed : copies)
		{
			if (Spawn(placed))
			{
				s_aItems.Insert(placed);
				created.Insert(placed.m_iId);
			}
		}

		s_aSel.Clear();
		foreach (int id : created)
		{
			s_aSel.Insert(id);
		}
		return created.Count();
	}

	//------------------------------------------------------------------------------------------------
	// Returns the number of the new group.
	protected static int NumberUnits(notnull array<EDN_Item> units)
	{
		int group = s_iNextGroup++;
		foreach (EDN_Item unit : units)
		{
			unit.m_iGroup = group;
		}
		CleanGroups();
		return group;
	}

	//------------------------------------------------------------------------------------------------
	// Units that were placed together: one group, and all of them selected.
	static void JoinUnits(notnull array<EDN_Item> units)
	{
		if (units.IsEmpty())
			return;

		SelectOnly(units[0].m_iId);
		if (units.Count() > 1)
			SelectGroup(NumberUnits(units), false);
	}

	//------------------------------------------------------------------------------------------------
	static string GroupSelected()
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);

		array<EDN_Item> units = {};
		foreach (EDN_Item item : items)
		{
			if (item.m_iCat == EDN_ECat.UNIT)
				units.Insert(item);
		}

		if (units.Count() < 2)
			return "Select two or more units (Shift+click or MULTI) to group them.";

		int group = NumberUnits(units);
		return string.Format("Grouped %1 units (group %2).", units.Count(), group);
	}

	//------------------------------------------------------------------------------------------------
	static string UngroupSelected()
	{
		array<EDN_Item> items = {};
		GetSelectedItems(items);

		int count = 0;
		foreach (EDN_Item item : items)
		{
			if (item.m_iGroup > 0)
			{
				item.m_iGroup = 0;
				count++;
			}
		}
		CleanGroups();
		return string.Format("Removed %1 units from their groups.", count);
	}

	//------------------------------------------------------------------------------------------------
	// A group with a single member is not a group.
	protected static void CleanGroups()
	{
		map<int, int> counts = new map<int, int>();
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iGroup <= 0)
				continue;

			int n;
			counts.Find(item.m_iGroup, n);
			counts.Set(item.m_iGroup, n + 1);
		}

		foreach (EDN_Item member : s_aItems)
		{
			if (member.m_iGroup <= 0)
				continue;

			int members;
			counts.Find(member.m_iGroup, members);
			if (members < 2)
				member.m_iGroup = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Who drives a vehicle, null when nobody does: the one at the wheel, or the one who will sit there.
	static EDN_Item DriverOf(EDN_Item vehicle)
	{
		if (!vehicle)
			return null;

		EDN_Item wanted;
		EDN_Item automatic;
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iVehicle != vehicle.m_iId || item.m_bDead)
				continue;

			if (item.m_iCat == EDN_ECat.UNIT)
			{
				CompartmentAccessComponent access = EDN_Crew.AccessOf(item.m_Entity);
				if (access && access.GetCompartment() && EDN_Crew.KindOf(access.GetCompartment()) == EDN_Crew.SEAT_DRIVER)
					return item;
			}
			if (item.m_iSeat == EDN_Crew.SEAT_DRIVER && !wanted)
				wanted = item;
			else if (item.m_iSeat == EDN_Crew.SEAT_AUTO && !automatic)
				automatic = item;
		}
		if (wanted)
			return wanted;
		return automatic;
	}

	//------------------------------------------------------------------------------------------------
	// Who gets a waypoint when this object is chosen: a vehicle means its driver, a waypoint the one of its route.
	static EDN_Item WalkerOf(EDN_Item item)
	{
		if (item && item.m_iCat == EDN_ECat.WAYPOINT)
			item = Find(item.m_iLink);
		if (item && item.m_iCat == EDN_ECat.VEHICLE)
			item = DriverOf(item);
		if (item && (item.m_iCat == EDN_ECat.UNIT || item.m_iCat == EDN_ECat.GROUP))
			return item;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static string Link(EDN_Item source, EDN_Item target)
	{
		if (!source || (source.m_iCat != EDN_ECat.WAYPOINT && source.m_iCat != EDN_ECat.TRIGGER))
			return "Select a waypoint or a trigger first.";

		if (source.m_iCat == EDN_ECat.TRIGGER)
		{
			if (!target || target.m_iCat != EDN_ECat.WAYPOINT)
				return "A trigger can only be linked to a waypoint (it releases it when it fires).";

			source.m_iLink = target.m_iId;
			source.m_iEffect = EDN_Triggers.EFFECT_RELEASE;
			return string.Format("Trigger %1 will release waypoint %2.", source.m_iId, target.m_iId);
		}

		if (target && target.m_iCat == EDN_ECat.VEHICLE)
		{
			target = DriverOf(target);
			if (!target)
				return "That vehicle has no driver: press DRIVER + GUNNERS first.";
		}
		if (!target || (target.m_iCat != EDN_ECat.UNIT && target.m_iCat != EDN_ECat.GROUP))
			return "A waypoint can only be linked to a unit or a group.";

		source.m_iLink = target.m_iId;
		return string.Format("%1 linked to %2 %3.", source.m_sLabel, target.m_iId, target.m_sLabel);
	}

	//------------------------------------------------------------------------------------------------
	// A unit, group, vehicle or object a trigger reacts to (picked again = removed from the list).
	static string ToggleWatch(EDN_Item trigger, EDN_Item target)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";

		if (!target || target.m_iCat == EDN_ECat.TRIGGER || target.m_iCat == EDN_ECat.WAYPOINT || target.m_iCat == EDN_ECat.SYSTEM || target.m_iCat == EDN_ECat.EFFECT || target.m_iCat == EDN_ECat.MARKER)
			return "Pick a unit, group, vehicle or object.";

		int at = trigger.m_aWatch.Find(target.m_iId);
		if (at >= 0)
		{
			trigger.m_aWatch.RemoveOrdered(at);
			return string.Format("%1 removed from the trigger (%2 left).", target.m_sLabel, trigger.m_aWatch.Count());
		}

		trigger.m_aWatch.Insert(target.m_iId);
		return string.Format("%1 added to the trigger (%2 total).", target.m_sLabel, trigger.m_aWatch.Count());
	}

	//------------------------------------------------------------------------------------------------
	// A vehicle whose soldiers get out when the trigger fires (picked again = removed).
	static string ToggleDrop(EDN_Item trigger, EDN_Item target)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";

		if (!target || target.m_iCat != EDN_ECat.VEHICLE)
			return "Pick a vehicle.";

		int at = trigger.m_aDrop.Find(target.m_iId);
		if (at >= 0)
		{
			trigger.m_aDrop.RemoveOrdered(at);
			return target.m_sLabel + " removed from the trigger.";
		}

		trigger.m_aDrop.Insert(target.m_iId);
		return string.Format("The soldiers of %1 will get out when the trigger fires (%2 vehicles).", target.m_sLabel, trigger.m_aDrop.Count());
	}

	//------------------------------------------------------------------------------------------------
	// Who gets into which vehicle when the trigger fires: a click on a vehicle sets it, a click on a unit or
	// group adds it (picked again = removed). A unit takes its whole editor group with it.
	static string ToggleBoard(EDN_Item trigger, EDN_Item target)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";

		if (target && target.m_iCat == EDN_ECat.VEHICLE)
		{
			trigger.m_iBoardVehicle = target.m_iId;
			return string.Format("They will get into %1. Now click the units.", target.m_sLabel);
		}

		if (!target || (target.m_iCat != EDN_ECat.UNIT && target.m_iCat != EDN_ECat.GROUP))
			return "Pick a unit, a group or the vehicle.";

		bool removing = trigger.m_aBoard.Find(target.m_iId) >= 0;
		foreach (EDN_Item mate : s_aItems)
		{
			if (mate != target && (target.m_iCat != EDN_ECat.UNIT || target.m_iGroup <= 0 || mate.m_iCat != EDN_ECat.UNIT || mate.m_iGroup != target.m_iGroup))
				continue;

			trigger.m_aBoard.RemoveItem(mate.m_iId);
			if (!removing)
				trigger.m_aBoard.Insert(mate.m_iId);
		}

		if (removing)
			return target.m_sLabel + " removed from the trigger.";
		if (trigger.m_iBoardVehicle == 0)
			return string.Format("%1 will get in. Now click the vehicle.", target.m_sLabel);
		return string.Format("%1 will get in when the trigger fires (%2 in the list).", target.m_sLabel, trigger.m_aBoard.Count());
	}

	//------------------------------------------------------------------------------------------------
	// What a trigger switches on (shows), off (removes) or marks as done. Picked again = removed from the list.
	static string ToggleSwitch(EDN_Item trigger, EDN_Item target, notnull array<int> ids, bool markersOnly)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";
		if (markersOnly && (!target || target.m_iCat != EDN_ECat.MARKER))
			return EDN_Lang.Say("Pick a map marker.", "Elige un marcador del mapa.");
		if (!EDN_State.CanSwitch(target) || target == trigger)
			return EDN_Lang.Say("Pick a spawn point, a map marker or another trigger.", "Elige un punto de aparición, un marcador del mapa u otro disparador.");

		int at = ids.Find(target.m_iId);
		if (at >= 0)
		{
			ids.RemoveOrdered(at);
			return EDN_Lang.Say("Removed from the list: ", "Quitado de la lista: ") + TitleOf(target);
		}
		ids.Insert(target.m_iId);
		return EDN_Lang.Say("Added to the list: ", "Añadido a la lista: ") + TitleOf(target);
	}

	//------------------------------------------------------------------------------------------------
	// Spawn points: the author gave it a name, in its window or in a mission made by a program.
	static bool HasName(EDN_Item item)
	{
		return !item.m_sText.IsEmpty() || EDN_Palette.IndexOf(EDN_Palette.PathOf(item.m_sPrefab)) >= 0 && EDN_Palette.GetLabel(EDN_Palette.IndexOf(EDN_Palette.PathOf(item.m_sPrefab))) != item.m_sLabel;
	}

	//------------------------------------------------------------------------------------------------
	// The name the author gave to a spawn point or marker, else the one of its kind.
	static string TitleOf(EDN_Item item)
	{
		if (item.m_iCat == EDN_ECat.MARKER)
			return EDN_Markers.Caption(item);
		if (item.m_iCat == EDN_ECat.SYSTEM && !item.m_sText.IsEmpty())
			return item.m_sText;
		return item.m_sLabel;
	}

	//------------------------------------------------------------------------------------------------
	// An effect the trigger launches (picked again = removed).
	static string ToggleFx(EDN_Item trigger, EDN_Item effect)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";

		if (!effect || effect.m_iCat != EDN_ECat.EFFECT)
			return "Pick an effect marker (create one in the EFFECTS tab).";

		int at = trigger.m_aFx.Find(effect.m_iId);
		if (at >= 0)
		{
			trigger.m_aFx.RemoveOrdered(at);
			return effect.m_sLabel + " removed from the trigger.";
		}

		trigger.m_aFx.Insert(effect.m_iId);
		return string.Format("%1 will be launched by the trigger (%2 effects).", effect.m_sLabel, trigger.m_aFx.Count());
	}

	//------------------------------------------------------------------------------------------------
	// A unit or group that stays hidden until the trigger fires (picked again = removed). A unit that
	// belongs to an editor group takes the whole group with it.
	static string ToggleHide(EDN_Item trigger, EDN_Item target)
	{
		if (!trigger || trigger.m_iCat != EDN_ECat.TRIGGER)
			return "Select a trigger first.";

		if (!target || (target.m_iCat != EDN_ECat.UNIT && target.m_iCat != EDN_ECat.GROUP))
			return "Pick a unit or a group.";

		array<EDN_Item> members = {};
		members.Insert(target);
		if (target.m_iCat == EDN_ECat.UNIT && target.m_iGroup > 0)
		{
			foreach (EDN_Item mate : s_aItems)
			{
				if (mate != target && mate.m_iCat == EDN_ECat.UNIT && mate.m_iGroup == target.m_iGroup)
					members.Insert(mate);
			}
		}

		bool removing = trigger.m_aHide.Find(target.m_iId) >= 0;
		foreach (EDN_Item member : members)
		{
			int memberAt = trigger.m_aHide.Find(member.m_iId);
			if (removing && memberAt >= 0)
				trigger.m_aHide.RemoveOrdered(memberAt);
			else if (!removing && memberAt < 0)
				trigger.m_aHide.Insert(member.m_iId);
		}

		if (removing)
			return string.Format("%1 will no longer be hidden (%2 hidden).", target.m_sLabel, trigger.m_aHide.Count());
		return string.Format("%1 stays hidden until the trigger fires (%2 hidden).", target.m_sLabel, trigger.m_aHide.Count());
	}

	//------------------------------------------------------------------------------------------------
	// Hidden units: invisible, switched off and parked; revealed where they were when their trigger fires.
	protected static void HideItem(EDN_Item item)
	{
		if (!item || !item.m_Entity)
			return;

		array<IEntity> units = {};
		GetUnits(item.m_Entity, units);
		foreach (IEntity unit : units)
		{
			// Members of a group appear over several seconds: the ones already hidden are skipped.
			if (s_aHiddenEntity.Find(unit) >= 0)
				continue;

			s_aHiddenOwner.Insert(item.m_iId);
			s_aHiddenEntity.Insert(unit);
			s_aHiddenPos.Insert(unit.GetOrigin());
			s_aHiddenAngles.Insert(unit.GetYawPitchRoll());
			SetAI(unit, false);
			ParkAt(unit);
			SetDamage(unit, false);
			unit.ClearFlags(EntityFlags.VISIBLE, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void RevealItem(EDN_Item item)
	{
		if (!item)
			return;

		if (s_aRevealed.Find(item.m_iId) < 0)
			s_aRevealed.Insert(item.m_iId);

		vector mat[4];
		for (int i = s_aHiddenOwner.Count() - 1; i >= 0; i--)
		{
			if (s_aHiddenOwner[i] != item.m_iId)
				continue;

			IEntity unit = s_aHiddenEntity[i];
			if (unit)
			{
				unit.SetFlags(EntityFlags.VISIBLE | EntityFlags.ACTIVE, true);
				SetDamage(unit, true);
				Math3D.AnglesToMatrix(s_aHiddenAngles[i], mat);
				mat[3] = s_aHiddenPos[i];
				BaseGameEntity body = BaseGameEntity.Cast(unit);
				if (body)
				{
					body.Teleport(mat);
				}
				else
				{
					unit.SetAngles(Vector(0, s_aHiddenAngles[i][0], 0));
					unit.SetOrigin(s_aHiddenPos[i]);
				}
				SetAI(unit, true);
			}

			s_aHiddenOwner.RemoveOrdered(i);
			s_aHiddenEntity.RemoveOrdered(i);
			s_aHiddenPos.RemoveOrdered(i);
			s_aHiddenAngles.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void HideForTriggers()
	{
		s_aHiddenOwner.Clear();
		s_aHiddenEntity.Clear();
		s_aHiddenPos.Clear();
		s_aHiddenAngles.Clear();
		s_aRevealed.Clear();
		foreach (EDN_Item trigger : s_aItems)
		{
			if (trigger.m_iCat != EDN_ECat.TRIGGER)
				continue;

			foreach (int hideId : trigger.m_aHide)
			{
				HideItem(Find(hideId));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Called while the mission runs: members of a hidden group that spawn late are hidden too.
	static void HideLate()
	{
		if (!s_bPlaying)
			return;

		foreach (EDN_Item trigger : s_aItems)
		{
			if (trigger.m_iCat != EDN_ECat.TRIGGER || trigger.m_aHide.IsEmpty())
				continue;

			foreach (int hideId : trigger.m_aHide)
			{
				if (s_aRevealed.Find(hideId) < 0)
					HideItem(Find(hideId));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Dedicated server: the scenario's entities are not saved by the persistence system (they would come back
	// after a restart as leftovers). Members of a group are found while they spawn.
	static void Maintain()
	{
		PersistenceSystem system = PersistenceSystem.GetInstance();
		if (!system)
			return;

		foreach (EDN_Item item : s_aItems)
		{
			if (!item.m_Entity)
				continue;

			array<IEntity> units = {};
			GetUnits(item.m_Entity, units);
			units.Insert(item.m_Entity);
			foreach (IEntity unit : units)
			{
				EntityID id = unit.GetID();
				if (s_aUntracked.Find(id) >= 0)
					continue;

				s_aUntracked.Insert(id);
				system.StopTracking(unit, true);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Characters (not players), groups, waypoints, effects and vehicles on the map that are no part of a running
	// mission: leftovers of old runs that the server saved. They are parked and no longer saved.
	protected static bool CollectStale(IEntity entity)
	{
		if (!entity)
			return true;

		bool stale;
		if (SCR_ChimeraCharacter.Cast(entity))
			stale = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(entity) <= 0;
		else if (AIGroup.Cast(entity) || AIWaypoint.Cast(entity) || SCR_ReplicatedParticleEffectEntity.Cast(entity) || Vehicle.Cast(entity))
			stale = true;

		if (stale && s_aKeep.Find(entity) < 0 && !IsParked(entity.GetOrigin()))
			s_aStale.Insert(entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// True for the corner of the map where the removed entities are.
	static bool IsParked(vector position)
	{
		float side = PARK_SIDE * PARK_STEP + 20;
		return position[0] < side && position[2] < side;
	}

	//------------------------------------------------------------------------------------------------
	static vector ParkPosition()
	{
		return Vector(5, Math.Max(GetGame().GetWorld().GetSurfaceY(5, 5), 0) + 1, 5);
	}

	//------------------------------------------------------------------------------------------------
	// Returns how many leftovers were removed.
	static int CleanWorld()
	{
		// What a guest sees belongs to the mission of the host.
		if (IsGuest())
			return 0;

		s_aStale.Clear();
		s_aKeep.Clear();
		foreach (EDN_Item item : s_aItems)
		{
			if (!item.m_Entity)
				continue;

			array<IEntity> mine = {};
			GetUnits(item.m_Entity, mine);
			mine.Insert(item.m_Entity);
			foreach (IEntity own : mine)
			{
				s_aKeep.Insert(own);
			}
		}

		vector mins;
		vector maxs;
		GetGame().GetWorld().GetBoundBox(mins, maxs);
		vector middle = (mins + maxs) * 0.5;
		middle[1] = 0;
		GetGame().GetWorld().QueryEntitiesBySphere(middle, vector.Distance(mins, maxs) * 0.5 + 200, CollectStale, null, EQueryEntitiesFlags.ALL);

		PersistenceSystem system = PersistenceSystem.GetInstance();
		int removed = 0;
		foreach (IEntity stale : s_aStale)
		{
			if (!stale)
				continue;

			if (system)
				system.StopTracking(stale, true);

			DeleteEntity(stale);
			removed++;
		}
		s_aStale.Clear();
		Print(string.Format("[EDEN] CleanWorld: %1 leftovers removed.", removed), LogLevel.NORMAL);
		return removed;
	}

	//------------------------------------------------------------------------------------------------
	// Equipment of a prop (picked in the EQUIPMENT window): a prefab and how many of it.
	static string AddLoot(EDN_Item prop, string prefab, string label)
	{
		if (!prop || prop.m_iCat != EDN_ECat.OBJECT)
			return "Select a prop first.";

		int at = prop.m_aLootPrefab.Find(prefab);
		if (at >= 0)
			return string.Format("%1 is already in the list of %2.", label, prop.m_sLabel);

		prop.m_aLootPrefab.Insert(prefab);
		prop.m_aLootQty.Insert(1);
		return string.Format("%1 added to %2 (%3 kinds).", label, prop.m_sLabel, prop.m_aLootPrefab.Count());
	}

	//------------------------------------------------------------------------------------------------
	static void ChangeLoot(EDN_Item prop, int index, int delta)
	{
		if (!prop || index < 0 || index >= prop.m_aLootPrefab.Count())
			return;

		prop.m_aLootPrefab.RemoveOrdered(index);
		prop.m_aLootQty.RemoveOrdered(index);
	}

	//------------------------------------------------------------------------------------------------
	// What the EQUIPMENT window tells about the prop's inventory.
	static string StorageInfo(EDN_Item prop)
	{
		if (!prop || !prop.m_Entity)
			return string.Empty;

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(prop.m_Entity.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return "This prop has no inventory: the list is ignored.";

		if (storage.IsHiddenInVicnity())
			return "Players cannot see this prop's storage (arsenal box). Use a crate to hand out items.";

		return string.Format("Inventory found (capacity %1): players can open it.", Math.Round(storage.GetMaxVolumeCapacity()));
	}

	//------------------------------------------------------------------------------------------------
	// The list as plain text, one line per item: "3 x {GUID}Prefabs/Weapons/.../Rifle.et".
	static string LootText(EDN_Item prop)
	{
		string text;
		if (!prop)
			return text;

		for (int i = 0; i < prop.m_aLootPrefab.Count(); i++)
		{
			text += prop.m_aLootPrefab[i] + "\n";
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Adds the prefabs of a text (one per line, an old "3 x prefab" prefix is ignored); returns how many lines were understood.
	static int AddLootFromText(EDN_Item prop, string text)
	{
		if (!prop || prop.m_iCat != EDN_ECat.OBJECT)
			return 0;

		text.Replace("\r", "");
		array<string> lines = {};
		text.Split("\n", lines, true);
		int understood = 0;
		foreach (string line : lines)
		{
			string prefab = line;
			int split = prefab.IndexOf(" x ");
			if (split > 0 && split < 5)
				prefab = prefab.Substring(split + 3, prefab.Length() - split - 3);

			prefab = prefab.Trim();
			if (!prefab.Contains("Prefabs/"))
				continue;

			if (prop.m_aLootPrefab.Find(prefab) < 0)
			{
				prop.m_aLootPrefab.Insert(prefab);
				prop.m_aLootQty.Insert(1);
			}
			understood++;
		}
		return understood;
	}

	//------------------------------------------------------------------------------------------------
	// The last copied list is also kept in a text file the author can open, edit and keep.
	static void SaveLootFile(string text)
	{
		FileHandle file = FileIO.OpenFile(LOOT_FILE, FileMode.WRITE);
		if (!file)
			return;

		file.WriteLine(text);
		file.Close();
	}

	//------------------------------------------------------------------------------------------------
	static string LoadLootFile()
	{
		string text;
		if (!FileIO.FileExists(LOOT_FILE))
			return text;

		FileHandle file = FileIO.OpenFile(LOOT_FILE, FileMode.READ);
		if (!file)
			return text;

		string line;
		while (file.ReadLine(line) >= 0)
		{
			text += line + "\n";
		}
		file.Close();
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Arsenal boxes hand out their items without spending supplies.
	protected static void FreeSupplies(EDN_Item prop)
	{
		if (!prop || !prop.m_Entity || !prop.m_Entity.FindComponent(SCR_ArsenalComponent))
			return;

		SCR_ResourceComponent resource = SCR_ResourceComponent.Cast(prop.m_Entity.FindComponent(SCR_ResourceComponent));
		if (!resource)
			return;

		resource.SetResourceTypeEnabled(false, EResourceType.SUPPLIES);
		Print(string.Format("[EDEN] %1: supplies disabled, now enabled = %2 (can change = %3).", prop.m_sLabel, resource.IsResourceTypeEnabled(EResourceType.SUPPLIES), resource.CanResourceTypeEnabledBeChanged(EResourceType.SUPPLIES)), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// The listed items are created and put into the prop's inventory (props without one are skipped).
	protected static void ApplyLoot(EDN_Item prop)
	{
		if (!prop || !prop.m_Entity || prop.m_aLootPrefab.IsEmpty())
			return;

		// An arsenal offers the list itself (unlimited, on every client) instead of holding items.
		SCR_ArsenalComponent arsenal = SCR_ArsenalComponent.Cast(prop.m_Entity.FindComponent(SCR_ArsenalComponent));
		if (arsenal)
		{
			arsenal.EDN_SetItems(prop.m_aLootPrefab);
			EDN_ArsenalSync.Publish(prop.m_Entity.GetOrigin(), prop.m_aLootPrefab);
			GetGame().GetCallqueue().CallLater(LogLootResult, 1500, false, prop);
			return;
		}

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(prop.m_Entity.FindComponent(BaseInventoryStorageComponent));
		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(prop.m_Entity.FindComponent(InventoryStorageManagerComponent));
		if (!storage)
		{
			Print(string.Format("[EDEN] %1 has no inventory: its equipment list is ignored.", prop.m_sLabel), LogLevel.WARNING);
			return;
		}

		// A prop without a storage manager of its own is filled through the manager of any placed unit.
		if (!manager)
		{
			foreach (EDN_Item other : s_aItems)
			{
				if (!other.m_Entity || other.m_iCat != EDN_ECat.UNIT)
					continue;

				manager = InventoryStorageManagerComponent.Cast(other.m_Entity.FindComponent(InventoryStorageManagerComponent));
				if (manager)
					break;
			}
		}

		if (!manager)
		{
			Print(string.Format("[EDEN] %1: no storage manager to fill it with.", prop.m_sLabel), LogLevel.WARNING);
			return;
		}

		bool ownManager = prop.m_Entity.FindComponent(InventoryStorageManagerComponent) != null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = prop.m_vPos + Vector(0, 1, 0);
		Math3D.MatrixCopy(mat, params.Transform);

		int inserted = 0;
		int refused = 0;
		for (int i = 0; i < prop.m_aLootPrefab.Count(); i++)
		{
			Resource res = EDN_Names.Load(prop.m_aLootPrefab[i]);
			if (!res || !res.IsValid())
				continue;

			for (int n = 0; n < 1; n++)
			{
				IEntity created = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
				if (!created)
					continue;

				bool done;
				if (ownManager)
					done = manager.TryInsertItem(created);
				else
					done = manager.TryInsertItemInStorage(created, storage);

				if (done)
				{
					inserted++;
				}
				else
				{
					DeleteEntity(created);
					refused++;
				}
			}
		}

		Print(string.Format("[EDEN] %1: %2 items inserted, %3 did not fit (own manager %4).", prop.m_sLabel, inserted, refused, ownManager), LogLevel.NORMAL);
		GetGame().GetCallqueue().CallLater(LogLootResult, 1500, false, prop);
	}

	//------------------------------------------------------------------------------------------------
	protected static void LogLootResult(EDN_Item prop)
	{
		if (!prop || !prop.m_Entity)
			return;

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(prop.m_Entity.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return;

		array<IEntity> held = {};
		storage.GetAll(held);
		Print(string.Format("[EDEN] %1 now holds %2 items (volume %3 of %4, hidden for players: %5).", prop.m_sLabel, held.Count(), Math.Round(storage.GetOccupiedSpace()), Math.Round(storage.GetMaxVolumeCapacity()), storage.IsHiddenInVicnity()), LogLevel.NORMAL);

		InventoryStorageManagerComponent own = InventoryStorageManagerComponent.Cast(prop.m_Entity.FindComponent(InventoryStorageManagerComponent));
		string managerType = "none";
		if (own)
			managerType = own.Type().ToString();

		string firstInfo = "empty";
		if (!held.IsEmpty() && held[0])
			firstInfo = string.Format("%1, child of the prop: %2", held[0].GetPrefabData().GetPrefabName(), held[0].GetParent() == prop.m_Entity);

		Print(string.Format("[EDEN] %1 storage %2, manager %3, first item %4.", prop.m_sLabel, storage.Type(), managerType, firstInfo), LogLevel.NORMAL);

		SCR_ArsenalComponent arsenal = SCR_ArsenalComponent.Cast(prop.m_Entity.FindComponent(SCR_ArsenalComponent));
		if (arsenal)
		{
			array<ResourceName> offered = {};
			arsenal.GetAvailablePrefabs(offered);
			Print(string.Format("[EDEN] %1 arsenal offers %2 items (list has %3).", prop.m_sLabel, offered.Count(), prop.m_aLootPrefab.Count()), LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Next character prefab of the same side in the palette after 'current' (empty current = first one).
	// allowDefault: after the last entry comes "default" (empty prefab).
	protected static void NextCharacter(int side, string current, bool allowDefault, out string prefab, out string label)
	{
		array<int> list = {};
		EDN_Palette.GetRoles(side, current, list);
		prefab = string.Empty;
		label = string.Empty;
		if (list.IsEmpty())
			return;

		int at = -1;
		string currentPath = current;
		int brace = currentPath.IndexOf("}");
		if (brace >= 0)
			currentPath = currentPath.Substring(brace + 1, currentPath.Length() - brace - 1);

		string entryLabel;
		string entryPrefab;
		int entryCat;
		int entrySide;
		for (int i = 0; i < list.Count(); i++)
		{
			EDN_Palette.Get(list[i], entryLabel, entryPrefab, entryCat, entrySide);
			if (!currentPath.IsEmpty() && entryPrefab.Contains(currentPath))
			{
				at = i;
				break;
			}
		}

		int next = at + 1;
		if (next >= list.Count())
		{
			if (allowDefault)
				return;
			next = 0;
		}

		EDN_Palette.Get(list[next], label, prefab, entryCat, entrySide);
	}

	//------------------------------------------------------------------------------------------------
	// Quick menu ROLE: swaps the character prefab for another one of the same faction.
	static void CycleRole(EDN_Item item)
	{
		if (!item || item.m_iCat != EDN_ECat.UNIT)
			return;

		string prefab;
		string label;
		NextCharacter(item.m_iSide, item.m_sPrefab, false, prefab, label);
		if (prefab.IsEmpty())
			return;

		item.m_iClass = 0;
		item.m_sPrefab = prefab;
		item.m_sLabel = label;
		Respawn(item);
	}

	//------------------------------------------------------------------------------------------------
	// Spawn point loadout: character a player gets when deploying here (empty = faction default).
	static void CycleLoadout(EDN_Item item)
	{
		if (!item)
			return;

		string prefab;
		string label;
		NextCharacter(item.m_iSide, item.m_sLoadout, true, prefab, label);
		item.m_sLoadout = prefab;
	}

	//------------------------------------------------------------------------------------------------
	static string LoadoutLabel(EDN_Item item)
	{
		if (!item || item.m_sLoadout.IsEmpty())
			return "DEFAULT";

		array<int> list = {};
		EDN_Palette.GetVisible(EDN_ECat.UNIT, item.m_iSide, list);
		string label;
		string prefab;
		int cat;
		int side;
		string wanted = item.m_sLoadout;
		foreach (int index : list)
		{
			EDN_Palette.Get(index, label, prefab, cat, side);
			if (prefab == wanted)
				return label;
		}
		return "CUSTOM";
	}

	//------------------------------------------------------------------------------------------------
	// Side for a spawn point of any faction: the one of the nearest soldiers, as they were placed in the editor, so
	// that every player always appears among friends. Without soldiers around it is BLUFOR.
	protected static int SideAround(vector position)
	{
		int side = 0;
		float nearest = 200;
		foreach (EDN_Item item : s_aItems)
		{
			if ((item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP) || item.m_iSide < 0 || item.m_iSide > 2)
				continue;

			float distance = vector.DistanceXZ(item.m_vPos, position);
			if (distance >= nearest)
				continue;

			nearest = distance;
			side = item.m_iSide;
		}
		return side;
	}

	//------------------------------------------------------------------------------------------------
	// What a player who deploys at this spawn point plays: faction key and character prefab.
	static ResourceName PlanSpawn(SCR_SpawnPoint point, out string factionKey)
	{
		EDN_Item item = FindByEntity(point);
		int side = 4;
		if (item)
			side = item.m_iSide;
		if (side < 0 || side > 3)
			side = SideAround(point.GetOrigin());

		factionKey = FactionKeyOf(side);

		string prefab;
		if (item && !item.m_sLoadout.IsEmpty())
		{
			prefab = item.m_sLoadout;
		}
		else
		{
			array<int> list = {};
			EDN_Palette.GetVisible(EDN_ECat.UNIT, side, list);
			if (!list.IsEmpty())
			{
				string label;
				int cat;
				int unitSide;
				EDN_Palette.Get(list[0], label, prefab, cat, unitSide);
			}
		}

		if (prefab.IsEmpty())
			return string.Empty;

		return Resolve(prefab);
	}

	//------------------------------------------------------------------------------------------------
	// Forgets everything without touching entities (a new world session starts: old entities are gone).
	static void ResetSession()
	{
		EDN_Props.Reset();
		EDN_Sky.Reset();
		EDN_Rules.Clear();
		EDN_State.Clear();
		s_aItems.Clear();
		s_aSel.Clear();
		EDN_Team.Reset();
		EDN_Soldiers.Clear();
		s_iNextId = EDN_Team.FirstNumber();
		s_iNextGroup = EDN_Team.FirstNumber();
		s_sName = string.Empty;
		EDN_History.Reset();
		s_aRuntime.Clear();
		s_mPreview.Clear();
		s_mGate.Clear();
		s_mFollow.Clear();
		s_bPlaying = false;
	}

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		// Vehicles last: their crew is removed first. The runtime groups go once their members are gone.
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iCat != EDN_ECat.VEHICLE)
				Despawn(item);
		}
		foreach (EDN_Item vehicle : s_aItems)
		{
			if (vehicle.m_iCat == EDN_ECat.VEHICLE)
				Despawn(vehicle);
		}
		DeleteRuntimeGroups();
		s_aItems.Clear();
		s_aSel.Clear();
		EDN_Soldiers.Clear();
		EDN_Sky.Clear();
		EDN_Rules.Clear();
		s_sName = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	// Play / Stop
	//------------------------------------------------------------------------------------------------
	static string Play()
	{
		if (s_bPlaying)
			return "Already playing.";

		EDN_History.Commit();
		s_bPlaying = true;
		EDN_Live.s_iRun++;
		EDN_Triggers.OnPlay();
		EDN_Crew.OnPlay();
		EDN_Skill.OnPlay();
		EDN_Orders.OnPlay();
		BuildAIGroups();
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_Entity)
			{
				if (item.m_iCat == EDN_ECat.VEHICLE)
					HoldPhysics(item, false);
				SetAI(item.m_Entity, true);
				SetDamage(item.m_Entity, true);
			}
		}
		ApplyAllOrders();
		EDN_Effects.OnPlay();

		EDN_ArsenalSync.Reset();
		foreach (EDN_Item prop : s_aItems)
		{
			if (prop.m_iCat == EDN_ECat.OBJECT)
			{
				FreeSupplies(prop);
				ApplyLoot(prop);
				prop.m_sLootDone = LootText(prop);
			}
		}
		HideForTriggers();
		EDN_Boxes.OnPlay();
		foreach (EDN_Item running : s_aItems)
		{
			running.m_Running = running.m_Entity;
		}

		string msg = string.Format("PLAY: %1 objects running.", s_aItems.Count());
		Print("[EDEN] " + msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	// Back to editing: everything is respawned from the model exactly as it was left.
	static string Stop()
	{
		if (!s_bPlaying)
			return "Already editing.";

		EDN_Live.Flush();
		s_bPlaying = false;
		if (Replication.IsServer())
			EDN_Live.s_iRun++;
		EDN_Triggers.OnStop();
		EDN_Boxes.OnStop();
		DeleteRuntimeGroups();
		s_mGate.Clear();
		s_mFollow.Clear();
		s_aHiddenOwner.Clear();
		s_aHiddenEntity.Clear();
		s_aHiddenPos.Clear();
		s_aHiddenAngles.Clear();

		if (EDN_History.Revert())
		{
			EDN_EdenGameMode session = EDN_EdenGameMode.GetEden();
			if (session && session.IsSession())
				GetGame().GetCallqueue().CallLater(LateClean, 2000, false);
			Print(string.Format("[EDEN] STOP: back to the %1 objects of the start.", s_aItems.Count()), LogLevel.NORMAL);
			return "STOP: what was changed during the mission was removed. REDO brings it back.";
		}

		// Vehicles first so that their occupants find them when they are seated again.
		int restored = 0;
		foreach (EDN_Item vehicle : s_aItems)
		{
			if (vehicle.m_iCat != EDN_ECat.VEHICLE)
				continue;

			Despawn(vehicle);
			if (Spawn(vehicle))
				restored++;
		}
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iCat == EDN_ECat.VEHICLE)
				continue;

			Despawn(item);
			if (Spawn(item))
				restored++;
		}

		// Soldiers that players left behind, for example the ones who died.
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode && mode.IsSession())
			GetGame().GetCallqueue().CallLater(LateClean, 2000, false);

		string msg = string.Format("STOP: restored %1 of %2 objects.", restored, s_aItems.Count());
		Print("[EDEN] " + msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	// Dedicated server, server side: the run is over, nothing is kept (the editor owns the scenario).
	static void EndRun()
	{
		if (!s_bPlaying)
			return;

		s_bPlaying = false;
		EDN_Live.s_iRun++;
		EDN_Triggers.OnStop();
		EDN_Boxes.OnStop();
		s_mGate.Clear();
		s_mFollow.Clear();
		s_aHiddenOwner.Clear();
		s_aHiddenEntity.Clear();
		s_aHiddenPos.Clear();
		s_aHiddenAngles.Clear();
		EDN_ArsenalSync.Reset();
		Clear();
		// Deleted entities are still found by a query in the same frame, so the clean-up waits.
		GetGame().GetCallqueue().CallLater(LateClean, 2000, false);
		Print("[EDEN] The run ended, the scenario was removed from the server.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void LateClean()
	{
		if (!s_bPlaying)
			CleanWorld();
	}

	//------------------------------------------------------------------------------------------------
	// Dedicated server, editor client: the server runs the mission, so the local preview is put away.
	static void RemotePlay()
	{
		if (s_bPlaying)
			return;

		EDN_History.Commit();
		s_bPlaying = true;
		foreach (EDN_Item item : s_aItems)
		{
			item.m_bLive = false;
			Despawn(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The scenario as text, one line per object, for the server.
	static void GetLines(notnull array<string> lines)
	{
		BuildLines(lines);
	}

	//------------------------------------------------------------------------------------------------
	protected static int GroupKey(EDN_Item item)
	{
		if (item.m_iGroup > 0)
			return item.m_iGroup;
		return -item.m_iId;
	}

	//------------------------------------------------------------------------------------------------
	// Every unit becomes a real AI group member for the run (editor groups together, lone units alone):
	// without a group an AI character does not fight or follow waypoints.
	protected static void BuildAIGroups()
	{
		DeleteRuntimeGroups();
		s_mGate.Clear();
		s_mFollow.Clear();

		map<int, SCR_AIGroup> byKey = new map<int, SCR_AIGroup>();
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iCat != EDN_ECat.UNIT || !item.m_Entity || item.m_bDead)
				continue;

			int key = GroupKey(item);
			SCR_AIGroup group;
			if (!byKey.Find(key, group))
			{
				group = SpawnRuntimeGroup(item);
				if (!group)
					continue;
				byKey.Insert(key, group);
			}
			group.AddAgentFromControlledEntity(item.m_Entity);
		}

		// Waypoints released by a trigger are kept back until the trigger fires.
		map<int, ref array<AIWaypoint>> chains = new map<int, ref array<AIWaypoint>>();
		map<int, int> lastHead = new map<int, int>();
		array<int> gated = {};
		foreach (EDN_Item trigger : s_aItems)
		{
			if (trigger.m_iCat == EDN_ECat.TRIGGER && trigger.m_iEffect == EDN_Triggers.EFFECT_RELEASE && trigger.m_iLink > 0)
				gated.Insert(trigger.m_iLink);
		}

		foreach (EDN_Item wp : s_aItems)
		{
			if (wp.m_iCat != EDN_ECat.WAYPOINT || wp.m_iLink == 0 || !wp.m_Entity)
				continue;

			AIWaypoint waypoint = AIWaypoint.Cast(wp.m_Entity);
			EDN_Item target = Find(wp.m_iLink);
			if (!waypoint || !target || !target.m_Entity)
				continue;

			AIGroup targetGroup;
			if (target.m_iCat == EDN_ECat.GROUP)
			{
				targetGroup = AIGroup.Cast(target.m_Entity);
			}
			else
			{
				SCR_AIGroup runtime;
				if (byKey.Find(GroupKey(target), runtime))
					targetGroup = runtime;
			}

			if (!targetGroup)
				continue;

			// Waypoints are handed over in the order they were placed. A Cycle waypoint loops the ones before it
			// (held-back ones included: they join the route once released).
			AIWaypointCycle cycle = AIWaypointCycle.Cast(waypoint);
			array<AIWaypoint> chain;
			if (cycle)
			{
				if (chains.Find(wp.m_iLink, chain) && !chain.IsEmpty())
				{
					array<AIWaypoint> looped = {};
					looped.Copy(chain);
					cycle.SetWaypoints(looped);
					Print(string.Format("[EDEN] Cycle %1 loops %2 waypoints", wp.m_iId, looped.Count()), LogLevel.NORMAL);
				}
			}
			else
			{
				if (!chains.Find(wp.m_iLink, chain))
				{
					chain = {};
					chains.Insert(wp.m_iLink, chain);
				}
				chain.Insert(waypoint);
			}

			// A waypoint released by a trigger is held back, and so is everything after it on the same route.
			int head;
			if (gated.Find(wp.m_iId) >= 0)
			{
				s_mGate.Insert(wp.m_iId, targetGroup);
				array<int> later = {};
				s_mFollow.Insert(wp.m_iId, later);
				lastHead.Set(wp.m_iLink, wp.m_iId);
				Print(string.Format("[EDEN] Waypoint %1 held back for %2 until its trigger fires", wp.m_iId, target.m_iId), LogLevel.NORMAL);
				continue;
			}

			array<int> pending;
			if (lastHead.Find(wp.m_iLink, head) && s_mFollow.Find(head, pending))
			{
				pending.Insert(wp.m_iId);
				Print(string.Format("[EDEN] Waypoint %1 waits behind held waypoint %2", wp.m_iId, head), LogLevel.NORMAL);
				continue;
			}

			targetGroup.AddWaypoint(waypoint);
			wp.m_Route = targetGroup;
			Print(string.Format("[EDEN] Waypoint %1 given to %2", wp.m_iId, target.m_iId), LogLevel.NORMAL);
		}

		Print(string.Format("[EDEN] BuildAIGroups: %1 runtime groups", s_aRuntime.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// The highest action cause: a setting with it applies to every behaviour of the AI.
	protected static int MaxCause()
	{
		int best = 0;
		for (int i = 0; i < 40; i++)
		{
			string name = typename.EnumToString(SCR_EAIBehaviorCause, i);
			if (!name.IsEmpty())
				best = i;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	// Stance / speed / fire behaviour chosen in the quick menu are handed to the AI when the scenario starts.
	protected static void ApplyAllOrders()
	{
		int cause = MaxCause();
		foreach (EDN_Item item : s_aItems)
		{
			if (!item.m_Entity || (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP))
				continue;
			if (item.m_iStance == 0 && item.m_iSpeed == 0 && item.m_iBehavior == 0)
				continue;

			array<IEntity> units = {};
			GetUnits(item.m_Entity, units);
			foreach (IEntity unit : units)
			{
				ApplyOrders(unit, item, cause);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// The group speed limit makes the whole formation walk / run / sprint as one.
	protected static void ApplyGroupSpeed(IEntity unit, EMovementType speed)
	{
		AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
		if (!control)
			return;

		AIAgent agent = control.GetControlAIAgent();
		if (!agent)
			return;

		AIGroup group = agent.GetParentGroup();
		if (!group)
			return;

		SCR_AIGroupSettingsComponent groupSettings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
		if (groupSettings)
			groupSettings.AddSetting(SCR_AIGroupCharactersMovementSpeedSetting.Create(SCR_EAISettingOrigin.EDITOR, speed), false, true);
		else
			Print("[EDEN] Orders: group has no settings component", LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ApplyOrders(IEntity unit, EDN_Item item, int cause)
	{
		SCR_AICharacterSettingsComponent settings = SCR_AICharacterSettingsComponent.FindOnControlledEntity(unit);
		if (settings)
		{
			if (item.m_iStance > 0)
			{
				ECharacterStance stance = ECharacterStance.STAND;
				if (item.m_iStance == 2)
					stance = ECharacterStance.CROUCH;
				else if (item.m_iStance == 3)
					stance = ECharacterStance.PRONE;

				settings.AddCharacterSetting(SCR_AICharacterStanceSetting.Create(SCR_EAISettingOrigin.EDITOR, cause, stance), false, true);
			}

			if (item.m_iSpeed > 0)
			{
				EMovementType speed = EMovementType.WALK;
				if (item.m_iSpeed == 2)
					speed = EMovementType.RUN;
				else if (item.m_iSpeed == 3)
					speed = EMovementType.SPRINT;

				settings.AddCharacterSetting(SCR_AICharacterMovementSpeedSetting.Create(SCR_EAISettingOrigin.EDITOR, cause, speed), false, true);
				SCR_AISettingBase applied = settings.GetCurrentSetting(SCR_AICharacterMovementSpeedSettingBase, cause);
				Print(string.Format("[EDEN] Orders: %1 speed %2 (cause %3) active: %4", unit, SpeedName(item.m_iSpeed), cause, applied != null), LogLevel.NORMAL);
				ApplyGroupSpeed(unit, speed);
			}
		}
		else
		{
			Print("[EDEN] Orders: no AI settings component on " + unit, LogLevel.WARNING);
		}

		if (item.m_iBehavior > 0)
		{
			AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
			AIAgent agent;
			if (control)
				agent = control.GetControlAIAgent();

			AIGroup group;
			if (agent)
				group = agent.GetParentGroup();

			SCR_AIGroupUtilityComponent utility;
			if (group)
				utility = SCR_AIGroupUtilityComponent.Cast(group.FindComponent(SCR_AIGroupUtilityComponent));

			if (utility)
			{
				EAIGroupCombatMode mode = EAIGroupCombatMode.RETURN_FIRE;
				if (item.m_iBehavior == 2)
					mode = EAIGroupCombatMode.HOLD_FIRE;

				utility.SetCombatMode(mode);
			}
			else
			{
				Print("[EDEN] Orders: no group utility for " + unit, LogLevel.WARNING);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// A trigger fired: hand the held-back waypoint to its group.
	static bool ReleaseWaypoint(int waypointId)
	{
		AIGroup group;
		EDN_Item wp = Find(waypointId);
		if (!wp || !wp.m_Entity || !s_mGate.Find(waypointId, group) || !group)
			return false;

		AIWaypoint waypoint = AIWaypoint.Cast(wp.m_Entity);
		if (!waypoint)
			return false;

		group.AddWaypoint(waypoint);
		wp.m_Route = group;
		s_mGate.Remove(waypointId);
		Print(string.Format("[EDEN] Waypoint %1 released", waypointId), LogLevel.NORMAL);

		// The rest of the route that was waiting behind it follows in order.
		array<int> later;
		if (s_mFollow.Find(waypointId, later))
		{
			foreach (int nextId : later)
			{
				EDN_Item nextItem = Find(nextId);
				if (!nextItem || !nextItem.m_Entity)
					continue;

				AIWaypoint nextWaypoint = AIWaypoint.Cast(nextItem.m_Entity);
				if (nextWaypoint)
				{
					group.AddWaypoint(nextWaypoint);
					nextItem.m_Route = group;
				}
			}
			s_mFollow.Remove(waypointId);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_AIGroup SpawnRuntimeGroup(EDN_Item leader)
	{
		return NewGroupFor(leader.m_Entity);
	}

	//------------------------------------------------------------------------------------------------
	// Empty AI group for the run, of the faction of the unit.
	static SCR_AIGroup NewGroupFor(IEntity unit)
	{
		// Group_USSR_Base and Group_FIA_Base fill themselves with a default squad: only the empty BLUFOR one is used.
		string path = "Prefabs/Groups/BLUFOR/Group_US_Base.et";

		Resource res = EDN_Names.Load(path);
		if (!res || !res.IsValid())
		{
			Print("[EDEN] SpawnRuntimeGroup: cannot load " + path, LogLevel.ERROR);
			return null;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = unit.GetOrigin() + Jitter();
		Math3D.MatrixCopy(mat, params.Transform);

		// The group prefab would fill itself with its default squad: the editor adds only its own units.
		SCR_AIGroup.IgnoreSpawning(true);
		IEntity ent = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		SCR_AIGroup.IgnoreSpawning(false);
		SCR_AIGroup group = SCR_AIGroup.Cast(ent);
		if (!group)
		{
			Print("[EDEN] SpawnRuntimeGroup: not an SCR_AIGroup: " + path, LogLevel.ERROR);
			if (ent)
				EDN_Scenario.DeleteEntity(ent);
			return null;
		}

		s_aRuntime.Insert(ent);

		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(unit.FindComponent(FactionAffiliationComponent));
		if (affiliation && affiliation.GetAffiliatedFaction())
			group.SetFaction(affiliation.GetAffiliatedFaction());

		return group;
	}

	//------------------------------------------------------------------------------------------------
	// Something that exists only during the run: it is removed when the run ends.
	static IEntity SpawnRuntime(ResourceName prefab, vector position, float yaw = 0)
	{
		Resource res = EDN_Names.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[EDEN] SpawnRuntime: cannot load " + prefab, LogLevel.ERROR);
			return null;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), mat);
		mat[3] = position;
		Math3D.MatrixCopy(mat, params.Transform);
		IEntity created = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (created)
			s_aRuntime.Insert(created);
		return created;
	}

	//------------------------------------------------------------------------------------------------
	static void DeleteRuntime(IEntity entity)
	{
		s_aRuntime.RemoveItem(entity);
		DeleteEntity(entity);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteRuntimeGroups()
	{
		// A soldier who sits in a vehicle takes it along when he is moved away.
		foreach (IEntity rider : s_aRuntime)
		{
			if (rider && ChimeraCharacter.Cast(rider))
				EDN_Crew.Eject(rider, ParkPosition());
		}

		foreach (IEntity ent : s_aRuntime)
		{
			if (ent)
				DeleteEntity(ent);
		}
		s_aRuntime.Clear();
	}

	//------------------------------------------------------------------------------------------------
	// Save / load (text, one object per line)
	//   id;prefab;label;x;y;z;yaw;cat;side;group;link
	//------------------------------------------------------------------------------------------------
	// One text line per object (see Load for the field order).
	protected static void BuildLines(notnull array<string> lines)
	{
		EDN_Sky.Save(lines);
		EDN_Rules.Save(lines);
		EDN_Soldiers.Save(lines);
		foreach (EDN_Item item : s_aItems)
		{
			string head = string.Format("%1;%2;%3;%4;%5;%6", item.m_iId, item.m_sPrefab, item.m_sLabel, item.m_vPos[0], item.m_vPos[1], item.m_vPos[2]);
			string tail = string.Format("%1;%2;%3;%4;%5", item.m_fYaw, item.m_iCat, item.m_iSide, item.m_iGroup, item.m_iLink);
			int once = 0;
			if (item.m_bOnce)
				once = 1;
			string extra = string.Format("%1;%2;%3;%4;%5;%6", item.m_iVehicle, item.m_fRadius, item.m_iActivation, item.m_iEffect, item.m_iMessage, once);
			string orders = string.Format("%1;%2;%3;%4;%5", item.m_iStance, item.m_iSpeed, item.m_iBehavior, item.m_iTarget, item.m_sLoadout);
			lines.Insert(head + ";" + tail + ";" + extra + ";" + orders + ";" + BuildMore(item));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Fields 22-31: dead;locked;type;watch ids;all;delay;text;effect ids;effect kind;count
	// Fields 32-36: hidden ids;loot;crew policy;seat;vehicles whose soldiers get out
	// Fields 37-41: vehicle to get into;who gets in;configured soldier;soldiers a box offers;what for
	protected static string BuildMore(EDN_Item item)
	{
		int dead = 0;
		if (item.m_bDead)
			dead = 1;
		int locked = 0;
		if (item.m_bLocked)
			locked = 1;
		int all = 0;
		if (item.m_bAll)
			all = 1;

		string watch;
		foreach (int watchId : item.m_aWatch)
		{
			if (!watch.IsEmpty())
				watch += ",";
			watch += watchId.ToString();
		}

		string fx;
		foreach (int fxId : item.m_aFx)
		{
			if (!fx.IsEmpty())
				fx += ",";
			fx += fxId.ToString();
		}

		string text = item.m_sText;
		text.Replace(";", ",");
		string hide;
		foreach (int hideId : item.m_aHide)
		{
			if (!hide.IsEmpty())
				hide += ",";
			hide += hideId.ToString();
		}

		string drop;
		foreach (int dropId : item.m_aDrop)
		{
			if (!drop.IsEmpty())
				drop += ",";
			drop += dropId.ToString();
		}

		string loot;
		for (int l = 0; l < item.m_aLootPrefab.Count(); l++)
		{
			if (!loot.IsEmpty())
				loot += ",";
			loot += item.m_aLootPrefab[l] + ":" + item.m_aLootQty[l].ToString();
		}

		string board = EDN_Soldiers.JoinIds(item.m_aBoard);
		string offer = EDN_Soldiers.JoinIds(item.m_aOffer);
		int off = 0;
		if (item.m_bOff)
			off = 1;
		string note = item.m_sNote;
		note.Replace(";", ",");
		string switches = string.Format(";%1;%2;%3;%4;%5;%6;%7;%8", off, EDN_Soldiers.JoinIds(item.m_aOn), EDN_Soldiers.JoinIds(item.m_aOff), EDN_Soldiers.JoinIds(item.m_aDone), item.m_iHour, item.m_iMinutes, item.m_iClock, item.m_iLeft);
		switches += ";" + note;
		if (item.m_bDropAll)
			switches += ";1";
		else if (item.m_iSkill != 0)
			switches += ";0";
		if (item.m_iSkill != 0)
			switches += ";" + item.m_iSkill;
		string last = string.Format(";%1;%2;%3;%4;%5", item.m_iBoardVehicle, board, item.m_iClass, offer, item.m_iOfferUse);

		return string.Format("%1;%2;%3;%4;%5;%6;%7;%8;%9", dead, locked, item.m_iType, watch, all, item.m_fDelay, text, fx, item.m_iFx) + ";" + item.m_iCount.ToString() + ";" + hide + ";" + loot + ";" + item.m_iCrew.ToString() + ";" + item.m_iSeat.ToString() + ";" + drop + last + switches;
	}

	//------------------------------------------------------------------------------------------------
	static void ParseIds(string text, notnull array<int> ids)
	{
		array<string> pieces = {};
		text.Split(",", pieces, true);
		foreach (string piece : pieces)
		{
			int value = piece.ToInt();
			if (value > 0)
				ids.Insert(value);
		}
	}

	//------------------------------------------------------------------------------------------------
	// "prefab:count,prefab:count"
	protected static void ParseLoot(string text, notnull EDN_Item item)
	{
		array<string> pieces = {};
		text.Split(",", pieces, true);
		foreach (string piece : pieces)
		{
			array<string> halves = {};
			piece.Split(":", halves, true);
			if (halves.Count() < 2)
				continue;

			int qty = halves[1].ToInt();
			if (qty > 0)
			{
				item.m_aLootPrefab.Insert(halves[0]);
				item.m_aLootQty.Insert(Math.ClampInt(qty, 1, 99));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemapIds(notnull array<int> ids, notnull map<int, int> idMap)
	{
		array<int> old = {};
		old.Copy(ids);
		ids.Clear();
		foreach (int oldId : old)
		{
			int mapped;
			if (idMap.Find(oldId, mapped))
				ids.Insert(mapped);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Named missions: every one is a file "$profile:EdenScenarios/<name>.edn"; the names are listed in
	// "index.txt" (listing a folder would raise a script-authorisation prompt).
	//------------------------------------------------------------------------------------------------
	static string GetName()
	{
		return s_sName;
	}

	//------------------------------------------------------------------------------------------------
	// Keeps letters, digits, space, '_' and '-': the name becomes a file name.
	static string CleanName(string name)
	{
		string result;
		string allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-";
		for (int i = 0; i < name.Length(); i++)
		{
			string ch = name.Get(i);
			if (!allowed.Contains(ch))
				ch = "_";
			result += ch;
		}
		result = result.Trim();
		if (result.Length() > 32)
			result = result.Substring(0, 32);
		return result;
	}

	//------------------------------------------------------------------------------------------------
	static string NamePath(string name)
	{
		return string.Format("%1/%2.edn", SaveDir(), name);
	}

	//------------------------------------------------------------------------------------------------
	// Every map has its own folder of missions.
	static string SaveDir()
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode && !mode.GetMapName().IsEmpty())
			return SAVE_DIR + "_" + mode.GetMapName();
		return SAVE_DIR;
	}

	//------------------------------------------------------------------------------------------------
	static bool Exists(string name)
	{
		return !name.IsEmpty() && FileIO.FileExists(NamePath(name));
	}

	//------------------------------------------------------------------------------------------------
	static void GetNames(notnull array<string> names)
	{
		array<string> lines = {};
		ReadFileLines(SaveDir() + "/index.txt", lines);
		foreach (string line : lines)
		{
			string name = CleanName(line);
			if (!name.IsEmpty() && names.Find(name) < 0 && Exists(name))
				names.Insert(name);
		}

		// Saves of the old three-slot version.
		for (int slot = 1; slot <= 3; slot++)
		{
			string legacy = "scenario_" + slot;
			if (names.Find(legacy) < 0 && Exists(legacy))
				names.Insert(legacy);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Files that somebody dropped in the folder. Returns how many are new.
	static int ScanFolder()
	{
		FileIO.MakeDirectory(SaveDir());
		array<string> names = {};
		GetNames(names);
		EDN_FileNames lister = new EDN_FileNames();
		FileIO.FindFiles(lister.OnFile, SaveDir(), ".edn");
		int added = 0;
		foreach (string name : lister.m_aNames)
		{
			// "mission" is the one of EXPORT.
			if (name.IsEmpty() || name == "mission" || names.Find(name) >= 0)
				continue;

			// The list only takes names that the editor could have given.
			if (CleanName(name) != name)
			{
				Print("[EDEN] Mission file skipped, rename it (letters, digits, space, _ and -, 32 at most): " + name, LogLevel.WARNING);
				continue;
			}
			names.Insert(name);
			added++;
		}
		if (added > 0)
			WriteIndex(names);
		return added;
	}

	//------------------------------------------------------------------------------------------------
	// The scenario as text, for the clipboard.
	static string ExportText()
	{
		array<string> lines = {};
		BuildLines(lines);
		string text = EDN_Rules.MapLine() + "\n";
		foreach (string line : lines)
		{
			text += line + "\n";
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// A mission that comes as text: the clipboard or a sample. Nothing changes when the text is no mission.
	static bool ImportText(string text, string name)
	{
		text.Replace("\r", "");
		array<string> raw = {};
		text.Split("\n", raw, true);
		array<string> lines = {};
		foreach (string line : raw)
		{
			array<string> parts = {};
			line.Split(";", parts, false);
			if (parts.Count() >= 11 && parts[0].ToInt() > 0 || parts.Count() > 2 && (parts[0] == "SOLDIER" || parts[0] == EDN_Squads.HEAD) || parts[0] == EDN_Sky.HEAD || parts[0] == EDN_Rules.HEAD)
				lines.Insert(line);
		}
		if (lines.IsEmpty())
			return false;

		LoadLines(lines, name);
		s_sName = CleanName(name);
		EDN_Team.OwnName();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void WriteIndex(notnull array<string> names)
	{
		FileIO.MakeDirectory(SaveDir());
		FileHandle fh = FileIO.OpenFile(SaveDir() + "/index.txt", FileMode.WRITE);
		if (!fh)
			return;

		foreach (string name : names)
		{
			fh.WriteLine(name);
		}
		fh.Close();
	}

	//------------------------------------------------------------------------------------------------
	// Saves (or overwrites) the scenario under a name.
	static string SaveAs(string rawName)
	{
		string name = CleanName(rawName);
		if (name.IsEmpty())
			return "Save failed: type a name first.";
		if (name == "mission")
			return "Save failed: \"mission\" is reserved for EXPORT, pick another name.";

		FileIO.MakeDirectory(SaveDir());
		string path = NamePath(name);
		FileHandle fh = FileIO.OpenFile(path, FileMode.WRITE);
		if (!fh)
			return "Save failed: cannot write " + path;

		array<string> lines = {};
		BuildLines(lines);
		fh.WriteLine(EDN_Rules.MapLine());
		foreach (string line : lines)
		{
			fh.WriteLine(line);
		}
		fh.Close();

		array<string> names = {};
		GetNames(names);
		if (names.Find(name) < 0)
			names.Insert(name);
		WriteIndex(names);

		s_sName = name;
		EDN_Team.OwnName();
		string msg = string.Format("Saved %1 objects as \"%2\".", s_aItems.Count(), name);
		Print("[EDEN] " + msg + " " + path, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	static string DeleteNamed(string name)
	{
		if (!Exists(name))
			return "Nothing to delete.";

		FileIO.DeleteFile(NamePath(name));
		array<string> names = {};
		GetNames(names);
		int at = names.Find(name);
		if (at >= 0)
			names.RemoveOrdered(at);
		WriteIndex(names);

		if (s_sName == name)
			s_sName = string.Empty;
		return string.Format("Deleted \"%1\".", name);
	}

	//------------------------------------------------------------------------------------------------
	// Mission export: the scenario is written as the profile file mission.edn (used by the mission world
	// when the addon carries no data) and baked into the addon script EDN_MissionData.c, so that the
	// published addon contains it and every player who has the addon runs the same mission.
	static string Export()
	{
		array<string> lines = {};
		BuildLines(lines);

		FileIO.MakeDirectory(SaveDir());
		string path = SaveDir() + "/mission.edn";
		FileHandle fh = FileIO.OpenFile(path, FileMode.WRITE);
		if (!fh)
			return "Export failed: cannot write " + path;

		foreach (string line : lines)
		{
			fh.WriteLine(line);
		}
		fh.Close();

		int spawns = 0;
		foreach (EDN_Item item : s_aItems)
		{
			if (item.m_iCat == EDN_ECat.SYSTEM)
				spawns++;
		}

		string baked = "baked into the addon";
		string script = EDN_MissionData.SCRIPT_PATH;
		FileHandle bake = FileIO.OpenFile(script, FileMode.WRITE);
		if (bake)
		{
			bake.WriteLine("// Generated by the Eden EXPORT button. Do not edit.");
			bake.WriteLine("class EDN_MissionData");
			bake.WriteLine("{");
			bake.WriteLine("\tstatic const string SCRIPT_PATH = \"" + EDN_MissionData.SCRIPT_PATH + "\";");
			bake.WriteLine("");
			bake.WriteLine("\tstatic void Fill(notnull array<string> lines)");
			bake.WriteLine("\t{");
			foreach (string data : lines)
			{
				string safe = data;
				safe.Replace("\\", "/");
				safe.Replace("\"", "'");
				bake.WriteLine("\t\tlines.Insert(\"" + safe + "\");");
			}
			bake.WriteLine("\t}");
			bake.WriteLine("}");
			bake.Close();
		}
		else
		{
			baked = "NOT baked (cannot write " + script + ")";
		}

		string msg = string.Format("Exported %1 objects (%2 spawn points): %3.", s_aItems.Count(), spawns, baked);
		if (spawns == 0)
			msg = msg + " Warning: no spawn point placed, players cannot join.";
		Print("[EDEN] " + msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	protected static int GuessCat(string prefab)
	{
		if (prefab.Contains("/Characters/"))
			return EDN_ECat.UNIT;
		if (prefab.Contains("/Groups/"))
			return EDN_ECat.GROUP;
		if (prefab.Contains("/Vehicles/"))
			return EDN_ECat.VEHICLE;
		if (prefab.Contains("/Waypoints/"))
			return EDN_ECat.WAYPOINT;
		if (prefab.Contains("/Spawning/"))
			return EDN_ECat.SYSTEM;
		return EDN_ECat.OBJECT;
	}

	//------------------------------------------------------------------------------------------------
	protected static int GuessSide(string prefab)
	{
		if (prefab.Contains("BLUFOR"))
			return 0;
		if (prefab.Contains("OPFOR"))
			return 1;
		if (prefab.Contains("INDFOR"))
			return 2;
		if (prefab.Contains("/CIV"))
			return 3;
		return 4;
	}

	//------------------------------------------------------------------------------------------------
	static string LoadNamed(string name)
	{
		if (!Exists(name))
			return string.Format("\"%1\" does not exist.", name);

		array<string> lines = {};
		if (!ReadFileLines(NamePath(name), lines))
			return "Load failed: cannot read " + NamePath(name);

		string result = LoadLines(lines, "\"" + name + "\"");
		s_sName = name;
		EDN_Team.OwnName();
		return result;
	}

	//------------------------------------------------------------------------------------------------
	static bool ReadFileLines(string path, notnull array<string> lines)
	{
		FileHandle fh = FileIO.OpenFile(path, FileMode.READ);
		if (!fh)
			return false;

		string text;
		while (fh.ReadLine(text) >= 0)
		{
			lines.Insert(text);
		}
		fh.Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// One line of a scenario, with the numbers it was written with. False when it is no object.
	protected static bool ParseItem(notnull array<string> parts, notnull EDN_Item item)
	{
		if (parts.Count() >= 11)
		{
			item.m_iId = parts[0].ToInt();
			item.m_sPrefab = parts[1];
			item.m_sLabel = parts[2];
			item.m_vPos = Vector(parts[3].ToFloat(), parts[4].ToFloat(), parts[5].ToFloat());
			item.m_fYaw = parts[6].ToFloat();
			item.m_iCat = parts[7].ToInt();
			item.m_iSide = parts[8].ToInt();
			item.m_iGroup = parts[9].ToInt();
			item.m_iLink = parts[10].ToInt();

			if (parts.Count() >= 17)
			{
				item.m_iVehicle = parts[11].ToInt();
				item.m_fRadius = parts[12].ToFloat();
				item.m_iActivation = parts[13].ToInt();
				item.m_iEffect = parts[14].ToInt();
				item.m_iMessage = parts[15].ToInt();
				item.m_bOnce = parts[16].ToInt() != 0;
			}

			if (parts.Count() >= 22)
			{
				item.m_iStance = parts[17].ToInt();
				item.m_iSpeed = parts[18].ToInt();
				item.m_iBehavior = parts[19].ToInt();
				item.m_iTarget = parts[20].ToInt();
				item.m_sLoadout = parts[21];
			}

			if (parts.Count() >= 32)
			{
				item.m_bDead = parts[22].ToInt() != 0;
				item.m_bLocked = parts[23].ToInt() != 0;
				item.m_iType = parts[24].ToInt();
				ParseIds(parts[25], item.m_aWatch);
				item.m_bAll = parts[26].ToInt() != 0;
				item.m_fDelay = parts[27].ToFloat();
				item.m_sText = parts[28];
				ParseIds(parts[29], item.m_aFx);
				item.m_iFx = parts[30].ToInt();
				item.m_iCount = parts[31].ToInt();
			}

			if (parts.Count() >= 34)
			{
				ParseIds(parts[32], item.m_aHide);
				ParseLoot(parts[33], item);
			}

			if (parts.Count() >= 36)
			{
				item.m_iCrew = Math.ClampInt(parts[34].ToInt(), 0, 3);
				item.m_iSeat = Math.ClampInt(parts[35].ToInt(), 0, 3);
			}

			if (parts.Count() >= 37)
				ParseIds(parts[36], item.m_aDrop);

			if (parts.Count() >= 42)
			{
				item.m_iBoardVehicle = parts[37].ToInt();
				ParseIds(parts[38], item.m_aBoard);
				item.m_iClass = parts[39].ToInt();
				ParseIds(parts[40], item.m_aOffer);
				// A thing that offers nobody yet starts like a new one.
				if (!item.m_aOffer.IsEmpty())
					item.m_iOfferUse = Math.ClampInt(parts[41].ToInt(), 1, 3);
			}

			if (parts.Count() >= 50)
			{
				item.m_bOff = parts[42].ToInt() != 0;
				ParseIds(parts[43], item.m_aOn);
				ParseIds(parts[44], item.m_aOff);
				ParseIds(parts[45], item.m_aDone);
				item.m_iHour = Math.ClampInt(parts[46].ToInt(), 0, 2);
				item.m_iMinutes = Math.ClampInt(parts[47].ToInt(), 0, 1439);
				item.m_iClock = Math.ClampInt(parts[48].ToInt(), -1, EDN_Sky.MAX_SPEED);
				item.m_iLeft = Math.ClampInt(parts[49].ToInt(), 0, 99);
				if (parts.Count() > 50)
					item.m_sNote = parts[50];
				item.m_bDropAll = parts.Count() > 51 && parts[51].ToInt() != 0;
				if (parts.Count() > 52)
					item.m_iSkill = Math.ClampInt(parts[52].ToInt(), 0, EDN_Skill.EXPERT);
			}
			return true;
		}

		if (parts.Count() < 6)
			return false;

		// Format of the first prototype: prefab;label;x;y;z;yaw
		item.m_sPrefab = parts[0];
		item.m_sLabel = parts[1];
		item.m_vPos = Vector(parts[2].ToFloat(), parts[3].ToFloat(), parts[4].ToFloat());
		item.m_fYaw = parts[5].ToFloat();
		item.m_iCat = GuessCat(item.m_sPrefab);
		item.m_iSide = GuessSide(item.m_sPrefab);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The same objects with the same numbers, for the server: the editor keeps sending changes to them.
	static string LoadSame(notnull array<string> lines, string source)
	{
		s_bKeepIds = true;
		string result = LoadLines(lines, source);
		s_bKeepIds = false;
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// Replaces the scenario with the objects described by the lines (Save / Export format).
	static string LoadLines(notnull array<string> lines, string source)
	{
		if (s_bPlaying)
			Stop();
		Clear();

		map<int, int> idMap = new map<int, int>();
		map<int, int> groupMap = new map<int, int>();
		array<int> links = {};	// old link id per created item, same order as created
		array<int> vehicles = {};	// old vehicle id per created item
		array<int> targets = {};	// old trigger target id per created item
		array<EDN_Item> created = {};
		int missing = 0;

		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Split(";", parts, false);
			if (EDN_Sky.Load(parts) || EDN_Rules.Load(parts) || EDN_Soldiers.Load(parts))
				continue;

			EDN_Item item = new EDN_Item();
			if (!ParseItem(parts, item))
				continue;

			// The numbers of the text are translated once everything is there.
			int oldId = item.m_iId;
			int oldLink = item.m_iLink;
			int oldVehicle = item.m_iVehicle;
			int oldTarget = item.m_iTarget;
			int oldGroup = item.m_iGroup;
			item.m_iLink = 0;
			item.m_iVehicle = 0;
			item.m_iTarget = 0;
			item.m_iGroup = 0;
			if (s_bKeepIds && oldId > 0)
				s_iNextId = EDN_Team.NextNumber(s_iNextId, oldId);
			else
				item.m_iId = s_iNextId++;

			if (oldGroup > 0)
			{
				int newGroup;
				if (!groupMap.Find(oldGroup, newGroup))
				{
					if (s_bKeepIds)
						newGroup = oldGroup;
					else
						newGroup = s_iNextGroup;
					s_iNextGroup = EDN_Team.NextNumber(s_iNextGroup, newGroup);
					groupMap.Insert(oldGroup, newGroup);
				}
				item.m_iGroup = newGroup;
			}

			// An object of a mod that is not active stays in the scenario, without an entity.
			if (!Spawn(item))
			{
				item.m_bMissing = true;
				missing++;
				Print("[EDEN] Load: missing prefab " + item.m_sPrefab, LogLevel.WARNING);
			}

			s_aItems.Insert(item);
			created.Insert(item);
			links.Insert(oldLink);
			vehicles.Insert(oldVehicle);
			targets.Insert(oldTarget);
			if (oldId > 0)
				idMap.Insert(oldId, item.m_iId);
		}

		for (int i = 0; i < created.Count(); i++)
		{
			int newLink;
			if (links[i] > 0 && idMap.Find(links[i], newLink))
				created[i].m_iLink = newLink;

			int newTarget;
			if (targets[i] > 0 && idMap.Find(targets[i], newTarget))
				created[i].m_iTarget = newTarget;

			RemapIds(created[i].m_aWatch, idMap);
			RemapIds(created[i].m_aFx, idMap);
			RemapIds(created[i].m_aHide, idMap);
			RemapIds(created[i].m_aDrop, idMap);
			RemapIds(created[i].m_aBoard, idMap);
			RemapIds(created[i].m_aOn, idMap);
			RemapIds(created[i].m_aOff, idMap);
			RemapIds(created[i].m_aDone, idMap);
			int newCarrier;
			if (created[i].m_iBoardVehicle > 0 && !idMap.Find(created[i].m_iBoardVehicle, newCarrier))
				newCarrier = 0;
			created[i].m_iBoardVehicle = newCarrier;

			// Triggers of older saves: "destroyed" was an activation with a single watched object.
			if (created[i].m_iCat == EDN_ECat.TRIGGER && created[i].m_iActivation == EDN_Triggers.ACT_DESTROYED)
			{
				created[i].m_iType = 1;
				created[i].m_iActivation = 4;
				if (created[i].m_iTarget > 0 && created[i].m_aWatch.IsEmpty())
					created[i].m_aWatch.Insert(created[i].m_iTarget);
			}

			int newVehicle;
			if (vehicles[i] > 0 && idMap.Find(vehicles[i], newVehicle))
			{
				created[i].m_iVehicle = newVehicle;
				QueueSeat(created[i]);
			}
		}

		string msg = string.Format("Loaded %1 objects from %2.", created.Count(), source);
		if (missing > 0)
			msg = string.Format("Loaded %1 objects from %2. %3 of them belong to a mod that is not active: they are kept but not shown.", created.Count(), source, missing);
		Print("[EDEN] " + msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	// Changes of the undo list, of other editors and, on the server, of the editor (see EDN_Live and EDN_Team)
	//------------------------------------------------------------------------------------------------
	// Only the objects in the list are touched. In a running mission they join it.
	static void Merge(notnull array<ref EDN_Change> changes)
	{
		int gone = 0;
		foreach (EDN_Change counted : changes)
		{
			if (counted.m_sAfter.IsEmpty())
				gone++;
		}

		// Another mission was loaded: making everything again is much faster.
		if (!s_bPlaying && gone > 30 && gone * 2 > s_aItems.Count())
		{
			EDN_Board board = new EDN_Board();
			board.SetCurrent();
			board.Apply(changes);
			array<string> lines = {};
			board.GetLines(lines);
			Restore(lines);
			return;
		}

		array<int> dressed = {};
		foreach (EDN_Change removed : changes)
		{
			if (!removed.m_sAfter.IsEmpty())
				continue;

			if (removed.m_iId == EDN_Sky.NUMBER)
				EDN_Sky.Clear();
			else if (removed.m_iId == EDN_Rules.NUMBER)
				EDN_Rules.Clear();
			else if (removed.m_iId < 0)
				EDN_Soldiers.Drop(-removed.m_iId);
			else
				RemoveItem(Find(removed.m_iId));
		}

		array<EDN_Item> changed = {};
		foreach (EDN_Change change : changes)
		{
			if (change.m_sAfter.IsEmpty())
				continue;

			array<string> parts = {};
			change.m_sAfter.Split(";", parts, false);
			if (EDN_Sky.Load(parts) || EDN_Rules.Load(parts))
				continue;
			if (EDN_Soldiers.Replace(parts))
			{
				dressed.Insert(-change.m_iId);
				continue;
			}

			ref EDN_Item wanted = new EDN_Item();
			if (!ParseItem(parts, wanted) || wanted.m_iId <= 0)
				continue;

			EDN_Item item = Find(wanted.m_iId);
			if (!item)
			{
				s_iNextId = EDN_Team.NextNumber(s_iNextId, wanted.m_iId);
				s_iNextGroup = EDN_Team.NextNumber(s_iNextGroup, wanted.m_iGroup);
				InsertAfter(wanted, change.m_iPrevAfter);
				if (!Spawn(wanted))
					wanted.m_bMissing = true;
				changed.Insert(wanted);
				continue;
			}
			TakeOver(item, wanted);
			changed.Insert(item);
		}

		// While editing, the units that are placed as a changed soldier show his new equipment.
		if (!s_bPlaying && !dressed.IsEmpty())
		{
			foreach (EDN_Item unit : s_aItems)
			{
				if (unit.m_iClass > 0 && dressed.Find(unit.m_iClass) >= 0 && changed.Find(unit) < 0)
					Rebuild(unit);
			}
		}

		foreach (EDN_Item touched : changed)
		{
			JoinRun(touched);
		}
		if (s_bPlaying && Replication.IsServer())
			RefreshRun();
	}

	//------------------------------------------------------------------------------------------------
	// See EDN_Board.Prev for the meaning of "prev". The order is the one of the waypoints.
	protected static void InsertAfter(EDN_Item item, int prev)
	{
		int at = -1;
		if (prev < 0 || prev == EDN_Board.FIRST || prev == EDN_Sky.NUMBER || prev == EDN_Rules.NUMBER)
			at = 0;
		else if (prev > 0)
		{
			foreach (int i, EDN_Item other : s_aItems)
			{
				if (other.m_iId == prev)
					at = i + 1;
			}
		}

		if (at >= 0)
			s_aItems.InsertAt(item, at);
		else
			s_aItems.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	// The same order as on the server.
	static void Reorder(notnull array<int> order)
	{
		array<ref EDN_Item> sorted = {};
		foreach (int id : order)
		{
			EDN_Item item = Find(id);
			if (item)
				sorted.Insert(item);
		}
		foreach (EDN_Item rest : s_aItems)
		{
			if (order.Find(rest.m_iId) < 0)
				sorted.Insert(rest);
		}
		s_aItems.Clear();
		foreach (EDN_Item kept : sorted)
		{
			s_aItems.Insert(kept);
		}
	}

	//------------------------------------------------------------------------------------------------
	// This editor got his own block of numbers.
	static void UseNumbers()
	{
		s_iNextId = Math.Max(s_iNextId, EDN_Team.FirstNumber());
		s_iNextGroup = Math.Max(s_iNextGroup, EDN_Team.FirstNumber());
		EDN_Soldiers.UseNumbers();
	}

	//------------------------------------------------------------------------------------------------
	static void SetName(string name)
	{
		s_sName = name;
	}

	//------------------------------------------------------------------------------------------------
	// Hosted game: the editor already changed the object itself, only the run has to follow.
	static void ChangeHere(EDN_Item item, string before)
	{
		if (!item)
			return;

		array<string> parts = {};
		before.Split(";", parts, false);
		if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			item.m_bFired = false;
			if (parts.Count() >= 34)
			{
				array<int> hidden = {};
				ParseIds(parts[32], hidden);
				foreach (int id : hidden)
				{
					if (item.m_aHide.Find(id) < 0)
						RevealItem(Find(id));
				}
			}
		}
		else if (item.m_iCat == EDN_ECat.WAYPOINT && item.m_Running && item.m_Running == item.m_Entity)
			Rebuild(item);
		else if (item.m_iCat == EDN_ECat.UNIT && parts.Count() >= 11 && parts[9].ToInt() != item.m_iGroup)
			item.m_Running = null;
		JoinRun(item);
	}

	//------------------------------------------------------------------------------------------------
	// Copies the settings of the editor's version into an object of the running mission.
	protected static void TakeOver(EDN_Item item, EDN_Item wanted)
	{
		bool moved = vector.DistanceSq(item.m_vPos, wanted.m_vPos) > 0.0004 || Math.AbsFloat(item.m_fYaw - wanted.m_fYaw) > 0.1;
		bool boards = item.m_iVehicle == 0 && wanted.m_iVehicle > 0;
		bool other = item.m_sPrefab != wanted.m_sPrefab || item.m_iClass != wanted.m_iClass;
		if (item.m_iVehicle > 0 && (item.m_iVehicle != wanted.m_iVehicle || item.m_iSeat != wanted.m_iSeat))
			other = true;
		if (item.m_iCat == EDN_ECat.WAYPOINT && (moved || item.m_fDelay != wanted.m_fDelay || item.m_iLink != wanted.m_iLink))
			other = true;
		if (item.m_iGroup != wanted.m_iGroup)
			item.m_Running = null;
		if (!s_bPlaying && (item.m_bDead != wanted.m_bDead || item.m_iStance != wanted.m_iStance))
			other = true;

		// Somebody who died is not brought back by a change of his vehicle.
		if (item.m_iCat == EDN_ECat.UNIT && item.m_iVehicle > 0 && !wanted.m_iVehicle && IsDestroyed(item))
		{
			other = false;
			moved = false;
		}

		foreach (int hidden : item.m_aHide)
		{
			if (wanted.m_aHide.Find(hidden) < 0)
				RevealItem(Find(hidden));
		}

		bool rearm = item.m_iCat == EDN_ECat.TRIGGER;
		item.m_sPrefab = wanted.m_sPrefab;
		item.m_sLabel = wanted.m_sLabel;
		item.m_iSide = wanted.m_iSide;
		item.m_vPos = wanted.m_vPos;
		item.m_fYaw = wanted.m_fYaw;
		item.m_iGroup = wanted.m_iGroup;
		item.m_iLink = wanted.m_iLink;
		item.m_iVehicle = wanted.m_iVehicle;
		item.m_fRadius = wanted.m_fRadius;
		item.m_iActivation = wanted.m_iActivation;
		item.m_iEffect = wanted.m_iEffect;
		item.m_iMessage = wanted.m_iMessage;
		item.m_bOnce = wanted.m_bOnce;
		item.m_iStance = wanted.m_iStance;
		item.m_iSpeed = wanted.m_iSpeed;
		item.m_iBehavior = wanted.m_iBehavior;
		item.m_iTarget = wanted.m_iTarget;
		item.m_sLoadout = wanted.m_sLoadout;
		item.m_bDead = wanted.m_bDead;
		item.m_bLocked = wanted.m_bLocked;
		item.m_iCrew = wanted.m_iCrew;
		item.m_iSeat = wanted.m_iSeat;
		item.m_iBoardVehicle = wanted.m_iBoardVehicle;
		item.m_iClass = wanted.m_iClass;
		item.m_iOfferUse = wanted.m_iOfferUse;
		item.m_bOff = wanted.m_bOff;
		item.m_bDropAll = wanted.m_bDropAll;
		item.m_iSkill = wanted.m_iSkill;
		item.m_iHour = wanted.m_iHour;
		item.m_iMinutes = wanted.m_iMinutes;
		item.m_iClock = wanted.m_iClock;
		item.m_iLeft = wanted.m_iLeft;
		item.m_sNote = wanted.m_sNote;
		item.m_aOn.Copy(wanted.m_aOn);
		item.m_aOff.Copy(wanted.m_aOff);
		item.m_aDone.Copy(wanted.m_aDone);
		item.m_iType = wanted.m_iType;
		item.m_bAll = wanted.m_bAll;
		item.m_fDelay = wanted.m_fDelay;
		item.m_sText = wanted.m_sText;
		item.m_iFx = wanted.m_iFx;
		item.m_iCount = wanted.m_iCount;
		item.m_aDrop.Copy(wanted.m_aDrop);
		item.m_aBoard.Copy(wanted.m_aBoard);
		item.m_aOffer.Copy(wanted.m_aOffer);
		item.m_aWatch.Copy(wanted.m_aWatch);
		item.m_aFx.Copy(wanted.m_aFx);
		item.m_aHide.Copy(wanted.m_aHide);
		item.m_aLootPrefab.Copy(wanted.m_aLootPrefab);
		item.m_aLootQty.Copy(wanted.m_aLootQty);
		if (rearm)
			item.m_bFired = false;

		if (item.m_iCat == EDN_ECat.SYSTEM)
			ApplySpawnPoint(item);
		if (IsDataOnly(item))
			return;

		if (other && !moved)
			Respawn(item);
		else if (other)
			Rebuild(item);
		else if (boards)
			QueueSeat(item);
		else if (moved)
			Settle(item);
	}

	//------------------------------------------------------------------------------------------------
	// An object that was added, changed or made again takes part in the running mission.
	static void JoinRun(EDN_Item item)
	{
		if (!s_bPlaying || !item || !Replication.IsServer())
			return;

		if (item.m_iCat == EDN_ECat.EFFECT)
		{
			EDN_Effects.Changed(item);
			return;
		}
		if (item.m_iCat == EDN_ECat.MARKER)
		{
			EDN_Markers.Changed(item);
			return;
		}
		if (!item.m_Entity)
			return;

		bool fresh = item.m_Running != item.m_Entity;
		item.m_Running = item.m_Entity;
		if (item.m_iCat == EDN_ECat.WAYPOINT)
		{
			if (fresh)
				HandOver(item);
			return;
		}
		if (item.m_iCat == EDN_ECat.OBJECT)
		{
			string loot = LootText(item);
			if (!fresh && loot == item.m_sLootDone)
				return;

			// What is inside cannot be told from what was put in: a changed list starts with an empty box.
			if (!fresh)
			{
				Respawn(item);
				item.m_Running = item.m_Entity;
			}
			item.m_sLootDone = loot;
			FreeSupplies(item);
			ApplyLoot(item);
			return;
		}
		if (item.m_iCat == EDN_ECat.VEHICLE)
		{
			if (item.m_bLocked)
				EDN_Effects.LockVehicle(item.m_Entity);
			else if (!fresh)
				EDN_Effects.UnlockVehicle(item.m_Entity);
			return;
		}
		if (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP)
			return;

		if (fresh && item.m_iCat == EDN_ECat.UNIT)
			JoinGroup(item);
		if (fresh)
		{
			foreach (EDN_Item waypoint : s_aItems)
			{
				if (waypoint.m_iCat == EDN_ECat.WAYPOINT && waypoint.m_iLink == item.m_iId && waypoint.m_Entity)
				{
					waypoint.m_Running = waypoint.m_Entity;
					HandOver(waypoint);
				}
			}
		}

		// The members of a group appear one after another.
		int wait = 0;
		if (fresh && item.m_iCat == EDN_ECat.GROUP)
			wait = 4000;
		GetGame().GetCallqueue().CallLater(OrdersOf, wait, false, item);
		if (item.m_bDead && item.m_iCat == EDN_ECat.UNIT && !IsDestroyed(item))
			EDN_Effects.KillUnit(item.m_Entity);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OrdersOf(EDN_Item item)
	{
		if (!s_bPlaying || !item || !item.m_Entity)
			return;

		array<IEntity> units = {};
		GetUnits(item.m_Entity, units);
		foreach (IEntity unit : units)
		{
			ApplyOrders(unit, item, MaxCause());
		}
	}

	//------------------------------------------------------------------------------------------------
	// A unit made during the mission: into the AI group of its editor group, or into one of its own.
	protected static void JoinGroup(EDN_Item item)
	{
		SetAI(item.m_Entity, true);
		SetDamage(item.m_Entity, true);
		if (item.m_bDead)
			return;

		SCR_AIGroup group;
		if (item.m_iGroup > 0)
		{
			foreach (EDN_Item mate : s_aItems)
			{
				if (mate == item || mate.m_iGroup != item.m_iGroup || !mate.m_Entity || mate.m_Running != mate.m_Entity)
					continue;

				group = SCR_AIGroup.Cast(GroupOf(mate));
				if (group)
					break;
			}
		}
		if (!group)
			group = SpawnRuntimeGroup(item);
		if (group)
			group.AddAgentFromControlledEntity(item.m_Entity);
		Print(string.Format("[EDEN] %1 %2 joins the running mission", item.m_iId, item.m_sLabel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// AI group of a unit or group of the mission.
	static AIGroup GroupOf(EDN_Item item)
	{
		if (!item || !item.m_Entity)
			return null;
		if (item.m_iCat == EDN_ECat.GROUP)
			return AIGroup.Cast(item.m_Entity);

		AIControlComponent control = AIControlComponent.Cast(item.m_Entity.FindComponent(AIControlComponent));
		if (!control || !control.GetControlAIAgent())
			return null;
		return control.GetControlAIAgent().GetParentGroup();
	}

	//------------------------------------------------------------------------------------------------
	// A waypoint placed or changed during the mission goes to the end of the route of its unit.
	protected static void HandOver(EDN_Item item)
	{
		AIWaypoint waypoint = AIWaypoint.Cast(item.m_Entity);
		AIGroup group = GroupOf(Find(item.m_iLink));
		if (!waypoint || !group)
			return;

		foreach (EDN_Item trigger : s_aItems)
		{
			if (trigger.m_iCat != EDN_ECat.TRIGGER || trigger.m_bFired || trigger.m_iEffect != EDN_Triggers.EFFECT_RELEASE || trigger.m_iLink != item.m_iId)
				continue;

			s_mGate.Set(item.m_iId, group);
			return;
		}

		AIWaypointCycle cycle = AIWaypointCycle.Cast(waypoint);
		if (cycle)
		{
			array<AIWaypoint> looped = {};
			foreach (EDN_Item other : s_aItems)
			{
				if (other == item)
					break;
				if (other.m_iCat == EDN_ECat.WAYPOINT && other.m_iLink == item.m_iLink && AIWaypoint.Cast(other.m_Entity))
					looped.Insert(AIWaypoint.Cast(other.m_Entity));
			}
			if (looped.IsEmpty())
				return;
			cycle.SetWaypoints(looped);
		}
		item.m_bFired = false;
		item.m_iHoldTick = 0;
		item.m_Route = group;
		group.AddWaypoint(waypoint);
		Print(string.Format("[EDEN] Waypoint %1 given to %2 during the mission", item.m_iId, item.m_iLink), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// An object is deleted during the mission: nobody may keep using it.
	protected static void LeaveRun(EDN_Item item)
	{
		if (!Replication.IsServer())
			return;

		if (item.m_iCat == EDN_ECat.EFFECT)
			EDN_Effects.Forget(item.m_iId);
		else if (item.m_iCat == EDN_ECat.MARKER)
			EDN_Markers.Forget(item.m_iId);
		else if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			foreach (int hidden : item.m_aHide)
			{
				RevealItem(Find(hidden));
			}
		}
		else if (item.m_iCat == EDN_ECat.WAYPOINT)
			TakeBack(item);
	}

	//------------------------------------------------------------------------------------------------
	protected static void TakeBack(EDN_Item item)
	{
		AIWaypoint waypoint = AIWaypoint.Cast(item.m_Entity);
		AIGroup group = item.m_Route;
		item.m_Route = null;
		s_mGate.Remove(item.m_iId);
		if (!waypoint || !group)
			return;

		array<AIWaypoint> route = {};
		group.GetWaypoints(route);
		if (route.Find(waypoint) >= 0)
			group.RemoveWaypoint(waypoint);
	}

	//------------------------------------------------------------------------------------------------
	// What the boxes offer depends on several objects, so they are looked at together.
	static void RefreshRun()
	{
		HideLate();
		EDN_Boxes.Refresh();
	}

	//------------------------------------------------------------------------------------------------
	// Undo / redo: same scenario name, same numbers.
	static void Restore(notnull array<string> lines)
	{
		string name = s_sName;
		array<int> selected = {};
		selected.Copy(s_aSel);
		s_bKeepIds = true;
		LoadLines(lines, "history");
		s_bKeepIds = false;
		s_sName = name;
		foreach (int id : selected)
		{
			if (Find(id))
				Toggle(id);
		}
	}
}
