// Effects placed in the scenario (smoke, flare, artillery, explosion) plus the "scenario start" rules of
// single units and vehicles (dead units, locked vehicles). Triggers launch effects by id; every effect
// can also be fired by hand from the editor to test it.

// One source of smoke. Smoke that lasts is lit again every time the grenade burns out.
class EDN_Smoke
{
	int m_iId;				// effect item it belongs to, negative = none
	int m_iKind;
	vector m_vPos;
	bool m_bLasts;
	int m_iSeconds;			// how long it has been burning
	EntityID m_Entity;		// an id, not a pointer: the engine deletes a stopped smoke by itself
}

class EDN_Effects
{
	protected static ref array<EntityID> s_aSpawned = {};
	protected static ref array<ref EDN_Smoke> s_aSmoke = {};	// the smoke this machine shows
	protected static ref array<ref EDN_Smoke> s_aBurning = {};	// server: smoke that lasts, for players who join late
	protected static int s_iLoose = -1;		// numbers of smoke that belongs to no effect item
	protected static float s_fSmoke;
	protected static const int BURN_SECONDS = 60;

	//------------------------------------------------------------------------------------------------
	static int KindCount()
	{
		return 9;
	}

	//------------------------------------------------------------------------------------------------
	static string KindName(int kind)
	{
		switch (kind)
		{
			case 0: return "Smoke (white)";
			case 1: return "Smoke (red)";
			case 2: return "Smoke (green)";
			case 3: return "Smoke (yellow)";
			case 4: return "Smoke (purple)";
			case 5: return "Artillery strike";
			case 6: return "Smoke screen (shells)";
			case 7: return "Flare";
			case 8: return "Explosion";
		}
		return "Effect";
	}

	//------------------------------------------------------------------------------------------------
	// Shell barrages are spread over an area; the others happen at one point.
	static bool IsBarrage(int kind)
	{
		return kind == 5 || kind == 6;
	}

	//------------------------------------------------------------------------------------------------
	protected static string KindPrefab(int kind)
	{
		switch (kind)
		{
			case 0: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_White.et";
			case 1: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_Red.et";
			case 2: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_Green.et";
			case 3: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_Yellow.et";
			case 4: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_Purple.et";
			case 5: return "Prefabs/Weapons/Warheads/Explosions/Explosion_Tnt_Large.et";
			case 6: return "Prefabs/Editor/EffectsModuleEntities/EffectModule_Particle_Smoke_White.et";
			case 7: return "Prefabs/Weapons/Ammo/FlareEffect_82mm_S832S_White_EffectModule.et";
		}
		return "Prefabs/Weapons/Warheads/Explosions/Explosion_Tnt_Large.et";
	}

	//------------------------------------------------------------------------------------------------
	// The module prefab alone shows white smoke on a copy that is not the authority, so the colour is set explicitly.
	protected static string SmokeParticle(int kind)
	{
		switch (kind)
		{
			case 0: return "Particles/Weapon/Smoke_grenade_M714_White.ptc";
			case 1: return "Particles/Weapon/Smoke_grenade_M18_Red.ptc";
			case 2: return "Particles/Weapon/Smoke_grenade_M18_Green.ptc";
			case 3: return "Particles/Weapon/Smoke_grenade_M18_Yellow.ptc";
			case 4: return "Particles/Weapon/Smoke_grenade_M18_Purple.ptc";
			case 6: return "Particles/Weapon/Smoke_grenade_M714_White.ptc";
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	// Sphere colour of the effect marker in the editor.
	static int KindColor(int kind)
	{
		switch (kind)
		{
			case 1: return ARGB(255, 255, 70, 70);
			case 2: return ARGB(255, 70, 230, 90);
			case 3: return ARGB(255, 255, 230, 60);
			case 4: return ARGB(255, 190, 90, 255);
			case 5: return ARGB(255, 255, 120, 20);
			case 7: return ARGB(255, 255, 255, 190);
			case 8: return ARGB(255, 255, 60, 20);
		}
		return ARGB(255, 235, 235, 235);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SpawnAt(string path, vector pos, int kind, int id = 0, bool lasts = false)
	{
		// Smoke is only a particle the players look at: the server tells the clients and spawns nothing itself.
		if (!SmokeParticle(kind).IsEmpty())
		{
			if (id == 0)
				id = s_iLoose--;
			if (lasts)
			{
				EDN_Smoke burning = new EDN_Smoke();
				burning.m_iId = id;
				burning.m_iKind = kind;
				burning.m_vPos = pos;
				s_aBurning.Insert(burning);
			}
			EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
			if (mode)
				mode.PlaySmoke(id, kind, pos, lasts);
			else
				StartSmoke(id, kind, pos, lasts);
			return;
		}

		ResourceName name = EDN_Scenario.Resolve(path);
		if (name.IsEmpty())
			return;

		Resource res = Resource.Load(name);
		if (!res || !res.IsValid())
			return;

		pos[1] = Math.Max(GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]), 0) + 0.2;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = pos;
		Math3D.MatrixCopy(mat, params.Transform);

		// The editor of a dedicated server only previews: its copy stays on that client.
		IEntity entity;
		if (Replication.IsServer())
			entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		else
			entity = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);

		Print(string.Format("[EDEN] Effect spawned %1 at %2 -> %3", path, pos, entity), LogLevel.NORMAL);
		if (!entity)
			return;

		s_aSpawned.Insert(entity.GetID());
	}

	//------------------------------------------------------------------------------------------------
	// Every machine with a screen makes its own smoke (a dedicated server never does).
	static void StartSmoke(int id, int kind, vector pos, bool lasts)
	{
		if (System.IsConsoleApp())
			return;

		EndSmoke(id);
		EDN_Smoke smoke = new EDN_Smoke();
		smoke.m_iId = id;
		smoke.m_iKind = kind;
		smoke.m_vPos = pos;
		smoke.m_bLasts = lasts;
		s_aSmoke.Insert(smoke);
		Light(smoke);
	}

	//------------------------------------------------------------------------------------------------
	// Every frame on every machine with a screen.
	static void Update(float timeSlice)
	{
		s_fSmoke += timeSlice;
		if (s_fSmoke < 1)
			return;

		s_fSmoke = 0;
		for (int i = s_aSmoke.Count() - 1; i >= 0; i--)
		{
			// The particles go on for minutes: a grenade is over after one.
			s_aSmoke[i].m_iSeconds++;
			if (!s_aSmoke[i].m_bLasts && s_aSmoke[i].m_iSeconds >= BURN_SECONDS)
			{
				EndSmoke(s_aSmoke[i].m_iId);
				continue;
			}
			if (GetGame().GetWorld().FindEntityByID(s_aSmoke[i].m_Entity))
				continue;
			if (s_aSmoke[i].m_bLasts)
				Light(s_aSmoke[i]);
			else
				s_aSmoke.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Light(EDN_Smoke smoke)
	{
		int kind = smoke.m_iKind;
		vector pos = smoke.m_vPos;
		ResourceName name = EDN_Scenario.Resolve(KindPrefab(kind));
		if (name.IsEmpty())
			return;

		Resource res = Resource.Load(name);
		if (!res || !res.IsValid())
			return;

		pos[1] = Math.Max(GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]), 0) + 0.2;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = pos;
		Math3D.MatrixCopy(mat, params.Transform);

		IEntity entity = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);
		Print(string.Format("[EDEN] Smoke %1 of kind %2 at %3 -> %4", smoke.m_iId, kind, pos, entity), LogLevel.NORMAL);
		ParticleEffectEntity particle = ParticleEffectEntity.Cast(entity);
		if (!particle)
		{
			if (entity)
				s_aSpawned.Insert(entity.GetID());
			return;
		}

		particle.SetEffectPath(SmokeParticle(kind));
		particle.SetDeleteWhenStopped(true);
		particle.Play();
		smoke.m_Entity = particle.GetID();
	}

	//------------------------------------------------------------------------------------------------
	// Stop() on a smoke crashes the game natively, so the entity is only hidden and parked.
	static void ClearSmokeLocal()
	{
		foreach (EDN_Smoke smoke : s_aSmoke)
		{
			IEntity entity = GetGame().GetWorld().FindEntityByID(smoke.m_Entity);
			if (entity)
				EDN_Scenario.DeleteEntity(entity);
		}
		s_aSmoke.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void EndSmoke(int id)
	{
		for (int i = s_aSmoke.Count() - 1; i >= 0; i--)
		{
			if (s_aSmoke[i].m_iId != id)
				continue;

			IEntity entity = GetGame().GetWorld().FindEntityByID(s_aSmoke[i].m_Entity);
			if (entity)
				EDN_Scenario.DeleteEntity(entity);
			s_aSmoke.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server: a player who joined while the mission runs sees the smoke that is there.
	static void TellLate(int playerId)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!pc || pc == GetGame().GetPlayerController())
			return;

		foreach (EDN_Smoke burning : s_aBurning)
		{
			pc.EDN_SendSmoke(burning.m_iId, burning.m_iKind, burning.m_vPos);
		}
	}

	//------------------------------------------------------------------------------------------------
	// A single white smoke, for the smoke cover waypoint.
	static void Puff(vector pos)
	{
		SpawnAt(string.Empty, pos, 0);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsSmoke(int kind)
	{
		return kind >= 0 && kind <= 4;
	}

	//------------------------------------------------------------------------------------------------
	// An effect starts with the mission when nothing else launches it.
	static bool StartsAlone(EDN_Item fx)
	{
		if (fx.m_iCat != EDN_ECat.EFFECT || fx.m_iActivation != 0)
			return false;

		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item trigger = EDN_Scenario.Get(i);
			if (trigger.m_iCat == EDN_ECat.TRIGGER && trigger.m_aFx.Find(fx.m_iId) >= 0)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server: placed or changed while the mission runs. Shells and explosions wait for FIRE NOW or a trigger, so that
	// nothing blows up while it is being placed.
	static void Changed(EDN_Item fx)
	{
		Forget(fx.m_iId);
		if (StartsAlone(fx) && (IsSmoke(fx.m_iFx) || fx.m_iFx == 7))
			Launch(fx);
	}

	//------------------------------------------------------------------------------------------------
	static void Forget(int id)
	{
		for (int i = s_aBurning.Count() - 1; i >= 0; i--)
		{
			if (s_aBurning[i].m_iId == id)
				s_aBurning.RemoveOrdered(i);
		}
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode)
			mode.EndSmoke(id);
	}

	//------------------------------------------------------------------------------------------------
	// Runs one effect item (a trigger, or FIRE NOW in the quick menu).
	static void Launch(EDN_Item fx)
	{
		if (!fx || fx.m_iCat != EDN_ECat.EFFECT)
			return;

		// The mission runs on the server: it has to fire there, for everybody.
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode && mode.IsRemoteEditor() && EDN_Scenario.IsPlaying())
		{
			mode.AskServer(EDN_ECmd.FIRE, fx.m_iId);
			return;
		}

		string path = KindPrefab(fx.m_iFx);
		if (!EDN_Scenario.IsPlaying() && path.Contains("Explosion"))
		{
			EDN_Interact.SetStatus("Explosions and artillery fire only while the mission runs (START).");
			return;
		}

		if (!IsBarrage(fx.m_iFx))
		{
			SpawnAt(path, fx.m_vPos, fx.m_iFx, fx.m_iId, EDN_Scenario.IsPlaying() && fx.m_fDelay == 0 && IsSmoke(fx.m_iFx));
			return;
		}

		int shells = Math.ClampInt(fx.m_iCount, 1, 40);
		int delay = 0;
		for (int i = 0; i < shells; i++)
		{
			float angle = Math.RandomFloat(0, Math.PI2);
			float dist = Math.Sqrt(Math.RandomFloat(0, 1)) * fx.m_fRadius;
			vector pos = fx.m_vPos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
			delay += Math.RandomInt(600, 2200);
			GetGame().GetCallqueue().CallLater(SpawnAt, delay, false, path, pos, fx.m_iFx, 0, false);
		}
		Print(string.Format("[EDEN] Effect %1: %2 shells over %3 ms", KindName(fx.m_iFx), shells, delay), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Removes what the effects left behind and stops barrages that are still coming.
	static void Cleanup()
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode && mode.IsRemoteEditor() && EDN_Scenario.IsPlaying())
		{
			mode.AskServer(EDN_ECmd.CLEARFX, 0);
			return;
		}

		GetGame().GetCallqueue().Remove(SpawnAt);
		s_aBurning.Clear();
		if (mode)
			mode.ClearSmoke();
		else
			ClearSmokeLocal();

		foreach (EntityID spawnedId : s_aSpawned)
		{
			IEntity entity = GetGame().GetWorld().FindEntityByID(spawnedId);
			if (entity)
				EDN_Scenario.DeleteEntity(entity);
		}
		s_aSpawned.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void KillUnit(IEntity unit)
	{
		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(unit.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!damage)
			return;

		damage.EnableDamageHandling(true);
		damage.Kill(Instigator.CreateInstigator(null));
		if (!damage.IsDestroyed())
			damage.SetHealthScaled(0);
		Print(string.Format("[EDEN] Dead soldier %1: destroyed=%2", unit, damage.IsDestroyed()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Nobody can get into the vehicle (crew already inside stays).
	static void LockVehicle(IEntity vehicle)
	{
		int locked = 0;
		SCR_BaseLockComponent lock = SCR_BaseLockComponent.Cast(vehicle.FindComponent(SCR_BaseLockComponent));
		if (lock)
			lock.SetLocked(true);

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (manager)
		{
			array<BaseCompartmentSlot> slots = {};
			manager.GetCompartments(slots);
			foreach (BaseCompartmentSlot slot : slots)
			{
				slot.SetCompartmentAccessible(false);
				locked++;
			}
		}
		Print(string.Format("[EDEN] Vehicle %1 locked (lock component %2, %3 compartments)", vehicle, lock != null, locked), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void UnlockVehicle(IEntity vehicle)
	{
		SCR_BaseLockComponent lock = SCR_BaseLockComponent.Cast(vehicle.FindComponent(SCR_BaseLockComponent));
		if (lock)
			lock.SetLocked(false);

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return;

		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			slot.SetCompartmentAccessible(true);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void OnPlay()
	{
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (!item.m_Entity)
				continue;

			if (item.m_iCat == EDN_ECat.UNIT && item.m_bDead)
				KillUnit(item.m_Entity);
			else if (item.m_iCat == EDN_ECat.VEHICLE && item.m_bLocked)
				LockVehicle(item.m_Entity);
		}
		EDN_Markers.OnPlay();
		for (int e = 0; e < EDN_Scenario.Count(); e++)
		{
			if (StartsAlone(EDN_Scenario.Get(e)))
				Launch(EDN_Scenario.Get(e));
		}
	}

	//------------------------------------------------------------------------------------------------
	static void OnStop()
	{
		Cleanup();
		EDN_Markers.OnStop();
	}
}
