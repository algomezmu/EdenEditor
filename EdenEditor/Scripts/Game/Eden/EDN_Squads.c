// Groups made by the mission maker: a name and a list of soldiers, the first one is the leader. They are placed like
// the groups of the game, but their units stay normal units of the editor that share a group.
//
// They use the numbers of the configured soldiers (EDN_Soldiers), so a number is a soldier or a group, never both.

class EDN_Squad
{
	int m_iId;
	string m_sName;
	ref array<string> m_aMembers = {};		// number of a configured soldier, or a character prefab
}

class EDN_Squads
{
	static const string HEAD = "SQUAD";
	static const int MAX = 22;			// as many as the window can list
	static const int MAX_MEMBERS = 16;
	protected static const float SPACE = 2.5;	// metres between two soldiers

	protected static ref array<ref EDN_Squad> s_aList = {};

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		s_aList.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		return s_aList.Count();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Squad Get(int index)
	{
		return s_aList[index];
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Squad Find(int id)
	{
		foreach (EDN_Squad squad : s_aList)
		{
			if (squad.m_iId == id)
				return squad;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Squad Add(string name)
	{
		if (s_aList.Count() >= MAX)
			return null;

		EDN_Squad squad = new EDN_Squad();
		squad.m_iId = EDN_Soldiers.NewId();
		squad.m_sName = EDN_Soldiers.CleanName(name);
		s_aList.Insert(squad);
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Squad Duplicate(notnull EDN_Squad other)
	{
		EDN_Squad copy = Add(other.m_sName + " 2");
		if (copy)
			copy.m_aMembers.Copy(other.m_aMembers);
		return copy;
	}

	//------------------------------------------------------------------------------------------------
	static void Drop(int id)
	{
		s_aList.RemoveItem(Find(id));
	}

	//------------------------------------------------------------------------------------------------
	// A configured soldier was deleted: his place is taken by the plain character.
	static void ForgetSoldier(notnull EDN_Soldier soldier)
	{
		string number = soldier.m_iId.ToString();
		foreach (EDN_Squad squad : s_aList)
		{
			foreach (int i, string member : squad.m_aMembers)
			{
				if (member == number)
					squad.m_aMembers[i] = soldier.m_sBase;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Null when the member is a plain character.
	static EDN_Soldier SoldierOf(string member)
	{
		if (member.Contains("/"))
			return null;
		return EDN_Soldiers.Find(member.ToInt());
	}

	//------------------------------------------------------------------------------------------------
	// Character prefab, empty when the soldier does not exist any more.
	static string BaseOf(string member)
	{
		if (member.Contains("/"))
			return member;

		EDN_Soldier soldier = SoldierOf(member);
		if (!soldier)
			return string.Empty;
		return soldier.m_sBase;
	}

	//------------------------------------------------------------------------------------------------
	static string MemberName(string member)
	{
		EDN_Soldier soldier = SoldierOf(member);
		if (soldier)
			return soldier.m_sName;

		string prefab = BaseOf(member);
		if (prefab.IsEmpty())
			return "?";
		return EDN_Words.Name(EDN_Palette.LabelOf(EDN_Palette.PathOf(prefab)));
	}

	//------------------------------------------------------------------------------------------------
	// The side of the leader.
	static int SideOf(notnull EDN_Squad squad)
	{
		if (squad.m_aMembers.IsEmpty())
			return 0;

		EDN_Soldier soldier = SoldierOf(squad.m_aMembers[0]);
		if (soldier)
			return soldier.m_iSide;
		return SideOfPrefab(squad.m_aMembers[0]);
	}

	//------------------------------------------------------------------------------------------------
	static int SideOfPrefab(string prefab)
	{
		int index = EDN_Palette.IndexOf(EDN_Palette.PathOf(prefab));
		if (index < 0)
			return 0;

		string label;
		string path;
		int cat;
		int side;
		EDN_Palette.Get(index, label, path, cat, side);
		return side;
	}

	//------------------------------------------------------------------------------------------------
	// Palette entry of the first soldier that can be placed, -1 when there is none.
	static int PaletteOf(notnull EDN_Squad squad)
	{
		foreach (string member : squad.m_aMembers)
		{
			string prefab = BaseOf(member);
			if (prefab.IsEmpty())
				continue;

			int index = EDN_Palette.IndexOf(EDN_Palette.PathOf(prefab));
			if (index >= 0)
				return index;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// The leader stands on the point, the others behind him in rows of three. Returns how many were placed.
	static int Place(notnull EDN_Squad squad, vector at, float yaw)
	{
		float angle = yaw * Math.DEG2RAD;
		vector ahead = Vector(Math.Sin(angle), 0, Math.Cos(angle));
		vector right = Vector(ahead[2], 0, -ahead[0]);
		BaseWorld world = GetGame().GetWorld();
		float height = at[1] - world.GetSurfaceY(at[0], at[2]);

		array<EDN_Item> units = {};
		foreach (string member : squad.m_aMembers)
		{
			string prefab = BaseOf(member);
			if (prefab.IsEmpty() || EDN_Palette.IndexOf(EDN_Palette.PathOf(prefab)) < 0)
				continue;

			vector spot = at;
			int behind = units.Count() - 1;
			if (behind >= 0)
			{
				int row = behind / 3;
				int column = behind - row * 3 - 1;
				float back = (row + 1) * SPACE;
				float across = column * SPACE;
				spot = at - ahead * back + right * across;
				// On a roof or a bridge everybody stays at the height of the leader.
				if (height < 0.5)
					spot[1] = world.GetSurfaceY(spot[0], spot[2]);
			}

			EDN_Soldier soldier = SoldierOf(member);
			int side = SideOfPrefab(prefab);
			if (soldier)
				side = soldier.m_iSide;
			EDN_Item unit = EDN_Scenario.Place(prefab, MemberName(member), EDN_ECat.UNIT, side, spot, yaw);
			if (!unit)
				continue;

			if (soldier)
				EDN_Soldiers.Assign(unit, soldier);
			units.Insert(unit);
		}

		EDN_Scenario.JoinUnits(units);
		return units.Count();
	}

	//------------------------------------------------------------------------------------------------
	// Text of the scenario
	//   SQUAD;id;name;member,member,...
	//------------------------------------------------------------------------------------------------
	static string LineOf(notnull EDN_Squad squad)
	{
		string members;
		foreach (int i, string member : squad.m_aMembers)
		{
			if (i > 0)
				members += ",";
			members += member;
		}
		return string.Format("%1;%2;%3;%4", HEAD, squad.m_iId, squad.m_sName, members);
	}

	//------------------------------------------------------------------------------------------------
	static void Save(notnull array<string> lines)
	{
		foreach (EDN_Squad squad : s_aList)
		{
			lines.Insert(LineOf(squad));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Null when the line is no group. The group is not in the list yet.
	static EDN_Squad Parse(notnull array<string> parts)
	{
		if (parts.Count() < 4 || parts[0] != HEAD)
			return null;

		EDN_Squad squad = new EDN_Squad();
		squad.m_iId = parts[1].ToInt();
		squad.m_sName = parts[2];
		parts[3].Split(",", squad.m_aMembers, true);
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	// True when the line was one of ours. A group that is there already is changed: the window may show it.
	static bool Load(notnull array<string> parts)
	{
		if (parts.IsEmpty() || parts[0] != HEAD)
			return false;

		EDN_Squad squad = Parse(parts);
		if (!squad)
			return true;

		EDN_Squad known = Find(squad.m_iId);
		if (known)
		{
			known.m_sName = squad.m_sName;
			known.m_aMembers.Copy(squad.m_aMembers);
			return true;
		}
		s_aList.Insert(squad);
		EDN_Soldiers.UseId(squad.m_iId);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Groups of a file, after its soldiers. numbers: number in the file -> number here, or the plain character when the
	// soldier did not fit in the list.
	static void Import(notnull array<string> lines, notnull map<string, string> numbers, out int added, out int repeated, out int full)
	{
		added = 0;
		repeated = 0;
		full = 0;
		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Trim().Split(";", parts, false);
			EDN_Squad squad = Parse(parts);
			if (!squad)
				continue;

			array<string> members = {};
			foreach (string member : squad.m_aMembers)
			{
				string here;
				if (member.Contains("/"))
					here = member;
				else
					numbers.Find(member, here);
				if (!here.IsEmpty() && members.Count() < MAX_MEMBERS)
					members.Insert(here);
			}
			squad.m_aMembers.Copy(members);
			squad.m_sName = EDN_Soldiers.CleanName(squad.m_sName);
			if (squad.m_sName.IsEmpty())
				squad.m_sName = "Group";

			if (IsRepeated(squad))
			{
				repeated++;
				continue;
			}

			EDN_Squad fresh = Add(squad.m_sName);
			if (!fresh)
			{
				full++;
				continue;
			}
			fresh.m_aMembers.Copy(members);
			added++;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsRepeated(notnull EDN_Squad squad)
	{
		foreach (EDN_Squad other : s_aList)
		{
			if (other.m_sName != squad.m_sName || other.m_aMembers.Count() != squad.m_aMembers.Count())
				continue;

			bool same = true;
			foreach (int i, string member : squad.m_aMembers)
			{
				if (other.m_aMembers[i] != member)
					same = false;
			}
			if (same)
				return true;
		}
		return false;
	}
}
