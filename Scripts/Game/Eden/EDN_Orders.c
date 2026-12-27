// Waypoints whose job the editor does itself, because the ones of the game do nothing without help:
//  - smoke cover: the game's one needs two soldiers, a smoke grenade and less than 40 m, and never moves the group
//  - heal: it wants to be told by a script whom to heal
//  - attack: without a target entity it never ends, and the rest of the route is never reached
//  - observation post: it fails when there is no tower or post around
// The group gets a waypoint that works (go there and stay) and the job is done here once it has arrived.

class EDN_Orders
{
	protected static const string WAIT = "Prefabs/AI/Waypoints/AIWaypoint_Wait.et";
	protected static const float FOREVER = 100000;
	protected static const float POST_RANGE = 25;
	protected static const float CLEAR_RANGE = 80;		// attack: nobody of the enemy may be this close
	protected static const int CLEAR_SECONDS = 8;
	protected static const int THROWERS = 3;

	protected static float s_fTime;
	protected static bool s_bPost;
	protected static int s_iSmoke;

	//------------------------------------------------------------------------------------------------
	static bool Is(EDN_Item item, string kind)
	{
		string prefab = item.m_sPrefab;
		return item.m_iCat == EDN_ECat.WAYPOINT && prefab.Contains("AIWaypoint_" + kind + ".et");
	}

	//------------------------------------------------------------------------------------------------
	// The waypoint of the game that is really used.
	static ResourceName EntityPrefab(EDN_Item item)
	{
		if (Is(item, "DeploySmokeCover") || Is(item, "Heal"))
			return EDN_Scenario.Resolve(WAIT);
		if (Is(item, "ObservationPost") && !HasPost(item.m_vPos))
			return EDN_Scenario.Resolve(WAIT);
		return item.m_sPrefab;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool OnPost(IEntity entity)
	{
		SCR_AISmartActionComponent action = SCR_AISmartActionComponent.Cast(entity.FindComponent(SCR_AISmartActionComponent));
		if (!action)
			return true;

		array<string> tags = {};
		action.GetTags(tags);
		if (tags.Find("ObservationPost") < 0)
			return true;

		s_bPost = true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasPost(vector at)
	{
		s_bPost = false;
		GetGame().GetWorld().QueryEntitiesBySphere(at, POST_RANGE, OnPost);
		return s_bPost;
	}

	//------------------------------------------------------------------------------------------------
	// The group stays there for a while: the time can be chosen.
	static bool CanWait(EDN_Item item)
	{
		return Is(item, "Wait") || Is(item, "Defend") || Is(item, "Scout") || Is(item, "SearchAndDestroy") || Is(item, "Suppress") || Is(item, "ObservationPost") || Is(item, "DeploySmokeCover") || Is(item, "Heal");
	}

	//------------------------------------------------------------------------------------------------
	static string WaitName(float seconds)
	{
		if (seconds < 0)
			return "ALWAYS";
		if (seconds == 0)
			return "AS USUAL";
		if (seconds < 60)
			return string.Format("%1 s", Math.Round(seconds));
		return string.Format("%1 min", Math.Round(seconds / 60));
	}

	//------------------------------------------------------------------------------------------------
	static float NextWait(float seconds)
	{
		array<float> steps = {10, 30, 60, 120, 300, 600};
		if (seconds < 0)
			return 0;
		foreach (float step : steps)
		{
			if (step > seconds + 0.1)
				return step;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Settings of a waypoint that was just made.
	static void Prepare(EDN_Item item)
	{
		AIWaypoint waypoint = AIWaypoint.Cast(item.m_Entity);
		if (!waypoint)
			return;

		// They throw from a distance, they do not walk into their own smoke.
		if (Is(item, "DeploySmokeCover"))
			waypoint.SetCompletionRadius(22);

		SCR_TimedWaypoint timed = SCR_TimedWaypoint.Cast(waypoint);
		if (!timed)
			return;

		float seconds = item.m_fDelay;
		if (seconds == 0)
		{
			if (Is(item, "DeploySmokeCover"))
				seconds = 20;
			else if (Is(item, "Heal"))
				seconds = 30;
			else if (Is(item, "ObservationPost"))
				seconds = -1;
			else
				return;
		}
		if (seconds < 0)
			seconds = FOREVER;
		timed.SetHoldingTime(seconds);
	}

	//------------------------------------------------------------------------------------------------
	// Posts and towers of the mission exist only now.
	static void OnPlay()
	{
		s_fTime = 0;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			item.m_iHoldTick = 0;
			item.m_Route = null;
			if (Is(item, "ObservationPost") && item.m_Entity && HasPost(item.m_vPos))
				EDN_Scenario.Rebuild(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server, while the mission runs.
	static void Update(float timeSlice)
	{
		s_fTime += timeSlice;
		if (s_fTime < 1)
			return;

		s_fTime = 0;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat != EDN_ECat.WAYPOINT || !item.m_Route || !item.m_Entity)
				continue;

			bool smoke = Is(item, "DeploySmokeCover");
			bool heal = Is(item, "Heal");
			bool attack = Is(item, "Attack");
			if (!smoke && !heal && !attack)
				continue;

			AIWaypoint waypoint = AIWaypoint.Cast(item.m_Entity);
			IEntity leader = item.m_Route.GetLeaderEntity();
			if (item.m_Route.GetCurrentWaypoint() != waypoint || !leader)
			{
				// A route that loops comes here again.
				item.m_iHoldTick = 0;
				continue;
			}
			// A group takes its places around the point, the leader may stay well off it. Once there, it is there.
			if (item.m_iHoldTick == 0 && vector.DistanceXZ(leader.GetOrigin(), item.m_vPos) > Math.Max(waypoint.GetCompletionRadius(), 20) + 4)
				continue;

			item.m_iHoldTick++;
			if (smoke)
				Smoke(item);
			else if (heal)
				Heal(item);
			else
				Attack(item, waypoint);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The place is taken once no enemy has been around for a moment.
	protected static void Attack(EDN_Item item, AIWaypoint waypoint)
	{
		array<AIAgent> agents = {};
		GetGame().GetAIWorld().GetAIAgents(agents);
		Faction own = SCR_AIGroup.Cast(item.m_Route).GetFaction();
		foreach (AIAgent agent : agents)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (!character || !EDN_Crew.IsAlive(character) || vector.DistanceXZ(character.GetOrigin(), item.m_vPos) > CLEAR_RANGE)
				continue;
			if (own && character.GetFaction() && own.IsFactionEnemy(character.GetFaction()))
			{
				item.m_iHoldTick = 1;
				return;
			}
		}

		if (item.m_iHoldTick < CLEAR_SECONDS)
			return;

		Print(string.Format("[EDEN] Attack %1: the place is clear, the route goes on", item.m_iId), LogLevel.NORMAL);
		item.m_iHoldTick = 0;
		item.m_Route.CompleteWaypoint(waypoint);
	}

	//------------------------------------------------------------------------------------------------
	// One wounded friend is treated every few seconds: members of the group first, then whoever is around.
	protected static void Heal(EDN_Item item)
	{
		if (item.m_iHoldTick % 4 != 0)
			return;

		array<AIAgent> agents = {};
		item.m_Route.GetAgents(agents);
		array<AIAgent> around = {};
		GetGame().GetAIWorld().GetAIAgents(around);
		agents.InsertAll(around);

		array<IEntity> patients = {};
		foreach (AIAgent agent : agents)
		{
			if (agent.GetControlledEntity())
				patients.Insert(agent.GetControlledEntity());
		}
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int player : players)
		{
			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(player);
			if (body)
				patients.Insert(body);
		}

		Faction own = SCR_AIGroup.Cast(item.m_Route).GetFaction();
		foreach (IEntity patient : patients)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(patient);
			if (!character || !EDN_Crew.IsAlive(character) || vector.DistanceXZ(character.GetOrigin(), item.m_vPos) > 25)
				continue;
			if (own && character.GetFaction() && own.IsFactionEnemy(character.GetFaction()))
				continue;

			SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(character.FindComponent(SCR_CharacterDamageManagerComponent));
			if (!damage || !IsHurt(damage))
				continue;

			damage.FullHeal();
			Print(string.Format("[EDEN] Heal %1: %2 is treated", item.m_iId, character), LogLevel.NORMAL);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A wound in an arm or a leg does not lower the total.
	protected static bool IsHurt(SCR_CharacterDamageManagerComponent damage)
	{
		if (damage.IsBleeding() || damage.GetHealthScaled() < 0.99)
			return true;

		array<HitZone> zones = {};
		damage.GetPhysicalHitZones(zones);
		foreach (HitZone zone : zones)
		{
			if (zone.GetHealthScaled() < 0.99)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Smoke(EDN_Item item)
	{
		if (item.m_iHoldTick == 1)
			Throw(item);

		// Somebody else to shoot at, a wall in the way: the smoke comes anyway.
		if (item.m_iHoldTick == 14 && !SmokeNear(item.m_vPos))
		{
			Print(string.Format("[EDEN] Smoke cover %1: nobody could throw, the smoke is made there", item.m_iId), LogLevel.NORMAL);
			EDN_Effects.Puff(item.m_vPos);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Throw(EDN_Item item)
	{
		array<AIAgent> agents = {};
		item.m_Route.GetAgents(agents);
		vector side = item.m_vPos - item.m_Route.GetLeaderEntity().GetOrigin();
		side = Vector(side[2], 0, -side[0]);
		side.Normalize();

		int thrown = 0;
		foreach (AIAgent agent : agents)
		{
			SCR_ChimeraAIAgent soldier = SCR_ChimeraAIAgent.Cast(agent);
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (!soldier || !soldier.m_InfoComponent || !character || !EDN_Crew.IsAlive(character) || character.IsInVehicle())
				continue;
			if (vector.Distance(character.GetOrigin(), item.m_vPos) > 42)
				continue;

			int wait = 200;
			if (!soldier.m_InfoComponent.HasRole(EUnitRole.HAS_SMOKE_GRENADE))
			{
				GiveSmoke(character);
				wait = 1500;
			}

			// Next to each other, so that it becomes a wall.
			float offset = 0;
			if (thrown == 1)
				offset = 6;
			else if (thrown == 2)
				offset = -6;
			GetGame().GetCallqueue().CallLater(ThrowAt, wait + thrown * 700, false, agent, item.m_vPos + side * offset);
			thrown++;
			if (thrown == THROWERS)
				break;
		}
		Print(string.Format("[EDEN] Smoke cover %1: %2 soldiers throw", item.m_iId, thrown), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void GiveSmoke(SCR_ChimeraCharacter character)
	{
		string prefab = "Prefabs/Weapons/Grenades/Smoke_ANM8HC.et";
		if (character.GetFactionKey() == "USSR")
			prefab = "Prefabs/Weapons/Grenades/Smoke_RDG2.et";

		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(character.FindComponent(InventoryStorageManagerComponent));
		if (manager)
			manager.TrySpawnPrefabToStorage(EDN_Scenario.Resolve(prefab));
	}

	//------------------------------------------------------------------------------------------------
	protected static void ThrowAt(AIAgent agent, vector target)
	{
		if (!agent || !agent.GetParentGroup())
			return;

		AICommunicationComponent comms = agent.GetParentGroup().GetCommunicationComponent();
		if (!comms)
			return;

		SCR_AIMessage_ThrowGrenadeTo order = SCR_AIMessage_ThrowGrenadeTo.Create(target, EWeaponType.WT_SMOKEGRENADE, 0.1);
		order.m_fPriorityLevel = SCR_AIActionBase.PRIORITY_LEVEL_PLAYER;
		order.SetReceiver(agent);
		comms.RequestBroadcast(order, agent);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool OnSmoke(IEntity entity)
	{
		if (entity.GetParent() || !entity.GetPrefabData())
			return true;

		string name = entity.GetPrefabData().GetPrefabName();
		if (name.Contains("/Grenades/") && name.Contains("Smoke_"))
			s_iSmoke++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool SmokeNear(vector at)
	{
		s_iSmoke = 0;
		GetGame().GetWorld().QueryEntitiesBySphere(at, 20, OnSmoke, null, EQueryEntitiesFlags.ALL);
		return s_iSmoke > 0;
	}
}
