// Deploy logic of the "Eden Editor" session: players wait until the host starts the mission (and the host
// until he asks to join), then they are put on the scenario's spawn points like in the exported mission.

[BaseContainerProps(category: "Respawn")]
class EDN_SessionSpawnLogic : EDN_MissionSpawnLogic
{
	protected ref array<int> m_aWaiting = {};

	//------------------------------------------------------------------------------------------------
	override protected void DoSpawn_S(int playerId)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode || !mode.CanDeploy(playerId))
		{
			if (m_aWaiting.Find(playerId) < 0)
				m_aWaiting.Insert(playerId);
			EndChoice_S(playerId);
			return;
		}

		m_aWaiting.RemoveItem(playerId);
		super.DoSpawn_S(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// The mission just started: everybody who was waiting (except an admin who stays in the editor).
	void DeployWaiting_S()
	{
		array<int> ids = {};
		ids.Copy(m_aWaiting);
		foreach (int id : ids)
		{
			if (GetGame().GetPlayerManager().IsPlayerConnected(id))
				DoSpawn_S(id);
			else
				m_aWaiting.RemoveItem(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The mission stopped: every connected player deploys again when it starts the next time.
	void WaitAll_S()
	{
		EndChoices_S();
		array<int> ids = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		foreach (int id : ids)
		{
			if (m_aWaiting.Find(id) < 0)
				m_aWaiting.Insert(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Deploy_S(int playerId)
	{
		DoSpawn_S(playerId);
	}
}
