// The hour of the mission. It is one more line of the scenario ("SKY;minutes;clock runs"), so undo, the
// saves and the other editors get it like any object. Without that line the hour of the map stays as it is.
//
// It is the same hour while editing and during the mission: START and STOP do not touch it. Only when a trigger
// changed the hour or the speed of time, STOP goes back to those of the mission.
//
// Only the machine that runs the game can set the hour; the game itself tells everybody else.

class EDN_Sky
{
	static const int NUMBER = 1999999999;		// see EDN_Board.NumberOf
	static const string HEAD = "SKY";
	static const int MAX_SPEED = 120;
	protected static const float REAL_DAY = 86400;
	protected static const int DAY = 1440;
	protected static const int NOON = 720;

	protected static bool s_bSet;
	protected static int s_iMinutes = NOON;
	protected static bool s_bRuns;
	protected static int s_iSpeed = 1;			// 6: an hour of the mission takes ten minutes

	protected static string s_sDone;			// server: what was set last
	protected static bool s_bKnown;				// server: the hour of the map was noted down
	protected static float s_fMapHour;
	protected static bool s_bMapRuns;
	protected static float s_fMapDay;
	protected static bool s_bTouched;			// server: a trigger changed the hour or the speed
	protected static float s_fWait;

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		s_bSet = false;
		s_iMinutes = NOON;
		s_bRuns = false;
		s_iSpeed = 1;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		Clear();
		s_sDone = string.Empty;
		s_bKnown = false;
		s_fWait = 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsSet()
	{
		return s_bSet;
	}

	//------------------------------------------------------------------------------------------------
	static bool Runs()
	{
		return s_bRuns;
	}

	//------------------------------------------------------------------------------------------------
	// "06:45"; the hour of now when the clock runs.
	static string Text()
	{
		int now = s_iMinutes;
		if (s_bRuns)
			now = Now();
		int hours = now / 60;
		int minutes = now - hours * 60;
		return hours.ToString(2) + ":" + minutes.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	static void Set(int minutes)
	{
		while (minutes < 0)
		{
			minutes += DAY;
		}
		while (minutes >= DAY)
		{
			minutes -= DAY;
		}
		s_bSet = true;
		s_iMinutes = minutes;
	}

	//------------------------------------------------------------------------------------------------
	// The first step starts from the hour that is on screen.
	static void Move(int delta)
	{
		int from = s_iMinutes;
		if (!s_bSet || s_bRuns)
			from = Math.Round(Now() / 15.0) * 15;
		Set(from + delta);
	}

	//------------------------------------------------------------------------------------------------
	// Minutes after midnight on the clock of the world.
	protected static int Now()
	{
		TimeAndWeatherManagerEntity manager = Manager();
		if (!manager)
			return s_iMinutes;

		int now = Math.Floor(manager.GetTimeOfTheDay() * 60 + 0.01);
		if (now >= DAY)
			now -= DAY;
		return now;
	}

	//------------------------------------------------------------------------------------------------
	// A clock that is stopped stays at the hour it shows.
	static void ToggleRuns()
	{
		if (s_bRuns)
			Set(Now());
		s_bRuns = !s_bRuns;
	}

	//------------------------------------------------------------------------------------------------
	static int Speed()
	{
		return s_iSpeed;
	}

	//------------------------------------------------------------------------------------------------
	static void SetSpeed(int speed)
	{
		if (s_bRuns)
			Set(Now());
		s_iSpeed = Math.ClampInt(speed, 1, MAX_SPEED);
		s_bRuns = true;
	}

	//------------------------------------------------------------------------------------------------
	// x1, x2, x6, x12, x24, x60, and x1 again.
	static int NextSpeed(int speed)
	{
		array<int> speeds = {1, 2, 6, 12, 24, 60};
		foreach (int candidate : speeds)
		{
			if (candidate > speed)
				return candidate;
		}
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	// A trigger changes the hour or the speed of time (see EDN_Item). It is no change of the mission: nothing of it is
	// saved, and EndRun takes it back.
	static void FromTrigger(int hour, int minutes, int clock)
	{
		TimeAndWeatherManagerEntity manager = Manager();
		if (!manager || !Replication.IsServer() || (hour == 0 && clock == 0))
			return;

		if (clock != 0)
			manager.SetIsDayAutoAdvanced(clock > 0);
		if (clock > 0)
			manager.SetDayDuration(REAL_DAY / clock);
		if (hour == 2)
			minutes += Now();
		while (minutes >= DAY)
		{
			minutes -= DAY;
		}
		if (hour != 0)
			manager.SetTimeOfTheDay(minutes / 60.0, true);
		s_bTouched = true;
		Print(string.Format("[EDEN] Sky: a trigger changed it (hour %1, %2 minutes, speed %3)", hour, minutes, clock), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void EndRun()
	{
		if (s_bTouched)
			s_sDone = "trigger";
		s_bTouched = false;
	}

	//------------------------------------------------------------------------------------------------
	// Shortly after sunrise and shortly before sunset of the date of the map.
	static int Dawn()
	{
		float hour = 6;
		TimeAndWeatherManagerEntity manager = Manager();
		if (manager && !manager.GetSunriseHour(hour))
			hour = 6;
		return Math.Round(hour * 60) + 10;
	}

	//------------------------------------------------------------------------------------------------
	static int Dusk()
	{
		float hour = 19;
		TimeAndWeatherManagerEntity manager = Manager();
		if (manager && !manager.GetSunsetHour(hour))
			hour = 19;
		return Math.Round(hour * 60) - 10;
	}

	//------------------------------------------------------------------------------------------------
	protected static TimeAndWeatherManagerEntity Manager()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return null;
		return world.GetTimeAndWeatherManager();
	}

	//------------------------------------------------------------------------------------------------
	// Text of the scenario
	//------------------------------------------------------------------------------------------------
	static void Save(notnull array<string> lines)
	{
		if (!s_bSet)
			return;

		int runs = 0;
		if (s_bRuns)
			runs = 1;
		lines.Insert(string.Format("%1;%2;%3;%4", HEAD, s_iMinutes, runs, s_iSpeed));
	}

	//------------------------------------------------------------------------------------------------
	// True when the line was ours.
	static bool Load(notnull array<string> parts)
	{
		if (parts.IsEmpty() || parts[0] != HEAD)
			return false;
		if (parts.Count() < 3)
			return true;

		Set(parts[1].ToInt());
		s_bRuns = parts[2] == "1";
		s_iSpeed = 1;
		if (parts.Count() > 3)
			s_iSpeed = Math.ClampInt(parts[3].ToInt(), 1, MAX_SPEED);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server, every frame: the hour is only set when something about it changed, never at START or STOP.
	static void Update(float timeSlice)
	{
		s_fWait += timeSlice;
		if (s_fWait < 0.3 || !Replication.IsServer())
			return;

		s_fWait = 0;
		TimeAndWeatherManagerEntity manager = Manager();
		if (!manager)
			return;

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!s_bKnown)
		{
			s_bKnown = true;
			s_fMapHour = manager.GetTimeOfTheDay();
			s_bMapRuns = manager.GetIsDayAutoAdvanced();
			s_fMapDay = manager.GetDayDuration();
		}

		// A dedicated server has no scenario of its own while the others edit, only its text.
		if (!EDN_Scenario.IsPlaying() && mode && mode.IsHeadless())
		{
			if (mode.IsStarting())
				return;

			Clear();
			array<string> parts = {};
			EDN_Team.Board().Line(NUMBER).Split(";", parts, false);
			Load(parts);
		}

		if (!s_bSet)
		{
			if (s_sDone.IsEmpty())
				return;

			s_sDone = string.Empty;
			manager.SetTimeOfTheDay(s_fMapHour, true);
			manager.SetIsDayAutoAdvanced(s_bMapRuns);
			manager.SetDayDuration(s_fMapDay);
			Print("[EDEN] Sky: the hour of the map", LogLevel.NORMAL);
			return;
		}

		string wanted = string.Format("%1;%2;%3", s_iMinutes, s_bRuns, s_iSpeed);
		if (wanted == s_sDone)
			return;

		s_sDone = wanted;
		manager.SetIsDayAutoAdvanced(s_bRuns);
		manager.SetDayDuration(REAL_DAY / s_iSpeed);
		manager.SetTimeOfTheDay(s_iMinutes / 60.0, true);
		Print(string.Format("[EDEN] Sky: %1 minutes after midnight, the clock runs: %2, speed %3", s_iMinutes, s_bRuns, s_iSpeed), LogLevel.NORMAL);
	}
}
