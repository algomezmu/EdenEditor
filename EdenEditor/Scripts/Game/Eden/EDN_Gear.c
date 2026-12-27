// Everything a soldier can wear or carry, from the game and from every loaded mod, sorted by where it goes.
// The prefabs are opened in the background (a few milliseconds per frame) the first time the SOLDIERS window opens.

class EDN_GearItem
{
	string m_sPrefab;
	string m_sName;
	string m_sLower;
	string m_sSource;
	int m_iKind;
}

class EDN_Gear
{
	// The first ones are the slots of a soldier
	static const int HEAD = 0;
	static const int JACKET = 1;
	static const int ARMOR = 2;
	static const int VEST = 3;
	static const int PANTS = 4;
	static const int BOOTS = 5;
	static const int BACKPACK = 6;
	static const int GLOVES = 7;
	static const int WEAPON1 = 8;
	static const int WEAPON2 = 9;
	static const int HANDGUN = 10;
	static const int SLOT_COUNT = 11;
	// and the rest what he carries
	static const int AMMO = 11;
	static const int CHARACTER = 99;	// not equipment: the soldier himself
	static const int GRENADE = 12;
	static const int MEDICAL = 13;
	static const int OTHER = 14;

	protected static const int BUDGET_MS = 6;

	protected static ref array<ref EDN_GearItem> s_aItems = {};
	protected static ref map<string, ref EDN_GearItem> s_mByPrefab = new map<string, ref EDN_GearItem>();
	protected static ref array<string> s_aQueue = {};
	protected static ref array<string> s_aQueueSource = {};
	protected static int s_iNext;
	protected static bool s_bStarted;
	protected static bool s_bChanged;
	protected static bool s_bOfficial;
	protected static string s_sSource;

	//------------------------------------------------------------------------------------------------
	static string KindName(int kind)
	{
		// Not in the table of EDN_Lang: there these words would also change the names of the items.
		if (EDN_Lang.IsSpanish())
		{
			array<string> names = {"CASCO/GORRO", "CHAQUETA", "CHALECO", "CORREAJE", "PANTALÓN", "BOTAS", "MOCHILA", "GUANTES", "ARMA 1", "ARMA 2", "PISTOLA", "MUNICIÓN", "GRANADAS", "MEDICINA", "OTRAS COSAS"};
			if (kind == CHARACTER)
				return "PERSONAJE";
			return names[Math.ClampInt(kind, 0, OTHER)];
		}

		switch (kind)
		{
			case HEAD: return "HEADGEAR";
			case JACKET: return "JACKET";
			case ARMOR: return "ARMOURED VEST";
			case VEST: return "WEBBING";
			case PANTS: return "TROUSERS";
			case BOOTS: return "BOOTS";
			case BACKPACK: return "BACKPACK";
			case GLOVES: return "GLOVES";
			case WEAPON1: return "WEAPON 1";
			case WEAPON2: return "WEAPON 2";
			case HANDGUN: return "HANDGUN";
			case AMMO: return "AMMUNITION";
			case GRENADE: return "GRENADES";
			case MEDICAL: return "MEDICAL";
			case CHARACTER: return "CHARACTER";
		}
		return "OTHER THINGS";
	}

	//------------------------------------------------------------------------------------------------
	// For narrow buttons
	static string ShortKind(int kind)
	{
		if (kind == AMMO && EDN_Lang.IsSpanish())
			return "MUNIC.";
		if (kind == AMMO)
			return "AMMO";
		if (kind == OTHER && EDN_Lang.IsSpanish())
			return "OTROS";
		return "OTHER";
	}

	//------------------------------------------------------------------------------------------------
	static typename AreaOf(int kind)
	{
		switch (kind)
		{
			case HEAD: return LoadoutHeadCoverArea;
			case JACKET: return LoadoutJacketArea;
			case ARMOR: return LoadoutArmoredVestSlotArea;
			case VEST: return LoadoutVestArea;
			case PANTS: return LoadoutPantsArea;
			case BOOTS: return LoadoutBootsArea;
			case BACKPACK: return LoadoutBackpackArea;
		}
		return LoadoutHandwearSlotArea;
	}

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		if (s_bStarted)
			return;

		s_bStarted = true;
		array<string> guids = {};
		GameProject.GetLoadedAddons(guids);
		foreach (string guid : guids)
		{
			string id = GameProject.GetAddonID(guid);
			if (id == "core" || id == EDN_Catalog.OWN_ADDON)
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
		}
		Print(string.Format("[EDEN] Gear: %1 prefabs to open", s_aQueue.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OnFile(ResourceName resource, string file = "")
	{
		string prefab = resource;
		string lower = EDN_Palette.PathOf(prefab);
		lower.ToLower();
		array<string> skipped = {"_base.et", "_base_", "/core/", "/heads/", "/dst/", "/warheads/", "/tripods/", "/aircraftweapons/", "/cannons/", "/preview", "/basebody/", "prefabseditable/"};
		foreach (string part : skipped)
		{
			if (lower.Contains(part))
				return;
		}

		if (s_bOfficial)
		{
			bool wear = lower.StartsWith("prefabs/characters/") && !lower.Contains("/factions/") && !lower.Contains("/campaign/") && !lower.Contains("/tutorial/");
			if (!wear && !lower.StartsWith("prefabs/weapons/") && !lower.StartsWith("prefabs/items/"))
				return;
		}

		s_aQueue.Insert(prefab);
		s_aQueueSource.Insert(s_sSource);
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
	// True once when the list is complete.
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
			Inspect(s_aQueue[s_iNext], s_aQueueSource[s_iNext]);
			s_iNext++;
		}

		if (IsBusy())
			return;

		s_aQueue.Clear();
		s_aQueueSource.Clear();
		s_iNext = 0;
		s_bChanged = true;
		Print(string.Format("[EDEN] Gear: ready, %1 items", s_aItems.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Inspect(string prefab, string source)
	{
		EDN_GearItem item = Read(prefab);
		if (!item || s_mByPrefab.Contains(prefab))
			return;

		item.m_sSource = source;
		s_mByPrefab.Insert(prefab, item);

		// Kept in the order of the names.
		int at = 0;
		int end = s_aItems.Count();
		while (at < end)
		{
			int middle = (at + end) / 2;
			if (s_aItems[middle].m_sLower.Compare(item.m_sLower) < 0)
				at = middle + 1;
			else
				end = middle;
		}
		s_aItems.InsertAt(item, at);
	}

	//------------------------------------------------------------------------------------------------
	// What the prefab is; null when nobody can carry it.
	protected static EDN_GearItem Read(string prefab)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(res);
		if (!source)
			return null;

		int kind = -1;
		bool carried;
		string name;
		string lower = EDN_Palette.PathOf(prefab);
		lower.ToLower();
		for (int i = 0; i < source.GetComponentCount(); i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component)
				continue;

			typename type = component.GetClassName().ToType();
			if (!type)
				continue;

			if (type.IsInherited(InventoryItemComponent))
			{
				carried = true;
				BaseContainer attributes = component.GetObject("Attributes");
				if (attributes)
				{
					BaseContainer info = attributes.GetObject("ItemDisplayName");
					if (info)
						info.Get("Name", name);
				}
			}
			else if (type.IsInherited(BaseLoadoutClothComponent))
			{
				BaseContainer area = component.GetObject("AreaType");
				if (area)
					kind = KindOfArea(area.GetClassName());
			}
			else if (type.IsInherited(WeaponComponent))
			{
				string slot;
				component.Get("WeaponSlotType", slot);
				if (slot == "primary")
					kind = WEAPON1;
				else if (slot == "secondary")
					kind = HANDGUN;
				else
					kind = GRENADE;
			}
			else if (type.IsInherited(BaseMagazineComponent) && kind < 0)
			{
				kind = AMMO;
			}
			else if (type.IsInherited(SCR_ConsumableItemComponent) && kind < 0)
			{
				kind = MEDICAL;
			}
		}

		if (!carried)
			return null;

		// Mines, mounted weapons and the parts of a mortar are not something to fight with in the hands or to wear.
		if ((kind == WEAPON1 || kind == HANDGUN) && (lower.Contains("mine_") || lower.Contains("/mines/") || lower.Contains("smokelauncher_")))
			kind = OTHER;
		if (kind == GRENADE && (lower.Contains("/mortar") || lower.Contains("/hmg_") || lower.Contains("/tripods/")))
			return null;
		if (kind < 0 && lower.Contains("/ammo/"))
			kind = AMMO;
		if (kind < 0 && lower.Contains("/medic"))
			kind = MEDICAL;
		if (kind < 0)
			kind = OTHER;

		if (name.StartsWith("#"))
			name = WidgetManager.Translate(name);
		if (name.StartsWith("#"))
			name = string.Empty;

		EDN_GearItem item = new EDN_GearItem();
		item.m_sPrefab = prefab;
		string file = EDN_Palette.LabelOf(EDN_Palette.PathOf(prefab));
		// Variants share the name shown by the game, so the file name is always there too.
		if (name.IsEmpty())
			item.m_sName = file;
		else
			item.m_sName = name + "  [" + file + "]";
		item.m_sLower = item.m_sName;
		item.m_sLower.ToLower();
		item.m_iKind = kind;
		return item;
	}

	//------------------------------------------------------------------------------------------------
	protected static int KindOfArea(string area)
	{
		for (int kind = HEAD; kind <= GLOVES; kind++)
		{
			if (AreaOf(kind).ToString() == area)
				return kind;
		}
		return OTHER;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_GearItem Find(string prefab)
	{
		EDN_GearItem item;
		if (s_mByPrefab.Find(prefab, item))
			return item;

		item = Read(prefab);
		if (item)
			item.m_sSource = string.Empty;
		return item;
	}

	//------------------------------------------------------------------------------------------------
	static string NameOf(string prefab)
	{
		EDN_GearItem item = Find(prefab);
		if (item)
			return item.m_sName;
		return EDN_Palette.LabelOf(EDN_Palette.PathOf(prefab));
	}

	//------------------------------------------------------------------------------------------------
	// Short name for a player: without the file name.
	static string ShortName(string prefab)
	{
		string name = NameOf(prefab);
		int at = name.IndexOf("  [");
		if (at > 0)
			return EDN_Words.Name(name.Substring(0, at), true);
		return EDN_Words.Name(name);
	}

	//------------------------------------------------------------------------------------------------
	// Name in the lists, in the language of the editor: "Combat boots  [Boots US 01]"
	static string Shown(notnull EDN_GearItem item)
	{
		int at = item.m_sName.IndexOf("  [");
		if (at < 1)
			return EDN_Words.Name(item.m_sName);
		return EDN_Words.Name(item.m_sName.Substring(0, at), true) + "  " + EDN_Words.Name(item.m_sName.Substring(at + 2, item.m_sName.Length() - at - 2));
	}

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		return s_aItems.Count();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_GearItem Get(int index)
	{
		return s_aItems[index];
	}

	//------------------------------------------------------------------------------------------------
	// Items of a kind whose name has every word of the text. The two weapon slots share one list. from: only this mod.
	static void Search(int kind, string text, string from, notnull array<int> found)
	{
		found.Clear();
		if (kind == WEAPON2)
			kind = WEAPON1;

		text.ToLower();
		array<string> words = {};
		text.Split(" ", words, true);
		array<ref array<string>> english = {};
		EDN_Words.Meanings(words, english);
		foreach (int i, EDN_GearItem item : s_aItems)
		{
			if (item.m_iKind != kind || (!from.IsEmpty() && item.m_sSource != from))
				continue;

			bool match = true;
			string source = item.m_sSource;
			source.ToLower();
			foreach (int w, string word : words)
			{
				if (EDN_Words.Find(item.m_sLower, word, english[w]) < 0 && !source.Contains(word) && !EDN_Words.IsFiller(word))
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
