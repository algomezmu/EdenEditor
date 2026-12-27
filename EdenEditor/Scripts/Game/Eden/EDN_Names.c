// Full names of prefabs: "Prefabs/x.et" -> "{GUID}Prefabs/x.et".
//
// Something spawned by its path alone looks right on the server, but the players connected to it can build it with
// other parts, and the game then throws them out ("RplCreationError: Number of items mismatch"). Outside Workbench,
// GetResourceName() gives back the path it was given, so the full names come from the resource database.
class EDN_Names
{
	protected static ref map<string, string> s_mFull;

	//------------------------------------------------------------------------------------------------
	static string Full(string name)
	{
		if (name.IsEmpty() || name.StartsWith("{"))
			return name;

		if (!s_mFull)
			Build();

		string full;
		if (s_mFull.Find(Key(name), full))
			return full;
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static Resource Load(string name)
	{
		return Resource.Load(Full(name));
	}

	//------------------------------------------------------------------------------------------------
	protected static string Key(string name)
	{
		string key = EDN_Palette.PathOf(name);
		key.ToLower();
		return key;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Build()
	{
		int begin = System.GetTickCount();
		s_mFull = new map<string, string>();
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.fileExtensions = {"et"};
		ResourceDatabase.SearchResources(filter, OnFile);
		Print(string.Format("[EDEN] Names: %1 prefabs in %2 ms", s_mFull.Count(), System.GetTickCount() - begin), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OnFile(ResourceName resource, string file = "")
	{
		string full = resource;
		if (full.StartsWith("{"))
			s_mFull.Set(Key(full), full);
	}
}
