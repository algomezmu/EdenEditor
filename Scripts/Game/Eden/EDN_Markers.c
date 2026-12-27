// Map markers with text placed in the scenario. While the scenario runs they are inserted into the
// map (static markers of the stock map marker manager); STOP removes them again.

class EDN_Markers
{
	protected static ref array<ref SCR_MapMarkerBase> s_aPlaced = {};
	protected static ref array<int> s_aOwner = {};		// item id of each one

	//------------------------------------------------------------------------------------------------
	static int KindCount()
	{
		return 4;
	}

	//------------------------------------------------------------------------------------------------
	static string KindName(int kind)
	{
		switch (kind)
		{
			case 0: return "Objective";
			case 1: return "Enemy";
			case 2: return "Friendly";
		}
		return "Info";
	}

	//------------------------------------------------------------------------------------------------
	static int KindColor(int kind)
	{
		switch (kind)
		{
			case 0: return ARGB(255, 255, 200, 40);
			case 1: return ARGB(255, 255, 70, 70);
			case 2: return ARGB(255, 80, 150, 255);
		}
		return ARGB(255, 235, 235, 235);
	}

	//------------------------------------------------------------------------------------------------
	static void Insert(EDN_Item item)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager)
		{
			Print("[EDEN] Markers: no map marker manager in this world", LogLevel.WARNING);
			return;
		}

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		bool mission = mode && mode.IsMission();

		int mx = item.m_vPos[0];
		int mz = item.m_vPos[2];
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(mx, mz);
		marker.SetCustomText(Caption(item));
		marker.SetColorEntry(item.m_iFx);
		marker.SetIconEntry(item.m_iFx);
		marker.SetCanBeRemovedByOwner(false);
		manager.InsertStaticMarker(marker, !mission, mission);
		s_aPlaced.Insert(marker);
		s_aOwner.Insert(item.m_iId);
		Print(string.Format("[EDEN] Marker \"%1\" at %2 %3 (mission %4)", Caption(item), mx, mz, mission), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// The text typed by the author, or the kind name when it was left empty.
	static string Caption(EDN_Item item)
	{
		if (item.m_sText.IsEmpty())
			return KindName(item.m_iFx);
		return item.m_sText;
	}

	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat == EDN_ECat.MARKER)
				Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void OnStop()
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (manager)
		{
			foreach (SCR_MapMarkerBase marker : s_aPlaced)
			{
				manager.RemoveStaticMarker(marker);
			}
		}
		s_aPlaced.Clear();
		s_aOwner.Clear();
	}

	//------------------------------------------------------------------------------------------------
	// Placed or changed while the mission runs.
	static void Changed(EDN_Item item)
	{
		Forget(item.m_iId);
		Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	static void Forget(int id)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		int at = s_aOwner.Find(id);
		if (at < 0 || !manager)
			return;

		manager.RemoveStaticMarker(s_aPlaced[at]);
		s_aPlaced.RemoveOrdered(at);
		s_aOwner.RemoveOrdered(at);
	}
}
