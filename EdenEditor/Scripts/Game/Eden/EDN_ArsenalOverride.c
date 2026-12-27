// An arsenal box can offer a list chosen by the mission author instead of its faction's default list.
//
// The config classes are SUBCLASSED, never modded: a modded config class loses its container attributes and
// the game's own prefabs that use it fail to load ("Unknown keyword m_OverwriteArsenalConfig"), which broke
// the replication of arsenal boxes on a dedicated server.

class EDN_ArsenalItem : SCR_ArsenalItemStandalone
{
	void EDN_Set(ResourceName prefab, SCR_EArsenalItemType type, SCR_EArsenalItemMode mode)
	{
		m_ItemResourceName = prefab;
		m_ItemResource = Resource.Load(prefab);
		m_eItemType = type;
		m_eItemMode = mode;
	}
}

class EDN_ArsenalConfig : SCR_ArsenalItemListConfig
{
	void EDN_Add(ResourceName prefab, SCR_EArsenalItemType type, SCR_EArsenalItemMode mode)
	{
		if (!m_aArsenalItems)
			m_aArsenalItems = {};

		EDN_ArsenalItem item = new EDN_ArsenalItem();
		item.EDN_Set(prefab, type, mode);
		m_aArsenalItems.Insert(item);
		m_mArsenalItemsByType.Clear();
	}
}

modded class SCR_ArsenalComponent
{
	// Server: the box offers (and accepts taking) exactly these items; the box's types and modes still filter them.
	void EDN_SetItems(array<string> prefabs)
	{
		EDN_ArsenalConfig config = new EDN_ArsenalConfig();
		foreach (string prefab : prefabs)
		{
			config.EDN_Add(prefab, m_eSupportedArsenalItemTypes, m_eSupportedArsenalItemModes);
		}

		m_OverwriteArsenalConfig = config;
		m_bCheckFactionForOverwriteArsenalConfig = false;
		RefreshArsenal();
	}
}

// The arsenal window lists what the local copy of the box offers: clients have no custom config,
// so they take the lists the server sent (EDN_ArsenalSync).
modded class SCR_InventoryOpenedStorageArsenalUI
{
	override protected void GetAllItems(out notnull array<IEntity> pItemsInStorage, BaseInventoryStorageComponent pStorage = null)
	{
		array<string> custom;
		if (!pStorage && m_Storage && EDN_ArsenalSync.Find(m_Storage.GetOwner(), custom))
		{
			ChimeraWorld chimeraWorld = GetGame().GetWorld();
			ItemPreviewManagerEntity previews = chimeraWorld.GetItemPreviewManager();
			foreach (string prefab : custom)
			{
				pItemsInStorage.Insert(previews.ResolvePreviewEntityForPrefab(prefab));
			}
			return;
		}

		super.GetAllItems(pItemsInStorage, pStorage);
	}
}
