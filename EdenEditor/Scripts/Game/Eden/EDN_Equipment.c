// Weapons, magazines, gear and medical items a prop can be filled with. Read once from the entity
// catalogs of the factions of the scenario, so it follows whatever the game (and its mods) offer.

class EDN_Equipment
{
	protected static ref array<string> s_aNames = {};
	protected static ref array<string> s_aPrefabs = {};
	protected static bool s_bBuilt;

	//------------------------------------------------------------------------------------------------
	static void Build()
	{
		if (s_bBuilt)
			return;

		SCR_FactionManager manager = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!manager)
			return;

		array<Faction> factions = {};
		manager.GetFactionsList(factions);

		map<string, bool> seen = new map<string, bool>();
		array<string> combined = {};
		foreach (Faction faction : factions)
		{
			SCR_Faction scrFaction = SCR_Faction.Cast(faction);
			if (!scrFaction)
				continue;

			array<SCR_EntityCatalog> catalogs = {};
			scrFaction.GetAllFactionEntityCatalogs(catalogs);
			foreach (SCR_EntityCatalog catalog : catalogs)
			{
				array<SCR_EntityCatalogEntry> entries = {};
				catalog.GetEntityList(entries);
				foreach (SCR_EntityCatalogEntry entry : entries)
				{
					string prefab = entry.GetPrefab();
					if (prefab.IsEmpty() || seen.Contains(prefab))
						continue;

					if (!prefab.Contains("/Weapons/") && !prefab.Contains("/Items/"))
						continue;

					seen.Insert(prefab, true);
					combined.Insert(NameOf(prefab) + "|" + prefab);
				}
			}
		}

		combined.Sort();
		foreach (string line : combined)
		{
			array<string> halves = {};
			line.Split("|", halves, true);
			if (halves.Count() < 2)
				continue;

			s_aNames.Insert(halves[0]);
			s_aPrefabs.Insert(halves[1]);
		}

		s_bBuilt = !s_aPrefabs.IsEmpty();
		Print(string.Format("[EDEN] Equipment list: %1 items from %2 factions.", s_aPrefabs.Count(), factions.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// "{GUID}Prefabs/Weapons/Rifles/M16/Rifle_M16A2.et" -> "Rifle_M16A2"
	static string NameOf(string prefab)
	{
		array<string> parts = {};
		prefab.Split("/", parts, true);
		if (parts.IsEmpty())
			return prefab;

		string name = parts[parts.Count() - 1];
		name.Replace(".et", "");
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		return s_aPrefabs.Count();
	}

	//------------------------------------------------------------------------------------------------
	static string Name(int index)
	{
		return s_aNames[index];
	}

	//------------------------------------------------------------------------------------------------
	static string Prefab(int index)
	{
		return s_aPrefabs[index];
	}

	//------------------------------------------------------------------------------------------------
	// Indexes of the items whose name contains every word of the search text.
	static void Search(string text, notnull array<int> found)
	{
		found.Clear();
		text.ToLower();
		array<string> words = {};
		text.Split(" ", words, true);
		for (int i = 0; i < s_aNames.Count(); i++)
		{
			string name = s_aNames[i];
			name.ToLower();
			bool match = true;
			foreach (string word : words)
			{
				if (!name.Contains(word))
				{
					match = false;
					break;
				}
			}

			if (match)
				found.Insert(i);
		}
	}
}
