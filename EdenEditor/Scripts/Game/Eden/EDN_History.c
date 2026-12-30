// Undo / redo. Every step holds the objects that one action of this editor changed, as text (the format of the saves),
// so any action can be undone without knowing about it here. The steps of the other editors are not in the list.

class EDN_Step
{
	ref array<ref EDN_Change> m_aChanges = {};
}

class EDN_History
{
	protected static const int MAX_STEPS = 40;

	protected static ref array<ref EDN_Step> s_aUndo = {};
	protected static ref array<ref EDN_Step> s_aRedo = {};
	protected static ref EDN_Board s_Start;		// the mission when it was started
	protected static ref EDN_Step s_Run;		// what this editor changed since then

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aUndo.Clear();
		s_aRedo.Clear();
		s_Start = null;
		s_Run = null;
	}

	//------------------------------------------------------------------------------------------------
	static void Add(notnull array<ref EDN_Change> changes)
	{
		if (EDN_Scenario.IsPlaying())
		{
			AddToRun(changes);
			return;
		}

		EDN_Step step = new EDN_Step();
		foreach (EDN_Change change : changes)
		{
			step.m_aChanges.Insert(change);
		}
		s_aUndo.Insert(step);
		s_aRedo.Clear();
		if (s_aUndo.Count() > MAX_STEPS)
			s_aUndo.RemoveOrdered(0);
	}

	//------------------------------------------------------------------------------------------------
	// During the mission everything becomes one step: from the first state of each object to the last one.
	protected static void AddToRun(notnull array<ref EDN_Change> changes)
	{
		if (!s_Run)
			s_Run = new EDN_Step();

		foreach (EDN_Change change : changes)
		{
			EDN_Change same;
			foreach (EDN_Change old : s_Run.m_aChanges)
			{
				if (old.m_iId == change.m_iId)
					same = old;
			}
			if (!same)
			{
				s_Run.m_aChanges.Insert(change);
				continue;
			}
			same.m_sAfter = change.m_sAfter;
			same.m_iPrevAfter = change.m_iPrevAfter;
			if (same.m_sAfter == same.m_sBefore)
				s_Run.m_aChanges.RemoveItemOrdered(same);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The mission starts: a change of a moment ago belongs to it.
	static void Commit()
	{
		s_Run = null;
		if (EDN_Team.NoScreen())
			return;

		EDN_Live.Flush();
		s_Start = new EDN_Board();
		s_Start.Copy(EDN_Live.Known());
	}

	//------------------------------------------------------------------------------------------------
	// Somebody changed the mission in the moment that it started: it belongs to the mission too.
	static void AddToStart(notnull array<ref EDN_Change> changes)
	{
		if (s_Start)
			s_Start.Apply(changes);
	}

	//------------------------------------------------------------------------------------------------
	// The mission is over: what was changed while it ran goes away. REDO brings back what this editor changed.
	// False when nothing was changed.
	static bool Revert()
	{
		ref EDN_Step run = s_Run;
		ref EDN_Board start = s_Start;
		s_Run = null;
		s_Start = null;
		if (!start || EDN_Team.NoScreen())
			return false;

		KeepSky(run, start);
		if (run && !run.m_aChanges.IsEmpty())
		{
			s_aRedo.Clear();
			s_aRedo.Insert(run);
		}

		array<ref EDN_Change> changes = {};
		EDN_Board.Diff(EDN_Live.Known(), start, changes);
		if (changes.IsEmpty())
			return false;

		array<string> lines = {};
		start.GetLines(lines);
		EDN_Scenario.Restore(lines);
		EDN_Live.Adopt();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The hour is the same while editing and during the mission: STOP leaves the one that was set last. For the editor
	// who changed it, it is a step like any other.
	protected static void KeepSky(EDN_Step run, notnull EDN_Board start)
	{
		start.Put(EDN_Sky.NUMBER, EDN_Live.Known().Line(EDN_Sky.NUMBER), EDN_Board.FIRST);
		if (!run)
			return;

		foreach (EDN_Change change : run.m_aChanges)
		{
			if (change.m_iId != EDN_Sky.NUMBER)
				continue;

			EDN_Step step = new EDN_Step();
			step.m_aChanges.Insert(change);
			s_aUndo.Insert(step);
			run.m_aChanges.RemoveItemOrdered(change);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	static bool CanUndo()
	{
		return !s_aUndo.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	static bool CanRedo()
	{
		return !s_aRedo.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	static string Undo()
	{
		if (EDN_Scenario.IsPlaying())
			return "The mission is running: press STOP to edit.";

		EDN_Live.Flush();
		if (!CanUndo())
			return "Nothing to undo.";

		ref EDN_Step step = s_aUndo[s_aUndo.Count() - 1];
		s_aUndo.RemoveOrdered(s_aUndo.Count() - 1);
		s_aRedo.Insert(step);
		if (Go(step, true) > 0)
			return "Undone, except what somebody else changed after you.";
		return "Undone.";
	}

	//------------------------------------------------------------------------------------------------
	static string Redo()
	{
		if (EDN_Scenario.IsPlaying())
			return "The mission is running: press STOP to edit.";

		// A change of a moment ago ends the list of what can be done again.
		EDN_Live.Flush();
		if (!CanRedo())
			return "Nothing to redo.";

		ref EDN_Step step = s_aRedo[s_aRedo.Count() - 1];
		s_aRedo.RemoveOrdered(s_aRedo.Count() - 1);
		s_aUndo.Insert(step);
		if (Go(step, false) > 0)
			return "Redone, except what somebody else changed.";
		return "Redone.";
	}

	//------------------------------------------------------------------------------------------------
	// Applies a step backwards or forwards. Returns how many objects stay as they are because another editor changed
	// them in the meantime, or has them selected now.
	protected static int Go(notnull EDN_Step step, bool back)
	{
		int skipped = 0;
		array<ref EDN_Change> todo = {};
		foreach (EDN_Change change : step.m_aChanges)
		{
			EDN_Change wanted = new EDN_Change();
			wanted.m_iId = change.m_iId;
			wanted.m_sBefore = change.m_sBefore;
			wanted.m_sAfter = change.m_sAfter;
			wanted.m_iPrevAfter = change.m_iPrevAfter;
			if (back)
			{
				wanted.m_sBefore = change.m_sAfter;
				wanted.m_sAfter = change.m_sBefore;
				wanted.m_iPrevAfter = change.m_iPrevBefore;
			}

			if (EDN_Live.Known().Line(change.m_iId) != wanted.m_sBefore || EDN_Team.IsHeld(change.m_iId))
			{
				skipped++;
				continue;
			}
			todo.Insert(wanted);
		}

		EDN_Live.ApplyOwn(todo);
		foreach (EDN_Change done : todo)
		{
			string line = EDN_Live.Known().Line(done.m_iId);
			if (line != done.m_sAfter && !line.IsEmpty())
				Rename(done.m_iId, done.m_sAfter, line);
		}
		return skipped;
	}

	//------------------------------------------------------------------------------------------------
	// The numbers may be written slightly differently after reading them.
	protected static void Rename(int id, string old, string line)
	{
		array<ref EDN_Step> steps = {};
		foreach (EDN_Step undo : s_aUndo)
		{
			steps.Insert(undo);
		}
		foreach (EDN_Step redo : s_aRedo)
		{
			steps.Insert(redo);
		}
		foreach (EDN_Step step : steps)
		{
			foreach (EDN_Change change : step.m_aChanges)
			{
				if (change.m_iId != id)
					continue;
				if (change.m_sBefore == old)
					change.m_sBefore = line;
				if (change.m_sAfter == old)
					change.m_sAfter = line;
			}
		}
	}
}
