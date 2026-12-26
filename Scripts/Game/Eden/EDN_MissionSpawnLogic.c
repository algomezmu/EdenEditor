// Deploy logic of the exported mission: every player is put on one of the scenario's spawn points,
// with the faction and character that spawn point was configured for in the editor.
// Dying respawns the player on a spawn point again (inherited from SCR_AutoSpawnLogic).

[BaseContainerProps(category: "Respawn")]
class EDN_MissionSpawnLogic : SCR_AutoSpawnLogic
{
	//------------------------------------------------------------------------------------------------
	override protected void DoSpawn_S(int playerId)
	{
		array<SCR_SpawnPoint> points = {};
		foreach (SCR_SpawnPoint candidate : SCR_SpawnPoint.GetSpawnPoints())
		{
			if (!candidate || !candidate.IsSpawnPointEnabled())
				continue;

			// Spawn points of old runs are parked at (5, 5).
			vector at = candidate.GetOrigin();
			if (Math.AbsFloat(at[0] - 5) < 30 && Math.AbsFloat(at[2] - 5) < 30)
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
		return true;
	}
}
