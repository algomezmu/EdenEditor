// Palette of prefabs the editor can place, organised like the Arma 3 Eden "Create" panel.
// Side: 0 BLUFOR, 1 OPFOR, 2 INDFOR, 3 CIV, 4 none.
// One source of the CREATE list (the game or a mod) and its sub-sections, in alphabetical order.
class EDN_PalGroup
{
	string m_sName;
	ref array<int> m_aItems = {};
}

class EDN_PalSource
{
	string m_sName;
	int m_iTotal;
	ref array<ref EDN_PalGroup> m_aGroups = {};
}

class EDN_Palette
{
	protected static ref array<string> s_aLabel = {};
	protected static ref array<string> s_aPrefab = {};
	protected static ref array<int> s_aCat = {};
	protected static ref array<int> s_aSide = {};
	protected static ref array<string> s_aSource = {};
	protected static ref array<string> s_aGroup = {};
	protected static ref array<string> s_aHay = {};		// lower case text the search looks in
	protected static ref map<string, int> s_mIndex = new map<string, int>();
	protected static ref map<string, ref array<ref EDN_PalSource>> s_mTree = new map<string, ref array<ref EDN_PalSource>>();
	protected static int s_iTreeCount;
	protected static int s_iBuiltIn;		// entries before this one are the hand-made lists
	protected static bool s_bInit;

	static const string VANILLA = "Vanilla";

	//------------------------------------------------------------------------------------------------
	// source: "Vanilla" or the name of the mod that provides the prefab; group: sub-section inside a tab.
	static void AddEx(int cat, int side, string label, string prefab, string source, string group)
	{
		// The saved scenarios separate their fields with this character.
		label.Replace(";", " ");
		string hay = label + " " + PathOf(prefab) + " " + source + " " + group;
		hay.ToLower();
		hay.Replace("_", " ");
		s_aHay.Insert(hay);
		string key = string.Format("%1|%2", cat, PathOf(prefab));
		if (!s_mIndex.Contains(key))
			s_mIndex.Insert(key, s_aCat.Count());

		s_aCat.Insert(cat);
		s_aSide.Insert(side);
		s_aLabel.Insert(label);
		s_aPrefab.Insert(prefab);
		s_aSource.Insert(source);
		s_aGroup.Insert(group);
	}

	//------------------------------------------------------------------------------------------------
	// "{GUID}Prefabs/Thing.et" -> "Prefabs/Thing.et"
	static string PathOf(string prefab)
	{
		int brace = prefab.IndexOf("}");
		if (brace < 0)
			return prefab;
		return prefab.Substring(brace + 1, prefab.Length() - brace - 1);
	}

	//------------------------------------------------------------------------------------------------
	// Entry with that prefab path in any category of real objects, or -1.
	static int IndexOf(string path)
	{
		array<int> cats = {EDN_ECat.OBJECT, EDN_ECat.VEHICLE, EDN_ECat.UNIT, EDN_ECat.GROUP, EDN_ECat.WAYPOINT, EDN_ECat.SYSTEM};
		foreach (int cat : cats)
		{
			int index;
			if (s_mIndex.Find(string.Format("%1|%2", cat, path), index))
				return index;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Name of an entry that is still valid in another session, for the favourites.
	static string KeyOf(int index)
	{
		Init();
		return string.Format("%1|%2", s_aCat[index], PathOf(s_aPrefab[index]));
	}

	//------------------------------------------------------------------------------------------------
	static int IndexOfKey(string key)
	{
		Init();
		int index;
		if (s_mIndex.Find(key, index))
			return index;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected static void A(int cat, int side, string label, string prefab)
	{
		AddEx(cat, side, label, prefab, VANILLA, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// "Folder/Some_Prefab_01.et;Other/Thing.et" below prefix -> one palette entry each (label from the file name).
	static void AddList(int cat, int side, string group, string prefix, string files)
	{
		AddListFrom(cat, side, VANILLA, group, prefix, files);
	}

	//------------------------------------------------------------------------------------------------
	static void AddListFrom(int cat, int side, string source, string group, string prefix, string files)
	{
		array<string> parts = {};
		files.Split(";", parts, true);
		foreach (string rel : parts)
		{
			AddEx(cat, side, LabelOf(rel), prefix + rel, source, group);
		}
	}

	//------------------------------------------------------------------------------------------------
	static string LabelOf(string path)
	{
		string name = FilePath.StripPath(path);
		name = FilePath.StripExtension(name);
		name.Replace("_", " ");
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static string TabName(int cat)
	{
		switch (cat)
		{
			case EDN_ECat.UNIT: return "UNITS";
			case EDN_ECat.GROUP: return "GROUPS";
			case EDN_ECat.VEHICLE: return "VEHICLES";
			case EDN_ECat.OBJECT: return "OBJECTS";
			case EDN_ECat.WAYPOINT: return "WAYPOINTS";
			case EDN_ECat.TRIGGER: return "TRIGGERS";
			case EDN_ECat.EFFECT: return "EFFECTS";
			case EDN_ECat.MARKER: return "MARKERS";
		}
		return "SYSTEMS";
	}

	//------------------------------------------------------------------------------------------------
	static void Init()
	{
		if (s_bInit)
			return;

		s_bInit = true;

		string us = "Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_";
		A(EDN_ECat.UNIT, 0, "Rifleman", us + "Rifleman.et");
		A(EDN_ECat.UNIT, 0, "Autorifleman", us + "AR.et");
		A(EDN_ECat.UNIT, 0, "Machinegunner", us + "MG.et");
		A(EDN_ECat.UNIT, 0, "Grenadier", us + "GL.et");
		A(EDN_ECat.UNIT, 0, "Light AT", us + "LAT.et");
		A(EDN_ECat.UNIT, 0, "Medic", us + "Medic.et");
		A(EDN_ECat.UNIT, 0, "Engineer", us + "Engineer.et");
		A(EDN_ECat.UNIT, 0, "Sniper", us + "Sniper.et");
		A(EDN_ECat.UNIT, 0, "Team Leader", us + "TL.et");
		A(EDN_ECat.UNIT, 0, "Squad Leader", us + "SL.et");
		A(EDN_ECat.UNIT, 0, "Platoon Leader", us + "PL.et");
		A(EDN_ECat.UNIT, 0, "Officer", us + "Officer.et");
		A(EDN_ECat.UNIT, 0, "Radio Operator", us + "RTO.et");
		A(EDN_ECat.UNIT, 0, "Crew", us + "Crew.et");
		A(EDN_ECat.UNIT, 0, "Helicopter Pilot", us + "HeliPilot.et");
		A(EDN_ECat.UNIT, 0, "Unarmed", us + "Unarmed.et");

		string ru = "Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_";
		A(EDN_ECat.UNIT, 1, "Rifleman", ru + "Rifleman.et");
		A(EDN_ECat.UNIT, 1, "Autorifleman", ru + "AR.et");
		A(EDN_ECat.UNIT, 1, "Machinegunner", ru + "MG.et");
		A(EDN_ECat.UNIT, 1, "Grenadier", ru + "GL.et");
		A(EDN_ECat.UNIT, 1, "Light AT", ru + "LAT.et");
		A(EDN_ECat.UNIT, 1, "Anti-Tank", ru + "AT.et");
		A(EDN_ECat.UNIT, 1, "Medic", ru + "Medic.et");
		A(EDN_ECat.UNIT, 1, "Engineer", ru + "Engineer.et");
		A(EDN_ECat.UNIT, 1, "Sharpshooter", ru + "Sharpshooter.et");
		A(EDN_ECat.UNIT, 1, "Squad Leader", ru + "SL.et");
		A(EDN_ECat.UNIT, 1, "Platoon Leader", ru + "PL.et");
		A(EDN_ECat.UNIT, 1, "Officer", ru + "Officer.et");
		A(EDN_ECat.UNIT, 1, "Radio Operator", ru + "RTO.et");
		A(EDN_ECat.UNIT, 1, "Crew", ru + "Crew.et");
		A(EDN_ECat.UNIT, 1, "Helicopter Pilot", ru + "HeliPilot.et");
		A(EDN_ECat.UNIT, 1, "Unarmed", ru + "Unarmed.et");

		string fia = "Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_";
		A(EDN_ECat.UNIT, 2, "Rifleman", fia + "Rifleman.et");
		A(EDN_ECat.UNIT, 2, "Machinegunner", fia + "MG.et");
		A(EDN_ECat.UNIT, 2, "Light AT", fia + "LAT.et");
		A(EDN_ECat.UNIT, 2, "Anti-Tank", fia + "AT.et");
		A(EDN_ECat.UNIT, 2, "Medic", fia + "Medic.et");
		A(EDN_ECat.UNIT, 2, "Sapper", fia + "Sapper.et");
		A(EDN_ECat.UNIT, 2, "Sharpshooter", fia + "Sharpshooter.et");
		A(EDN_ECat.UNIT, 2, "Squad Leader", fia + "SL.et");
		A(EDN_ECat.UNIT, 2, "Platoon Leader", fia + "PL.et");
		A(EDN_ECat.UNIT, 2, "Radio Operator", fia + "RTO.et");
		A(EDN_ECat.UNIT, 2, "Unarmed", fia + "Unarmed.et");

		string civ = "Prefabs/Characters/Factions/CIV/";
		A(EDN_ECat.UNIT, 3, "Civilian (random)", civ + "GenericCivilians/Character_CIV_Randomized.et");
		A(EDN_ECat.UNIT, 3, "Businessman", civ + "Businessman/Character_CIV_Businessman_Randomized.et");
		A(EDN_ECat.UNIT, 3, "Construction Worker", civ + "ConstructionWorker/Character_CIV_ConstructionWorker_Randomized.et");
		A(EDN_ECat.UNIT, 3, "Dock Worker", civ + "Dockworker/Character_CIV_Dockworker_Randomized.et");

		string gus = "Prefabs/Groups/BLUFOR/Group_US_";
		A(EDN_ECat.GROUP, 0, "Rifle Squad", gus + "RifleSquad.et");
		A(EDN_ECat.GROUP, 0, "Fire Team", gus + "FireTeam.et");
		A(EDN_ECat.GROUP, 0, "Light Fire Team", gus + "LightFireTeam.et");
		A(EDN_ECat.GROUP, 0, "Machinegun Team", gus + "MachineGunTeam.et");
		A(EDN_ECat.GROUP, 0, "Sniper Team", gus + "SniperTeam.et");
		A(EDN_ECat.GROUP, 0, "Recon Team", gus + "ReconTeam.et");
		A(EDN_ECat.GROUP, 0, "Sentry Team", gus + "SentryTeam.et");
		A(EDN_ECat.GROUP, 0, "AT Team", gus + "Team_LAT.et");
		A(EDN_ECat.GROUP, 0, "Grenadier Team", gus + "Team_GL.et");
		A(EDN_ECat.GROUP, 0, "Suppression Team", gus + "Team_Suppress.et");
		A(EDN_ECat.GROUP, 0, "Medical Section", gus + "MedicalSection.et");
		A(EDN_ECat.GROUP, 0, "Engineer Team", gus + "EngineerTeam.et");
		A(EDN_ECat.GROUP, 0, "Sapper Team", gus + "SapperTeam.et");
		A(EDN_ECat.GROUP, 0, "Ammo Team", gus + "AmmoTeam.et");
		A(EDN_ECat.GROUP, 0, "Platoon HQ", gus + "PlatoonHQ.et");

		string gru = "Prefabs/Groups/OPFOR/Group_USSR_";
		A(EDN_ECat.GROUP, 1, "Rifle Squad", gru + "RifleSquad.et");
		A(EDN_ECat.GROUP, 1, "Fire Group", gru + "FireGroup.et");
		A(EDN_ECat.GROUP, 1, "Light Fire Team", gru + "LightFireTeam.et");
		A(EDN_ECat.GROUP, 1, "Machinegun Team", gru + "MachineGunTeam.et");
		A(EDN_ECat.GROUP, 1, "Maneuver Group", gru + "ManeuverGroup.et");
		A(EDN_ECat.GROUP, 1, "Search Group", gru + "SearchGroup.et");
		A(EDN_ECat.GROUP, 1, "Sentry Team", gru + "SentryTeam.et");
		A(EDN_ECat.GROUP, 1, "AT Team", gru + "Team_AT.et");
		A(EDN_ECat.GROUP, 1, "Light AT Team", gru + "Team_LAT.et");
		A(EDN_ECat.GROUP, 1, "Grenadier Team", gru + "Team_GL.et");
		A(EDN_ECat.GROUP, 1, "Suppression Team", gru + "Team_Suppress.et");
		A(EDN_ECat.GROUP, 1, "Medical Section", gru + "MedicalSection.et");
		A(EDN_ECat.GROUP, 1, "Engineer Team", gru + "EngineerTeam.et");
		A(EDN_ECat.GROUP, 1, "Sapper Team", gru + "SapperTeam.et");
		A(EDN_ECat.GROUP, 1, "Platoon HQ", gru + "PlatoonHQ.et");

		string gfia = "Prefabs/Groups/INDFOR/Group_FIA_";
		A(EDN_ECat.GROUP, 2, "Rifle Squad", gfia + "RifleSquad.et");
		A(EDN_ECat.GROUP, 2, "Fire Team", gfia + "FireTeam.et");
		A(EDN_ECat.GROUP, 2, "Light Fire Team", gfia + "LightFireTeam.et");
		A(EDN_ECat.GROUP, 2, "Machinegun Team", gfia + "MachineGunTeam.et");
		A(EDN_ECat.GROUP, 2, "Recon Team", gfia + "ReconTeam.et");
		A(EDN_ECat.GROUP, 2, "Sentry Team", gfia + "SentryTeam.et");
		A(EDN_ECat.GROUP, 2, "Sharpshooter Team", gfia + "SharpshooterTeam.et");
		A(EDN_ECat.GROUP, 2, "AT Team", gfia + "Team_AT.et");
		A(EDN_ECat.GROUP, 2, "Light AT Team", gfia + "Team_LAT.et");
		A(EDN_ECat.GROUP, 2, "Medical Section", gfia + "MedicalSection.et");
		A(EDN_ECat.GROUP, 2, "Sapper Team", gfia + "SapperTeam.et");
		A(EDN_ECat.GROUP, 2, "Platoon HQ", gfia + "PlatoonHQ.et");

		// Vehicles and objects (Props / Structures) come from the generated list.
		EDN_PaletteData.Fill();

		string wp = "Prefabs/AI/Waypoints/AIWaypoint_";
		A(EDN_ECat.WAYPOINT, 4, "Move", wp + "Move.et");
		A(EDN_ECat.WAYPOINT, 4, "Patrol", wp + "Patrol.et");
		A(EDN_ECat.WAYPOINT, 4, "Defend", wp + "Defend.et");
		A(EDN_ECat.WAYPOINT, 4, "Attack", wp + "Attack.et");
		A(EDN_ECat.WAYPOINT, 4, "Search and Destroy", wp + "SearchAndDestroy.et");
		A(EDN_ECat.WAYPOINT, 4, "Cycle (loop)", wp + "Cycle.et");
		A(EDN_ECat.WAYPOINT, 4, "Move, ignore enemies", wp + "ForcedMove.et");
		A(EDN_ECat.WAYPOINT, 4, "Scout", wp + "Scout.et");
		A(EDN_ECat.WAYPOINT, 4, "Observation Post", wp + "ObservationPost.et");
		A(EDN_ECat.WAYPOINT, 4, "Wait", wp + "Wait.et");
		A(EDN_ECat.WAYPOINT, 4, "Suppress", wp + "Suppress.et");
		A(EDN_ECat.WAYPOINT, 4, "Get in nearest vehicle", wp + "GetInNearest.et");
		A(EDN_ECat.WAYPOINT, 4, "Get out", wp + "GetOut.et");
		A(EDN_ECat.WAYPOINT, 4, "Smoke cover", wp + "DeploySmokeCover.et");
		A(EDN_ECat.WAYPOINT, 4, "Heal", wp + "Heal.et");

		A(EDN_ECat.TRIGGER, 4, "Area Trigger", "0");
		A(EDN_ECat.TRIGGER, 4, "Destroy Trigger", "1");

		for (int fx = 0; fx < EDN_Effects.KindCount(); fx++)
		{
			A(EDN_ECat.EFFECT, 4, EDN_Effects.KindName(fx), fx.ToString());
		}

		for (int mk = 0; mk < EDN_Markers.KindCount(); mk++)
		{
			A(EDN_ECat.MARKER, 4, "Map marker: " + EDN_Markers.KindName(mk), mk.ToString());
		}

		A(EDN_ECat.SYSTEM, 4, "Spawn Point (any faction)", "Prefabs/MP/Spawning/SpawnPoint_FFA.et");

		s_iBuiltIn = s_aLabel.Count();
		EDN_Catalog.Start();
	}

	//------------------------------------------------------------------------------------------------
	// Soldier that fits a seat of a vehicle: a pilot in an aircraft, crew at the wheel or a gun, a rifleman behind.
	static void CrewPrefab(int side, int seat, string vehicle, out string prefab, out string label)
	{
		string wanted = "Rifleman";
		if (seat != EDN_Crew.SEAT_CARGO && vehicle.Contains("/Helicopters/"))
			wanted = "Helicopter Pilot";
		else if (seat != EDN_Crew.SEAT_CARGO)
			wanted = "Crew";

		Init();
		for (int i = 0; i < s_aLabel.Count(); i++)
		{
			if (s_aCat[i] != EDN_ECat.UNIT || s_aSide[i] != side)
				continue;

			// The first unit of the side stands in when the side has no such soldier.
			if (prefab.IsEmpty() || s_aLabel[i] == wanted)
			{
				prefab = s_aPrefab[i];
				label = s_aLabel[i];
			}
			if (s_aLabel[i] == wanted)
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Source > sub-section > entries of a tab. side: 0-3 for units and groups. Kept until the catalog grows.
	static array<ref EDN_PalSource> GetTree(int cat, int side)
	{
		Init();
		if (s_iTreeCount != s_aLabel.Count())
		{
			s_mTree.Clear();
			s_iTreeCount = s_aLabel.Count();
		}

		if (cat != EDN_ECat.UNIT && cat != EDN_ECat.GROUP)
			side = 4;
		string treeKey = string.Format("%1|%2", cat, side);
		array<ref EDN_PalSource> tree;
		if (s_mTree.Find(treeKey, tree))
			return tree;

		tree = {};
		map<string, EDN_PalSource> sources = new map<string, EDN_PalSource>();
		map<string, EDN_PalGroup> groups = new map<string, EDN_PalGroup>();
		map<string, ref array<string>> names = new map<string, ref array<string>>();
		foreach (int i, int entryCat : s_aCat)
		{
			if (entryCat != cat || (side < 4 && s_aSide[i] != side && s_aSide[i] >= 0))
				continue;

			string sourceName = s_aSource[i];
			EDN_PalSource source;
			if (!sources.Find(sourceName, source))
			{
				source = new EDN_PalSource();
				source.m_sName = sourceName;
				tree.Insert(source);
				sources.Insert(sourceName, source);
				names.Insert(sourceName, new array<string>());
			}
			source.m_iTotal++;

			string groupKey = sourceName + "|" + s_aGroup[i];
			EDN_PalGroup group;
			if (!groups.Find(groupKey, group))
			{
				group = new EDN_PalGroup();
				group.m_sName = s_aGroup[i];
				source.m_aGroups.Insert(group);
				groups.Insert(groupKey, group);
			}
			group.m_aItems.Insert(i);
		}

		foreach (EDN_PalSource sorted : tree)
		{
			array<string> order = {};
			map<string, ref EDN_PalGroup> byName = new map<string, ref EDN_PalGroup>();
			foreach (EDN_PalGroup unsorted : sorted.m_aGroups)
			{
				order.Insert(unsorted.m_sName);
				byName.Insert(unsorted.m_sName, unsorted);
			}
			order.Sort();
			sorted.m_aGroups.Clear();
			foreach (string name : order)
			{
				sorted.m_aGroups.Insert(byName.Get(name));
			}
		}
		s_mTree.Insert(treeKey, tree);
		return tree;
	}

	//------------------------------------------------------------------------------------------------
	// Entries that contain every word, first the ones where the name itself does. cat < 0: every category.
	// source empty: every source. Returns how many there are, also beyond the limit.
	static int Search(string text, int cat, int side, string source, int limit, notnull array<int> result)
	{
		Init();
		text.ToLower();
		text.Replace("_", " ");
		array<string> words = {};
		text.Split(" ", words, true);
		array<ref array<string>> english = {};
		EDN_Words.Meanings(words, english);
		array<int> later = {};
		int total = 0;
		foreach (int i, string hay : s_aHay)
		{
			if (cat >= 0 && s_aCat[i] != cat)
				continue;
			if (side >= 0 && side < 4 && s_aSide[i] != side)
				continue;
			if (!source.IsEmpty() && s_aSource[i] != source)
				continue;

			bool match = true;
			bool inName = true;
			int nameLength = s_aLabel[i].Length();
			foreach (int w, string word : words)
			{
				int at = EDN_Words.Find(hay, word, english[w]);
				if (at < 0 && EDN_Words.IsFiller(word))
					continue;
				if (at < 0)
				{
					match = false;
					break;
				}
				if (at >= nameLength)
					inName = false;
			}
			if (!match)
				continue;

			total++;
			if (inName && result.Count() < limit)
				result.Insert(i);
			else if (later.Count() < limit)
				later.Insert(i);
		}

		foreach (int index : later)
		{
			if (result.Count() >= limit)
				break;
			result.Insert(index);
		}
		return total;
	}

	//------------------------------------------------------------------------------------------------
	static void GetSources(notnull array<string> result)
	{
		Init();
		string last;
		foreach (string source : s_aSource)
		{
			if (source == last)
				continue;
			last = source;
			if (result.Find(source) < 0)
				result.Insert(source);
		}
	}

	//------------------------------------------------------------------------------------------------
	static int CountOf(string source)
	{
		int count = 0;
		foreach (string name : s_aSource)
		{
			if (source.IsEmpty() || name == source)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	static int GetCat(int index)
	{
		return s_aCat[index];
	}

	//------------------------------------------------------------------------------------------------
	static string GetPrefab(int index)
	{
		return s_aPrefab[index];
	}

	//------------------------------------------------------------------------------------------------
	// Soldiers that ROLE and LOADOUT step through: the usual ones of the side, or those of the same mod.
	static void GetRoles(int side, string current, notnull array<int> result)
	{
		Init();
		int at = IndexOf(PathOf(current));
		foreach (int i, int cat : s_aCat)
		{
			if (cat != EDN_ECat.UNIT || s_aSide[i] != side)
				continue;
			if (at < s_iBuiltIn && i >= s_iBuiltIn)
				break;
			if (at >= s_iBuiltIn && (s_aSource[i] != s_aSource[at] || s_aGroup[i] != s_aGroup[at]))
				continue;
			result.Insert(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	static string GetSource(int index)
	{
		Init();
		return s_aSource[index];
	}

	//------------------------------------------------------------------------------------------------
	static string GetGroup(int index)
	{
		Init();
		return s_aGroup[index];
	}

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		Init();
		return s_aLabel.Count();
	}

	//------------------------------------------------------------------------------------------------
	static void Get(int index, out string label, out string prefab, out int cat, out int side)
	{
		Init();
		label = s_aLabel[index];
		prefab = s_aPrefab[index];
		cat = s_aCat[index];
		side = s_aSide[index];
	}

	//------------------------------------------------------------------------------------------------
	static string GetLabel(int index)
	{
		Init();
		if (index < 0 || index >= s_aLabel.Count())
			return string.Empty;
		return s_aLabel[index];
	}

	//------------------------------------------------------------------------------------------------
	// The name in the language of the editor. Orders, effects... are translated by EDN_Lang.
	static string Shown(int index)
	{
		string label = GetLabel(index);
		if (label.IsEmpty() || s_aCat[index] > EDN_ECat.OBJECT)
			return label;
		return EDN_Words.Name(label, s_aGroup[index].IsEmpty());
	}

	//------------------------------------------------------------------------------------------------
	// Palette indices shown for a tab (and side, for units / groups).
	static void GetVisible(int cat, int side, notnull array<int> result)
	{
		Init();
		for (int i = 0; i < s_aLabel.Count(); i++)
		{
			if (s_aCat[i] != cat)
				continue;

			if ((cat == EDN_ECat.UNIT || cat == EDN_ECat.GROUP) && s_aSide[i] != side)
				continue;

			result.Insert(i);
		}
	}
}
