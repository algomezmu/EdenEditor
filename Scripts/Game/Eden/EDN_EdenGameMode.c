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
	protected float m_fLook;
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
	protected int m_iEditorId = -1;	// server: player who edits the mission
	protected string m_sRx;			// server: scenario text received from the editor
	protected bool m_bJoinPending;	// server: the editor wants to play as soon as the mission runs
	protected int m_iPlayAsIndex = -1;	// server: unit (item index) the editor takes over once the mission runs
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
	// The admin is the host of the session (or the only player of a single player game).
	bool IsAdminLocal()
	{
		return Replication.IsServer() && !System.IsConsoleApp();
	}

	//------------------------------------------------------------------------------------------------
	// Dedicated server: this client is logged in as an admin and edits the mission here.
	bool IsRemoteEditor()
	{
		return m_bDedicated && !System.IsConsoleApp() && SCR_Global.IsAdmin();
	}

	//------------------------------------------------------------------------------------------------
	bool IsAdminPlayer(int playerId)
	{
		if (System.IsConsoleApp())
			return playerId == m_iEditorId;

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

		return true;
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
			if (m_bTestRun)
				Srv_ExitPlayAs("Mission ended.");
			else
				Srv_Stop();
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

		m_bStopping = true;
		m_bAdminPlays = false;
		if (m_bAdminChar)
			ReturnAdminToEditor();
		RemoveSoldier();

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
			TakeSoldier(pc);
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
	protected void LeaveSoldier(PlayerController pc)
	{
		IEntity entity = pc.GetControlledEntity();
		pc.SetControlledEntity(null);
		if (!entity)
			return;

		if (!EDN_Scenario.IsPlaying() || m_bStopping || !IsAlive(entity))
		{
			GetGame().GetCallqueue().CallLater(EDN_Scenario.DeleteEntity, 200, false, entity);
			return;
		}

		EDN_Scenario.TakeOwnership(entity);
		EDN_Scenario.SetAI(entity, false);
		m_Soldier = entity;
		Print("[EDEN] Session: the soldier of the admin stays in the mission", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Server: the admin goes back to the soldier he left.
	protected void TakeSoldier(PlayerController pc)
	{
		if (pc != GetGame().GetPlayerController())
		{
			RplComponent rpl = RplComponent.Cast(m_Soldier.FindComponent(RplComponent));
			if (rpl)
				rpl.GiveExt(pc.GetRplIdentity(), false);
		}
		pc.SetControlledEntity(m_Soldier);
		m_Soldier = null;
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
		if (m_bDedicated)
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
			LeaveSoldier(pc);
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

		// Dedicated server: an admin who logs in becomes the editor.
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
			EDN_Triggers.Update(timeSlice);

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
		SendLook(timeSlice);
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
	// Dedicated server: while the mission runs the server has to know what the editor camera looks at, or it
	// sends nothing from there.
	protected void SendLook(float timeSlice)
	{
		if (!m_bDedicated || !m_FreeCam || !EDN_Scenario.IsPlaying())
			return;

		m_fLook += timeSlice;
		if (m_fLook < 0.5)
			return;

		m_fLook = 0;
		vector at = m_FreeCam.GetPosition();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.EDN_Send(EDN_ECmd.LOOK, 0, string.Format("%1,%2", Math.Round(at[0]), Math.Round(at[2])));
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

			for (int index = 0; index < EDN_Scenario.Count(); index++)
			{
				if (EDN_Scenario.Get(index) == item)
					return RemoteRequest(EDN_ECmd.PLAYAS, index);
			}
			return "PLAY AS: the selected object is not part of the scenario.";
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
			source = "$profile:EdenScenarios/mission.edn";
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
	// Dedicated server: the editor client asks, the server runs the mission.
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

			string text;
			foreach (string line : lines)
			{
				text += line + "\n";
			}

			// Chunks end after a ';' or ',' so that no multi-byte character is cut in two.
			pc.EDN_Send(EDN_ECmd.BEGIN, 0, string.Empty);
			int length = text.Length();
			int pos = 0;
			while (pos < length)
			{
				int cut = CutPoint(text, pos, 600);
				pc.EDN_Send(EDN_ECmd.DATA, 0, text.Substring(pos, cut - pos));
				pos = cut;
			}
		}

		pc.EDN_Send(cmd, arg, string.Empty);
		return "Sent to the server...";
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
	void OnServerState(int state, string text)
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
				EDN_Scenario.Stop();

			RemoteBackToEditor();
			EDN_Interact.MarkDirty();
			return;
		}

		EDN_Scenario.RemotePlay();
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
	// Dedicated server, server side
	//------------------------------------------------------------------------------------------------
	void ServerCommand(int playerId, int cmd, int arg, string text)
	{
		if (!m_bSession || !System.IsConsoleApp())
			return;

		if (!SCR_Global.IsAdmin(playerId))
		{
			Print(string.Format("[EDEN] Player %1 sent an editor command without being an admin: ignored.", playerId), LogLevel.WARNING);
			return;
		}

		PlayerManager manager = GetGame().GetPlayerManager();
		if (cmd == EDN_ECmd.HELLO || m_iEditorId < 0 || !manager.IsPlayerConnected(m_iEditorId))
			m_iEditorId = playerId;

		if (playerId != m_iEditorId)
		{
			Srv_Reply(playerId, 0, "Another admin is editing the mission.");
			return;
		}

		switch (cmd)
		{
			case EDN_ECmd.HELLO:
				Srv_Reply(playerId, Srv_State(), string.Empty);
				break;
			case EDN_ECmd.BEGIN:
				m_sRx = string.Empty;
				break;
			case EDN_ECmd.DATA:
				m_sRx += text;
				break;
			case EDN_ECmd.START:
				if (EDN_Scenario.IsPlaying())
					Srv_Join();
				else
					Srv_Start(false, -1);
				break;
			case EDN_ECmd.JOIN:
				Srv_Join();
				break;
			case EDN_ECmd.STOP:
				Srv_Stop();
				break;
			case EDN_ECmd.LEAVE:
				Srv_Leave();
				break;
			case EDN_ECmd.PLAYAS:
				Srv_PlayAs(arg);
				break;
			case EDN_ECmd.EXITPLAY:
				Srv_ExitPlayAs(string.Empty);
				break;
			case EDN_ECmd.CLEAN:
				Srv_Clean();
				break;
			case EDN_ECmd.LOOK:
				Srv_Look(playerId, text);
				break;
			case EDN_ECmd.CHANGE:
				EDN_Live.Receive(text);
				break;
			case EDN_ECmd.CHANGED:
				EDN_Live.Apply();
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
	protected void Srv_Clean()
	{
		if (EDN_Scenario.IsPlaying())
		{
			Srv_Reply(m_iEditorId, Srv_State(), "Stop the mission first.");
			return;
		}

		Srv_Reply(m_iEditorId, 0, string.Format("Map cleaned: %1 leftovers removed.", EDN_Scenario.CleanWorld()));
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Look(int playerId, string text)
	{
		array<string> at = {};
		text.Split(",", at, true);
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (pc && at.Count() == 2)
			RplComponent.InsertMPObserver(pc.GetRplIdentity(), at[0].ToFloat(), at[1].ToFloat());
	}

	//------------------------------------------------------------------------------------------------
	protected int Srv_State()
	{
		if (!EDN_Scenario.IsPlaying())
			return 0;
		if (m_Possessed)
			return 3;
		if (m_bAdminPlays)
			return 2;
		if (IsAlive(m_Soldier))
			return 4;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Reply(int playerId, int state, string text)
	{
		if (playerId < 0)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc)
			pc.EDN_Reply(state, text);
	}

	//------------------------------------------------------------------------------------------------
	// Builds the received scenario; the mission begins a moment later (group members need that time).
	protected void Srv_Start(bool join, int playAs)
	{
		if (EDN_Scenario.IsPlaying() || m_bStarting)
		{
			Srv_Reply(m_iEditorId, Srv_State(), "Already running.");
			return;
		}

		array<string> lines = {};
		m_sRx.Split("\n", lines, true);
		if (lines.IsEmpty())
		{
			Srv_Reply(m_iEditorId, 0, "The server received no scenario, try again.");
			return;
		}

		EDN_Live.Drop();
		m_bStarting = true;
		m_bStopping = false;
		m_bAdminPlays = false;
		m_bJoinPending = join;
		m_bTestRun = playAs >= 0;
		m_iPlayAsIndex = playAs;

		Print("[EDEN] Session: " + EDN_Scenario.LoadSame(lines, "the editor"), LogLevel.NORMAL);
		GetGame().GetCallqueue().CallLater(Srv_BeginPlay, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_BeginPlay()
	{
		m_bStarting = false;
		Print("[EDEN] Session: " + EDN_Scenario.Play(), LogLevel.NORMAL);

		if (m_bTestRun)
		{
			Srv_TakeOver();
			return;
		}

		BroadcastMessage("Mission started");
		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (logic)
			logic.DeployWaiting_S();

		if (m_bJoinPending)
		{
			m_bJoinPending = false;
			Srv_JoinNow();
			return;
		}

		Srv_Reply(m_iEditorId, 1, "Mission started: players are deploying.");
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_Join()
	{
		if (!EDN_Scenario.IsPlaying())
		{
			Srv_Start(true, -1);
			return;
		}

		Srv_JoinNow();
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_JoinNow()
	{
		EDN_SessionSpawnLogic logic = GetSessionLogic();
		if (!logic)
		{
			Srv_Reply(m_iEditorId, Srv_State(), "JOIN: no spawn logic on the server.");
			return;
		}

		m_bAdminPlays = true;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(m_iEditorId);
		if (pc && IsAlive(m_Soldier))
		{
			TakeSoldier(pc);
			Srv_Reply(m_iEditorId, 2, string.Empty);
			return;
		}

		logic.Deploy_S(m_iEditorId);
		Print("[EDEN] Session: the admin joins as a player", LogLevel.NORMAL);
		Srv_Reply(m_iEditorId, 2, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// The editor's character stays where it is; the mission keeps running.
	protected void Srv_Leave()
	{
		m_bAdminPlays = false;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(m_iEditorId);
		if (pc)
			LeaveSoldier(pc);
		Srv_Reply(m_iEditorId, Srv_State(), string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Everybody goes back to waiting, the scenario is removed from the server.
	protected void Srv_Stop()
	{
		if (!EDN_Scenario.IsPlaying())
		{
			Srv_Reply(m_iEditorId, 0, "Already stopped.");
			return;
		}

		m_bStopping = true;
		m_bAdminPlays = false;
		m_bJoinPending = false;
		m_bTestRun = false;
		m_Possessed = null;
		m_iPlayAsIndex = -1;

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

		RemoveSoldier();
		EveryoneWaits();
		EDN_Scenario.EndRun();
		BroadcastMessage("Mission stopped: the host is editing");
		m_bStopping = false;
		Print("[EDEN] Session: mission stopped", LogLevel.NORMAL);
		Srv_Reply(m_iEditorId, 0, "Mission stopped.");
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_PlayAs(int index)
	{
		if (EDN_Scenario.IsPlaying() || m_bStarting)
		{
			Srv_Reply(m_iEditorId, Srv_State(), "PLAY AS only works while editing: press STOP first, or play as your own soldier.");
			return;
		}
		m_iPlayAsIndex = index;

		Srv_Start(false, index);
	}

	//------------------------------------------------------------------------------------------------
	protected void Srv_TakeOver()
	{
		if (m_iPlayAsIndex < 0 || m_iPlayAsIndex >= EDN_Scenario.Count())
		{
			Srv_ExitPlayAs("PLAY AS: the unit was not found on the server.");
			return;
		}

		EDN_Item item = EDN_Scenario.Get(m_iPlayAsIndex);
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

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(m_iEditorId);
		if (!target || !pc)
		{
			Srv_ExitPlayAs("PLAY AS: " + item.m_sLabel + " has no character to control.");
			return;
		}

		EDN_Scenario.SetAI(target, false);
		RplComponent rpl = RplComponent.Cast(target.FindComponent(RplComponent));
		if (rpl)
			rpl.GiveExt(pc.GetRplIdentity(), false);

		pc.SetControlledEntity(target);
		m_Possessed = target;
		m_fDeadTime = 0;
		Print("[EDEN] Session: the editor controls " + item.m_sLabel, LogLevel.NORMAL);
		Srv_Reply(m_iEditorId, 3, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// A test run (PLAY AS on a stopped mission) ends the mission, a running mission keeps running.
	protected void Srv_ExitPlayAs(string message)
	{
		IEntity unit = m_Possessed;
		m_Possessed = null;
		m_fDeadTime = 0;
		m_iPlayAsIndex = -1;

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(m_iEditorId);
		if (pc)
			pc.SetControlledEntity(null);

		if (m_bTestRun)
		{
			m_bTestRun = false;
			EDN_Scenario.EndRun();
			Srv_Reply(m_iEditorId, 0, message);
			return;
		}

		if (unit)
			EDN_Scenario.SetAI(unit, true);

		Srv_Reply(m_iEditorId, Srv_State(), message);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerFrame(float timeSlice)
	{
		EDN_Triggers.Update(timeSlice);

		// The server saves and reloads the world: whatever an old run left behind is removed once, shortly after the start.
		m_fServerTime += timeSlice;
		if (!m_bAutoCleaned && m_fServerTime > 20 && !EDN_Scenario.IsPlaying() && !m_bStarting)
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
		if (EDN_Scenario.IsPlaying() && !m_bAdminPlays && !m_bTestRun && m_iEditorId >= 0)
			EDN_Live.SendPlaces(timeSlice, m_iEditorId);

		if (!m_Possessed)
			return;

		DamageManagerComponent damage = DamageManagerComponent.Cast(m_Possessed.FindComponent(DamageManagerComponent));
		if (damage && damage.GetState() == EDamageState.DESTROYED)
		{
			m_fDeadTime += timeSlice;
			if (m_fDeadTime > 4)
				Srv_ExitPlayAs("You died.");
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
		float x = 2000;
		float z = 2000;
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

		EDN_EdenMenu.Show();

		if (m_bDedicated)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.EDN_Send(EDN_ECmd.HELLO, 0, string.Empty);
		}
	}
}
