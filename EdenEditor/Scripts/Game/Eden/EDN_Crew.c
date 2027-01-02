// Soldiers in vehicles: seats, crew policy, and the hooks that keep the AI of a crew inside.
//
// Every way an AI leaves a vehicle on its own (combat, turret without a line of fire, retreat, investigate, heal...)
// ends in the behaviour SCR_AIGetOutVehicle. The policy of the vehicle decides whether that behaviour may run.
// An order of the mission maker (Get Out / Get In waypoint) always works.
class EDN_Crew
{
	static const int STAY = 0;		// stays inside in combat, leaves only a burning / destroyed / immobile vehicle
	static const int NEVER = 1;		// never leaves on its own
	static const int FREE = 2;		// the AI of the game decides
	static const int TROOPS = 3;	// driver and gunners never leave and follow their orders, the soldiers get out in combat
	static const int POLICY_COUNT = 4;

	// The same for a single soldier (m_iCrew of a unit)
	static const int UNIT_VEHICLE = 0;	// as the vehicle says
	static const int UNIT_STAY = 1;		// stays inside
	static const int UNIT_DROP = 2;		// gets out in combat

	static const int SEAT_AUTO = 0;
	static const int SEAT_DRIVER = 1;
	static const int SEAT_GUNNER = 2;
	static const int SEAT_CARGO = 3;

	// Seats promised to a soldier who is about to appear in them: the game marks a seat as taken only some frames
	// later, and until then the next soldier would ask for the same one.
	protected static ref map<BaseCompartmentSlot, int> s_mClaim = new map<BaseCompartmentSlot, int>();
	protected static ref map<IEntity, int> s_mOnItsWay = new map<IEntity, int>();
	protected static const int CLAIM_MS = 700;

	//------------------------------------------------------------------------------------------------
	static void Claim(BaseCompartmentSlot slot, IEntity unit)
	{
		if (s_mOnItsWay.Count() > 200)
			s_mOnItsWay.Clear();
		s_mOnItsWay.Set(unit, System.GetTickCount());
		s_mClaim.Set(slot, System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	// The unit is on its way to a seat: when the game is slow that takes longer than one try.
	static bool IsOnItsWay(IEntity unit)
	{
		int tick;
		return s_mOnItsWay.Find(unit, tick) && System.GetTickCount() - tick < CLAIM_MS;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsClaimed(BaseCompartmentSlot slot)
	{
		int tick;
		return s_mClaim.Find(slot, tick) && System.GetTickCount() - tick < CLAIM_MS;
	}

	//------------------------------------------------------------------------------------------------
	static string PolicyName(int value)
	{
		switch (value)
		{
			case NEVER: return "NEVER LEAVE";
			case FREE: return "AI DECIDES";
			case TROOPS: return "ONLY SOLDIERS GET OUT";
		}
		return "STAY INSIDE";
	}

	//------------------------------------------------------------------------------------------------
	static string PolicyHelp(int policy)
	{
		switch (policy)
		{
			case NEVER: return "Nobody leaves this vehicle, and the driver follows his waypoints even under fire.";
			case FREE: return "The AI of the game decides when they get out.";
			case TROOPS: return "In combat the soldiers get out; driver and gunners never do, and the driver keeps following his waypoints.";
		}
		return "They stay inside in combat and stop to fight; they leave a vehicle that burns or cannot move.";
	}

	//------------------------------------------------------------------------------------------------
	static string UnitPolicyName(int value)
	{
		switch (value)
		{
			case UNIT_STAY: return "STAY INSIDE";
			case UNIT_DROP: return "GET OUT IN COMBAT";
		}
		return "AS THE VEHICLE";
	}

	//------------------------------------------------------------------------------------------------
	static string SeatName(int value)
	{
		switch (value)
		{
			case SEAT_DRIVER: return "DRIVER";
			case SEAT_GUNNER: return "GUNNER";
			case SEAT_CARGO: return "PASSENGER";
		}
		return "AUTO";
	}

	//------------------------------------------------------------------------------------------------
	// Kind of a real seat, as one of the SEAT_ constants.
	static int KindOf(BaseCompartmentSlot slot)
	{
		if (slot.IsPiloting() || PilotCompartmentSlot.Cast(slot))
			return SEAT_DRIVER;
		if (TurretCompartmentSlot.Cast(slot))
			return SEAT_GUNNER;
		return SEAT_CARGO;
	}

	//------------------------------------------------------------------------------------------------
	// All seats of a vehicle, those of its turrets included.
	static void GetSeats(IEntity vehicle, notnull array<BaseCompartmentSlot> seats)
	{
		if (!vehicle)
			return;

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (manager)
			manager.GetCompartments(seats);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsFree(BaseCompartmentSlot slot)
	{
		return slot && !slot.GetOccupant() && !slot.IsReserved() && slot.IsCompartmentAccessible();
	}

	//------------------------------------------------------------------------------------------------
	// Free seat of the wanted kind. AUTO fills the driver first, then the guns, then the passenger seats.
	static BaseCompartmentSlot FindSeat(IEntity vehicle, int wanted)
	{
		array<BaseCompartmentSlot> seats = {};
		GetSeats(vehicle, seats);

		BaseCompartmentSlot best;
		int bestKind = 99;
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (!IsFree(seat) || IsClaimed(seat))
				continue;

			int kind = KindOf(seat);
			if (kind == wanted)
				return seat;
			if (wanted == SEAT_AUTO && kind < bestKind)
			{
				best = seat;
				bestKind = kind;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	static CompartmentAccessComponent AccessOf(IEntity unit)
	{
		if (!unit)
			return null;
		return CompartmentAccessComponent.Cast(unit.FindComponent(CompartmentAccessComponent));
	}

	//------------------------------------------------------------------------------------------------
	static bool IsIn(IEntity unit, IEntity vehicle)
	{
		CompartmentAccessComponent access = AccessOf(unit);
		if (!access)
			return false;

		BaseCompartmentSlot slot = access.GetCompartment();
		return slot && slot.GetOccupant() == unit && (slot.GetVehicle() == vehicle || slot.GetOwner() == vehicle);
	}

	//------------------------------------------------------------------------------------------------
	// Takes the unit out at once, without animation or door.
	static void Eject(IEntity unit, vector position)
	{
		CompartmentAccessComponent access = AccessOf(unit);
		if (!access || !access.IsInCompartment())
			return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = position;
		access.GetOutVehicle_NoDoor(mat, false, true, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity VehicleOf(IEntity unit)
	{
		CompartmentAccessComponent access = AccessOf(unit);
		if (!access)
			return null;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot)
			return null;

		IEntity vehicle = slot.GetVehicle();
		if (!vehicle)
			vehicle = slot.GetOwner();
		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	// True when this character has to stay in the vehicle it sits in now.
	static bool MustStay(IEntity unit)
	{
		if (!unit || !EDN_Scenario.IsPlaying())
			return false;

		IEntity vehicle = VehicleOf(unit);
		if (!vehicle)
			return false;

		EDN_Item item = EDN_Scenario.FindByEntity(vehicle);
		if (!item || s_aDropped.Find(unit) >= 0)
			return false;

		// Soldiers who get out in combat do it all together with DropTroops, not one by one when the AI wants to.
		int own = UNIT_VEHICLE;
		EDN_Item soldier = EDN_Scenario.FindUnit(unit);
		if (soldier)
			own = soldier.m_iCrew;
		if (item.m_iCrew == NEVER || item.m_iCrew == TROOPS)
			return true;
		if (item.m_iCrew == FREE && own == UNIT_VEHICLE)
			return false;

		if (EDN_Scenario.IsDestroyed(item) || SCR_AIVehicleUsability.VehicleIsOnFire(vehicle))
			return false;

		// A gun on a tripod has no engine: it cannot be immobile.
		array<BaseCompartmentSlot> seats = {};
		GetSeats(vehicle, seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (KindOf(seat) == SEAT_DRIVER)
				return SCR_AIVehicleUsability.VehicleCanMove(vehicle);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The group drives a vehicle whose driver follows his orders whatever happens, and it has somewhere to go.
	static bool KeepsDriving(SCR_AIGroup group)
	{
		if (!group || !EDN_Scenario.IsPlaying() || !group.GetCurrentWaypoint())
			return false;

		array<AIAgent> agents = {};
		group.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			IEntity unit = agent.GetControlledEntity();
			if (!unit)
				continue;

			CompartmentAccessComponent access = AccessOf(unit);
			if (!access || !access.GetCompartment() || KindOf(access.GetCompartment()) != SEAT_DRIVER)
				continue;

			EDN_Item item = EDN_Scenario.FindByEntity(access.GetCompartment().GetOwner().GetRootParent());
			if (item && (item.m_iCrew == NEVER || item.m_iCrew == TROOPS))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Soldiers get out, driver and gunners stay
	//------------------------------------------------------------------------------------------------
	protected static ref array<IEntity> s_aDropped = {};		// ordered to get out: nothing holds them back any more
	protected static ref array<IEntity> s_aStopped = {};		// vehicles that wait for their soldiers
	protected static float s_fCheck;

	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		s_aDropped.Clear();
		s_aStopped.Clear();
		EDN_Boarding.Reset();
		s_fCheck = 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsAlive(IEntity unit)
	{
		DamageManagerComponent damage = DamageManagerComponent.Cast(unit.FindComponent(DamageManagerComponent));
		return !damage || damage.GetState() != EDamageState.DESTROYED;
	}

	//------------------------------------------------------------------------------------------------
	protected static AIAgent AgentOf(IEntity unit)
	{
		AIControlComponent control = AIControlComponent.Cast(unit.FindComponent(AIControlComponent));
		if (!control)
			return null;
		return control.GetControlAIAgent();
	}

	//------------------------------------------------------------------------------------------------
	// The soldier sees an enemy or is under fire.
	protected static bool InCombat(IEntity unit)
	{
		SCR_ChimeraAIAgent agent = SCR_ChimeraAIAgent.Cast(AgentOf(unit));
		if (!agent || !agent.m_UtilityComponent)
			return false;

		SCR_AIUtilityComponent utility = agent.m_UtilityComponent;
		if (utility.m_CombatComponent && utility.m_CombatComponent.GetCurrentTarget())
			return true;
		return utility.m_AIInfo && utility.m_AIInfo.GetThreatState() == EAIThreatState.THREATENED;
	}

	//------------------------------------------------------------------------------------------------
	// While the mission runs: lets the soldiers out of the vehicles that got into a fight.
	static void Update(float timeSlice)
	{
		s_fCheck += timeSlice;
		if (s_fCheck < 1)
			return;

		s_fCheck = 0;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item vehicle = EDN_Scenario.Get(i);
			if (vehicle.m_iCat != EDN_ECat.VEHICLE || !vehicle.m_Entity || s_aStopped.Find(vehicle.m_Entity) >= 0)
				continue;

			array<IEntity> leaving = {};
			bool combat = CollectTroops(vehicle, false, false, leaving);
			if (combat && !leaving.IsEmpty())
				Drop(vehicle, leaving);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Fills the soldiers of a vehicle who may get out; returns true when somebody inside is in combat.
	// all = false: only those whose setting says "in combat". crew: driver and gunners too.
	protected static bool CollectTroops(EDN_Item vehicle, bool all, bool crew, notnull array<IEntity> leaving)
	{
		bool combat = false;
		array<BaseCompartmentSlot> seats = {};
		GetSeats(vehicle.m_Entity, seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			IEntity unit = seat.GetOccupant();
			if (!unit || !IsAlive(unit) || EntityUtils.IsPlayer(unit))
				continue;

			if (InCombat(unit))
				combat = true;
			if (KindOf(seat) != SEAT_CARGO)
			{
				if (crew)
					leaving.Insert(unit);
				continue;
			}

			int own = UNIT_VEHICLE;
			EDN_Item soldier = EDN_Scenario.FindUnit(unit);
			if (soldier)
				own = soldier.m_iCrew;
			if (all || own == UNIT_DROP || (own == UNIT_VEHICLE && vehicle.m_iCrew == TROOPS))
				leaving.Insert(unit);
		}
		return combat;
	}

	//------------------------------------------------------------------------------------------------
	// A trigger orders it: every soldier gets out, whatever the settings say. With crew the driver and the gunners do
	// too, and the vehicle stays there. Returns how many.
	static int DropTroops(EDN_Item vehicle, bool crew)
	{
		if (!vehicle || !vehicle.m_Entity || vehicle.m_iCat != EDN_ECat.VEHICLE || s_aStopped.Find(vehicle.m_Entity) >= 0)
			return 0;

		array<IEntity> leaving = {};
		CollectTroops(vehicle, true, crew, leaving);
		if (!leaving.IsEmpty())
			Drop(vehicle, leaving);
		return leaving.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Drop(EDN_Item vehicle, notnull array<IEntity> leaving)
	{
		Print(string.Format("[EDEN] %1 soldiers get out of vehicle %2", leaving.Count(), vehicle.m_iId), LogLevel.NORMAL);
		s_aStopped.Insert(vehicle.m_Entity);
		Brake(vehicle.m_Entity, true);
		GetGame().GetCallqueue().CallLater(DropWhenStopped, 200, false, vehicle.m_Entity, leaving, 0);
	}

	//------------------------------------------------------------------------------------------------
	// For a vehicle that waits until everybody got in.
	static void Halt(IEntity vehicle, bool stop)
	{
		int at = s_aStopped.Find(vehicle);
		if (stop && at < 0)
			s_aStopped.Insert(vehicle);
		else if (!stop && at >= 0)
			s_aStopped.Remove(at);
		Brake(vehicle, stop);
	}

	//------------------------------------------------------------------------------------------------
	// A soldier who got out before belongs to a vehicle again.
	static void Recall(IEntity unit)
	{
		s_aDropped.RemoveItem(unit);
	}

	//------------------------------------------------------------------------------------------------
	// He sits in some vehicle: he gets out of it. Returns false when he is on foot.
	static bool LeaveOther(IEntity unit)
	{
		IEntity vehicle = VehicleOf(unit);
		if (!vehicle)
			return false;

		s_aDropped.Insert(unit);
		StepOut(unit, vehicle, false);
		GetGame().GetCallqueue().CallLater(StepOut, 3000, false, unit, vehicle, true);
		GetGame().GetCallqueue().CallLater(Recall, 3500, false, unit);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The driver halts for the soldiers and takes up his orders again afterwards.
	protected static void Brake(IEntity vehicle, bool stop)
	{
		array<BaseCompartmentSlot> seats = {};
		GetSeats(vehicle, seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			IEntity driver = seat.GetOccupant();
			if (KindOf(seat) != SEAT_DRIVER || !driver || EntityUtils.IsPlayer(driver))
				continue;

			// An aircraft without its pilot falls: it only drops soldiers once it is on the ground.
			if (vehicle.FindComponent(HelicopterControllerComponent))
				return;
			EDN_Scenario.SetAI(driver, !stop);
		}

		CarControllerComponent car = CarControllerComponent.Cast(vehicle.FindComponent(CarControllerComponent));
		if (car)
			car.SetPersistentHandBrake(stop);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool CanLeaveNow(IEntity vehicle)
	{
		Physics physics = vehicle.GetPhysics();
		if (physics && physics.GetVelocity().Length() > 1.5)
			return false;

		vector pos = vehicle.GetOrigin();
		return pos[1] - GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) < 4 || !vehicle.FindComponent(HelicopterControllerComponent);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DropWhenStopped(IEntity vehicle, array<IEntity> leaving, int attempt)
	{
		if (!vehicle || !EDN_Scenario.IsPlaying())
			return;

		if (!CanLeaveNow(vehicle))
		{
			// A helicopter may still need minutes to land; a car stops within seconds.
			if (attempt < 3000)
				GetGame().GetCallqueue().CallLater(DropWhenStopped, 200, false, vehicle, leaving, attempt + 1);
			return;
		}

		SplitGroups(vehicle, leaving);
		int delay = 0;
		foreach (IEntity unit : leaving)
		{
			if (!unit)
				continue;

			s_aDropped.Insert(unit);
			// The driver was switched off to stop the vehicle.
			EDN_Scenario.SetAI(unit, true);
			GetGame().GetCallqueue().CallLater(StepOut, delay, false, unit, vehicle, false);
			GetGame().GetCallqueue().CallLater(StepOut, delay + 5000, false, unit, vehicle, true);
			delay += 350;
		}
		GetGame().GetCallqueue().CallLater(DriveOn, delay + 3500, false, vehicle);
	}

	//------------------------------------------------------------------------------------------------
	// force: the animated way did not work (blocked door), the soldier is put next to the vehicle.
	protected static void StepOut(IEntity unit, IEntity vehicle, bool force)
	{
		if (!unit || !vehicle || !EDN_Scenario.IsPlaying() || !IsAlive(unit) || !IsIn(unit, vehicle))
			return;

		CompartmentAccessComponent access = AccessOf(unit);
		if (!force)
		{
			access.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false);
			return;
		}

		vector mat[4];
		vehicle.GetWorldTransform(mat);
		vector pos = mat[3] + mat[0] * 3.5;
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		Eject(unit, pos);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DriveOn(IEntity vehicle)
	{
		if (!vehicle)
			return;

		int at = s_aStopped.Find(vehicle);
		if (at >= 0)
			s_aStopped.Remove(at);
		if (EDN_Scenario.IsPlaying())
			Brake(vehicle, false);
	}

	//------------------------------------------------------------------------------------------------
	// The crew keeps the group and its waypoints. Soldiers of the same group become a group of their own, or the
	// AI would call them back to the vehicle (or the driver out of it).
	protected static void SplitGroups(IEntity vehicle, notnull array<IEntity> leaving)
	{
		array<AIGroup> crewGroups = {};
		array<BaseCompartmentSlot> seats = {};
		GetSeats(vehicle, seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			IEntity member = seat.GetOccupant();
			if (!member || KindOf(seat) == SEAT_CARGO)
				continue;

			AIAgent crewAgent = AgentOf(member);
			if (!crewAgent || !crewAgent.GetParentGroup())
				continue;

			// The whole crew leaves: it keeps its group, but not the route of the vehicle.
			if (AllLeave(crewAgent.GetParentGroup(), leaving))
				ForgetRoute(crewAgent.GetParentGroup());
			else
				crewGroups.Insert(crewAgent.GetParentGroup());
		}

		map<AIGroup, SCR_AIGroup> split = new map<AIGroup, SCR_AIGroup>();
		foreach (IEntity unit : leaving)
		{
			if (!unit)
				continue;

			AIAgent agent = AgentOf(unit);
			if (!agent)
				continue;

			AIGroup old = agent.GetParentGroup();
			if (old && crewGroups.Find(old) < 0)
				continue;

			SCR_AIGroup fresh;
			if (!split.Find(old, fresh))
			{
				fresh = EDN_Scenario.NewGroupFor(unit);
				if (!fresh)
					return;
				split.Insert(old, fresh);
			}
			if (old)
				old.RemoveAgent(agent);
			fresh.AddAgentFromControlledEntity(unit);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AllLeave(AIGroup group, notnull array<IEntity> leaving)
	{
		array<AIAgent> agents = {};
		group.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			IEntity unit = agent.GetControlledEntity();
			if (unit && IsAlive(unit) && !leaving.Contains(unit))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ForgetRoute(AIGroup group)
	{
		array<AIWaypoint> route = {};
		group.GetWaypoints(route);
		foreach (AIWaypoint waypoint : route)
		{
			group.RemoveWaypoint(waypoint);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The mission maker ordered it: the action belongs to a Get In / Get Out waypoint.
	static bool IsOrdered(SCR_AIActivityBase activity)
	{
		return activity && SCR_BoardingWaypoint.Cast(activity.m_RelatedWaypoint);
	}

	//------------------------------------------------------------------------------------------------
	static void FailAction(SCR_AIActionBase action)
	{
		if (action)
			action.Fail();
	}
}

//------------------------------------------------------------------------------------------------
// The one behaviour that takes an AI out of a vehicle.
modded class SCR_AIGetOutVehicle
{
	override float CustomEvaluate()
	{
		if (m_Utility && !EDN_Crew.IsOrdered(SCR_AIActivityBase.Cast(GetRelatedGroupActivity())) && EDN_Crew.MustStay(m_Utility.m_OwnerEntity))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
// A failed "get in" throws the soldier out of the vehicle he already sits in.
modded class SCR_AIGetInVehicle
{
	override void OnActionFailed()
	{
		BaseCompartmentSlot slot = m_CompartmentToGetIn.m_Value;
		if (slot && m_Utility && EDN_Crew.MustStay(m_Utility.m_OwnerEntity))
		{
			slot.SetCompartmentAccessible(true);
			slot.SetReserved(null);
			m_CompartmentToGetIn.m_Value = null;
		}
		super.OnActionFailed();
	}
}

//------------------------------------------------------------------------------------------------
// Gunner without a line of fire: he keeps the gun instead of leaving it and coming back.
modded class SCR_AICombatComponent
{
	override void TryAddDismountTurretActions(vector targetPos, bool addGetOut = true, bool addGetIn = true, float dangerLookPriority = 0)
	{
		if (m_Utility && EDN_Crew.MustStay(m_Utility.m_OwnerEntity))
		{
			if (dangerLookPriority > 0)
				m_Utility.m_LookAction.LookAt(targetPos, dangerLookPriority);
			return;
		}
		super.TryAddDismountTurretActions(targetPos, addGetOut, addGetIn, dangerLookPriority);
	}
}

//------------------------------------------------------------------------------------------------
// Things done on foot (investigate, heal, pick up...) are dropped instead of leaving the vehicle for them.
modded class SCR_AIUtilityComponent
{
	override void WrapBehaviorOutsideOfVehicle(SCR_AIActionBase action)
	{
		if (action && EDN_Crew.MustStay(m_OwnerEntity))
		{
			action.SetPriority(0);
			GetGame().GetCallqueue().CallLater(EDN_Crew.FailAction, 200, false, action);
			return;
		}
		super.WrapBehaviorOutsideOfVehicle(action);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_AITargetReaction_RetreatFromEnemy
{
	override void PerformReaction(notnull SCR_AIUtilityComponent utility, notnull SCR_AIThreatSystem threatSystem, BaseTarget baseTarget, vector lastSeenPosition)
	{
		if (EDN_Crew.MustStay(utility.m_OwnerEntity))
			return;
		super.PerformReaction(utility, threatSystem, baseTarget, lastSeenPosition);
	}
}

//------------------------------------------------------------------------------------------------
// In contact the group of a vehicle stops to fight. A crew that follows its orders drives on; the gunner still fires.
modded class SCR_AIVehicleCombatActivity
{
	override float CustomEvaluate()
	{
		float priority = super.CustomEvaluate();
		if (priority > 0 && EDN_Crew.KeepsDriving(m_Utility.m_Owner))
			return 0;
		return priority;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_AIAttackClusterActivity
{
	override float CustomEvaluate()
	{
		float priority = super.CustomEvaluate();
		if (priority > 0 && EDN_Crew.KeepsDriving(m_Utility.m_Owner))
			return 0;
		return priority;
	}
}
