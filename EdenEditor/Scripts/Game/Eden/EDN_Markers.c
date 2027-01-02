// Map markers with text placed in the scenario. While the scenario runs they are inserted into the
// map (static markers of the stock map marker manager); STOP removes them again.

class EDN_Markers
{
	static const string DONE_SIGN = "[OK] ";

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
	// The nearest one to KindColor in the list of colours of the map of the game.
	protected static int MapColor(int kind)
	{
		switch (kind)
		{
			case 1: return 3;
			case 2: return 7;
			case 3: return 4;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	static void Insert(EDN_Item item)
	{
		// Hidden until a trigger shows it.
		int state = EDN_State.Of(item);
		if (state == EDN_State.OFF)
			return;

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
		string text = Caption(item);
		if (state == EDN_State.DONE)
			text = DONE_SIGN + text;
		if (!item.m_sNote.IsEmpty())
			text += "\n" + item.m_sNote;
		marker.SetCustomText(text);
		marker.SetColorEntry(MapColor(item.m_iFx));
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

//------------------------------------------------------------------------------------------------
// The description of a marker is the second line of its text: it is only read with the mouse over the marker. The
// marker of a completed objective is grey.
modded class SCR_MapMarkerWidgetComponent
{
	protected string m_sEdnTitle;
	protected string m_sEdnNote;
	protected bool m_bEdnDone;

	//------------------------------------------------------------------------------------------------
	override void SetText(string text, bool skipProfanityFilter = false)
	{
		m_sEdnNote = string.Empty;
		if (text.StartsWith(EDN_Markers.DONE_SIGN))
		{
			m_bEdnDone = true;
			SetColor(Color.Gray);
		}
		int cut = text.IndexOf("\n");
		if (cut > 0)
		{
			m_sEdnTitle = text.Substring(0, cut);
			m_sEdnNote = text.Substring(cut + 1, text.Length() - cut - 1);
			text = m_sEdnTitle;
		}
		super.SetText(text, skipProfanityFilter);
	}

	//------------------------------------------------------------------------------------------------
	override void SetColor(Color color)
	{
		if (!m_bEdnDone)
		{
			super.SetColor(color);
			return;
		}
		ref Color grey = new Color(0.35, 0.35, 0.35, 1);
		super.SetColor(grey);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (!m_sEdnNote.IsEmpty() && m_wMarkerText)
			m_wMarkerText.SetText(m_sEdnTitle + ": " + m_sEdnNote);
		return super.OnMouseEnter(w, x, y);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (!m_sEdnNote.IsEmpty() && m_wMarkerText)
			m_wMarkerText.SetText(m_sEdnTitle);
		bool result = super.OnMouseLeave(w, enterW, x, y);
		ShowEdnTitle();
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// The game only shows the text with the mouse over the marker. The title of a marker of the mission is always there.
	override void SetTextVisible(bool state)
	{
		super.SetTextVisible(state);
		ShowEdnTitle();
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowEdnTitle()
	{
		if (m_wMarkerText && m_MarkerObject && m_MarkerObject.GetType() == SCR_EMapMarkerType.PLACED_CUSTOM && m_MarkerObject.GetMarkerOwnerID() < 0)
			m_wMarkerText.SetVisible(true);
	}
}
