// Editing while the mission runs. The scenario as text (the lines of the saves) is compared with what the running
// mission knows, and only the lines that differ are handed over: added, changed and deleted objects. That way every
// button of the editor works during the mission without knowing about it.
//
// Hosted game: the objects are already changed, they only have to join the run. Dedicated server: the lines are sent.
// The other way round the server tells where the units have got to, so that the markers follow them.

class EDN_Live
{
	protected static const int QUIET_MS = 300;
	protected static const int CHUNK = 600;

	protected static ref map<int, string> s_mKnown = new map<int, string>();	// soldiers have negative numbers
	protected static ref map<int, string> s_mPlaces = new map<int, string>();	// server: what the editor was told last
	protected static bool s_bReady;
	protected static bool s_bPending;
	protected static int s_iTouched;
	protected static float s_fPlaces;
	protected static string s_sRx;

	//------------------------------------------------------------------------------------------------
	static void Touch()
	{
		s_bPending = true;
		s_iTouched = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Read(notnull map<int, string> state)
	{
		array<string> lines = {};
		EDN_Scenario.GetLines(lines);
		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Split(";", parts, false);
			if (parts.Count() < 2)
				continue;
			if (parts[0] == "SOLDIER")
				state.Set(-parts[1].ToInt(), line);
			else
				state.Set(parts[0].ToInt(), line);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Editor, every frame.
	static void Update()
	{
		if (!EDN_Scenario.IsPlaying())
		{
			s_bReady = false;
			return;
		}

		// What was placed until now is what the mission started with.
		if (!s_bReady)
		{
			s_bReady = true;
			s_bPending = false;
			s_mKnown.Clear();
			Read(s_mKnown);
			return;
		}

		if (!s_bPending || EDN_Interact.IsDragging() || System.GetTickCount() - s_iTouched < QUIET_MS)
			return;

		s_bPending = false;
		Compare();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Compare()
	{
		map<int, string> now = new map<int, string>();
		Read(now);

		array<int> removed = {};
		array<int> changed = {};
		foreach (int id, string line : s_mKnown)
		{
			if (!now.Contains(id))
				removed.Insert(id);
		}
		// In the order of the scenario: a waypoint comes after its unit.
		array<string> lines = {};
		EDN_Scenario.GetLines(lines);
		array<string> sent = {};
		foreach (string text : lines)
		{
			array<string> parts = {};
			text.Split(";", parts, false);
			int number;
			if (parts.Count() < 2)
				continue;
			if (parts[0] == "SOLDIER")
				number = -parts[1].ToInt();
			else
				number = parts[0].ToInt();

			string before;
			if (s_mKnown.Find(number, before) && before == text)
				continue;
			changed.Insert(number);
			sent.Insert(text);
		}
		if (removed.IsEmpty() && changed.IsEmpty())
			return;

		if (Replication.IsServer())
		{
			foreach (int own : changed)
			{
				string old;
				s_mKnown.Find(own, old);
				if (own > 0)
					EDN_Scenario.ChangeHere(EDN_Scenario.Find(own), old);
			}
			EDN_Scenario.RefreshRun();
		}
		else
			Send(removed, sent);

		s_mKnown.Copy(now);
		Print(string.Format("[EDEN] Live: %1 changed, %2 removed", changed.Count(), removed.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Send(notnull array<int> removed, notnull array<string> lines)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		string text = "-";
		foreach (int id : removed)
		{
			text += id.ToString() + ",";
		}
		foreach (string line : lines)
		{
			text += "\n" + line;
		}

		int length = text.Length();
		int pos = 0;
		while (pos < length)
		{
			int cut = EDN_EdenGameMode.CutPoint(text, pos, CHUNK);
			pc.EDN_Send(EDN_ECmd.CHANGE, 0, text.Substring(pos, cut - pos));
			pos = cut;
		}
		pc.EDN_Send(EDN_ECmd.CHANGED, 0, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static void Receive(string text)
	{
		s_sRx += text;
	}

	//------------------------------------------------------------------------------------------------
	static void Drop()
	{
		s_sRx = string.Empty;
		s_mPlaces.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void Apply()
	{
		array<string> lines = {};
		s_sRx.Split("\n", lines, true);
		s_sRx = string.Empty;
		if (lines.IsEmpty() || !EDN_Scenario.IsPlaying())
			return;

		array<int> removed = {};
		array<string> numbers = {};
		lines[0].Substring(1, lines[0].Length() - 1).Split(",", numbers, true);
		foreach (string number : numbers)
		{
			removed.Insert(number.ToInt());
		}
		lines.RemoveOrdered(0);
		EDN_Scenario.Change(removed, lines);
		Print(string.Format("[EDEN] Live: %1 changed, %2 removed by the editor", lines.Count(), removed.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Tells the editor where units and vehicles are, only those that moved. "id,x,y,z,dead,"
	static void SendPlaces(float timeSlice, int playerId)
	{
		s_fPlaces += timeSlice;
		if (s_fPlaces < 1)
			return;

		s_fPlaces = 0;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!pc)
			return;

		string text;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP && item.m_iCat != EDN_ECat.VEHICLE)
				continue;

			vector at = EDN_Scenario.At(item);
			int dead = 0;
			if (EDN_Scenario.IsDestroyed(item) && !item.m_bMissing)
				dead = 1;
			string place = string.Format("%1,%2,%3,%4,%5,", item.m_iId, Math.Round(at[0] * 2) / 2, Math.Round(at[1] * 2) / 2, Math.Round(at[2] * 2) / 2, dead);
			string told;
			if (s_mPlaces.Find(item.m_iId, told) && told == place)
				continue;

			s_mPlaces.Set(item.m_iId, place);
			text += place;
			if (text.Length() > CHUNK)
			{
				pc.EDN_SendPlaces(text);
				text = string.Empty;
			}
		}
		if (!text.IsEmpty())
			pc.EDN_SendPlaces(text);
	}

	//------------------------------------------------------------------------------------------------
	// Editor client
	static void ReadPlaces(string text)
	{
		if (!EDN_Scenario.IsPlaying())
			return;

		array<string> parts = {};
		text.Split(",", parts, false);
		for (int i = 0; i + 4 < parts.Count(); i += 5)
		{
			EDN_Item item = EDN_Scenario.Find(parts[i].ToInt());
			if (!item)
				continue;

			item.m_vLive = Vector(parts[i + 1].ToFloat(), parts[i + 2].ToFloat(), parts[i + 3].ToFloat());
			item.m_bLive = true;
			item.m_bGone = parts[i + 4].ToInt() != 0;
		}
	}
}
