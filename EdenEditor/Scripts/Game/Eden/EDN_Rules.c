// Settings of the whole mission that are not an object. Like the hour they are one more line of the scenario
// ("RULES;keep equipment;difficulty"), which is only written when something is not as usual.
//
// A saved or copied mission also says which map it was made for ("MAP;name"). That line is only in the text.

class EDN_Rules
{
	static const int NUMBER = 1999999998;		// see EDN_Board.NumberOf
	static const string HEAD = "RULES";
	protected static const string MAP = "MAP";

	static bool s_bKeepKit = true;		// who took equipment from a box has it again after he died
	static int s_iSkill = 2;			// difficulty of the mission, see EDN_Skill

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		s_bKeepKit = true;
		s_iSkill = EDN_Skill.NORMAL;
	}

	//------------------------------------------------------------------------------------------------
	static void Save(notnull array<string> lines)
	{
		if (s_bKeepKit && s_iSkill == EDN_Skill.NORMAL)
			return;

		string line = HEAD + ";0";
		if (s_bKeepKit)
			line = HEAD + ";1";
		if (s_iSkill != EDN_Skill.NORMAL)
			line += ";" + s_iSkill;
		lines.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	// True when the line was ours.
	static bool Load(notnull array<string> parts)
	{
		if (parts.IsEmpty() || (parts[0] != HEAD && parts[0] != MAP))
			return false;

		if (parts[0] == HEAD && parts.Count() > 1)
		{
			s_bKeepKit = parts[1] != "0";
			s_iSkill = EDN_Skill.NORMAL;
			if (parts.Count() > 2)
				s_iSkill = Math.ClampInt(parts[2].ToInt(), EDN_Skill.EASY, EDN_Skill.EXPERT);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string MapName()
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode || mode.GetMapName().IsEmpty())
			return "Arland";
		return mode.GetMapName();
	}

	//------------------------------------------------------------------------------------------------
	static string MapLine()
	{
		return MAP + ";" + MapName();
	}

	//------------------------------------------------------------------------------------------------
	// The map these lines were made for, when it is not this one. Empty: it is, or nobody knows.
	static string OtherMap(notnull array<string> lines)
	{
		foreach (string line : lines)
		{
			if (!line.StartsWith(MAP + ";"))
				continue;

			string name = line.Substring(MAP.Length() + 1, line.Length() - MAP.Length() - 1);
			name.Replace("\r", "");
			name = name.Trim();
			if (name.IsEmpty() || name == MapName())
				return string.Empty;
			return name;
		}
		return string.Empty;
	}
}
