// How good the soldiers of the computer are: the whole mission has a level (EDN_Rules.s_iSkill), and a unit or a
// group can have its own (EDN_Item.m_iSkill). The game only offers two things for it: how well they aim, and how
// fast they notice somebody they can see.
class EDN_Skill
{
	static const int MISSION = 0;		// only units: the level of the mission
	static const int EASY = 1;
	static const int NORMAL = 2;		// as the game has it
	static const int HARD = 3;
	static const int EXPERT = 4;

	protected static const float EVERY = 2;
	protected static float s_fWait;

	//------------------------------------------------------------------------------------------------
	static string Name(int level)
	{
		switch (level)
		{
			case EASY: return EDN_Lang.Say("EASY", "FÁCIL");
			case NORMAL: return EDN_Lang.Say("NORMAL", "NORMAL");
			case HARD: return EDN_Lang.Say("HARD", "DIFÍCIL");
			case EXPERT: return EDN_Lang.Say("EXPERT", "EXPERTO");
		}
		return EDN_Lang.Say("AS THE MISSION", "LA DE LA MISIÓN");
	}

	//------------------------------------------------------------------------------------------------
	static string About(int level)
	{
		switch (level)
		{
			case EASY: return EDN_Lang.Say("They aim worse and take longer to notice you.", "Apuntan peor y tardan más en verte.");
			case HARD: return EDN_Lang.Say("They aim better and notice you sooner.", "Apuntan mejor y te ven antes.");
			case EXPERT: return EDN_Lang.Say("They aim very well and notice you much sooner.", "Apuntan muy bien y te ven mucho antes.");
		}
		return EDN_Lang.Say("As the game has them.", "Como los trae el juego.");
	}

	//------------------------------------------------------------------------------------------------
	static int LevelOf(notnull EDN_Item item)
	{
		if (item.m_iSkill == MISSION)
			return EDN_Rules.s_iSkill;
		return item.m_iSkill;
	}

	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		s_fWait = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Looks again and again, because units also appear during the mission and the level can be changed while playing.
	static void Update(float timeSlice)
	{
		s_fWait -= timeSlice;
		if (s_fWait > 0)
			return;

		s_fWait = EVERY;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP)
				continue;

			array<IEntity> units = {};
			EDN_Scenario.GetUnits(item.m_Entity, units);
			int level = LevelOf(item);
			foreach (IEntity unit : units)
			{
				Apply(unit, level);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Apply(IEntity unit, int level)
	{
		SCR_AICombatComponent combat = SCR_AICombatComponent.Cast(unit.FindComponent(SCR_AICombatComponent));
		if (!combat)
			return;

		EAISkill aim = combat.GetAISkillDefault();
		float eyes = 1;
		if (level == EASY)
		{
			aim = EAISkill.ROOKIE;
			eyes = 0.6;
		}
		else if (level == HARD)
		{
			aim = EAISkill.VETERAN;
			eyes = 1.5;
		}
		else if (level == EXPERT)
		{
			aim = EAISkill.EXPERT;
			eyes = 2;
		}

		if (combat.GetAISkill() != aim)
			combat.SetAISkill(aim);
		if (!float.AlmostEqual(combat.GetPerceptionFactor(), eyes) && IsReady(unit))
			combat.SetPerceptionFactor(eyes);
	}

	//------------------------------------------------------------------------------------------------
	// The game does not check it: without a working AI the perception cannot be changed yet.
	protected static bool IsReady(IEntity unit)
	{
		AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
		if (!control || !control.GetControlAIAgent() || !unit.FindComponent(PerceptionComponent))
			return false;

		SCR_AIUtilityComponent utility = SCR_AIUtilityComponent.Cast(control.GetControlAIAgent().FindComponent(SCR_AIUtilityComponent));
		return utility && utility.m_ThreatSystem && utility.m_CombatComponent;
	}
}
