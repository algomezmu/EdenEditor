// What the editor shows of the mission: everything, or only some kinds of objects. What is not shown has no dot in
// the view, cannot be clicked there and is not in the ENTITIES list. The models stay where they are.
// What is selected is always shown. While something is being picked for a trigger or a waypoint, everything is.
class EDN_View
{
	static const int COUNT = 8;

	protected static int s_iShown;		// one bit per kind, 0 = everything

	//------------------------------------------------------------------------------------------------
	static string Name(int kind)
	{
		switch (kind)
		{
			case 0: return EDN_Lang.Say("UNITS", "UNIDADES");
			case 1: return EDN_Lang.Say("VEHICLES", "VEHÍCULOS");
			case 2: return EDN_Lang.Say("OBJECTS", "OBJETOS");
			case 3: return EDN_Lang.Say("WAYPOINTS", "WAYPOINTS");
			case 4: return EDN_Lang.Say("TRIGGERS", "DISPARADORES");
			case 5: return EDN_Lang.Say("EFFECTS", "EFECTOS");
			case 6: return EDN_Lang.Say("MARKERS", "MARCADORES");
		}
		return EDN_Lang.Say("SYSTEMS", "SISTEMAS");
	}

	//------------------------------------------------------------------------------------------------
	protected static int KindOf(EDN_Item item)
	{
		switch (item.m_iCat)
		{
			case EDN_ECat.UNIT: return 0;
			case EDN_ECat.GROUP: return 0;
			case EDN_ECat.VEHICLE: return 1;
			case EDN_ECat.OBJECT: return 2;
			case EDN_ECat.WAYPOINT: return 3;
			case EDN_ECat.TRIGGER: return 4;
			case EDN_ECat.EFFECT: return 5;
			case EDN_ECat.MARKER: return 6;
		}
		return 7;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsAll()
	{
		return s_iShown == 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOn(int kind)
	{
		return (s_iShown & (1 << kind)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	static void ShowAll()
	{
		s_iShown = 0;
	}

	//------------------------------------------------------------------------------------------------
	// The first one shows only that kind, more can be added. Without any, or with all of them, everything is shown.
	static void Toggle(int kind)
	{
		s_iShown = s_iShown ^ (1 << kind);
		if (s_iShown == (1 << COUNT) - 1)
			s_iShown = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Something new was placed: it must not vanish.
	static void Reveal(EDN_Item item)
	{
		if (item && s_iShown != 0 && !IsOn(KindOf(item)))
			Toggle(KindOf(item));
	}

	//------------------------------------------------------------------------------------------------
	static bool InList(EDN_Item item)
	{
		return s_iShown == 0 || IsOn(KindOf(item)) || EDN_Scenario.IsSelected(item.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	static bool InView(EDN_Item item)
	{
		return EDN_Interact.s_iLinkSource != 0 || InList(item);
	}

	//------------------------------------------------------------------------------------------------
	static int CountShown()
	{
		int count;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			if (InList(EDN_Scenario.Get(i)))
				count++;
		}
		return count;
	}
}
