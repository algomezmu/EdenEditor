// Looks for mistakes in the mission before it starts: things that would never work, or would stop it halfway.
class EDN_Check
{
	static ref array<int> s_aIds = {};			// the object of each problem, 0 = the whole mission
	static ref array<string> s_aTexts = {};		// ready to be shown

	//------------------------------------------------------------------------------------------------
	protected static void Add(int id, string english, string spanish)
	{
		s_aIds.Insert(id);
		s_aTexts.Insert(EDN_Lang.Say(english, spanish));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsSwitchedOn(int id)
	{
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat == EDN_ECat.TRIGGER && (item.m_aOn.Contains(id) || item.m_aDone.Contains(id)))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// How many problems there are.
	static int Run()
	{
		s_aIds.Clear();
		s_aTexts.Clear();
		int points = 0;
		int active = 0;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			string name = string.Format("%1 %2", item.m_iId, EDN_Scenario.TitleOf(item));
			if (item.m_bMissing)
				Add(item.m_iId, name + ": its mod is not loaded, it will not be there.", name + ": su mod no está cargado, no aparecerá.");

			if (item.m_iCat == EDN_ECat.SYSTEM)
			{
				points++;
				if (!item.m_bOff)
					active++;
			}

			if (item.m_bOff && EDN_State.CanSwitch(item) && !IsSwitchedOn(item.m_iId))
				Add(item.m_iId, name + ": it is off at the start and no trigger switches it on.", name + ": empieza apagado y ningún disparador lo activa.");

			if (item.m_iCat == EDN_ECat.TRIGGER)
				CheckTrigger(item, name);
			else if (item.m_iCat == EDN_ECat.WAYPOINT)
				CheckWaypoint(item, i, name);
		}

		if (points > 0 && active == 0)
			Add(0, "No spawn point is on at the start: the players wait until a trigger switches one on.", "Ningún punto de aparición está activo al empezar: los jugadores esperan hasta que un disparador active uno.");
		return s_aIds.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckTrigger(EDN_Item item, string name)
	{
		if (item.m_iType == 1 && item.m_aWatch.IsEmpty())
			Add(item.m_iId, name + ": it waits for something destroyed, but its list is empty.", name + ": espera que se destruya algo, pero su lista está vacía.");
		if (item.m_iEffect == EDN_Triggers.EFFECT_RELEASE && !EDN_Scenario.Find(item.m_iLink))
			Add(item.m_iId, name + ": it releases a waypoint, but none was picked.", name + ": libera un waypoint, pero no hay ninguno elegido.");
		if (!item.m_aBoard.IsEmpty() && !EDN_Scenario.Find(item.m_iBoardVehicle))
			Add(item.m_iId, name + ": units get in, but the vehicle is missing.", name + ": hay unidades que suben, pero falta el vehículo.");
	}

	//------------------------------------------------------------------------------------------------
	// A wait without an end blocks everything that comes after it, also what a trigger releases.
	protected static void CheckWaypoint(EDN_Item item, int index, string name)
	{
		if (item.m_iLink == 0)
		{
			Add(item.m_iId, name + ": it is not linked to anybody.", name + ": no está enlazado a nadie.");
			return;
		}
		if (item.m_fDelay >= 0 || !EDN_Orders.CanWait(item))
			return;

		for (int i = index + 1; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item next = EDN_Scenario.Get(i);
			if (next.m_iCat != EDN_ECat.WAYPOINT || next.m_iLink != item.m_iLink)
				continue;

			Add(item.m_iId, string.Format("%1: it waits for ever, so waypoint %2 is never reached.", name, next.m_iId), string.Format("%1: espera sin fin, así que nunca se llega al waypoint %2.", name, next.m_iId));
			return;
		}
	}
}
