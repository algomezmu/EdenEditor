// Slice 2: Eden-style EDIT / PLAY / STOP.
//   PLAY: snapshot everything a player placed in the editor, then unpause the game.
//   STOP: remove whatever exists now, respawn the snapshot, pause again (back to editing).
// Server-side logic. Pausing goes through the local editor's pause component (works for a listen
// server host and in Workbench; dedicated-server pause needs the editor owner, see MODLOG.md).

enum EDN_EScenarioState
{
	EDIT,
	PLAY
}

class EDN_EntityRecord
{
	ResourceName m_sPrefab;
	vector m_aTransform[4];
	int m_iAuthorID;
}

class EDN_ScenarioController
{
	protected static EDN_EScenarioState s_eState = EDN_EScenarioState.EDIT;
	protected static ref array<ref EDN_EntityRecord> s_aSnapshot = new array<ref EDN_EntityRecord>();

	static EDN_EScenarioState GetState()
	{
		return s_eState;
	}

	static int GetSnapshotCount()
	{
		return s_aSnapshot.Count();
	}

	//------------------------------------------------------------------------------------------------
	static string Play()
	{
		if (s_eState == EDN_EScenarioState.PLAY)
			return "Already playing. Use #edn_stop.";

		CaptureSnapshot();
		s_eState = EDN_EScenarioState.PLAY;
		SetPaused(false);

		string msg = string.Format("[EDEN] PLAY: snapshot of %1 entities taken", s_aSnapshot.Count());
		Print(msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	static string Stop()
	{
		if (s_eState == EDN_EScenarioState.EDIT)
			return "Already editing. Use #edn_play.";

		SetPaused(true);
		DeleteCapturedEntities();
		int restored = RestoreSnapshot();
		s_eState = EDN_EScenarioState.EDIT;

		string msg = string.Format("[EDEN] STOP: restored %1 of %2 entities", restored, s_aSnapshot.Count());
		Print(msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	// Only things a player placed in the editor (they have an author) and only simple root types.
	// Waypoints, triggers, groups' members are handled in later slices.
	protected static bool IsCapturable(SCR_EditableEntityComponent entity)
	{
		if (!entity || entity.GetAuthorUID().IsEmpty())
			return false;

		EEditableEntityType type = entity.GetEntityType();
		return type == EEditableEntityType.GENERIC
			|| type == EEditableEntityType.GROUP
			|| type == EEditableEntityType.CHARACTER
			|| type == EEditableEntityType.VEHICLE
			|| type == EEditableEntityType.ITEM;
	}

	//------------------------------------------------------------------------------------------------
	protected static void GetCapturable(out notnull array<SCR_EditableEntityComponent> result)
	{
		SCR_EditableEntityCore core = SCR_EditableEntityCore.Cast(SCR_EditableEntityCore.GetInstance(SCR_EditableEntityCore));
		if (!core)
			return;

		set<SCR_EditableEntityComponent> all = new set<SCR_EditableEntityComponent>();
		core.GetAllEntities(all, true, true);

		foreach (SCR_EditableEntityComponent entity : all)
		{
			if (IsCapturable(entity))
				result.Insert(entity);
		}
	}

	//------------------------------------------------------------------------------------------------
	// One text line per editor-placed entity, for the UI entity list.
	static int GetEntityLines(out notnull array<string> lines, int maxLines)
	{
		array<SCR_EditableEntityComponent> entities = {};
		GetCapturable(entities);

		foreach (SCR_EditableEntityComponent entity : entities)
		{
			if (lines.Count() >= maxLines)
				break;

			string name;
			SCR_UIInfo info = entity.GetInfo();
			if (info)
				name = info.GetName();
			if (name.IsEmpty())
				name = "Entity";

			vector pos;
			entity.GetPos(pos);
			lines.Insert(string.Format("%1  [%2, %3]", name, Math.Round(pos[0]), Math.Round(pos[2])));
		}

		return entities.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static void CaptureSnapshot()
	{
		s_aSnapshot.Clear();

		array<SCR_EditableEntityComponent> entities = {};
		GetCapturable(entities);

		foreach (SCR_EditableEntityComponent entity : entities)
		{
			ResourceName prefab = entity.GetPrefab();
			if (prefab.IsEmpty())
				continue;

			EDN_EntityRecord rec = new EDN_EntityRecord();
			rec.m_sPrefab = prefab;
			rec.m_iAuthorID = entity.GetAuthorPlayerID();

			vector transform[4];
			entity.GetTransform(transform);
			Math3D.MatrixCopy(transform, rec.m_aTransform);

			s_aSnapshot.Insert(rec);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteCapturedEntities()
	{
		array<SCR_EditableEntityComponent> entities = {};
		GetCapturable(entities);

		foreach (SCR_EditableEntityComponent entity : entities)
		{
			entity.Delete();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int RestoreSnapshot()
	{
		int restored = 0;
		BaseWorld world = GetGame().GetWorld();

		foreach (EDN_EntityRecord rec : s_aSnapshot)
		{
			Resource res = EDN_Names.Load(rec.m_sPrefab);
			if (!res || !res.IsValid())
				continue;

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixCopy(rec.m_aTransform, params.Transform);

			IEntity spawned = GetGame().SpawnEntityPrefab(res, world, params);
			if (!spawned)
				continue;

			// Keep the author so the next PLAY captures it again.
			SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.GetEditableEntity(spawned);
			if (editable)
				editable.SetAuthor(rec.m_iAuthorID);

			restored++;
		}

		return restored;
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetPaused(bool paused)
	{
		SCR_PauseGameTimeEditorComponent pause = SCR_PauseGameTimeEditorComponent.Cast(SCR_PauseGameTimeEditorComponent.GetInstance(SCR_PauseGameTimeEditorComponent));
		if (pause)
			pause.SetPause(paused);
		else
			Print("[EDEN] No local editor pause component; open the editor (Game Master) first.", LogLevel.WARNING);
	}
}
