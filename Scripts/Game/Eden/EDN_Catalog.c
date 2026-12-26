// Finds every prefab that can be placed: the ones of the game that are not in the built-in list and the ones of
// every other loaded mod. The files of the game are sorted by their folder; the prefabs of a mod can be anywhere, so
// those are opened and sorted by what they are. That happens in the background, a few milliseconds per frame.

class EDN_CatFile
{
	string m_sPrefab;
	string m_sPath;
	string m_sSource;
	bool m_bOfficial;
}

class EDN_Catalog
{
	static const string OWN_ADDON = "EdenEditor";
	protected static const int BUDGET_MS = 4;

	protected static bool s_bStarted;
	protected static bool s_bChanged;
	protected static ref array<ref EDN_CatFile> s_aQueue = {};
	protected static int s_iNext;
	protected static string s_sSource;
	protected static bool s_bOfficial;
	protected static int s_iAdded;
	protected static ref map<string, string> s_mNames = new map<string, string>();

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		if (s_bStarted)
			return;

		s_bStarted = true;
		int begin = System.GetTickCount();
		array<string> guids = {};
		GameProject.GetLoadedAddons(guids);
		foreach (string guid : guids)
		{
			string id = GameProject.GetAddonID(guid);
			if (id == "core" || id == OWN_ADDON)
				continue;

			s_bOfficial = GameProject.IsVanillaAddon(guid);
			s_sSource = GameProject.GetAddonTitle(guid);
			if (id == "ArmaReforger")
				s_sSource = EDN_Palette.VANILLA;
			else if (s_sSource.IsEmpty())
				s_sSource = id;

			SearchResourcesFilter filter = new SearchResourcesFilter();
			filter.fileExtensions = {"et"};
			filter.rootPath = "$" + id + ":";
			ResourceDatabase.SearchResources(filter, OnFile);
			Print(string.Format("[EDEN] Catalog: %1 (%2), %3 entries so far, %4 prefabs to open", s_sSource, id, EDN_Palette.Count(), s_aQueue.Count()), LogLevel.NORMAL);
		}
		s_bChanged = true;
		Print(string.Format("[EDEN] Catalog: files listed in %1 ms", System.GetTickCount() - begin), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsBusy()
	{
		return s_iNext < s_aQueue.Count();
	}

	//------------------------------------------------------------------------------------------------
	static int Percent()
	{
		if (!IsBusy())
			return 100;
		return s_iNext * 100 / s_aQueue.Count();
	}

	//------------------------------------------------------------------------------------------------
	// True once after new entries were added.
	static bool ConsumeChanged()
	{
		bool changed = s_bChanged;
		s_bChanged = false;
		return changed;
	}

	//------------------------------------------------------------------------------------------------
	static void Update()
	{
		if (!IsBusy())
			return;

		int begin = System.GetTickCount();
		while (IsBusy() && System.GetTickCount() - begin < BUDGET_MS)
		{
			Inspect(s_aQueue[s_iNext]);
			s_iNext++;
		}

		if (IsBusy())
			return;

		s_aQueue.Clear();
		s_iNext = 0;
		s_bChanged = true;
		Print(string.Format("[EDEN] Catalog: ready, %1 entries (%2 found by opening prefabs)", EDN_Palette.Count(), s_iAdded), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsPart(string lower)
	{
		array<string> parts = {"_base.et", "_base_", "/dst/", "_dst_", "/vehparts/", "/parts/", "/core/", "/probes/", "/debris", "wegenerator", "/uniforms/", "/heads/", "/autotest", "notspawned", "/worlds/"};
		foreach (string part : parts)
		{
			if (lower.Contains(part))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void OnFile(ResourceName resource, string file = "")
	{
		string prefab = resource;
		string path = EDN_Palette.PathOf(prefab);
		string lower = path;
		lower.ToLower();
		if (IsPart(lower) || EDN_Palette.IndexOf(path) >= 0)
			return;

		if (s_bOfficial && !lower.StartsWith("prefabs/vehicles/"))
		{
			AddOfficial(prefab, path);
			return;
		}

		EDN_CatFile entry = new EDN_CatFile();
		entry.m_sPrefab = prefab;
		entry.m_sPath = path;
		entry.m_sSource = s_sSource;
		entry.m_bOfficial = s_bOfficial;
		s_aQueue.Insert(entry);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddOfficial(string prefab, string path)
	{
		array<string> folders = {};
		path.Split("/", folders, true);
		int count = folders.Count();
		if (count < 3 || folders[0] != "Prefabs")
			return;

		string top = folders[1];
		string file = folders[count - 1];
		if (top == "Characters")
		{
			if (file.StartsWith("Character_"))
				EDN_Palette.AddEx(EDN_ECat.UNIT, SideOfPath(path), EDN_Palette.LabelOf(file.Substring(10, file.Length() - 10)), prefab, s_sSource, FolderName(folders, 3));
		}
		else if (top == "Groups")
		{
			if (file.StartsWith("Group_"))
				EDN_Palette.AddEx(EDN_ECat.GROUP, SideOfPath(path), EDN_Palette.LabelOf(file.Substring(6, file.Length() - 6)), prefab, s_sSource, FolderName(folders, 3));
		}
		else if (top == "Structures" || top == "Props" || top == "Compositions" || top == "Vegetation" || top == "Rocks" || top == "Weapons" || top == "Items")
		{
			string group = top + ": General";
			if (count > 3)
				group = top + ": " + folders[2];
			if (count > 4 && (folders[2] == "Military" || folders[2] == "BuildingParts" || folders[2] == "Walls" || top == "Compositions" || top == "Weapons" || top == "Items"))
				group += " - " + folders[3];
			EDN_Palette.AddEx(EDN_ECat.OBJECT, 4, EDN_Palette.LabelOf(file), prefab, s_sSource, group);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Name of the folder at that depth, or empty when the file is there already.
	protected static string FolderName(notnull array<string> folders, int depth)
	{
		if (folders.Count() <= depth + 1)
			return "More";
		string name = folders[depth];
		if (folders.Count() > depth + 2)
			name = folders[folders.Count() - 2];
		name.Replace("_", " ");
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static int SideOfPath(string path)
	{
		string lower = path;
		lower.ToLower();
		if (lower.Contains("blufor") || lower.Contains("/us_"))
			return 0;
		if (lower.Contains("opfor") || lower.Contains("ussr"))
			return 1;
		if (lower.Contains("indfor") || lower.Contains("/fia"))
			return 2;
		if (lower.Contains("/civ") || lower.Contains("_civ_"))
			return 3;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Opens a prefab and files it by its class.
	protected static void Inspect(notnull EDN_CatFile entry)
	{
		Resource res = Resource.Load(entry.m_sPrefab);
		if (!res || !res.IsValid())
			return;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(res);
		if (!source)
			return;

		typename type = source.GetClassName().ToType();
		if (!type)
			return;

		int cat = -1;
		if (type.IsInherited(ChimeraCharacter))
			cat = EDN_ECat.UNIT;
		else if (type.IsInherited(Vehicle))
			cat = EDN_ECat.VEHICLE;
		else if (type.IsInherited(SCR_AIGroup))
			cat = EDN_ECat.GROUP;
		else if (type.IsInherited(AIWaypoint))
			cat = EDN_ECat.WAYPOINT;
		else if (!entry.m_bOfficial && !type.IsInherited(BaseGameMode) && !type.IsInherited(FactionManager) && HasLooks(source))
			cat = EDN_ECat.OBJECT;
		if (cat < 0)
			return;

		int side = 4;
		if (cat == EDN_ECat.UNIT || cat == EDN_ECat.GROUP)
			side = SideOfSource(source, entry.m_sPath, cat);

		string label = EDN_Palette.LabelOf(entry.m_sPath);
		if (cat == EDN_ECat.UNIT && label.StartsWith("Character "))
			label = label.Substring(10, label.Length() - 10);
		else if (cat == EDN_ECat.GROUP && label.StartsWith("Group "))
			label = label.Substring(6, label.Length() - 6);

		EDN_Palette.AddEx(cat, side, label, entry.m_sPrefab, entry.m_sSource, GroupOf(entry, cat));
		s_iAdded++;
	}

	//------------------------------------------------------------------------------------------------
	protected static string GroupOf(notnull EDN_CatFile entry, int cat)
	{
		array<string> folders = {};
		entry.m_sPath.Split("/", folders, true);
		if (folders.Count() > 0 && folders[0] == "Prefabs")
			folders.RemoveOrdered(0);
		if (!folders.IsEmpty())
			folders.RemoveOrdered(folders.Count() - 1);
		if (folders.IsEmpty())
			return "General";

		string group;
		if (cat == EDN_ECat.OBJECT)
		{
			group = folders[0] + ": General";
			if (folders.Count() > 1)
				group = folders[0] + ": " + folders[1];
			if (folders.Count() > 2)
				group += " - " + folders[2];
			return group;
		}

		// "Vehicles/Wheeled/M151A2" -> "Wheeled", like the built-in list.
		if (folders.Count() > 1)
			group = folders[1];
		else
			group = folders[0];
		if (cat != EDN_ECat.VEHICLE && folders.Count() > 2)
			group = folders[folders.Count() - 1];
		group.Replace("_", " ");
		return group;
	}

	//------------------------------------------------------------------------------------------------
	// Something to see: a mesh, or parts that make up a composition.
	protected static bool HasLooks(notnull IEntitySource source)
	{
		if (source.GetNumChildren() > 0)
			return true;

		for (int i = 0; i < source.GetComponentCount(); i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component || component.GetClassName() != "MeshObject")
				continue;

			ResourceName mesh;
			component.Get("Object", mesh);
			return !mesh.IsEmpty();
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static string FactionOf(notnull IEntitySource source)
	{
		string key;
		for (int i = 0; i < source.GetComponentCount(); i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component)
				continue;

			typename type = component.GetClassName().ToType();
			if (type && type.IsInherited(FactionAffiliationComponent))
			{
				component.Get("faction affiliation", key);
				return key;
			}
		}
		return key;
	}

	//------------------------------------------------------------------------------------------------
	// A faction that a mod adds goes to the side it is allied with; without an ally it is independent.
	protected static int SideOfSource(notnull IEntitySource source, string path, int cat)
	{
		string key;
		if (cat == EDN_ECat.GROUP)
			source.Get("m_faction", key);
		else
			key = FactionOf(source);

		int side = EDN_Scenario.SideOfKey(key);
		if (side >= 0)
			return side;

		FactionManager manager = GetGame().GetFactionManager();
		if (manager && !key.IsEmpty())
		{
			Faction faction = manager.GetFactionByKey(key);
			for (int i = 0; i < 4 && faction; i++)
			{
				Faction other = manager.GetFactionByKey(EDN_Scenario.FactionKeyOf(i));
				if (other && faction.IsFactionFriendly(other))
					return i;
			}
		}
		return SideOfPath(path);
	}

	//------------------------------------------------------------------------------------------------
	// Name shown by the game for a prefab, in the language of the game; empty when it has none.
	static string NiceName(string prefab)
	{
		string name;
		if (s_mNames.Find(prefab, name))
			return name;

		Resource res = Resource.Load(prefab);
		if (res && res.IsValid())
		{
			IEntityComponentSource editable = SCR_EditableEntityComponentClass.GetEditableEntitySource(res);
			if (editable)
			{
				BaseContainer info = editable.GetObject("m_UIInfo");
				if (info)
					info.Get("Name", name);
			}
		}

		if (name.StartsWith("#"))
			name = WidgetManager.Translate(name);
		if (name.StartsWith("#"))
			name = string.Empty;
		s_mNames.Insert(prefab, name);
		return name;
	}
}
