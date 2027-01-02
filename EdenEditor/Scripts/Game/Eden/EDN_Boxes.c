// A box of the mission that offers the configured soldiers: the player opens it like any other object, picks a
// soldier and takes his equipment, or takes the soldier himself along.
//
// The server prepares the equipment when the mission starts, tells every player what each box offers, and does
// the work when a player asks. Each player's own game puts an invisible action point on the box.

class EDN_BoxOffer
{
	int m_iId;
	string m_sName;
	int m_iSide;
	string m_sBase;
	string m_sItems;		// see EDN_Soldiers.Describe
	string m_sKit;			// server only, see EDN_Soldiers.Pack
}

class EDN_Box
{
	int m_iId;				// item id of the prop
	vector m_vPos;			// where the action point is
	int m_iUse;				// 1 equipment, 2 soldier joins, 3 both
	string m_sLabel;
	ref array<int> m_aOffer = {};
	IEntity m_Point;
}

class EDN_Boxes
{
	static const int EQUIP = 1;
	static const int RECRUIT = 2;
	protected static const float REACH = 9;
	protected static const int SQUAD_MAX = 12;
	protected static const ResourceName POINT = "{5F3A1C2B9D7E4A72}Prefabs/Eden/EDN_BoxPoint.et";
	protected static const ResourceName FOLLOW = "Prefabs/AI/Waypoints/AIWaypoint_Follow.et";

	protected static ref array<ref EDN_Box> s_aBoxes = {};
	protected static ref array<ref EDN_BoxOffer> s_aOffers = {};
	protected static ref map<int, SCR_AIGroup> s_mSquads = new map<int, SCR_AIGroup>();
	protected static ref map<int, string> s_mKit = new map<int, string>();		// server: the last equipment of each player
	protected static string s_sText;		// what the clients were told
	protected static string s_sIncoming;
	protected static int s_iRun;
	protected static string s_sSeen;		// the boxes and soldiers it was prepared for

	//------------------------------------------------------------------------------------------------
	static EDN_Box FindBox(int id)
	{
		foreach (EDN_Box box : s_aBoxes)
		{
			if (box.m_iId == id)
				return box;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_BoxOffer FindOffer(int id)
	{
		foreach (EDN_BoxOffer offer : s_aOffers)
		{
			if (offer.m_iId == id)
				return offer;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Box FindByPoint(IEntity point)
	{
		foreach (EDN_Box box : s_aBoxes)
		{
			if (box.m_Point == point)
				return box;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// The boxes of the mission may have changed while it runs. The soldiers that follow a player stay with him.
	static void Refresh()
	{
		string now;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat == EDN_ECat.OBJECT && !item.m_aOffer.IsEmpty() && item.m_Entity)
				now += string.Format("%1;%2;%3;%4\n", item.m_iId, item.m_vPos, EDN_Soldiers.JoinIds(item.m_aOffer), item.m_iOfferUse);
			else if (item.m_iCat == EDN_ECat.SYSTEM && !item.m_aOffer.IsEmpty())
				now += EDN_Soldiers.JoinIds(item.m_aOffer) + "\n";
		}
		if (!now.IsEmpty())
		{
			array<string> soldiers = {};
			EDN_Soldiers.Save(soldiers);
			now += SCR_StringHelper.Join("\n", soldiers);
		}
		if (now == s_sSeen)
			return;

		map<int, SCR_AIGroup> squads = new map<int, SCR_AIGroup>();
		squads.Copy(s_mSquads);
		map<int, string> kits = new map<int, string>();
		kits.Copy(s_mKit);
		bool told = !s_sText.IsEmpty();
		OnPlay();
		s_sSeen = now;
		s_mSquads.Copy(squads);
		s_mKit.Copy(kits);
		if (told && now.IsEmpty())
			Tell(-1);
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		Forget();
		s_iRun++;
		if (!Replication.IsServer())
			return;

		array<int> wanted = {};
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat == EDN_ECat.SYSTEM)
			{
				// A spawn point: its players appear with the equipment of these soldiers.
				foreach (int spawnId : item.m_aOffer)
				{
					if (wanted.Find(spawnId) < 0)
						wanted.Insert(spawnId);
				}
				continue;
			}
			if (item.m_iCat != EDN_ECat.OBJECT || item.m_aOffer.IsEmpty() || !item.m_Entity)
				continue;

			vector mins;
			vector maxs;
			item.m_Entity.GetWorldBounds(mins, maxs);
			EDN_Box box = new EDN_Box();
			box.m_iId = item.m_iId;
			box.m_vPos = Vector((mins[0] + maxs[0]) * 0.5, Math.Min(maxs[1] + 0.1, item.m_Entity.GetOrigin()[1] + 1.8), (mins[2] + maxs[2]) * 0.5);
			box.m_iUse = item.m_iOfferUse;
			box.m_sLabel = item.m_sLabel;
			box.m_aOffer.Copy(item.m_aOffer);
			s_aBoxes.Insert(box);
			foreach (int id : item.m_aOffer)
			{
				if (wanted.Find(id) < 0)
					wanted.Insert(id);
			}
		}

		if (wanted.IsEmpty())
			return;

		// A model of every soldier is dressed far away and its equipment noted down.
		foreach (int n, int soldierId : wanted)
		{
			EDN_Soldier soldier = EDN_Soldiers.Find(soldierId);
			if (!soldier)
				continue;

			EDN_BoxOffer offer = new EDN_BoxOffer();
			offer.m_iId = soldier.m_iId;
			offer.m_sName = soldier.m_sName;
			offer.m_iSide = soldier.m_iSide;
			offer.m_sBase = EDN_Scenario.Resolve(soldier.m_sBase);
			s_aOffers.Insert(offer);

			IEntity model = EDN_Scenario.SpawnRuntime(offer.m_sBase, EDN_Scenario.ParkPosition() + Vector(3 + n * 2, 0, 3));
			if (!model)
				continue;

			EDN_Scenario.SetAI(model, false);
			EDN_Scenario.SetDamage(model, false);
			GetGame().GetCallqueue().CallLater(DressModel, 400, false, model, soldierId, s_iRun);
			GetGame().GetCallqueue().CallLater(NoteModel, 1000, false, model, soldierId, s_iRun);
		}
		GetGame().GetCallqueue().CallLater(Publish, 1300, false, s_iRun);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DressModel(IEntity model, int soldierId, int run)
	{
		EDN_Soldier soldier = EDN_Soldiers.Find(soldierId);
		if (model && soldier && run == s_iRun)
			EDN_Soldiers.Dress(model, soldier);
	}

	//------------------------------------------------------------------------------------------------
	protected static void NoteModel(IEntity model, int soldierId, int run)
	{
		EDN_BoxOffer offer = FindOffer(soldierId);
		if (!model || !offer || run != s_iRun)
			return;

		offer.m_sKit = EDN_Soldiers.Pack(model);
		offer.m_sItems = EDN_Soldiers.Describe(model);
		EDN_Scenario.DeleteRuntime(model);
	}

	//------------------------------------------------------------------------------------------------
	static void OnStop()
	{
		s_iRun++;
		if (EDN_BoxUI.IsOpenBox())
			EDN_EdenMenu.Hide();
		bool told = !s_sText.IsEmpty();
		Forget();
		if (told && Replication.IsServer())
			Tell(-1);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Forget()
	{
		foreach (EDN_Box box : s_aBoxes)
		{
			if (box.m_Point)
				EDN_Scenario.DeleteEntity(box.m_Point);
		}
		s_aBoxes.Clear();
		s_aOffers.Clear();
		s_mSquads.Clear();
		s_mKit.Clear();
		s_sText = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Publish(int run)
	{
		if (run != s_iRun)
			return;

		// One line per soldier and per box.
		s_sText = string.Empty;
		foreach (EDN_BoxOffer offer : s_aOffers)
		{
			s_sText += string.Format("S;%1;%2;%3;%4;%5\n", offer.m_iId, offer.m_sName, offer.m_iSide, offer.m_sBase, offer.m_sItems);
		}
		foreach (EDN_Box box : s_aBoxes)
		{
			s_sText += string.Format("B;%1;%2;%3;%4;%5;%6;%7\n", box.m_iId, box.m_vPos[0], box.m_vPos[1], box.m_vPos[2], box.m_iUse, EDN_Soldiers.JoinIds(box.m_aOffer), box.m_sLabel);
			AddPoint(box);
		}
		Print(string.Format("[EDEN] Boxes: %1 with %2 configured soldiers", s_aBoxes.Count(), s_aOffers.Count()), LogLevel.NORMAL);
		Tell(-1);
	}

	//------------------------------------------------------------------------------------------------
	// playerId < 0: everybody. The text goes in pieces, a message has a limited size.
	static void Tell(int playerId)
	{
		array<int> ids = {};
		if (playerId >= 0)
			ids.Insert(playerId);
		else
			GetGame().GetPlayerManager().GetPlayers(ids);

		foreach (int id : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(id));
			if (!pc || pc == GetGame().GetPlayerController())
				continue;

			pc.EDN_SendBoxes(0, string.Empty);
			int length = s_sText.Length();
			int pos = 0;
			while (pos < length)
			{
				int cut = EDN_EdenGameMode.CutPoint(s_sText, pos, 600);
				pc.EDN_SendBoxes(1, s_sText.Substring(pos, cut - pos));
				pos = cut;
			}
			pc.EDN_SendBoxes(2, string.Empty);
		}
	}

	//------------------------------------------------------------------------------------------------
	// A player who joined while the mission runs.
	static void TellLate(int playerId)
	{
		if (!s_sText.IsEmpty())
			Tell(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// Client: 0 begin, 1 a piece, 2 complete.
	static void Receive(int step, string text)
	{
		if (step == 0)
		{
			s_sIncoming = string.Empty;
			return;
		}
		if (step == 1)
		{
			s_sIncoming += text;
			return;
		}

		Forget();
		if (EDN_BoxUI.IsOpenBox())
			EDN_EdenMenu.Hide();
		s_sText = s_sIncoming;
		array<string> lines = {};
		s_sIncoming.Split("\n", lines, true);
		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Split(";", parts, false);
			if (parts[0] == "S" && parts.Count() >= 6)
			{
				EDN_BoxOffer offer = new EDN_BoxOffer();
				offer.m_iId = parts[1].ToInt();
				offer.m_sName = parts[2];
				offer.m_iSide = parts[3].ToInt();
				offer.m_sBase = parts[4];
				offer.m_sItems = parts[5];
				s_aOffers.Insert(offer);
			}
			else if (parts[0] == "B" && parts.Count() >= 8)
			{
				EDN_Box box = new EDN_Box();
				box.m_iId = parts[1].ToInt();
				box.m_vPos = Vector(parts[2].ToFloat(), parts[3].ToFloat(), parts[4].ToFloat());
				box.m_iUse = parts[5].ToInt();
				EDN_Scenario.ParseIds(parts[6], box.m_aOffer);
				box.m_sLabel = parts[7];
				s_aBoxes.Insert(box);
				AddPoint(box);
			}
		}
		Print(string.Format("[EDEN] Boxes: the server offers %1 with %2 soldiers", s_aBoxes.Count(), s_aOffers.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddPoint(EDN_Box box)
	{
		if (System.IsConsoleApp())
			return;

		Resource res = Resource.Load(POINT);
		if (!res || !res.IsValid())
		{
			Print("[EDEN] Boxes: cannot load " + POINT, LogLevel.ERROR);
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = box.m_vPos;
		box.m_Point = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	// The player chose something in the window.
	static void Ask(int boxId, int soldierId, int use)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		if (Replication.IsServer())
			Note(Serve(pc, boxId, soldierId, use));
		else
			pc.EDN_AskBox(boxId, soldierId, use);
	}

	//------------------------------------------------------------------------------------------------
	static void Note(string text)
	{
		if (!text.IsEmpty())
		{
			EDN_Hud.ShowMessage(text, 5);
			EDN_BoxUI.Tell(text);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server: does it, and returns what the player is told.
	static string Serve(notnull SCR_PlayerController pc, int boxId, int soldierId, int use)
	{
		EDN_Box box = FindBox(boxId);
		EDN_BoxOffer offer = FindOffer(soldierId);
		IEntity player = pc.GetControlledEntity();
		if (!EDN_Scenario.IsPlaying() || !box || !offer || !player || !EDN_Crew.IsAlive(player))
			return "Not possible now.";
		if (box.m_aOffer.Find(soldierId) < 0 || (use != EQUIP && use != RECRUIT) || (box.m_iUse & use) == 0)
			return "This box does not offer that.";
		if (vector.Distance(player.GetOrigin(), box.m_vPos) > REACH)
			return "You are too far from the box.";

		if (use == EQUIP)
		{
			s_mKit.Set(pc.GetPlayerId(), offer.m_sKit);
			if (!EDN_Soldiers.Unpack(player, offer.m_sKit))
			{
				Print("[EDEN] Boxes: the equipment of " + offer.m_sName + " could not be applied completely", LogLevel.WARNING);
				return "Part of the equipment could not be taken.";
			}
			Print("[EDEN] Boxes: a player took the equipment of " + offer.m_sName, LogLevel.NORMAL);
			return "You are now equipped as: " + offer.m_sName;
		}
		return Recruit(pc, player, box, offer);
	}

	//------------------------------------------------------------------------------------------------
	// The player appears with what he took from a box the last time.
	static bool KeepsKit(int playerId)
	{
		return EDN_Rules.s_bKeepKit && s_mKit.Contains(playerId);
	}

	//------------------------------------------------------------------------------------------------
	// Server: a player appeared. Who had taken equipment from a box gets it again, complete; the others get the
	// equipment of the configured soldier of their spawn point (0 = none).
	static void Reequip(int playerId, IEntity entity, int soldierId)
	{
		if (!entity)
			return;

		if (KeepsKit(playerId))
			GetGame().GetCallqueue().CallLater(ReequipNow, 800, false, playerId, entity);
		else if (soldierId > 0)
			GetGame().GetCallqueue().CallLater(EquipAs, 500, false, playerId, entity, soldierId, 0);
	}

	//------------------------------------------------------------------------------------------------
	// Right after the start the equipment of the soldiers is still being noted down.
	protected static void EquipAs(int playerId, IEntity entity, int soldierId, int tries)
	{
		if (!entity || !EDN_Crew.IsAlive(entity))
			return;

		EDN_BoxOffer offer = FindOffer(soldierId);
		if (!offer || offer.m_sKit.IsEmpty())
		{
			if (tries < 20)
				GetGame().GetCallqueue().CallLater(EquipAs, 300, false, playerId, entity, soldierId, tries + 1);
			else
				Print("[EDEN] Boxes: no equipment for the configured soldier " + soldierId, LogLevel.WARNING);
			return;
		}

		bool complete = EDN_Soldiers.Unpack(entity, offer.m_sKit);
		Print(string.Format("[EDEN] Boxes: player %1 appears as %2 (complete: %3)", playerId, offer.m_sName, complete), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReequipNow(int playerId, IEntity entity)
	{
		string kit;
		if (!entity || !EDN_Crew.IsAlive(entity) || !s_mKit.Find(playerId, kit) || kit.IsEmpty())
			return;

		bool complete = EDN_Soldiers.Unpack(entity, kit);
		Print(string.Format("[EDEN] Boxes: player %1 has the equipment of his box again (complete: %2)", playerId, complete), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Recruit(SCR_PlayerController pc, IEntity player, EDN_Box box, EDN_BoxOffer offer)
	{
		int playerId = pc.GetPlayerId();
		SCR_AIGroup squad = SquadOf(playerId, player);
		if (!squad)
			return "Not possible now.";
		if (squad.GetAgentsCount() >= SQUAD_MAX)
			return "Your squad is full.";

		// Next to the player, on the side away from the box.
		vector away = player.GetOrigin() - box.m_vPos;
		away[1] = 0;
		if (away.Length() < 0.1)
			away = Vector(1, 0, 0);
		away.Normalize();
		int members = squad.GetAgentsCount();
		float aside = Math.Repeat(members, 5) - 2;
		vector place = player.GetOrigin() + away * 1.6 + Vector(away[2], 0, -away[0]) * aside;
		vector free;
		if (SCR_WorldTools.FindEmptyTerrainPosition(free, place, 4, 0.5, 2))
			place = free;

		IEntity soldier = EDN_Scenario.SpawnRuntime(offer.m_sBase, place, player.GetYawPitchRoll()[0]);
		if (!soldier)
			return "Not possible now.";

		// He fights for the side of the player whatever uniform he wears.
		FactionAffiliationComponent mine = FactionAffiliationComponent.Cast(player.FindComponent(FactionAffiliationComponent));
		FactionAffiliationComponent his = FactionAffiliationComponent.Cast(soldier.FindComponent(FactionAffiliationComponent));
		if (mine && his && mine.GetAffiliatedFaction())
			his.SetAffiliatedFaction(mine.GetAffiliatedFaction());

		GetGame().GetCallqueue().CallLater(Enlist, 400, false, soldier, player, playerId, offer.m_iId, s_iRun);
		return offer.m_sName + " joins you.";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Enlist(IEntity soldier, IEntity player, int playerId, int soldierId, int run)
	{
		EDN_BoxOffer offer = FindOffer(soldierId);
		if (!soldier || !player || !offer || run != s_iRun)
			return;

		if (!EDN_Soldiers.Unpack(soldier, offer.m_sKit))
			Print("[EDEN] Boxes: the equipment of " + offer.m_sName + " could not be applied completely", LogLevel.WARNING);

		EDN_Scenario.SetAI(soldier, true);
		SCR_AIGroup squad = SquadOf(playerId, player);
		if (!squad)
			return;

		// With a group of the game the player can command him; without one he follows.
		SCR_AIGroup commanded = CommandedBy(playerId);
		if (squad == commanded)
		{
			SCR_PlayerControllerGroupComponent groups = SCR_PlayerControllerGroupComponent.GetPlayerControllerComponent(playerId);
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(soldier);
			SCR_GroupsManagerComponent manager = SCR_GroupsManagerComponent.GetInstance();
			if (groups && character && manager)
				groups.AddAIToSlaveGroup(character, manager.GetPlayerGroup(playerId));
		}
		else
		{
			squad.AddAgentFromControlledEntity(soldier);
		}
		Print(string.Format("[EDEN] Boxes: %1 joined player %2 (%3 in his squad, commanded: %4)", offer.m_sName, playerId, squad.GetAgentsCount(), squad == commanded), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// The AI group of the game that this player leads, if there is one.
	protected static SCR_AIGroup CommandedBy(int playerId)
	{
		SCR_GroupsManagerComponent manager = SCR_GroupsManagerComponent.GetInstance();
		if (!manager)
			return null;

		SCR_AIGroup group = manager.GetPlayerGroup(playerId);
		if (!group || !group.IsPlayerLeader(playerId))
			return null;
		return group.GetSlave();
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_AIGroup SquadOf(int playerId, IEntity player)
	{
		SCR_AIGroup squad = CommandedBy(playerId);
		if (squad)
			return squad;

		if (s_mSquads.Find(playerId, squad) && squad)
			return squad;

		squad = EDN_Scenario.NewGroupFor(player);
		if (!squad)
			return null;

		squad.SetDeleteWhenEmpty(false);
		s_mSquads.Set(playerId, squad);
		Follow(squad, player);
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Follow(SCR_AIGroup squad, IEntity player)
	{
		SCR_EntityWaypoint waypoint = SCR_EntityWaypoint.Cast(EDN_Scenario.SpawnRuntime(FOLLOW, player.GetOrigin()));
		if (!waypoint)
			return;

		waypoint.SetEntity(player);
		squad.AddWaypoint(waypoint);
	}
}

//------------------------------------------------------------------------------------------------
// The action a player sees at the box.
class EDN_BoxAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return EDN_Boxes.FindByPoint(GetOwner()) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = EDN_Lang.Tr("Configured soldiers");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		EDN_Box box = EDN_Boxes.FindByPoint(pOwnerEntity);
		if (box && pUserEntity == SCR_PlayerController.GetLocalControlledEntity())
			EDN_BoxUI.Show(box.m_iId);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	// Server -> player: what the boxes offer.
	void EDN_SendBoxes(int step, string text)
	{
		Rpc(EDN_RpcBoxes, step, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcBoxes(int step, string text)
	{
		EDN_Boxes.Receive(step, text);
	}

	// Player -> server: his choice.
	void EDN_AskBox(int boxId, int soldierId, int use)
	{
		Rpc(EDN_RpcAskBox, boxId, soldierId, use);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void EDN_RpcAskBox(int boxId, int soldierId, int use)
	{
		Rpc(EDN_RpcBoxNote, EDN_Boxes.Serve(this, boxId, soldierId, use));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcBoxNote(string text)
	{
		EDN_Boxes.Note(text);
	}
}
