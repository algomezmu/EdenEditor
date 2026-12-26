// A trigger orders units to get into a vehicle: they walk to it and get in, and the vehicle waits for them.

class EDN_BoardJob
{
	int m_iVehicle;							// item id of the vehicle
	IEntity m_Vehicle;
	float m_fTime;
	ref array<IEntity> m_aUnits = {};
	ref array<float> m_aNear = {};			// seconds each one has been standing next to the vehicle
	ref array<AIGroup> m_aGroups = {};
	ref array<AIWaypoint> m_aWaypoints = {};
}

class EDN_Boarding
{
	protected static const ResourceName WAYPOINT = "Prefabs/AI/Waypoints/AIWaypoint_GetInSelected.et";
	protected static const float NEAR = 9;			// metres from the vehicle
	protected static const float PATIENCE = 14;		// seconds next to it before he is put into his seat
	protected static const float LIMIT = 240;		// the vehicle does not wait longer than this

	protected static ref array<ref EDN_BoardJob> s_aJobs = {};
	protected static float s_fCheck;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aJobs.Clear();
		s_fCheck = 0;
	}

	//------------------------------------------------------------------------------------------------
	// The vehicle is waiting for somebody.
	static bool IsWaiting(IEntity vehicle)
	{
		foreach (EDN_BoardJob job : s_aJobs)
		{
			if (job.m_Vehicle == vehicle)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Returns how many soldiers were ordered to get in.
	static int Order(EDN_Item trigger)
	{
		EDN_Item vehicle = EDN_Scenario.Find(trigger.m_iBoardVehicle);
		if (trigger.m_aBoard.IsEmpty() || !vehicle || !vehicle.m_Entity || EDN_Scenario.IsDestroyed(vehicle))
			return 0;

		EDN_BoardJob job = new EDN_BoardJob();
		job.m_iVehicle = vehicle.m_iId;
		job.m_Vehicle = vehicle.m_Entity;
		bool passengers = true;
		foreach (int id : trigger.m_aBoard)
		{
			EDN_Item item = EDN_Scenario.Find(id);
			if (!item || !item.m_Entity || item.m_bDead)
				continue;

			array<IEntity> units = {};
			EDN_Scenario.GetUnits(item.m_Entity, units);
			foreach (IEntity unit : units)
			{
				if (!EDN_Crew.IsAlive(unit) || EntityUtils.IsPlayer(unit) || EDN_Crew.IsIn(unit, vehicle.m_Entity))
					continue;

				job.m_aUnits.Insert(unit);
				job.m_aNear.Insert(0);
				if (item.m_iSeat != EDN_Crew.SEAT_CARGO)
					passengers = false;
			}
		}

		if (job.m_aUnits.IsEmpty())
			return 0;

		EDN_Crew.Halt(vehicle.m_Entity, true);
		int count = job.m_aUnits.Count();
		int delay = 0;
		foreach (IEntity rider : job.m_aUnits)
		{
			EDN_Crew.Recall(rider);
			if (EDN_Crew.LeaveOther(rider))
				delay = 4000;
		}
		s_aJobs.Insert(job);
		GetGame().GetCallqueue().CallLater(Send, delay, false, job, passengers);
		Print(string.Format("[EDEN] %1 soldiers are ordered into vehicle %2", count, vehicle.m_iId), LogLevel.NORMAL);
		return count;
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
	// Gives each group the order. Soldiers whose group does not come along get a group of their own.
	protected static void Send(EDN_BoardJob job, bool passengers)
	{
		if (!job || s_aJobs.Find(job) < 0 || !job.m_Vehicle || !EDN_Scenario.IsPlaying())
			return;

		map<AIGroup, AIGroup> target = new map<AIGroup, AIGroup>();
		foreach (IEntity unit : job.m_aUnits)
		{
			if (!unit)
				continue;

			AIAgent agent = AgentOf(unit);
			if (!agent)
				continue;

			AIGroup old = agent.GetParentGroup();
			AIGroup group;
			if (!target.Find(old, group))
			{
				group = old;
				if (!old || !AllComing(old, job))
					group = EDN_Scenario.NewGroupFor(unit);
				if (!group)
					continue;
				target.Insert(old, group);
				job.m_aGroups.Insert(group);
			}

			if (group != old)
			{
				if (old)
					old.RemoveAgent(agent);
				SCR_AIGroup joined = SCR_AIGroup.Cast(group);
				if (joined)
					joined.AddAgentFromControlledEntity(unit);
			}
		}

		foreach (AIGroup sent : job.m_aGroups)
		{
			SCR_BoardingEntityWaypoint waypoint = SCR_BoardingEntityWaypoint.Cast(EDN_Scenario.SpawnRuntime(WAYPOINT, job.m_Vehicle.GetOrigin()));
			if (!waypoint)
				continue;

			waypoint.SetEntity(job.m_Vehicle);
			if (passengers)
				waypoint.SetAllowance(false, false, true);
			job.m_aWaypoints.Insert(waypoint);
			sent.AddWaypointAt(waypoint, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AllComing(AIGroup group, EDN_BoardJob job)
	{
		array<AIAgent> agents = {};
		group.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			IEntity member = agent.GetControlledEntity();
			if (member && EDN_Crew.IsAlive(member) && job.m_aUnits.Find(member) < 0)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Update(float timeSlice)
	{
		s_fCheck += timeSlice;
		if (s_fCheck < 1)
			return;

		float passed = s_fCheck;
		s_fCheck = 0;
		for (int i = s_aJobs.Count() - 1; i >= 0; i--)
		{
			if (Step(s_aJobs[i], passed))
				continue;

			ref EDN_BoardJob done = s_aJobs[i];
			s_aJobs.Remove(i);
			Finish(done);
		}
	}

	//------------------------------------------------------------------------------------------------
	// False when nobody is left to wait for.
	protected static bool Step(EDN_BoardJob job, float passed)
	{
		job.m_fTime += passed;
		if (!job.m_Vehicle || EDN_Scenario.IsDestroyed(EDN_Scenario.Find(job.m_iVehicle)) || job.m_fTime > LIMIT)
			return false;

		bool waiting;
		foreach (int i, IEntity unit : job.m_aUnits)
		{
			if (!unit || !EDN_Crew.IsAlive(unit) || EntityUtils.IsPlayer(unit) || EDN_Crew.IsIn(unit, job.m_Vehicle))
				continue;

			// Somebody who cannot get a seat stays outside.
			CompartmentAccessComponent access = EDN_Crew.AccessOf(unit);
			if (!access)
				continue;
			if (access.IsGettingIn() || EDN_Crew.IsOnItsWay(unit))
			{
				waiting = true;
				continue;
			}

			vector mins;
			vector maxs;
			job.m_Vehicle.GetWorldBounds(mins, maxs);
			float reach = NEAR + vector.Distance(mins, maxs) * 0.5;
			if (vector.Distance(unit.GetOrigin(), job.m_Vehicle.GetOrigin()) < reach)
				job.m_aNear[i] = job.m_aNear[i] + passed;

			BaseCompartmentSlot seat = EDN_Crew.FindSeat(job.m_Vehicle, EDN_Crew.SEAT_AUTO);
			if (job.m_aNear[i] < PATIENCE)
			{
				waiting = true;
				continue;
			}
			if (!seat)
				continue;

			// He stands next to it and does not find the way in (blocked door, combat): put him into the seat.
			waiting = true;
			EDN_Crew.Claim(seat, unit);
			access.GetInVehicle(seat.GetOwner(), seat, true, -1, ECloseDoorAfterActions.INVALID, true);
		}
		return waiting;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Finish(EDN_BoardJob job)
	{
		int inside;
		foreach (IEntity unit : job.m_aUnits)
		{
			if (unit && job.m_Vehicle && EDN_Crew.IsIn(unit, job.m_Vehicle))
				inside++;
		}
		Print(string.Format("[EDEN] Vehicle %1: %2 of %3 soldiers got in after %4 s", job.m_iVehicle, inside, job.m_aUnits.Count(), Math.Round(job.m_fTime)), LogLevel.NORMAL);

		foreach (int i, AIWaypoint waypoint : job.m_aWaypoints)
		{
			if (!waypoint)
				continue;
			if (i < job.m_aGroups.Count() && job.m_aGroups[i])
				job.m_aGroups[i].RemoveWaypoint(waypoint);
			EDN_Scenario.DeleteRuntime(waypoint);
		}

		if (job.m_Vehicle && !IsWaiting(job.m_Vehicle) && EDN_Scenario.IsPlaying())
			EDN_Crew.Halt(job.m_Vehicle, false);
	}
}
