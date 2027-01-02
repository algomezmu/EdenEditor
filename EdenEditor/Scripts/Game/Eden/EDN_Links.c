// What a placed object is linked to: orders, triggers, vehicles and group mates. Used by the panel of the
// selection, by TAB (go from one linked object to the next) and by the LINES button.
class EDN_LinkEnd
{
	int m_iId;
	string m_sHow;		// what the other object is for this one
}

class EDN_Links
{
	static const int LINES_ALL = 0;
	static const int LINES_SELECTION = 1;	// only the lines of the selection (all of them when nothing is selected)
	static const int LINES_OFF = 2;

	protected static int s_iLines;
	protected static int s_iRoot;		// where the walk with TAB started
	protected static ref array<int> s_aSelGroups = {};

	//------------------------------------------------------------------------------------------------
	protected static void Add(notnull array<ref EDN_LinkEnd> ends, int self, int id, string how)
	{
		if (id <= 0 || id == self || !EDN_Scenario.Find(id))
			return;

		foreach (EDN_LinkEnd known : ends)
		{
			if (known.m_iId == id)
				return;
		}

		EDN_LinkEnd end = new EDN_LinkEnd();
		end.m_iId = id;
		end.m_sHow = how;
		ends.Insert(end);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddAll(notnull array<ref EDN_LinkEnd> ends, int self, notnull array<int> ids, string how)
	{
		foreach (int id : ids)
		{
			Add(ends, self, id, how);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Every object linked to this one, in both directions. Group mates come last.
	static void Of(EDN_Item item, notnull array<ref EDN_LinkEnd> ends)
	{
		ends.Clear();
		if (!item)
			return;

		int self = item.m_iId;
		int count = EDN_Scenario.Count();

		if (item.m_iCat == EDN_ECat.WAYPOINT && item.m_iLink != 0)
		{
			// The route is the order of the waypoints in the list.
			int before;
			int after;
			bool passed;
			for (int r = 0; r < count; r++)
			{
				EDN_Item step = EDN_Scenario.Get(r);
				if (step.m_iId == self)
				{
					passed = true;
					continue;
				}
				if (step.m_iCat != EDN_ECat.WAYPOINT || step.m_iLink != item.m_iLink)
					continue;
				if (!passed)
					before = step.m_iId;
				else if (after == 0)
					after = step.m_iId;
			}
			Add(ends, self, after, "Next:");
			Add(ends, self, before, "Previous:");
			Add(ends, self, item.m_iLink, "Order for:");
		}
		else if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			AddAll(ends, self, item.m_aWatch, "Fired by:");
			Add(ends, self, item.m_iLink, "Releases:");
			AddAll(ends, self, item.m_aFx, "Launches:");
			AddAll(ends, self, item.m_aHide, "Shows:");
			AddAll(ends, self, item.m_aDrop, "Empties:");
			AddAll(ends, self, item.m_aOn, "Switches on:");
			AddAll(ends, self, item.m_aOff, "Switches off:");
			AddAll(ends, self, item.m_aDone, "Completes:");
			Add(ends, self, item.m_iBoardVehicle, "They board:");
			AddAll(ends, self, item.m_aBoard, "Boards:");
		}

		Add(ends, self, item.m_iVehicle, "Inside of:");

		// The driver has the orders of a vehicle.
		EDN_Item driver;
		if (item.m_iCat == EDN_ECat.VEHICLE)
			driver = EDN_Scenario.DriverOf(item);
		for (int d = 0; driver && d < count; d++)
		{
			EDN_Item drive = EDN_Scenario.Get(d);
			if (drive.m_iCat == EDN_ECat.WAYPOINT && drive.m_iLink == driver.m_iId)
				Add(ends, self, drive.m_iId, "Waypoint:");
		}

		for (int i = 0; i < count; i++)
		{
			EDN_Item other = EDN_Scenario.Get(i);
			if (other.m_iCat == EDN_ECat.WAYPOINT && other.m_iLink == self)
				Add(ends, self, other.m_iId, "Waypoint:");
			else if (other.m_iVehicle == self)
				Add(ends, self, other.m_iId, "On board:");
			else if (other.m_iCat == EDN_ECat.TRIGGER)
			{
				bool linked = other.m_iLink == self || other.m_iBoardVehicle == self || other.m_aWatch.Contains(self) || other.m_aFx.Contains(self);
				if (linked || other.m_aHide.Contains(self) || other.m_aDrop.Contains(self) || other.m_aBoard.Contains(self) || other.m_aOn.Contains(self) || other.m_aOff.Contains(self) || other.m_aDone.Contains(self))
					Add(ends, self, other.m_iId, "Trigger:");
			}
		}

		if (item.m_iCat != EDN_ECat.UNIT || item.m_iGroup <= 0)
			return;

		// The orders of a group belong to all its members, whoever they were linked to.
		for (int g = 0; g < count; g++)
		{
			EDN_Item order = EDN_Scenario.Get(g);
			if (order.m_iCat != EDN_ECat.WAYPOINT || order.m_iLink == 0)
				continue;
			EDN_Item owner = EDN_Scenario.Find(order.m_iLink);
			if (owner && owner.m_iCat == EDN_ECat.UNIT && owner.m_iGroup == item.m_iGroup)
				Add(ends, self, order.m_iId, "Waypoint:");
		}
		for (int m = 0; m < count; m++)
		{
			EDN_Item mate = EDN_Scenario.Get(m);
			if (mate.m_iCat == EDN_ECat.UNIT && mate.m_iGroup == item.m_iGroup)
				Add(ends, self, mate.m_iId, "Same group:");
		}
	}

	//------------------------------------------------------------------------------------------------
	// Everything that can be reached from an object, each one once.
	protected static void Network(int root, notnull array<int> found)
	{
		array<int> open = {root};
		array<ref EDN_LinkEnd> ends = {};
		while (!open.IsEmpty())
		{
			int last = open.Count() - 1;
			int id = open[last];
			open.RemoveOrdered(last);
			if (found.Contains(id))
				continue;

			found.Insert(id);
			Of(EDN_Scenario.Find(id), ends);
			for (int i = ends.Count() - 1; i >= 0; i--)
			{
				if (!found.Contains(ends[i].m_iId))
					open.Insert(ends[i].m_iId);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Selects the object and takes the camera there.
	static bool GoTo(int id)
	{
		EDN_Item item = EDN_Scenario.Find(id);
		if (!item || !EDN_Team.MayTake(id))
			return false;

		EDN_Interact.s_bMenu = false;
		EDN_Scenario.SelectOnly(id);
		EDN_EdenUI.ShowInList();
		EDN_Interact.FocusSelection();
		EDN_Interact.SetStatus(string.Format("Selected %1 (%2). Drag to move.", EDN_Scenario.NameOf(item), 1));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// TAB and the buttons: the next (1) or the previous (-1) object of the network of the selection.
	static void Step(int direction)
	{
		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (!primary)
		{
			EDN_Interact.SetStatus("Select an object first.");
			return;
		}

		array<int> network = {};
		if (EDN_Scenario.Find(s_iRoot))
			Network(s_iRoot, network);
		int at = network.Find(primary.m_iId);
		if (at < 0)
		{
			s_iRoot = primary.m_iId;
			network.Clear();
			Network(s_iRoot, network);
			at = 0;
		}

		int count = network.Count();
		if (count < 2)
		{
			EDN_Interact.SetStatus("The selected object is not linked to anything.");
			return;
		}

		// Objects that another editor holds are passed over.
		for (int i = 1; i < count; i++)
		{
			at = (at + direction + count) % count;
			if (GoTo(network[at]))
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Lines between linked objects
	//------------------------------------------------------------------------------------------------
	static int Lines()
	{
		return s_iLines;
	}

	//------------------------------------------------------------------------------------------------
	static string LinesLabel()
	{
		switch (s_iLines)
		{
			case LINES_SELECTION: return "LINES: SELECTION";
			case LINES_OFF: return "LINES: OFF";
		}
		return "LINES: ALL";
	}

	//------------------------------------------------------------------------------------------------
	static void NextLines()
	{
		s_iLines = (s_iLines + 1) % 3;
		if (s_iLines == LINES_SELECTION)
			EDN_Interact.SetStatus("Only the lines of what you select are shown.");
		else if (s_iLines == LINES_OFF)
			EDN_Interact.SetStatus("The lines are hidden.");
		else
			EDN_Interact.SetStatus("All the lines are shown.");
	}

	//------------------------------------------------------------------------------------------------
	// Call once before the lines of a frame.
	static void BeginLines()
	{
		s_aSelGroups.Clear();
		if (s_iLines != LINES_SELECTION)
			return;

		array<EDN_Item> selected = {};
		EDN_Scenario.GetSelectedItems(selected);
		foreach (EDN_Item item : selected)
		{
			if (item.m_iCat == EDN_ECat.UNIT && item.m_iGroup > 0 && !s_aSelGroups.Contains(item.m_iGroup))
				s_aSelGroups.Insert(item.m_iGroup);
		}
	}

	//------------------------------------------------------------------------------------------------
	static bool IsShown(int a, int b)
	{
		if (s_iLines == LINES_ALL)
			return true;
		if (s_iLines == LINES_OFF)
			return false;
		return EDN_Scenario.SelectedCount() == 0 || EDN_Scenario.IsSelected(a) || EDN_Scenario.IsSelected(b);
	}

	//------------------------------------------------------------------------------------------------
	// The route of a selected unit is shown whole, also when it belongs to a mate of its group.
	static bool IsRouteShown(EDN_Item waypoint, EDN_Item from, EDN_Item owner)
	{
		if (IsShown(waypoint.m_iId, from.m_iId))
			return true;
		if (s_iLines == LINES_OFF)
			return false;
		if (owner.m_iVehicle > 0 && EDN_Scenario.IsSelected(owner.m_iVehicle))
			return true;
		return EDN_Scenario.IsSelected(owner.m_iId) || (owner.m_iGroup > 0 && s_aSelGroups.Contains(owner.m_iGroup));
	}
}
