// Area triggers (Eden style): a circle on the map that fires when units of a given side are inside.
// Pure data (EDN_Item with category TRIGGER); evaluated here every half second while the scenario plays.
// Effects: show a message, release a waypoint that was held back, end the scenario (back to the editor).

class EDN_Triggers
{
	static const int EFFECT_MESSAGE = 0;
	static const int EFFECT_RELEASE = 1;
	static const int EFFECT_END = 2;
	static const int ACT_PLAYER = 5;
	static const int ACT_DESTROYED = 6;

	protected static const float INTERVAL = 0.5;
	protected static float s_fAccum;
	protected static float s_fSincePlay;

	//------------------------------------------------------------------------------------------------
	static int ActivationCount()
	{
		return 6;
	}

	//------------------------------------------------------------------------------------------------
	static string ActivationName(int activation)
	{
		switch (activation)
		{
			case 0: return "BLUFOR present";
			case 1: return "OPFOR present";
			case 2: return "INDEPENDENT present";
			case 3: return "CIVILIAN present";
			case 4: return "Anyone present";
			case ACT_DESTROYED: return "Unit / object destroyed";
		}
		return "Player present";
	}

	//------------------------------------------------------------------------------------------------
	static int EffectCount()
	{
		return 3;
	}

	//------------------------------------------------------------------------------------------------
	static string EffectName(int effect)
	{
		switch (effect)
		{
			case EFFECT_MESSAGE: return "Message only";
			case EFFECT_RELEASE: return "Release waypoint";
		}
		return "End scenario";
	}

	//------------------------------------------------------------------------------------------------
	static int MessageCount()
	{
		return 7;
	}

	//------------------------------------------------------------------------------------------------
	static string MessageText(int message)
	{
		switch (message)
		{
			case 1: return "Objective completed";
			case 2: return "Area secured";
			case 3: return "Enemy contact";
			case 4: return "Reinforcements are on their way";
			case 5: return "Mission accomplished";
			case 6: return "Mission failed";
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static string MessageLabel(int message)
	{
		string text = MessageText(message);
		if (text.IsEmpty())
			return "(no message)";
		return text;
	}

	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		s_fAccum = 0;
		s_fSincePlay = 0;
		EDN_State.Clear();
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Scenario.Get(i).m_bFired = false;
			EDN_Scenario.Get(i).m_iMost = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	static void OnStop()
	{
		GetGame().GetCallqueue().Remove(Execute);
		EDN_Hud.ClearMessage();
		EDN_Effects.OnStop();
		EDN_State.Clear();
		EDN_Sky.EndRun();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsAlive(IEntity entity)
	{
		DamageManagerComponent damage = DamageManagerComponent.Cast(entity.FindComponent(DamageManagerComponent));
		return !damage || damage.GetState() != EDamageState.DESTROYED;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Inside(EDN_Item trigger, IEntity entity)
	{
		vector pos = entity.GetOrigin();
		float dx = pos[0] - trigger.m_vPos[0];
		float dz = pos[2] - trigger.m_vPos[2];
		return dx * dx + dz * dz <= trigger.m_fRadius * trigger.m_fRadius;
	}

	//------------------------------------------------------------------------------------------------
	// Unit filter: only the listed units / groups / vehicles count (ANY of them, or ALL of them).
	protected static bool WatchedInside(EDN_Item trigger)
	{
		int inside = 0;
		foreach (int watchId : trigger.m_aWatch)
		{
			EDN_Item watched = EDN_Scenario.Find(watchId);
			if (!watched || !watched.m_Entity)
				continue;

			array<IEntity> units = {};
			EDN_Scenario.GetUnits(watched.m_Entity, units);
			foreach (IEntity unit : units)
			{
				if (IsAlive(unit) && Inside(trigger, unit))
				{
					inside++;
					break;
				}
			}
		}

		if (trigger.m_bAll)
			return inside == trigger.m_aWatch.Count();
		return inside > 0;
	}

	//------------------------------------------------------------------------------------------------
	// "Less than X % left": soldiers of a group count one by one. The number at the start is the most that was seen,
	// because the members of a group appear over several seconds.
	protected static bool FewLeft(EDN_Item trigger)
	{
		int alive = 0;
		foreach (int watchId : trigger.m_aWatch)
		{
			EDN_Item watched = EDN_Scenario.Find(watchId);
			if (!watched || !watched.m_Entity)
				continue;

			if (watched.m_iCat != EDN_ECat.UNIT && watched.m_iCat != EDN_ECat.GROUP)
			{
				if (!EDN_Scenario.IsDestroyed(watched))
					alive++;
				continue;
			}

			array<IEntity> units = {};
			EDN_Scenario.GetUnits(watched.m_Entity, units);
			foreach (IEntity unit : units)
			{
				if (unit && IsAlive(unit))
					alive++;
			}
		}

		trigger.m_iMost = Math.Max(trigger.m_iMost, alive);
		return trigger.m_iMost > 0 && alive * 100 < trigger.m_iMost * trigger.m_iLeft;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsTriggered(EDN_Item trigger)
	{
		if (trigger.m_iType == 1)
		{
			// Objects are being created and woken up during the first moments of play.
			if (s_fSincePlay < 3 || trigger.m_aWatch.IsEmpty())
				return false;

			if (trigger.m_iLeft > 0)
				return FewLeft(trigger);

			int destroyed = 0;
			foreach (int watchId : trigger.m_aWatch)
			{
				if (EDN_Scenario.IsDestroyed(EDN_Scenario.Find(watchId)))
					destroyed++;
			}

			if (trigger.m_bAll)
				return destroyed == trigger.m_aWatch.Count();
			return destroyed > 0;
		}

		if (!trigger.m_aWatch.IsEmpty())
			return WatchedInside(trigger);

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		bool mission = mode && mode.IsMission();

		if (mission)
		{
			if (PlayerInside(trigger))
				return true;

			if (trigger.m_iActivation == ACT_PLAYER)
				return false;
		}

		if (trigger.m_iActivation == ACT_PLAYER)
		{
			if (!mode)
				return false;

			IEntity player = mode.GetPossessed();
			return player && IsAlive(player) && Inside(trigger, player);
		}

		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (!item.m_Entity)
				continue;
			if (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP)
				continue;
			if (trigger.m_iActivation < 4 && item.m_iSide != trigger.m_iActivation)
				continue;

			array<IEntity> units = {};
			EDN_Scenario.GetUnits(item.m_Entity, units);
			foreach (IEntity unit : units)
			{
				if (IsAlive(unit) && Inside(trigger, unit))
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Mission mode: players joined through the deploy logic count as units of their faction.
	protected static bool PlayerInside(EDN_Item trigger)
	{
		PlayerManager manager = GetGame().GetPlayerManager();
		if (!manager)
			return false;

		array<int> ids = {};
		manager.GetPlayers(ids);
		foreach (int id : ids)
		{
			IEntity entity = manager.GetPlayerControlledEntity(id);
			if (!entity || !IsAlive(entity) || !Inside(trigger, entity))
				continue;

			if (trigger.m_iActivation >= 4)
				return true;

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (character && character.GetFactionKey() == EDN_Scenario.FactionKeyOf(trigger.m_iActivation))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Fire(EDN_Item trigger)
	{
		trigger.m_bFired = true;
		Print(string.Format("[EDEN] Trigger %1 fired (effect %2, delay %3 s)", trigger.m_iId, EffectName(trigger.m_iEffect), trigger.m_fDelay), LogLevel.NORMAL);

		if (trigger.m_fDelay > 0.1)
			GetGame().GetCallqueue().CallLater(Execute, trigger.m_fDelay * 1000, false, trigger);
		else
			Execute(trigger);
	}

	//------------------------------------------------------------------------------------------------
	// Message, waypoint release / end of scenario, then the effects of the trigger.
	static void Execute(EDN_Item trigger)
	{
		if (!trigger || !EDN_Scenario.IsPlaying())
			return;

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		string text = trigger.m_sText;
		if (text.IsEmpty())
			text = MessageText(trigger.m_iMessage);
		if (!text.IsEmpty())
		{
			if (mode)
				mode.BroadcastMessage(text);
			else
				EDN_Hud.ShowMessage(text, 6);
		}

		foreach (int fxId : trigger.m_aFx)
		{
			EDN_Effects.Launch(EDN_Scenario.Find(fxId));
		}

		foreach (int hideId : trigger.m_aHide)
		{
			EDN_Scenario.RevealItem(EDN_Scenario.Find(hideId));
		}

		foreach (int dropId : trigger.m_aDrop)
		{
			EDN_Crew.DropTroops(EDN_Scenario.Find(dropId), trigger.m_bDropAll);
		}

		EDN_Boarding.Order(trigger);
		EDN_State.Apply(trigger);
		EDN_Sky.FromTrigger(trigger.m_iHour, trigger.m_iMinutes, trigger.m_iClock);

		if (trigger.m_iEffect == EFFECT_RELEASE)
		{
			EDN_Scenario.ReleaseWaypoint(trigger.m_iLink);
		}
		else if (trigger.m_iEffect == EFFECT_END)
		{
			if (mode)
				mode.EndScenario();
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Update(float timeSlice)
	{
		if (!EDN_Scenario.IsPlaying())
			return;

		s_fAccum += timeSlice;
		s_fSincePlay += timeSlice;
		if (s_fAccum < INTERVAL)
			return;

		s_fAccum = 0;
		EDN_Scenario.HideLate();
		EDN_Crew.Update(INTERVAL);
		EDN_Skill.Update(INTERVAL);
		EDN_Boarding.Update(INTERVAL);
		EDN_Orders.Update(INTERVAL);
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item trigger = EDN_Scenario.Get(i);
			if (trigger.m_iCat != EDN_ECat.TRIGGER)
				continue;
			if (trigger.m_bFired && trigger.m_bOnce)
				continue;
			if (!EDN_State.IsOn(trigger))
				continue;

			if (IsTriggered(trigger))
			{
				if (!trigger.m_bFired)
				{
					Fire(trigger);
					if (!EDN_Scenario.IsPlaying())
						return;
				}
			}
			else if (!trigger.m_bOnce)
			{
				// A repeating trigger fires again after everybody left the area.
				trigger.m_bFired = false;
			}
		}
	}
}
