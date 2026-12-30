// Finds out what the editor changed. The scenario as text (the lines of the saves) is compared with what it was, and only
// the lines that differ are handed on: to the undo list, to the running mission and to the other editors. That way every
// button of the editor works without knowing about any of them.
//
// Hosted game: the objects are already changed, they only have to join the run. Editor on another machine: the lines are
// sent to the server (see EDN_Team). The other way round the server tells where the units have got to, so that the markers
// follow them.

class EDN_Live
{
	protected static const int QUIET_MS = 300;
	protected static const int CHUNK = 600;

	static int s_iRun;		// goes up with every START and STOP: a change that arrives late is recognised by it

	protected static ref EDN_Board s_Known = new EDN_Board();
	protected static ref map<int, int> s_mWaiting = new map<int, int>();	// own changes that the server has not confirmed
	protected static ref map<int, string> s_mPlaces = new map<int, string>();	// server: what the editors were told last
	protected static int s_iSequence;
	protected static bool s_bPending;
	protected static int s_iTouched;
	protected static float s_fPlaces;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_Known.Clear();
		s_mWaiting.Clear();
		s_mPlaces.Clear();
		s_iSequence = 0;
		s_bPending = false;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Board Known()
	{
		return s_Known;
	}

	//------------------------------------------------------------------------------------------------
	// Something may have changed: it is looked at once the user is done with the action.
	static void Touch()
	{
		s_bPending = true;
		s_iTouched = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	// Editor, every frame.
	static void Update()
	{
		if (!s_bPending || EDN_Interact.IsDragging() || System.GetTickCount() - s_iTouched < QUIET_MS)
			return;

		Flush();
	}

	//------------------------------------------------------------------------------------------------
	static void Flush()
	{
		Compare(true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Compare(bool keep)
	{
		s_bPending = false;
		EDN_Board now = new EDN_Board();
		now.SetCurrent();
		array<ref EDN_Change> changes = {};
		EDN_Board.Diff(s_Known, now, changes);
		if (changes.IsEmpty())
			return;

		s_Known.Copy(now);
		if (keep)
			EDN_History.Add(changes);

		if (Replication.IsServer())
		{
			if (EDN_Scenario.IsPlaying())
			{
				foreach (EDN_Change own : changes)
				{
					if (own.m_iId > 0 && !own.m_sAfter.IsEmpty())
						EDN_Scenario.ChangeHere(EDN_Scenario.Find(own.m_iId), own.m_sBefore);
				}
				EDN_Scenario.RefreshRun();
			}
			EDN_Team.Relay(changes, null);
		}
		else
			Send(changes);

		Print(string.Format("[EDEN] Live: %1 changed", changes.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Send(notnull array<ref EDN_Change> changes)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		s_iSequence++;
		foreach (EDN_Change change : changes)
		{
			s_mWaiting.Set(change.m_iId, s_iSequence);
		}

		string text = EDN_Board.Pack(s_iRun, changes);
		int length = text.Length();
		int pos = 0;
		while (pos < length)
		{
			int cut = EDN_EdenGameMode.CutPoint(text, pos, CHUNK);
			pc.EDN_Send(EDN_ECmd.CHANGE, 0, text.Substring(pos, cut - pos));
			pos = cut;
		}
		pc.EDN_Send(EDN_ECmd.CHANGED, s_iSequence, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// The server has everything up to this number.
	static void Confirm(int sequence)
	{
		array<int> done = {};
		foreach (int id, int number : s_mWaiting)
		{
			if (number <= sequence)
				done.Insert(id);
		}
		foreach (int id : done)
		{
			s_mWaiting.Remove(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	// He comes in again: what was not confirmed before will never be, and may not keep out what the others change.
	static void ForgetWaiting()
	{
		s_mWaiting.Clear();
	}

	//------------------------------------------------------------------------------------------------
	// Undo / redo: changes the objects and hands it on, without making a new step.
	static void ApplyOwn(notnull array<ref EDN_Change> changes)
	{
		if (changes.IsEmpty())
			return;

		EDN_Scenario.Merge(changes);
		Compare(false);
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// Changes of another editor. What this editor changed in the meantime wins: the server receives it later.
	static void ApplyOther(notnull array<ref EDN_Change> changes)
	{
		if (!EDN_Interact.IsDragging())
			Flush();

		array<ref EDN_Change> todo = {};
		foreach (EDN_Change change : changes)
		{
			if (!s_mWaiting.Contains(change.m_iId))
				todo.Insert(change);
		}
		if (todo.IsEmpty())
			return;

		EDN_Scenario.Merge(todo);

		// Only what the other one changed counts as known: the rest is found by the next look.
		EDN_Board now = new EDN_Board();
		now.SetCurrent();
		foreach (EDN_Change done : todo)
		{
			s_Known.Put(done.m_iId, now.Line(done.m_iId), done.m_iPrevAfter);
		}
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// The whole mission as the server has it.
	static void ApplyAll(string text)
	{
		if (!EDN_Interact.IsDragging())
			Flush();

		EDN_Board now = new EDN_Board();
		now.SetCurrent();
		EDN_Board wanted = new EDN_Board();
		wanted.SetText(text);
		array<ref EDN_Change> changes = {};
		EDN_Board.Diff(now, wanted, changes);
		ApplyOther(changes);
		EDN_Scenario.Reorder(wanted.m_aOrder);
		Print(string.Format("[EDEN] Team: the server has %1 lines, %2 were different here", wanted.m_aOrder.Count(), changes.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// What is on screen now is what everybody knows.
	static void Adopt()
	{
		s_bPending = false;
		s_Known.SetCurrent();
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static void ForgetPlaces()
	{
		s_mPlaces.Clear();
		s_fPlaces = 1;
	}

	//------------------------------------------------------------------------------------------------
	// Tells the editors where units and vehicles are, only those that moved. "id,x,y,z,dead,"
	static void SendPlaces(float timeSlice)
	{
		s_fPlaces += timeSlice;
		if (s_fPlaces < 1)
			return;

		s_fPlaces = 0;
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
				EDN_Team.SendPlaces(text);
				text = string.Empty;
			}
		}
		if (!text.IsEmpty())
			EDN_Team.SendPlaces(text);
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
