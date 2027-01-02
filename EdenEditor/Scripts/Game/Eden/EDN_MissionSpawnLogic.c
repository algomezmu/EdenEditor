// Deploy logic of the exported mission: every player is put on one of the scenario's spawn points,
// with the faction and character that spawn point was configured for in the editor. Only the spawn points that are
// switched on count (see EDN_State). When there are several the player chooses. Spawn points with the same name and
// faction are one place: any of them is used.
// A spawn point can offer configured soldiers: the player appears with the equipment of one of them, and chooses it
// when there are several. Who took equipment from a box keeps that one instead (see EDN_Rules).
// Dying respawns the player on a spawn point again (inherited from SCR_AutoSpawnLogic).

[BaseContainerProps(category: "Respawn")]
class EDN_MissionSpawnLogic : SCR_AutoSpawnLogic
{
	protected static const int CHOICE_MS = 90000;

	protected ref array<int> m_aChoosing = {};						// players with the list on screen
	protected ref array<int> m_aChoiceTick = {};
	protected ref map<int, int> m_mChosen = new map<int, int>();	// player -> item id of the spawn point, -1 any
	protected ref map<int, int> m_mKitWanted = new map<int, int>();	// player -> configured soldier he chose, -1 any
	protected ref map<int, int> m_mKit = new map<int, int>();		// player -> configured soldier he appears as

	//------------------------------------------------------------------------------------------------
	override protected void DoSpawn_S(int playerId)
	{
		array<SCR_SpawnPoint> points = {};
		foreach (SCR_SpawnPoint candidate : SCR_SpawnPoint.GetSpawnPoints())
		{
			if (!candidate || !candidate.IsSpawnPointEnabled())
				continue;

			// Spawn points of old runs are parked in the corner of the map.
			if (EDN_Scenario.IsParked(candidate.GetOrigin()))
				continue;

			EDN_Item item = EDN_Scenario.FindByEntity(candidate);
			if (item && !EDN_State.IsOn(item))
				continue;

			points.Insert(candidate);
		}

		if (points.IsEmpty())
		{
			Print("[EDEN] Mission: no spawn point yet, retrying", LogLevel.WARNING);
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		SCR_SpawnPoint point = points.GetRandomElement();
		if (CountNames(points) > 1)
		{
			point = ChosenPoint(playerId, points);
			if (!point)
			{
				AskWhere_S(playerId, points);
				return;
			}
		}

		int soldierId;
		array<int> kits = {};
		if (!EDN_Boxes.KeepsKit(playerId))
			KitsOf(point, points, kits);
		if (kits.Count() == 1)
		{
			soldierId = kits[0];
		}
		else if (kits.Count() > 1)
		{
			int wanted;
			bool answered = m_mKitWanted.Find(playerId, wanted);
			if (answered && wanted < 0)
			{
				soldierId = kits.GetRandomElement();
			}
			else if (answered && kits.Contains(wanted))
			{
				soldierId = wanted;
			}
			else
			{
				AskKit_S(playerId, kits);
				return;
			}
		}
		m_mKit.Set(playerId, soldierId);
		EndChoice_S(playerId);

		string factionKey;
		ResourceName character = EDN_Scenario.PlanSpawn(point, factionKey);
		if (character.IsEmpty())
		{
			Print("[EDEN] Mission: no character for the spawn point", LogLevel.ERROR);
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		auto factionComponent = GetPlayerFactionComponent_S(playerId);
		Faction faction = GetGame().GetFactionManager().GetFactionByKey(factionKey);
		if (factionComponent && faction)
			factionComponent.RequestFaction(faction);

		SCR_SpawnPointSpawnData data = new SCR_SpawnPointSpawnData(character, point.GetRplId());
		auto respawn = GetPlayerRespawnComponent_S(playerId);
		bool handlerMissing = true;
		PlayerController owner = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (owner)
		{
			SCR_SpawnPointRespawnRequestComponent request = SCR_SpawnPointRespawnRequestComponent.Cast(owner.FindComponent(SCR_SpawnPointRespawnRequestComponent));
			handlerMissing = !request || !request.GetHandlerComponent();
		}

		if (handlerMissing || !respawn.CanSpawn(data))
		{
			// The player controller was created before the game mode and never found the respawn handlers.
			if (DeployManual_S(playerId, character, point))
				Print(string.Format("[EDEN] Mission: deployed player %1 as %2 (%3) without the respawn handlers", playerId, character, factionKey), LogLevel.NORMAL);
			else
				OnPlayerSpawnFailed_S(playerId);
			return;
		}

		Print(string.Format("[EDEN] Mission: spawning player %1 as %2 (%3)", playerId, character, factionKey), LogLevel.NORMAL);
		respawn.RequestSpawn(data);
	}

	//------------------------------------------------------------------------------------------------
	// Spawns the character on the spawn point and hands it to the player's controller.
	protected bool DeployManual_S(int playerId, ResourceName character, SCR_SpawnPoint point)
	{
		PlayerController controller = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!controller)
			return false;

		Resource resource = Resource.Load(character);
		if (!resource || !resource.IsValid())
			return false;

		vector position = point.GetOrigin();
		vector angles = point.GetAngles();

		// Somebody stands there already, for example when everybody appears at the same time.
		array<int> others = {};
		GetGame().GetPlayerManager().GetPlayers(others);
		foreach (int other : others)
		{
			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(other);
			vector free;
			if (body && vector.Distance(body.GetOrigin(), point.GetOrigin()) < 1 && SCR_WorldTools.FindEmptyTerrainPosition(free, position, 6, 0.5, 2))
				position = free;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = position;
		IEntity entity = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
		if (!entity)
			return false;

		entity.SetYawPitchRoll(angles);
		if (controller != GetGame().GetPlayerController())
		{
			RplComponent rpl = RplComponent.Cast(entity.FindComponent(RplComponent));
			if (rpl)
				rpl.GiveExt(controller.GetRplIdentity(), false);
		}

		controller.SetControlledEntity(entity);
		GiveKit_S(playerId, entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Points that were given no name are all different places.
	protected static string PlaceOf(SCR_SpawnPoint point)
	{
		EDN_Item item = EDN_Scenario.FindByEntity(point);
		if (!item)
			return "?";
		if (!EDN_Scenario.HasName(item))
			return item.m_iId.ToString();
		return item.m_iSide.ToString() + ";" + EDN_Scenario.TitleOf(item);
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountNames(notnull array<SCR_SpawnPoint> points)
	{
		array<string> names = {};
		foreach (SCR_SpawnPoint point : points)
		{
			string name = PlaceOf(point);
			if (!names.Contains(name))
				names.Insert(name);
		}
		return names.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_SpawnPoint ChosenPoint(int playerId, notnull array<SCR_SpawnPoint> points)
	{
		int wanted;
		if (!m_mChosen.Find(playerId, wanted))
			return null;

		string place;
		foreach (SCR_SpawnPoint point : points)
		{
			EDN_Item item = EDN_Scenario.FindByEntity(point);
			if (item && item.m_iId == wanted)
				place = PlaceOf(point);
		}
		array<SCR_SpawnPoint> same = {};
		foreach (SCR_SpawnPoint candidate : points)
		{
			if (!place.IsEmpty() && PlaceOf(candidate) == place)
				same.Insert(candidate);
		}
		if (!same.IsEmpty())
			return same.GetRandomElement();

		// Nobody answered: any of them.
		if (wanted < 0)
			return points.GetRandomElement();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// The configured soldiers a place offers: those of all its spawn points.
	protected static void KitsOf(SCR_SpawnPoint point, notnull array<SCR_SpawnPoint> points, notnull array<int> kits)
	{
		string place = PlaceOf(point);
		foreach (SCR_SpawnPoint candidate : points)
		{
			EDN_Item item = EDN_Scenario.FindByEntity(candidate);
			if (!item || PlaceOf(candidate) != place)
				continue;

			foreach (int id : item.m_aOffer)
			{
				if (!kits.Contains(id) && EDN_Soldiers.Find(id))
					kits.Insert(id);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GiveKit_S(int playerId, IEntity entity)
	{
		int soldierId;
		m_mKit.Find(playerId, soldierId);
		EDN_Boxes.Reequip(playerId, entity, soldierId);
	}

	//------------------------------------------------------------------------------------------------
	protected void AskKit_S(int playerId, notnull array<int> kits)
	{
		string text = EDN_SpawnUI.KITS + "\n";
		foreach (int id : kits)
		{
			string name = EDN_Soldiers.Find(id).m_sName;
			name.Replace(";", ",");
			text += string.Format("%1;%2\n", id, name);
		}
		Waits(playerId);
		Print(string.Format("[EDEN] Mission: player %1 chooses between %2 soldiers", playerId, kits.Count()), LogLevel.NORMAL);
		EDN_SpawnUI.Send(playerId, text);
	}

	//------------------------------------------------------------------------------------------------
	protected void Waits(int playerId)
	{
		if (m_aChoosing.Contains(playerId))
			return;

		int now = System.GetTickCount();
		m_aChoosing.Insert(playerId);
		m_aChoiceTick.Insert(now);
		GetGame().GetCallqueue().CallLater(ChooseForHim_S, CHOICE_MS, false, playerId, now);
	}

	//------------------------------------------------------------------------------------------------
	protected void AskWhere_S(int playerId, notnull array<SCR_SpawnPoint> points)
	{
		string text;
		array<string> places = {};
		foreach (SCR_SpawnPoint point : points)
		{
			EDN_Item item = EDN_Scenario.FindByEntity(point);
			if (!item || places.Contains(PlaceOf(point)))
				continue;

			places.Insert(PlaceOf(point));
			string name;
			if (EDN_Scenario.HasName(item))
				name = EDN_Scenario.TitleOf(item);
			name.Replace(";", ",");
			vector at = point.GetOrigin();
			text += string.Format("%1;%2;%3;%4;%5\n", item.m_iId, item.m_iSide, Math.Round(at[0]), Math.Round(at[2]), name);
		}

		Waits(playerId);
		Print(string.Format("[EDEN] Mission: player %1 chooses between %2 places", playerId, places.Count()), LogLevel.NORMAL);
		EDN_SpawnUI.Send(playerId, text);
	}

	//------------------------------------------------------------------------------------------------
	protected void EndChoice_S(int playerId)
	{
		// The choice counts once: the next time he may want another one.
		m_mChosen.Remove(playerId);
		m_mKitWanted.Remove(playerId);
		int at = m_aChoosing.Find(playerId);
		if (at < 0)
			return;

		m_aChoosing.RemoveOrdered(at);
		m_aChoiceTick.RemoveOrdered(at);
		EDN_SpawnUI.Send(playerId, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Nobody stays out of the mission because he does not answer.
	protected void ChooseForHim_S(int playerId, int tick)
	{
		int at = m_aChoosing.Find(playerId);
		if (at < 0 || m_aChoiceTick[at] != tick)
			return;

		if (!m_mChosen.Contains(playerId))
			m_mChosen.Set(playerId, -1);
		m_mKitWanted.Set(playerId, -1);
		Choose_S(playerId, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	// The player answered (item id of a spawn point, or a configured soldier; 0 nothing). If it was switched off in the
	// meantime he is asked again.
	void Choose_S(int playerId, int id, bool kit)
	{
		if (!m_aChoosing.Contains(playerId))
			return;

		if (!GetGame().GetPlayerManager().IsPlayerConnected(playerId))
		{
			EndChoice_S(playerId);
			return;
		}

		if (id > 0 && kit)
			m_mKitWanted.Set(playerId, id);
		else if (id > 0)
			m_mChosen.Set(playerId, id);
		DoSpawn_S(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// A trigger switched spawn points on or off: who is choosing gets the new list, or appears if only one is left.
	void Refresh_S()
	{
		array<int> ids = {};
		ids.Copy(m_aChoosing);
		foreach (int id : ids)
		{
			if (GetGame().GetPlayerManager().IsPlayerConnected(id))
				DoSpawn_S(id);
			else
				EndChoice_S(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	void EndChoices_S()
	{
		array<int> ids = {};
		ids.Copy(m_aChoosing);
		foreach (int id : ids)
		{
			EndChoice_S(id);
		}
		m_mChosen.Clear();
		m_mKitWanted.Clear();
		m_mKit.Clear();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerSpawned_S(int playerId, IEntity entity)
	{
		super.OnPlayerSpawned_S(playerId, entity);
		GiveKit_S(playerId, entity);
	}
}
