// What the triggers switched on and off while the mission runs: spawn points, map markers and other triggers.
//
// The setting of the editor (EDN_Item.m_bOff) is only how the mission starts. What a trigger changes is kept here and
// forgotten at STOP, so that it never gets into the saved mission. Only the machine that runs the mission uses it.

class EDN_State
{
	static const int OFF = 0;
	static const int ON = 1;
	static const int DONE = 2;		// markers: the objective is completed

	protected static ref map<int, int> s_mState = new map<int, int>();

	//------------------------------------------------------------------------------------------------
	static bool CanSwitch(EDN_Item item)
	{
		return item && (item.m_iCat == EDN_ECat.SYSTEM || item.m_iCat == EDN_ECat.MARKER || item.m_iCat == EDN_ECat.TRIGGER);
	}

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		s_mState.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static int Of(EDN_Item item)
	{
		int state;
		if (s_mState.Find(item.m_iId, state))
			return state;
		if (item.m_bOff)
			return OFF;
		return ON;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOn(EDN_Item item)
	{
		return Of(item) != OFF;
	}

	//------------------------------------------------------------------------------------------------
	// A trigger fired. What it switches off goes first, so that the players who wait see the new spawn points only.
	static void Apply(EDN_Item trigger)
	{
		bool points = false;
		foreach (int offId : trigger.m_aOff)
		{
			if (Put(EDN_Scenario.Find(offId), OFF))
				points = true;
		}
		foreach (int onId : trigger.m_aOn)
		{
			if (Put(EDN_Scenario.Find(onId), ON))
				points = true;
		}
		foreach (int doneId : trigger.m_aDone)
		{
			EDN_Item objective = EDN_Scenario.Find(doneId);
			if (objective && objective.m_iCat == EDN_ECat.MARKER)
				Put(objective, DONE);
		}

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (points && mode)
			mode.SpawnPointsChanged();
	}

	//------------------------------------------------------------------------------------------------
	// True when it was a spawn point.
	protected static bool Put(EDN_Item item, int state)
	{
		if (!CanSwitch(item) || Of(item) == state)
			return false;

		// A trigger that is switched on again works again, also one that fires only once.
		if (item.m_iCat == EDN_ECat.TRIGGER && state == ON)
			item.m_bFired = false;

		s_mState.Set(item.m_iId, state);
		Print(string.Format("[EDEN] %1 %2 is now %3 (0 off, 1 on, 2 done)", item.m_sLabel, item.m_iId, state), LogLevel.NORMAL);
		if (item.m_iCat == EDN_ECat.MARKER)
			EDN_Markers.Changed(item);
		return item.m_iCat == EDN_ECat.SYSTEM;
	}
}
