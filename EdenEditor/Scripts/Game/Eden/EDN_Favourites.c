// Favourite and recently used entries of the CREATE panel, kept between sessions in the profile folder.

class EDN_Favourites
{
	protected static const string FILE = "$profile:EdenScenarios/favourites.txt";
	protected static const int MAX_RECENT = 40;

	protected static ref array<string> s_aFavourites = {};
	protected static ref array<string> s_aRecent = {};
	protected static bool s_bLoaded;

	//------------------------------------------------------------------------------------------------
	protected static void Load()
	{
		if (s_bLoaded)
			return;

		s_bLoaded = true;
		if (!FileIO.FileExists(FILE))
			return;

		FileHandle file = FileIO.OpenFile(FILE, FileMode.READ);
		if (!file)
			return;

		string line;
		while (file.ReadLine(line) >= 0)
		{
			if (line.Length() < 3)
				continue;
			string key = line.Substring(2, line.Length() - 2);
			if (line.StartsWith("F "))
				s_aFavourites.Insert(key);
			else if (line.StartsWith("R "))
				s_aRecent.Insert(key);
		}
		file.Close();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Save()
	{
		FileIO.MakeDirectory("$profile:EdenScenarios");
		FileHandle file = FileIO.OpenFile(FILE, FileMode.WRITE);
		if (!file)
			return;

		foreach (string favourite : s_aFavourites)
		{
			file.WriteLine("F " + favourite);
		}
		foreach (string recent : s_aRecent)
		{
			file.WriteLine("R " + recent);
		}
		file.Close();
	}

	//------------------------------------------------------------------------------------------------
	static bool Is(int index)
	{
		Load();
		return s_aFavourites.Find(EDN_Palette.KeyOf(index)) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	// Returns true when the entry is a favourite now.
	static bool Toggle(int index)
	{
		Load();
		string key = EDN_Palette.KeyOf(index);
		int at = s_aFavourites.Find(key);
		if (at >= 0)
			s_aFavourites.RemoveOrdered(at);
		else
			s_aFavourites.Insert(key);
		Save();
		return at < 0;
	}

	//------------------------------------------------------------------------------------------------
	static void Used(int index)
	{
		Load();
		string key = EDN_Palette.KeyOf(index);
		if (!s_aRecent.IsEmpty() && s_aRecent[0] == key)
			return;

		int at = s_aRecent.Find(key);
		if (at >= 0)
			s_aRecent.RemoveOrdered(at);
		s_aRecent.InsertAt(key, 0);
		if (s_aRecent.Count() > MAX_RECENT)
			s_aRecent.Resize(MAX_RECENT);
		Save();
	}

	//------------------------------------------------------------------------------------------------
	// Palette indexes of the favourites (or of the recent ones); entries of a mod that is not loaded are skipped.
	static void GetList(bool recent, notnull array<int> result)
	{
		Load();
		array<string> keys = s_aFavourites;
		if (recent)
			keys = s_aRecent;
		foreach (string key : keys)
		{
			int index = EDN_Palette.IndexOfKey(key);
			if (index >= 0)
				result.Insert(index);
		}
	}
}
