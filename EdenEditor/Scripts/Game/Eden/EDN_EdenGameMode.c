// Standalone Eden game mode (no Game Master / editor dependency).
// Derives from SCR_BaseGameMode (spawn system) but none of the Conflict / Game Master logic.
// Place an "EDN_EdenGameMode" entity (with an RplComponent) in the mission world.
//
// Slice 4a: on start, every client gets its own free camera and the Eden overlay.
// Fly controls, picking and placement come next (see MODLOG.md).

[EntityEditorProps(category: "Eden", description: "Eden scenario editor game mode")]
class EDN_EdenGameModeClass : SCR_BaseGameModeClass
{
}

class EDN_EdenGameMode : SCR_BaseGameMode
{
	[Attribute("0")]
	protected bool m_bMissionMode;

	// Session mode (the "Eden Editor" scenario): the host is the admin and edits the mission in the game;
	// every other player waits until the admin starts it and then deploys on the spawn points.
	[Attribute("0")]
	protected bool m_bSession;

	// Worlds other than Arland: where the camera starts, and the name added to the folder of the missions. The
	// places of a mission only make sense on its own map.
	[Attribute("2000 0 2000", UIWidgets.Coords)]
	protected vector m_vCameraStart;

	[Attribute("")]
	protected string m_sMapName;

	protected CameraBase m_Camera;
	protected ref EDN_FreeCam m_FreeCam;

	//------------------------------------------------------------------------------------------------
	void FocusCamera(vector point, float distance)
	{
		if (m_FreeCam)
			m_FreeCam.Focus(point, distance);
	}

	//------------------------------------------------------------------------------------------------
	protected int m_iObserverTick;
	protected IEntity m_Possessed;
	protected float m_fDeadTime;

	protected bool m_bAdminPlays;	// server: the admin asked to play as a normal character
	protected bool m_bAdminChar;	// admin: currently controlling that character (editor hidden)
	protected IEntity m_Soldier;	// server: the admin's soldier while the admin looks around with the editor camera
	protected bool m_bSoldierWaits;	// editor client: the server keeps such a soldier
	protected vector m_vLeft;		// where the admin left him
	protected int m_iStartTick;
	protected int m_iAlone;
	protected bool m_bStopping;		// server: the mission is being stopped, nobody deploys
	protected bool m_bTestRun;		// PLAY AS started the mission just for a test: other players keep waiting
	protected bool m_bWaitHint;
	protected bool m_bExitDown;
	protected float m_fHintTimer;
	protected int m_iExitTick;

	// Dedicated server: the admin edits on his client, the server runs the mission.
	[RplProp()]
	protected bool m_bDedicated;	// set by the server for the clients
	protected bool m_bAllowed;		// client of a hosted game: the host lets this player edit
	protected int m_iStarter = -1;	// server: player who started the mission
	protected int m_iPlayAs;		// server: number of the unit that the editor takes over once the mission runs
	protected bool m_bStarting;		// server: the scenario is being built
	protected bool m_bEditorStarted;	// client: the editor is shown here
	protected vector m_vStartPos;
	protected int m_iRemote;		// editor client: 0 idle, 1 mission running, 2 joined as a player, 3 playing as a unit
	protected bool m_bRemotePlayAs;
	protected float m_fServerTime;	// server: seconds since the game started
	protected float m_fMaintain;
	protected bool m_bAutoCleaned;

	//------------------------------------------------------------------------------------------------
	bool IsMission()
	{
		return m_bMissionMode || m_bSession;
	}

	//------------------------------------------------------------------------------------------------
	bool IsSession()
	{
		return m_bSession;
	}

	//------------------------------------------------------------------------------------------------
	// Empty on Arland, the first map of the editor.
	string GetMapName()
	{
		return m_sMapName;
	}

	//------------------------------------------------------------------------------------------------
	// The admin is the host of the session (or the only player of a single player game).
	bool IsAdminLocal()
	{
		return Replication.IsServer() && !System.IsConsoleApp();
	}

	//------------------------------------------------------------------------------------------------
	// This client edits the mission of another machine: as an admin of a dedicated server, or because the host allows it.
	bool IsRemoteEditor()
	{
		if (System.IsConsoleApp() || Replication.IsServer())
			return false;

		return m_bAllowed || (m_bDedicated && SCR_Global.IsAdmin());
	}

	//------------------------------------------------------------------------------------------------
	bool IsDedicated()
	{
		return m_bDedicated;
	}

	//------------------------------------------------------------------------------------------------
	// A dedicated server: nobody edits on this machine, the mission is only here as text until it starts.
	bool IsHeadless()
	{
		return System.IsConsoleApp();
	}

	//------------------------------------------------------------------------------------------------
	bool IsStarting()
	{
		return m_bStarting;
	}

	//------------------------------------------------------------------------------------------------
	// Server: may this player, on another machine, edit the mission?
	bool MayEdit(int playerId)
	{
		if (!GetGame().GetPlayerManager().IsPlayerConnected(playerId))
			return false;
		if (IsHeadless())
			return SCR_Global.IsAdmin(playerId);
		return EDN_Team.IsAllowed(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// The editor is on the screen of this machine.
	bool IsEditing()
	{
		return m_bEditorStarted && !m_bAdminChar && !m_Possessed && !m_bRemotePlayAs;
	}

	//------------------------------------------------------------------------------------------------
	vector CameraPos()
	{
		if (!m_FreeCam)
			return vector.Zero;
		return m_FreeCam.GetPosition();
	}

	//------------------------------------------------------------------------------------------------
	// The host himself.
	bool IsAdminPlayer(int playerId)
	{
		if (!IsAdminLocal())
			return false;

		PlayerController pc = GetGame().GetPlayerController();
		return pc && pc.GetPlayerId() == playerId;
	}

	//------------------------------------------------------------------------------------------------
	// Server: may this player be put on a spawn point now?
	bool CanDeploy(int playerId)
	{
		if (m_bStopping || m_bTestRun || !EDN_Scenario.IsPlaying())
			return false;

		if (IsAdminPlayer(playerId))
			return m_bAdminPlays;

		EDN_Editor editor = EDN_Team.FindEditor(playerId);
		if (editor)
			return editor.m_bPlays;

		// An editor who has only just connected starts in the editor.
		return !MayEdit(playerId);
	}

	//------------------------------------------------------------------------------------------------
	protected EDN_MissionSpawnLogic GetMissionLogic()
	{
		SCR_RespawnSystemComponent respawn = SCR_RespawnSystemComponent.GetInstance();
		if (!respawn)
			return null;

		return EDN_MissionSpawnLogic.Cast(respawn.GetSpawnLogic());
	}

	//------------------------------------------------------------------------------------------------
	void SpawnPointsChanged()
	{
		EDN_MissionSpawnLogic logic = GetMissionLogic();
		if (logic && Replication.IsServer())
			logic.Refresh_S();
	}

	//------------------------------------------------------------------------------------------------
	void SpawnPointChosen(int playerId, int id, bool kit)
	{
		EDN_MissionSpawnLogic logic = GetMissionLogic();
		if (logic && Replication.IsServer())
			logic.Choose_S(playerId, id, kit);
	}

	//------------------------------------------------------------------------------------------------
	protected EDN_SessionSpawnLogic GetSessionLogic()
	{
		SCR_RespawnSystemComponent respawn = SCR_RespawnSystemComponent.GetInstance();
		if (!respawn)
			return null;

		return EDN_SessionSpawnLogic.Cast(respawn.GetSpawnLogic());
	}

	//------------------------------------------------------------------------------------------------
	// Admin: starts the mission for everybody. The admin stays in the editor camera (JOIN to play).
	string StartSession()
	{
		// Pressed again while the mission runs: back into the game. A double click does not count.
		if (m_bSession && EDN_Scenario.IsPlaying())
		{
			if (System.GetTickCount() - m_iStartTick < 1500)
				return string.Empty;
			return JoinAsPlayer();
		}
		m_iStartTick = System.GetTickCount();

		if (m_bSession && IsRemoteEditor())
			return RemoteRequest(EDN_ECmd.START, 0);

		if (!m_bSession || !IsAdminLocal())
			return "Only the host can start the mission.";

		int spawns = 0;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			if (EDN_Scenario.Get(i).m_iCat == EDN_ECat.SYSTEM)
				spawns++;
		}
		if (spawns == 0)
			return "START: place a spawn point first (SYSTEMS tab), players need one to join.";

		m_bStopping = false;
		m_bTestRun = false;
		EDN_Scenario.Play();
		BroadcastMessage("Mission started");

		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (logic)
			logic.DeployWaiting_S();

		Print("[EDEN] Session: mission started", LogLevel.NORMAL);
		return "Mission started: players are deploying.";
	}

	//------------------------------------------------------------------------------------------------
	protected void DoStopSession()
	{
		if (System.IsConsoleApp())
		{
			EDN_Editor tester = Tester();
			if (m_bTestRun && tester)
				Srv_ExitPlayAs(tester, "Mission ended.");
			else
				Srv_Stop(null);
			return;
		}

		if (m_Possessed)
		{
			ExitCharacter();
			if (!EDN_Scenario.IsPlaying())
				return;
		}

		StopSession();
	}

	//------------------------------------------------------------------------------------------------
	// Admin: back to editing for everybody. Player characters are removed; they wait for the next start.
	string StopSession()
	{
		if (m_bSession && IsRemoteEditor())
			return RemoteRequest(EDN_ECmd.STOP, 0);

		if (!m_bSession || !IsAdminLocal())
			return "Only the host can stop the mission.";

		if (!EDN_Scenario.IsPlaying())
			return "Already editing.";

		EDN_Editor tester = Tester();
		if (tester)
		{
			Srv_ExitPlayAs(tester, "Mission stopped.");
			if (!EDN_Scenario.IsPlaying())
				return "Mission stopped.";
		}

		m_bStopping = true;
		m_bAdminPlays = false;
		if (m_bAdminChar)
			ReturnAdminToEditor();
		RemoveSoldier();
		ResetEditors();
		m_bTestRun = false;

		PlayerManager manager = GetGame().GetPlayerManager();
		array<int> ids = {};
		manager.GetPlayers(ids);
		foreach (int id : ids)
		{
			IEntity entity = manager.GetPlayerControlledEntity(id);
			if (!entity)
				continue;

			PlayerController other = manager.GetPlayerController(id);
			if (other)
				other.SetControlledEntity(null);

			EDN_Scenario.DeleteEntity(entity);
		}

		EveryoneWaits();
		string result = EDN_Scenario.Stop();
		BroadcastMessage("Mission stopped: the host is editing");
		m_bStopping = false;
		Print("[EDEN] Session: mission stopped", LogLevel.NORMAL);
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// Admin: plays as a normal character on one of the spawn points, like every other player.
	// Starts the mission first when it is not running.
	string JoinAsPlayer()
	{
		if (m_bSession && IsRemoteEditor())
			return RemoteRequest(EDN_ECmd.JOIN, 0);

		if (!m_bSession || !IsAdminLocal())
			return "Only the host can join from the editor.";
		if (m_bTestRun)
			return "Another editor is trying a unit: wait, or press STOP.";

		if (!EDN_Scenario.IsPlaying())
		{
			string started = StartSession();
			if (!EDN_Scenario.IsPlaying())
				return started;
		}

		PlayerController pc = GetGame().GetPlayerController();
		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (!pc || !logic)
			return "JOIN: no player controller or spawn logic.";

		m_bAdminPlays = true;
		m_bAdminChar = true;
		m_bExitDown = false;
		m_iExitTick = 0;
		EDN_EdenMenu.Hide();
		if (IsAlive(m_Soldier))
		{
			TakeSoldier(pc, m_Soldier);
			m_Soldier = null;
			m_fHintTimer = 0.7;
			return string.Empty;
		}
		logic.Deploy_S(pc.GetPlayerId());
		Print("[EDEN] Session: the admin joins as a player", LogLevel.NORMAL);
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsAlive(IEntity unit)
	{
		if (!unit)
			return false;

		DamageManagerComponent damage = DamageManagerComponent.Cast(unit.FindComponent(DamageManagerComponent));
		return !damage || damage.GetState() != EDamageState.DESTROYED;
	}

	//------------------------------------------------------------------------------------------------
	// The admin has a soldier in the running mission and can go back to him.
	bool HasSoldierWaiting()
	{
		return m_bSoldierWaits || IsAlive(m_Soldier);
	}

	//------------------------------------------------------------------------------------------------
	// Server: the admin looks around with the editor camera. His soldier stays in the mission, standing still.
	// Returns the soldier, or null when there is nobody to go back to.
	protected IEntity LeaveSoldier(PlayerController pc)
	{
		IEntity entity = pc.GetControlledEntity();
		pc.SetControlledEntity(null);
		if (!entity)
			return null;

		if (!EDN_Scenario.IsPlaying() || m_bStopping || !IsAlive(entity))
		{
			GetGame().GetCallqueue().CallLater(EDN_Scenario.DeleteEntity, 200, false, entity);
			return null;
		}

		EDN_Scenario.TakeOwnership(entity);
		EDN_Scenario.SetAI(entity, false);
		Print("[EDEN] Session: the soldier of the admin stays in the mission", LogLevel.NORMAL);
		return entity;
	}

	//------------------------------------------------------------------------------------------------
	// Server: the admin goes back to the soldier he left.
	protected void TakeSoldier(PlayerController pc, IEntity soldier)
	{
		if (pc != GetGame().GetPlayerController())
		{
			RplComponent rpl = RplComponent.Cast(soldier.FindComponent(RplComponent));
			if (rpl)
				rpl.GiveExt(pc.GetRplIdentity(), false);
		}
		pc.SetControlledEntity(soldier);
		Print("[EDEN] Session: the admin is back in his soldier", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveSoldier()
	{
		if (m_Soldier)
			EDN_Scenario.DeleteEntity(m_Soldier);
		m_Soldier = null;
	}

	//------------------------------------------------------------------------------------------------
	// The mission stopped: everybody is in the list of the next start.
	protected void EveryoneWaits()
	{
		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (logic)
			logic.WaitAll_S();
	}

	//------------------------------------------------------------------------------------------------
	// Admin: shows the editor again. The mission goes on and the admin's soldier waits in it.
	void ReturnAdminToEditor()
	{
		if (!Replication.IsServer())
		{
			SCR_PlayerController remotePc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (remotePc)
			{
				if (remotePc.GetControlledEntity())
					m_vLeft = remotePc.GetControlledEntity().GetOrigin();
				remotePc.EDN_Send(EDN_ECmd.LEAVE, 0, string.Empty);
			}
			return;
		}

		m_bAdminPlays = false;
		m_bAdminChar = false;
		EDN_Hud.SetHint(string.Empty);

		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
		{
			m_Soldier = LeaveSoldier(pc);
			if (m_Soldier)
				FocusCamera(m_Soldier.GetOrigin(), 14);
		}

		CameraManager cm = GetGame().GetCameraManager();
		if (cm && m_Camera)
			cm.SetCamera(m_Camera);

		EDN_EdenMenu.Show();
		Print("[EDEN] Session: the admin is back in the editor", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Leaves the editor camera once the player has a character (stock camera takes over).
	protected void ReleaseCamera()
	{
		CameraManager cm = GetGame().GetCameraManager();
		if (!cm || !m_Camera || cm.CurrentCamera() != m_Camera)
			return;

		array<CameraBase> cams = {};
		cm.GetCamerasList(cams);
		foreach (CameraBase cam : cams)
		{
			if (cam != m_Camera)
			{
				cm.SetCamera(cam);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Other players: a fixed camera and a waiting message until they get a character.
	protected void ClientFrame(float timeSlice)
	{
		m_fHintTimer += timeSlice;
		if (m_fHintTimer < 1)
			return;

		m_fHintTimer = 0;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;

		// Dedicated server: an admin who logs in becomes an editor. Hosted game: the host allowed it.
		if (!m_bEditorStarted && m_Camera && IsRemoteEditor())
		{
			BeginEditor();
			return;
		}

		// The mission was stopped: back to the waiting camera.
		if (pc.GetControlledEntity())
			m_iAlone = 0;
		else
			m_iAlone++;
		CameraManager cameras = GetGame().GetCameraManager();
		if (m_iAlone >= 2 && cameras && m_Camera && cameras.CurrentCamera() != m_Camera)
			cameras.SetCamera(m_Camera);

		if (pc.GetControlledEntity())
		{
			if (m_bWaitHint)
			{
				EDN_Hud.SetHint(string.Empty);
				m_bWaitHint = false;
			}
			ReleaseCamera();
		}
		else if (!m_bWaitHint)
		{
			EDN_Hud.SetHint("Waiting for the host to start the mission...");
			m_bWaitHint = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Admin controlling a character: double-press of the camera key returns to the editor.
	protected void AdminCharacterFrame(float timeSlice)
	{
		m_fHintTimer += timeSlice;
		if (m_fHintTimer >= 1)
		{
			m_fHintTimer = 0;
			PlayerController pc = GetGame().GetPlayerController();
			if (pc && pc.GetControlledEntity())
				ReleaseCamera();
		}

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		if (EDN_BoxUI.TakesKeys())
			return;

		bool down = input.GetActionTriggered("SwitchCameraType");
		if (down && !m_bExitDown)
		{
			int now = System.GetTickCount();
			if (m_iExitTick > 0 && now - m_iExitTick < 1200)
			{
				m_bExitDown = true;
				ReturnAdminToEditor();
				return;
			}
			m_iExitTick = now;
		}
		m_bExitDown = down;
	}

	//------------------------------------------------------------------------------------------------
	protected void SessionFrame(float timeSlice)
	{
		if (System.IsConsoleApp())
		{
			ServerFrame(timeSlice);
			return;
		}

		EDN_Hud.Update(timeSlice);
		if (Replication.IsServer())
		{
			EDN_Triggers.Update(timeSlice);
			EDN_Team.ServerFrame(this, timeSlice);
			WatchPossessed(timeSlice);
		}

		if (!m_bEditorStarted)
		{
			ClientFrame(timeSlice);
			return;
		}

		if (m_Possessed)
		{
			PossessedFrame(timeSlice);
			return;
		}

		if (m_bRemotePlayAs)
		{
			RemotePlayAsFrame(timeSlice);
			return;
		}

		if (m_bAdminChar)
		{
			AdminCharacterFrame(timeSlice);
			return;
		}

		UpdateObserver();
		EDN_Team.EditorFrame(this, timeSlice);
		if (m_FreeCam && !EDN_EdenUI.IsDialogOpen())
		{
			m_FreeCam.Update(timeSlice);
			EDN_Interact.Update(m_FreeCam.GetPosition());
		}

		EDN_Scenario.HoldUnits();
		EDN_Interact.PollKeys();
		EDN_Interact.DrawEditor();
		EDN_EdenUI.Tick();
	}

	//------------------------------------------------------------------------------------------------
	// The editor camera is no entity: without an observer nothing is streamed around the local player.
	protected void UpdateObserver()
	{
		if (!m_FreeCam || !Replication.IsServer())
			return;

		m_iObserverTick++;
		if (m_iObserverTick < 30)
			return;

		m_iObserverTick = 0;
		vector pos = m_FreeCam.GetPosition();
		RplComponent.InsertMPObserver(RplIdentity.Local(), pos[0], pos[2]);
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetPossessed()
	{
		return m_Possessed;
	}

	//------------------------------------------------------------------------------------------------
	// Message on the screen of every player (in the editor: only the local one).
	void BroadcastMessage(string text)
	{
		if (IsMission() && Replication.IsServer())
			Rpc(RpcDo_Message, text);

		if (!System.IsConsoleApp())
			EDN_Hud.ShowMessage(text, 6);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Message(string text)
	{
		EDN_Hud.ShowMessage(text, 6);
	}

	//------------------------------------------------------------------------------------------------
	// Smoke is spawned by every client itself (the server tells them), never by a dedicated server.
	void PlaySmoke(int id, int kind, vector pos, bool lasts)
	{
		if (Replication.IsServer() && Replication.IsRunning())
			Rpc(RpcDo_Smoke, id, kind, pos, lasts);

		if (!System.IsConsoleApp())
			EDN_Effects.StartSmoke(id, kind, pos, lasts);
	}

	//------------------------------------------------------------------------------------------------
	void EndSmoke(int id)
	{
		if (Replication.IsServer() && Replication.IsRunning())
			Rpc(RpcDo_SmokeEnd, id);

		if (!System.IsConsoleApp())
			EDN_Effects.EndSmoke(id);
	}

	//------------------------------------------------------------------------------------------------
	void ClearSmoke()
	{
		if (Replication.IsServer() && Replication.IsRunning())
			Rpc(RpcDo_SmokeClear);

		if (!System.IsConsoleApp())
			EDN_Effects.ClearSmokeLocal();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Smoke(int id, int kind, vector pos, bool lasts)
	{
		EDN_Effects.StartSmoke(id, kind, pos, lasts);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SmokeEnd(int id)
	{
		EDN_Effects.EndSmoke(id);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SmokeClear()
	{
		EDN_Effects.ClearSmokeLocal();
	}

	//------------------------------------------------------------------------------------------------
	// A trigger ended the scenario: back to the editor with everything restored.
	void EndScenario()
	{
		if (m_bSession)
		{
			GetGame().GetCallqueue().CallLater(BroadcastMessage, 3000, false, "Mission ended");
			GetGame().GetCallqueue().CallLater(DoStopSession, 7000, false);
			return;
		}

		if (m_bMissionMode)
		{
			GetGame().GetCallqueue().CallLater(BroadcastMessage, 3000, false, "Mission ended");
			return;
		}

		GetGame().GetCallqueue().CallLater(DoEndScenario, 2500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DoEndScenario()
	{
		if (m_Possessed)
			ExitCharacter();
		else
			EDN_Scenario.Stop();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_EdenGameMode GetEden()
	{
		return EDN_EdenGameMode.Cast(GetGame().GetGameMode());
	}

	//------------------------------------------------------------------------------------------------
	// The stock handlers build kill-feed / score data (SCR_InstigatorContextData) that assumes
	// player-controlled characters and an editor manager, and throw a null-pointer VM exception
	// for AI scenario units. The editor has no scoring, so deaths are only logged.
	override void OnControllableDestroyed(IEntity entity, IEntity killerEntity, notnull Instigator instigator)
	{
		Print(string.Format("[EDEN] Unit killed: %1 by %2", entity, killerEntity), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	override void OnControllableDeleted(IEntity entity)
	{
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);
		if (!System.IsConsoleApp())
			EDN_Effects.Update(timeSlice);
		if (Replication.IsServer())
		{
			EDN_Sky.Update(timeSlice);
			EDN_Props.ServerFrame(timeSlice);
		}

		if (m_bSession)
		{
			SessionFrame(timeSlice);
			return;
		}

		if (m_bMissionMode)
		{
			if (!System.IsConsoleApp())
				EDN_Hud.Update(timeSlice);
			if (Replication.IsServer())
				EDN_Triggers.Update(timeSlice);
			return;
		}

		EDN_Hud.Update(timeSlice);
		EDN_Triggers.Update(timeSlice);

		if (m_Possessed)
		{
			PossessedFrame(timeSlice);
			return;
		}

		UpdateObserver();
		if (m_FreeCam && !EDN_EdenUI.IsDialogOpen())
		{
			m_FreeCam.Update(timeSlice);
			EDN_Interact.Update(m_FreeCam.GetPosition());
		}

		EDN_Scenario.HoldUnits();
		EDN_Interact.PollKeys();
		EDN_Interact.DrawEditor();
		EDN_EdenUI.Tick();
	}

	//------------------------------------------------------------------------------------------------
	// PLAY AS: death or Backspace / Esc returns to the editor.
	protected void PossessedFrame(float timeSlice)
	{
		DamageManagerComponent damage = DamageManagerComponent.Cast(m_Possessed.FindComponent(DamageManagerComponent));
		if (damage && damage.GetState() == EDamageState.DESTROYED)
		{
			if (m_fDeadTime == 0)
				EDN_Hud.SetHint("You died. Returning to the editor...");

			m_fDeadTime += timeSlice;
			if (m_fDeadTime > 4)
			{
				Print("[EDEN] possessed unit died, returning to the editor", LogLevel.NORMAL);
				ExitCharacter();
				return;
			}
		}

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		// The key that closes the window of a box must not leave the game as well.
		if (EDN_BoxUI.TakesKeys())
			return;

		array<string> exitActions = {"MenuBack", "HideUI", "MenuBackWB", "SwitchCameraType"};
		foreach (string exitAction : exitActions)
		{
			if (input.GetActionTriggered(exitAction))
			{
				Print(string.Format("[EDEN] possessed: action %1 fired, returning to the editor", exitAction), LogLevel.NORMAL);
				ExitCharacter();
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Eden "play as": starts the scenario and takes control of a placed character. For a group, the
	// first member is used. Backspace or Esc returns to the editor with everything restored.
	string EnterCharacter(EDN_Item item)
	{
		if (m_bSession && EDN_Scenario.IsPlaying())
			return "PLAY AS only works while editing: press STOP first, or play as your own soldier.";

		if (!item)
			return "PLAY AS: first select a character or group.";

		if (m_bSession && IsRemoteEditor())
		{
			if (item.m_iCat != EDN_ECat.UNIT && item.m_iCat != EDN_ECat.GROUP)
				return "PLAY AS: " + item.m_sLabel + " is not a character or group. Select a unit.";

			return RemoteRequest(EDN_ECmd.PLAYAS, item.m_iId);
		}

		if (!item.m_Entity)
			return "PLAY AS: the selected object has no entity (see log).";

		array<IEntity> units = {};
		EDN_Scenario.GetUnits(item.m_Entity, units);

		IEntity target;
		foreach (IEntity unit : units)
		{
			if (ChimeraCharacter.Cast(unit))
			{
				target = unit;
				break;
			}
		}

		if (!target)
			return "PLAY AS: " + item.m_sLabel + " is not a character or group. Select a unit.";

		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return "PLAY AS: no player controller.";

		if (m_bSession && !EDN_Scenario.IsPlaying())
			m_bTestRun = true;

		EDN_Scenario.Play();
		EDN_Scenario.SetAI(target, false);

		if (!pc.SetControlledEntity(target))
			Print("[EDEN] EnterCharacter: SetControlledEntity returned false", LogLevel.WARNING);

		m_Possessed = target;
		m_fDeadTime = 0;
		EDN_EdenMenu.Hide();
		EDN_Hud.SetHint("BACKSPACE: return to the editor. If you joined as a player (JOIN): double-press BACKSPACE.");
		GetGame().GetCallqueue().CallLater(FixCamera, 300, false);
		Print("[EDEN] EnterCharacter: controlling " + item.m_sLabel, LogLevel.NORMAL);
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void FixCamera()
	{
		CameraManager cm = GetGame().GetCameraManager();
		if (!cm || !m_Possessed)
			return;

		array<CameraBase> cams = {};
		cm.GetCamerasList(cams);
		Print(string.Format("[EDEN] FixCamera: current=%1 own=%2 cameras=%3", cm.CurrentCamera(), m_Camera, cams.Count()), LogLevel.NORMAL);

		if (cm.CurrentCamera() != m_Camera)
			return;

		foreach (CameraBase cam : cams)
		{
			if (cam == m_Camera)
				continue;

			cm.SetCamera(cam);
			Print("[EDEN] FixCamera: switched to " + cam, LogLevel.NORMAL);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ExitCharacter()
	{
		if (!m_Possessed)
			return;

		// A mission that was already running (START) keeps running: only the unit goes back to its AI.
		bool keepRunning = m_bSession && !m_bTestRun;
		if (keepRunning)
			EDN_Scenario.SetAI(m_Possessed, true);

		m_bTestRun = false;
		m_Possessed = null;
		m_fDeadTime = 0;
		EDN_Hud.SetHint(string.Empty);
		EDN_Hud.ClearMessage();
		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
			pc.SetControlledEntity(null);

		CameraManager cm = GetGame().GetCameraManager();
		if (cm && m_Camera)
			cm.SetCamera(m_Camera);

		if (!keepRunning)
			EDN_Scenario.Stop();
		EDN_EdenMenu.Show();
		Print("[EDEN] ExitCharacter: back in the editor", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// A player who connects while the mission runs needs the item lists of the arsenal boxes.
	override void OnPlayerRegistered(int playerId)
	{
		super.OnPlayerRegistered(playerId);

		if (m_bSession && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(EDN_ArsenalSync.SendAll, 3000, false, playerId);
		if (Replication.IsServer())
		{
			EDN_Props.Forget(playerId);
			GetGame().GetCallqueue().CallLater(EDN_Boxes.TellLate, 3000, false, playerId);
			GetGame().GetCallqueue().CallLater(EDN_Effects.TellLate, 3000, false, playerId);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameStart()
	{
		super.OnGameStart();
		Print("[EDEN] EDN_EdenGameMode: game started", LogLevel.NORMAL);
		EDN_Scenario.ResetSession();
		EDN_Hud.Reset();
		EDN_Interact.Reset();
		ProbeEnvironment();

		if (m_bSession)
		{
			if (System.IsConsoleApp())
			{
				// The admin edits on his own client; this server only runs the mission he sends.
				m_bDedicated = true;
				Replication.BumpMe();
				SetEventMask(EntityEvent.FRAME);
				Print("[EDEN] Session: dedicated server, waiting for an admin to send the mission.", LogLevel.NORMAL);
				return;
			}

			GetGame().GetCallqueue().CallLater(StartEditorView, 1000, false);
			return;
		}

		if (m_bMissionMode)
		{
			StartMission();
			return;
		}

		// A dedicated server has no screen, camera or UI.
		if (System.IsConsoleApp())
			return;

		GetGame().GetCallqueue().CallLater(StartEditorView, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	// Mission mode: the server rebuilds the exported scenario and starts it; players deploy at its spawn points.
	protected void StartMission()
	{
		SetEventMask(EntityEvent.FRAME);
		if (!Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(LoadMission, 2000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void LoadMission()
	{
		array<string> lines = {};
		EDN_MissionData.Fill(lines);
		string source = "the mission baked into the addon";
		if (lines.IsEmpty())
		{
			source = EDN_Scenario.SaveDir() + "/mission.edn";
			EDN_Scenario.ReadFileLines(source, lines);
		}

		if (lines.IsEmpty())
		{
			Print("[EDEN] Mission: no scenario found (EXPORT one from the editor first).", LogLevel.ERROR);
			return;
		}

		Print("[EDEN] Mission: " + EDN_Scenario.LoadLines(lines, source), LogLevel.NORMAL);
		GetGame().GetCallqueue().CallLater(PlayMission, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayMission()
	{
		Print("[EDEN] Mission: " + EDN_Scenario.Play(), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Logs which environment systems the loaded world provides (AI, weather, factions).
	protected void ProbeEnvironment()
	{
		ChimeraWorld chimeraWorld = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity weather;
		if (chimeraWorld)
			weather = chimeraWorld.GetTimeAndWeatherManager();

		Print(string.Format("[EDEN] ENV aiWorld=%1 weather=%2 factionMgr=%3 loadoutMgr=%4",
			GetGame().GetAIWorld(), weather, GetGame().GetFactionManager(), GetGame().GetLoadoutManager()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Editor on a client: he asks, the server runs the mission.
	protected string RemoteRequest(int cmd, int arg)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return "No player controller.";

		bool needsMission = cmd == EDN_ECmd.START || cmd == EDN_ECmd.JOIN || cmd == EDN_ECmd.PLAYAS;
		if (needsMission && !EDN_Scenario.IsPlaying())
		{
			array<string> lines = {};
			EDN_Scenario.GetLines(lines);
			if (lines.IsEmpty())
				return "Nothing to start: place something first.";

			int spawns = 0;
			for (int i = 0; i < EDN_Scenario.Count(); i++)
			{
				if (EDN_Scenario.Get(i).m_iCat == EDN_ECat.SYSTEM)
					spawns++;
			}
			if (spawns == 0 && cmd != EDN_ECmd.PLAYAS)
				return "START: place a spawn point first (SYSTEMS tab), players need one to join.";
		}

		// The server has everything but the change of a moment ago.
		EDN_Live.Flush();
		pc.EDN_Send(cmd, arg, string.Empty);
		return "Sent to the server...";
	}

	//------------------------------------------------------------------------------------------------
	void SendToServer(int cmd, int arg, string text)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.EDN_Send(cmd, arg, text);
	}

	//------------------------------------------------------------------------------------------------
	void AskServer(int cmd, int arg)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.EDN_Send(cmd, arg, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	static int CutPoint(string text, int start, int limit)
	{
		int total = text.Length();
		int end = start + limit;
		if (end >= total)
			return total;

		for (int c = end; c > start; c--)
		{
			string ch = text.Get(c - 1);
			if (ch == ";" || ch == "," || ch == "\n")
				return c;
		}
		return end;
	}

	//------------------------------------------------------------------------------------------------
	// Editor client: what the server reports (0 idle, 1 mission running, 2 joined as a player, 3 playing as a unit,
	// 4 mission running and the admin's soldier waits in it).
	// "run" goes up with every START and STOP.
	void OnServerState(int state, int run, string text)
	{
		if (!text.IsEmpty())
			EDN_Interact.SetStatus(text);

		m_bSoldierWaits = state == 4;
		if (state == 4)
			state = 1;

		int old = m_iRemote;
		m_iRemote = state;

		if (state == 0)
		{
			if (EDN_Scenario.IsPlaying())
				EDN_Interact.SetStatus(EDN_Scenario.Stop());

			EDN_Live.s_iRun = run;
			RemoteBackToEditor();
			EDN_Interact.MarkDirty();
			return;
		}

		EDN_Scenario.RemotePlay();
		EDN_Live.s_iRun = run;
		if (state == 1)
		{
			if (old >= 2)
			{
				RemoteBackToEditor();
				if (m_bSoldierWaits)
					FocusCamera(m_vLeft, 14);
			}
		}
		else if (state == 2)
		{
			m_bRemotePlayAs = false;
			m_bAdminChar = true;
			m_bExitDown = false;
			m_iExitTick = 0;
			EDN_EdenMenu.Hide();
		}
		else if (state == 3)
		{
			m_bAdminChar = false;
			m_bRemotePlayAs = true;
			m_bExitDown = false;
			EDN_EdenMenu.Hide();
			EDN_Hud.SetHint("BACKSPACE: return to the editor.");
		}
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// Hosted game: the host lets this player edit, or not any more. Dedicated server: he is no admin any more.
	void SetAllowed(bool allowed)
	{
		m_bAllowed = allowed;
		if (allowed || !m_bEditorStarted)
			return;

		if (IsEditing())
			EDN_EdenMenu.Hide();
		m_bEditorStarted = false;
		m_bAdminChar = false;
		m_bRemotePlayAs = false;
		m_bSoldierWaits = false;
		m_iRemote = 0;
		m_iAlone = 0;
		m_FreeCam = null;
		EDN_Scenario.Clear();
		EDN_Scenario.ResetSession();
		EDN_Hud.SetHint(string.Empty);
		EDN_Hud.ShowMessage("You are not an editor any more.", 6);
		m_bWaitHint = false;
		Print("[EDEN] Session: this player is no editor any more", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoteBackToEditor()
	{
		bool wasCharacter = m_bAdminChar || m_bRemotePlayAs;
		m_bAdminChar = false;
		m_bRemotePlayAs = false;
		EDN_Hud.SetHint(string.Empty);
		if (!wasCharacter)
			return;

		CameraManager cm = GetGame().GetCameraManager();
		if (cm && m_Camera)
			cm.SetCamera(m_Camera);

		EDN_EdenMenu.Show();
	}

	//------------------------------------------------------------------------------------------------
	// Editor client playing as a unit: any of the exit keys returns to the editor.
	protected void RemotePlayAsFrame(float timeSlice)
	{
		m_fHintTimer += timeSlice;
		if (m_fHintTimer >= 1)
		{
			m_fHintTimer = 0;
			PlayerController framePc = GetGame().GetPlayerController();
			if (framePc && framePc.GetControlledEntity())
				ReleaseCamera();
		}

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		bool down = false;
		// The key that closes the window of a box must not leave the game as well.
		if (EDN_BoxUI.TakesKeys())
			return;

		array<string> exitActions = {"MenuBack", "HideUI", "MenuBackWB", "SwitchCameraType"};
		foreach (string exitAction : exitActions)
		{
			if (input.GetActionTriggered(exitAction))
				down = true;
		}

		if (down && !m_bExitDown)
		{
			m_bExitDown = true;
			SCR_PlayerController exitPc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (exitPc)
				exitPc.EDN_Send(EDN_ECmd.EXITPLAY, 0, string.Empty);
			return;
		}
		m_bExitDown = down;
	}

	//------------------------------------------------------------------------------------------------
	// Server: what editors on other machines ask for (see EDN_Team)
	//------------------------------------------------------------------------------------------------
	void ServerCommand(int playerId, int cmd, int arg, string text)
	{
		if (!m_bSession || !Replication.IsServer())
			return;

		if (!MayEdit(playerId))
		{
			Print(string.Format("[EDEN] Player %1 sent an editor command and is no editor: ignored.", playerId), LogLevel.WARNING);
			return;
		}

		EDN_Editor editor = EDN_Team.Enter(playerId);
		switch (cmd)
		{
			case EDN_ECmd.HELLO:
				// He was already playing: he stays in the game and can open the editor from there.
				if (EDN_Scenario.IsPlaying() && GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId))
					editor.m_bPlays = true;
				Srv_Reply(editor, string.Empty);
				EDN_Team.Welcome(editor);
				break;
			case EDN_ECmd.START:
				if (EDN_Scenario.IsPlaying())
					Srv_Join(editor);
				else
					Srv_Start(editor, false, 0);
				break;
			case EDN_ECmd.JOIN:
				Srv_Join(editor);
				break;
			case EDN_ECmd.STOP:
				Srv_Stop(editor);
				break;
			case EDN_ECmd.LEAVE:
				Srv_Leave(editor);
				break;
			case EDN_ECmd.PLAYAS:
				Srv_PlayAs(editor, arg);
				break;
			case EDN_ECmd.EXITPLAY:
				Srv_ExitPlayAs(editor, string.Empty);
				break;
			case EDN_ECmd.CLEAN:
				Srv_Clean(editor);
				break;
			case EDN_ECmd.LOOK:
				editor.m_sLook = text;
				Srv_Look(playerId, text);
				break;
			case EDN_ECmd.CHANGE:
				editor.m_sText += text;
				break;
			case EDN_ECmd.CHANGED:
				EDN_Team.Received(editor, arg);
				break;
			case EDN_ECmd.NAME:
				EDN_Team.SetName(editor, text);
				break;
			case EDN_ECmd.FIRE:
				EDN_Effects.Launch(EDN_Scenario.Find(arg));
				break;
			case EDN_ECmd.CLEARFX:
				EDN_Effects.Cleanup();
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void TellEditor(int playerId, int kind, int arg, string text)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc)
			pc.EDN_Tell(kind, arg, text);
	}

	//------------------------------------------------------------------------------------------------
	void TellPlaces(int playerId, string text)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc)
			pc.EDN_SendPlaces(text);
	}

	//------------------------------------------------------------------------------------------------
	void TellState(notnull EDN_Editor editor, string text)
	{
		Srv_Reply(editor, text);
	}

	//------------------------------------------------------------------------------------------------
	// Server: he left the game, is no admin any more, or the host does not want him to edit. While the mission runs he
	// goes on as a normal player.
	void DropEditor(notnull EDN_Editor editor)
	{
		ref EDN_Editor keep = editor;
		int playerId = editor.m_iPlayer;
		if (editor.m_Possessed)
			Srv_ExitPlayAs(editor, string.Empty);

		EDN_Team.Leave(editor);
		TellEditor(playerId, EDN_ETell.CLOSE, 0, string.Empty);
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		bool connected = pc && GetGame().GetPlayerManager().IsPlayerConnected(playerId);
		if (!connected || !EDN_Scenario.IsPlaying() || m_bTestRun)
		{
			if (keep.m_Soldier)
				EDN_Scenario.DeleteEntity(keep.m_Soldier);
			return;
		}
		if (keep.m_bPlays)
			return;

		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (IsAlive(keep.m_Soldier))
			TakeSoldier(pc, keep.m_Soldier);
		else if (logic)
			logic.Deploy_S(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// Editor button: removes what is left on the map (not part of a running mission).
	string CleanMap()
	{
		if (m_bSession && IsRemoteEditor())
			return RemoteRequest(EDN_ECmd.CLEAN, 0);

		if (EDN_Scenario.IsPlaying())
			return "Stop the mission first.";

		return string.Format("Map cleaned: %1 leftovers removed.", EDN_Scenario.CleanWorld());
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Clean(notnull EDN_Editor editor)
	{
		if (EDN_Scenario.IsPlaying())
		{
			Srv_Reply(editor, "Stop the mission first.");
			return;
		}

		Srv_Reply(editor, string.Format("Map cleaned: %1 leftovers removed.", EDN_Scenario.CleanWorld()));
	}

	//------------------------------------------------------------------------------------------------
	// "x,y,z;selected objects"
	protected void Srv_Look(int playerId, string text)
	{
		array<string> halves = {};
		text.Split(";", halves, false);
		array<string> at = {};
		halves[0].Split(",", at, true);
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (pc && at.Count() == 3)
			RplComponent.InsertMPObserver(pc.GetRplIdentity(), at[0].ToFloat(), at[2].ToFloat());
	}

	//------------------------------------------------------------------------------------------------
	protected int Srv_State(notnull EDN_Editor editor)
	{
		if (!EDN_Scenario.IsPlaying())
			return 0;
		if (editor.m_Possessed)
			return 3;
		if (editor.m_bPlays)
			return 2;
		if (IsAlive(editor.m_Soldier))
			return 4;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Reply(EDN_Editor editor, string text)
	{
		if (!editor)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(editor.m_iPlayer));
		if (pc)
			pc.EDN_Reply(Srv_State(editor), EDN_Live.s_iRun, text);
	}

	//------------------------------------------------------------------------------------------------
	// The editor who tries a unit with PLAY AS.
	protected EDN_Editor Tester()
	{
		array<EDN_Editor> editors = {};
		EDN_Team.GetEditors(editors);
		foreach (EDN_Editor editor : editors)
		{
			if (editor.m_Possessed)
				return editor;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// The mission stops: every editor is back in his editor.
	protected void ResetEditors()
	{
		array<EDN_Editor> editors = {};
		EDN_Team.GetEditors(editors);
		foreach (EDN_Editor editor : editors)
		{
			editor.m_bPlays = false;
			editor.m_bJoin = false;
			editor.m_Possessed = null;
			editor.m_fDead = 0;
			if (editor.m_Soldier)
				EDN_Scenario.DeleteEntity(editor.m_Soldier);
			editor.m_Soldier = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	// "playAs" is the number of a unit that the editor tries, 0 for a normal start.
	protected void Srv_Start(notnull EDN_Editor editor, bool join, int playAs)
	{
		if (EDN_Scenario.IsPlaying() || m_bStarting)
		{
			Srv_Reply(editor, "Already running.");
			return;
		}

		editor.m_bJoin = join;
		m_iStarter = editor.m_iPlayer;
		m_iPlayAs = playAs;
		m_bStopping = false;

		// Hosted game: the objects are here, it starts like with the button of the host.
		if (!IsHeadless())
		{
			if (playAs > 0)
			{
				m_bTestRun = true;
				EDN_Scenario.Play();
				Srv_TakeOver(editor);
				return;
			}

			string result = StartSession();
			if (EDN_Scenario.IsPlaying())
				EDN_Team.TellOthers(editor, "%1 started the mission.");
			if (EDN_Scenario.IsPlaying() && join)
			{
				editor.m_bJoin = false;
				Srv_JoinNow(editor);
				return;
			}
			Srv_Reply(editor, result);
			return;
		}

		array<string> lines = {};
		EDN_Team.Board().GetLines(lines);
		if (lines.IsEmpty())
		{
			Srv_Reply(editor, "Nothing to start: place something first.");
			return;
		}

		m_bStarting = true;
		m_bTestRun = playAs > 0;
		Print("[EDEN] Session: " + EDN_Scenario.LoadSame(lines, "the editors"), LogLevel.NORMAL);

		// The mission begins a moment later: group members need that time.
		GetGame().GetCallqueue().CallLater(Srv_BeginPlay, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_BeginPlay()
	{
		m_bStarting = false;
		EDN_Team.KeepStart();
		Print("[EDEN] Session: " + EDN_Scenario.Play(), LogLevel.NORMAL);

		EDN_Editor editor = EDN_Team.FindEditor(m_iStarter);
		if (m_bTestRun)
		{
			if (editor)
				Srv_TakeOver(editor);
			else
				Srv_Stop(null);
			return;
		}

		BroadcastMessage("Mission started");
		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (logic)
			logic.DeployWaiting_S();
		if (!editor)
			return;

		EDN_Team.TellOthers(editor, "%1 started the mission.");
		if (editor.m_bJoin)
		{
			editor.m_bJoin = false;
			Srv_JoinNow(editor);
			return;
		}

		Srv_Reply(editor, "Mission started: players are deploying.");
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Join(notnull EDN_Editor editor)
	{
		if (!EDN_Scenario.IsPlaying())
		{
			Srv_Start(editor, true, 0);
			return;
		}

		Srv_JoinNow(editor);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_JoinNow(notnull EDN_Editor editor)
	{
		if (m_bTestRun)
		{
			Srv_Reply(editor, "Another editor is trying a unit: wait, or press STOP.");
			return;
		}

		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (!logic)
		{
			Srv_Reply(editor, "JOIN: no spawn logic on the server.");
			return;
		}

		editor.m_bPlays = true;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(editor.m_iPlayer);
		if (pc && IsAlive(editor.m_Soldier))
		{
			TakeSoldier(pc, editor.m_Soldier);
			editor.m_Soldier = null;
			Srv_Reply(editor, string.Empty);
			return;
		}

		logic.Deploy_S(editor.m_iPlayer);
		Print("[EDEN] Session: an editor joins as a player", LogLevel.NORMAL);
		Srv_Reply(editor, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// The editor's character stays where it is; the mission keeps running.
	protected void Srv_Leave(notnull EDN_Editor editor)
	{
		editor.m_bPlays = false;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(editor.m_iPlayer);
		if (pc)
			editor.m_Soldier = LeaveSoldier(pc);
		EDN_Live.ForgetPlaces();
		Srv_Reply(editor, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Everybody goes back to waiting. A dedicated server removes the objects of the mission.
	protected void Srv_Stop(EDN_Editor editor)
	{
		if (!EDN_Scenario.IsPlaying())
		{
			Srv_Reply(editor, "Already stopped.");
			return;
		}

		if (editor)
			EDN_Team.TellOthers(editor, "%1 stopped the mission.");

		if (!IsHeadless())
		{
			if (m_Possessed)
				ExitCharacter();
			if (EDN_Scenario.IsPlaying())
				StopSession();
			Srv_Reply(editor, "Mission stopped.");
			return;
		}

		m_bStopping = true;
		m_bTestRun = false;
		m_iPlayAs = 0;

		PlayerManager manager = GetGame().GetPlayerManager();
		array<int> ids = {};
		manager.GetPlayers(ids);
		foreach (int id : ids)
		{
			IEntity entity = manager.GetPlayerControlledEntity(id);
			if (!entity)
				continue;

			PlayerController other = manager.GetPlayerController(id);
			if (other)
				other.SetControlledEntity(null);

			EDN_Scenario.DeleteEntity(entity);
		}

		ResetEditors();
		EveryoneWaits();
		EDN_Scenario.EndRun();
		BroadcastMessage("Mission stopped: the host is editing");
		m_bStopping = false;
		Print("[EDEN] Session: mission stopped", LogLevel.NORMAL);
		Srv_Reply(editor, "Mission stopped.");
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_PlayAs(notnull EDN_Editor editor, int id)
	{
		if (EDN_Scenario.IsPlaying() || m_bStarting)
		{
			Srv_Reply(editor, "PLAY AS only works while editing: press STOP first, or play as your own soldier.");
			return;
		}

		Srv_Start(editor, false, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_TakeOver(notnull EDN_Editor editor)
	{
		EDN_Item item = EDN_Scenario.Find(m_iPlayAs);
		if (!item)
		{
			Srv_EndTest(editor, "PLAY AS: the unit was not found on the server.");
			return;
		}

		array<IEntity> units = {};
		EDN_Scenario.GetUnits(item.m_Entity, units);
		IEntity target;
		foreach (IEntity unit : units)
		{
			if (ChimeraCharacter.Cast(unit))
			{
				target = unit;
				break;
			}
		}

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(editor.m_iPlayer);
		if (!target || !pc)
		{
			Srv_EndTest(editor, "PLAY AS: " + item.m_sLabel + " has no character to control.");
			return;
		}

		EDN_Scenario.SetAI(target, false);
		RplComponent rpl = RplComponent.Cast(target.FindComponent(RplComponent));
		if (rpl)
			rpl.GiveExt(pc.GetRplIdentity(), false);

		pc.SetControlledEntity(target);
		editor.m_Possessed = target;
		editor.m_fDead = 0;
		Print("[EDEN] Session: the editor controls " + item.m_sLabel, LogLevel.NORMAL);
		Srv_Reply(editor, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// A test run (PLAY AS on a stopped mission) ends the mission, a running mission keeps running.
	protected void Srv_ExitPlayAs(notnull EDN_Editor editor, string message)
	{
		IEntity unit = editor.m_Possessed;
		editor.m_Possessed = null;
		editor.m_fDead = 0;
		if (!unit)
		{
			Srv_Reply(editor, message);
			return;
		}

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(editor.m_iPlayer);
		if (pc)
			pc.SetControlledEntity(null);

		if (m_bTestRun)
		{
			Srv_EndTest(editor, message);
			return;
		}

		EDN_Scenario.SetAI(unit, true);
		Srv_Reply(editor, message);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_EndTest(notnull EDN_Editor editor, string message)
	{
		m_bTestRun = false;
		m_iPlayAs = 0;
		if (IsHeadless())
			EDN_Scenario.EndRun();
		else
			EDN_Scenario.Stop();
		Srv_Reply(editor, message);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerFrame(float timeSlice)
	{
		EDN_Triggers.Update(timeSlice);
		EDN_Team.ServerFrame(this, timeSlice);

		// The server saves and reloads the world: whatever an old run left behind is removed once, shortly after the start.
		m_fServerTime += timeSlice;
		if (!m_bAutoCleaned && m_fServerTime > 20 && IsHeadless() && !EDN_Scenario.IsPlaying() && !m_bStarting)
		{
			m_bAutoCleaned = true;
			Print(string.Format("[EDEN] Session: %1 leftovers of old runs removed at the start.", EDN_Scenario.CleanWorld()), LogLevel.NORMAL);
		}

		m_fMaintain += timeSlice;
		if (m_fMaintain > 1)
		{
			m_fMaintain = 0;
			EDN_Scenario.Maintain();
		}
		WatchPossessed(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	// Server: an editor who tries a unit and dies goes back to his editor.
	protected void WatchPossessed(float timeSlice)
	{
		array<EDN_Editor> editors = {};
		EDN_Team.GetEditors(editors);
		foreach (EDN_Editor editor : editors)
		{
			if (!editor.m_Possessed || IsAlive(editor.m_Possessed))
				continue;

			editor.m_fDead += timeSlice;
			if (editor.m_fDead > 4)
				Srv_ExitPlayAs(editor, "You died.");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void StartEditorView()
	{
		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
		{
			Print("[EDEN] EDN_EdenGameMode: no camera manager", LogLevel.ERROR);
			return;
		}

		BaseWorld world = GetGame().GetWorld();
		float x = m_vCameraStart[0];
		float z = m_vCameraStart[2];
		float ground = Math.Max(world.GetSurfaceY(x, z), 0);
		vector pos = Vector(x, ground + 60, z);

		// The respawn system covers the screen with a loading placeholder until a character spawns.
		// The editor never spawns one, so remove it.
		SCR_RespawnSystemComponent respawnSystem = SCR_RespawnSystemComponent.GetInstance();
		if (respawnSystem)
			respawnSystem.DestroyLoadingPlaceholder();

		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = pos;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixCopy(transform, params.Transform);

		m_Camera = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, world, params));
		if (!m_Camera)
		{
			Print("[EDEN] EDN_EdenGameMode: could not spawn the editor camera", LogLevel.ERROR);
			return;
		}

		cameraManager.SetCamera(m_Camera);
		Print(string.Format("[EDEN] EDN_EdenGameMode: editor camera active at %1", pos), LogLevel.NORMAL);

		SetEventMask(EntityEvent.FRAME);
		m_vStartPos = pos;

		// Session: only the editor (the host, or an admin of a dedicated server) gets the editor;
		// everybody else keeps this camera while waiting.
		if (m_bSession && !IsAdminLocal() && !IsRemoteEditor())
			return;

		BeginEditor();
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginEditor()
	{
		m_bEditorStarted = true;
		m_FreeCam = new EDN_FreeCam(m_Camera, m_vStartPos, 0, -35);

		if (m_bWaitHint)
		{
			EDN_Hud.SetHint(string.Empty);
			m_bWaitHint = false;
		}

		// Somebody who becomes an editor while he plays stays in the game: he opens the editor when he wants.
		PlayerController own = GetGame().GetPlayerController();
		if (!Replication.IsServer() && own && own.GetControlledEntity())
		{
			m_bAdminChar = true;
			m_iRemote = 2;
			EDN_Hud.ShowMessage("You can edit the mission now: double-press BACKSPACE to open the editor.", 8);
		}
		else
			EDN_EdenMenu.Show();

		if (!Replication.IsServer())
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.EDN_Send(EDN_ECmd.HELLO, 0, string.Empty);
		}
	}
}
