// The scenario as numbered lines of text (the lines of the saves), and the differences between two of them.
// Undo, live edit and editing with several people all work with these differences. Soldiers and own groups have negative numbers.

class EDN_Change
{
	int m_iId;
	string m_sBefore;		// empty: it did not exist
	string m_sAfter;		// empty: it is gone
	int m_iPrevBefore;		// the line in front of it (see EDN_Board.Prev)
	int m_iPrevAfter;
}

class EDN_Board
{
	static const int FIRST = 2000000000;	// nothing is in front of the line

	ref array<int> m_aOrder = {};
	ref map<int, string> m_mLine = new map<int, string>();

	//------------------------------------------------------------------------------------------------
	static int NumberOf(string line)
	{
		int cut = line.IndexOf(";");
		if (cut <= 0)
			return 0;

		string head = line.Substring(0, cut);
		if (head == EDN_Sky.HEAD)
			return EDN_Sky.NUMBER;
		if (head == EDN_Rules.HEAD)
			return EDN_Rules.NUMBER;
		if (head != "SOLDIER" && head != EDN_Squads.HEAD)
			return head.ToInt();

		array<string> parts = {};
		line.Split(";", parts, false);
		if (parts.Count() < 2)
			return 0;
		return -parts[1].ToInt();
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		m_aOrder.Clear();
		m_mLine.Clear();
	}

	//------------------------------------------------------------------------------------------------
	void Set(notnull array<string> lines)
	{
		Clear();
		foreach (string line : lines)
		{
			int id = NumberOf(line);
			if (id == 0 || m_mLine.Contains(id))
				continue;

			m_aOrder.Insert(id);
			m_mLine.Insert(id, line);
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetText(string text)
	{
		array<string> lines = {};
		text.Split("\n", lines, true);
		Set(lines);
	}

	//------------------------------------------------------------------------------------------------
	// What the editor shows now.
	void SetCurrent()
	{
		array<string> lines = {};
		EDN_Scenario.GetLines(lines);
		Set(lines);
	}

	//------------------------------------------------------------------------------------------------
	void Copy(notnull EDN_Board other)
	{
		m_aOrder.Copy(other.m_aOrder);
		m_mLine.Copy(other.m_mLine);
	}

	//------------------------------------------------------------------------------------------------
	string Line(int id)
	{
		string line;
		m_mLine.Find(id, line);
		return line;
	}

	//------------------------------------------------------------------------------------------------
	void GetLines(notnull array<string> lines)
	{
		foreach (int id : m_aOrder)
		{
			lines.Insert(m_mLine.Get(id));
		}
	}

	//------------------------------------------------------------------------------------------------
	string Text()
	{
		array<string> lines = {};
		GetLines(lines);
		return SCR_StringHelper.Join("\n", lines);
	}

	//------------------------------------------------------------------------------------------------
	// Number of the line in front, FIRST when there is none, 0 when it is the last one.
	int Prev(int id)
	{
		int at = m_aOrder.Find(id);
		if (at < 0 || at == m_aOrder.Count() - 1)
			return 0;
		if (at == 0)
			return FIRST;
		return m_aOrder[at - 1];
	}

	//------------------------------------------------------------------------------------------------
	void Put(int id, string line, int prev)
	{
		if (line.IsEmpty())
		{
			if (m_mLine.Contains(id))
			{
				m_mLine.Remove(id);
				m_aOrder.RemoveItemOrdered(id);
			}
			return;
		}

		bool known = m_mLine.Contains(id);
		m_mLine.Set(id, line);
		if (known)
			return;

		int at = m_aOrder.Find(prev);
		if (prev == FIRST)
			m_aOrder.InsertAt(id, 0);
		else if (prev == 0 || at < 0)
			m_aOrder.Insert(id);
		else
			m_aOrder.InsertAt(id, at + 1);
	}

	//------------------------------------------------------------------------------------------------
	// Removed lines first, in their old order; then new and changed ones in their new order.
	static void Diff(notnull EDN_Board before, notnull EDN_Board after, notnull array<ref EDN_Change> changes)
	{
		foreach (int i, int gone : before.m_aOrder)
		{
			if (after.m_mLine.Contains(gone))
				continue;

			EDN_Change removed = new EDN_Change();
			removed.m_iId = gone;
			removed.m_sBefore = before.m_mLine.Get(gone);
			if (i == 0)
				removed.m_iPrevBefore = FIRST;
			else if (i < before.m_aOrder.Count() - 1)
				removed.m_iPrevBefore = before.m_aOrder[i - 1];
			changes.Insert(removed);
		}

		foreach (int k, int id : after.m_aOrder)
		{
			string line = after.m_mLine.Get(id);
			string old;
			if (!before.m_mLine.Find(id, old))
				old = string.Empty;
			if (old == line)
				continue;

			EDN_Change change = new EDN_Change();
			change.m_iId = id;
			change.m_sBefore = old;
			change.m_sAfter = line;
			if (k == 0)
				change.m_iPrevAfter = FIRST;
			else if (k < after.m_aOrder.Count() - 1)
				change.m_iPrevAfter = after.m_aOrder[k - 1];
			changes.Insert(change);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Apply(notnull array<ref EDN_Change> changes)
	{
		foreach (EDN_Change change : changes)
		{
			Put(change.m_iId, change.m_sAfter, change.m_iPrevAfter);
		}
	}

	//------------------------------------------------------------------------------------------------
	// "run;removed,removed," and then one "previous>line" per new or changed object.
	static string Pack(int run, notnull array<ref EDN_Change> changes)
	{
		string gone;
		array<string> lines = {string.Empty};
		foreach (EDN_Change change : changes)
		{
			if (change.m_sAfter.IsEmpty())
				gone += change.m_iId.ToString() + ",";
			else
				lines.Insert(change.m_iPrevAfter.ToString() + ">" + change.m_sAfter);
		}
		lines[0] = run.ToString() + ";" + gone;
		return SCR_StringHelper.Join("\n", lines);
	}

	//------------------------------------------------------------------------------------------------
	static int Unpack(string text, notnull array<ref EDN_Change> changes)
	{
		array<string> lines = {};
		text.Split("\n", lines, true);
		if (lines.IsEmpty())
			return -1;

		array<string> head = {};
		lines[0].Split(";", head, false);
		if (head.Count() < 2)
			return -1;

		array<string> gone = {};
		head[1].Split(",", gone, true);
		foreach (string number : gone)
		{
			EDN_Change removed = new EDN_Change();
			removed.m_iId = number.ToInt();
			changes.Insert(removed);
		}

		for (int i = 1; i < lines.Count(); i++)
		{
			int cut = lines[i].IndexOf(">");
			if (cut <= 0)
				continue;

			EDN_Change change = new EDN_Change();
			change.m_iPrevAfter = lines[i].Substring(0, cut).ToInt();
			change.m_sAfter = lines[i].Substring(cut + 1, lines[i].Length() - cut - 1);
			change.m_iId = NumberOf(change.m_sAfter);
			if (change.m_iId != 0)
				changes.Insert(change);
		}
		return head[0].ToInt();
	}
}
