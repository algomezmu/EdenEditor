// Research tools, client side. They read the game's packed files through the virtual file system
// and write the result to $profile:EdenDump/ so the real formats (.ent, .et, .layout, .conf) can be read.
//   #edn_dump <path>          e.g. #edn_dump $ArmaReforger:worlds/GameMaster/GM_Arland.ent
//   #edn_ls <folder> <ext>    e.g. #edn_ls $ArmaReforger:worlds/ .ent
// Output: <profile>/EdenDump/dump_<n>.txt and ls_<n>.txt (path of the file is printed in the log).

class EDN_FileLister
{
	ref array<string> m_aFiles = {};

	void OnFile(string fileName, FileAttribute attributes = 0, string filesystem = string.Empty)
	{
		m_aFiles.Insert(fileName);
	}
}

class EDN_DumpTools
{
	protected static int s_iCounter;

	static string Dump(string path)
	{
		FileHandle src = FileIO.OpenFile(path, FileMode.READ);
		if (!src)
			return string.Format("Cannot open %1", path);

		FileIO.MakeDirectory("$profile:EdenDump");
		s_iCounter++;
		string outPath = string.Format("$profile:EdenDump/dump_%1.txt", s_iCounter);
		FileHandle dst = FileIO.OpenFile(outPath, FileMode.WRITE);
		if (!dst)
		{
			src.Close();
			return "Cannot write " + outPath;
		}

		dst.WriteLine("### " + path);
		int lines = 0;
		string line;
		while (src.ReadLine(line) >= 0 && lines < 20000)
		{
			dst.WriteLine(line);
			lines++;
		}

		src.Close();
		dst.Close();

		string msg = string.Format("[EDEN] DUMP %1 -> %2 (%3 lines)", path, outPath, lines);
		Print(msg, LogLevel.NORMAL);
		return msg;
	}

	static string CopyBinary(string path, string outPath)
	{
		FileHandle src = FileIO.OpenFile(path, FileMode.READ);
		if (!src)
			return string.Format("Cannot open %1", path);

		FileHandle dst = FileIO.OpenFile(outPath, FileMode.WRITE);
		if (!dst)
		{
			src.Close();
			return "Cannot write " + outPath;
		}

		int word;
		int total;
		int got = src.Read(word, 4);
		while (got > 0 && total < 40000000)
		{
			dst.Write(word, got);
			total += got;
			got = src.Read(word, 4);
		}

		src.Close();
		dst.Close();
		string msg = string.Format("[EDEN] COPYBIN %1 -> %2 (%3 bytes)", path, outPath, total);
		Print(msg, LogLevel.NORMAL);
		return msg;
	}

	//------------------------------------------------------------------------------------------------
	// Temporary research: faction and game mode data for the arsenal boxes, written to $profile:EdenDump/.
	static void DumpResearch()
	{
		array<string> files = {
			"$ArmaReforger:Scripts/Game/UI/Inventory/SCR_InventoryOpenedStorageArsenalUI.c",
			"$ArmaReforger:Scripts/Game/UI/Inventory/SCR_ArsenalInventorySlotUI.c",
			"$ArmaReforger:Scripts/Game/Components/Arsenal/SCR_ArsenalItemStandalone.c",
			"$ArmaReforger:Scripts/Game/UserActions/SCR_OpenStorageAction.c",
			"$ArmaReforger:Scripts/Game/Inventory/SCR_InventoryStorageManagerComponent.c",
			"$ArmaReforger:Scripts/Game/EntityCatalog/EntityCatalogEntryData/SCR_BaseEntityCatalogData.c"
		};
		foreach (string file : files)
		{
			Dump(file);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void DumpChain(string path)
	{
		for (int depth = 0; depth < 6 && path != string.Empty; depth++)
		{
			Dump(path);
			path = AncestorOf(path);
		}
	}

	//------------------------------------------------------------------------------------------------
	// First line of a prefab is: Class : "{GUID}Path/To/Parent.et" {
	protected static string AncestorOf(string path)
	{
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
			return string.Empty;

		string line;
		file.ReadLine(line);
		file.Close();

		int open = line.IndexOf("\"{");
		if (open < 0)
			return string.Empty;

		int close = line.IndexOf("}");
		string rest = line.Substring(close + 1, line.Length() - close - 1);
		int quote = rest.IndexOf("\"");
		if (quote < 1)
			return string.Empty;

		return "$ArmaReforger:" + rest.Substring(0, quote);
	}

	//------------------------------------------------------------------------------------------------
	static string List(string folder, string ext)
	{
		EDN_FileLister lister = new EDN_FileLister();
		FileIO.FindFiles(lister.OnFile, folder, ext);

		FileIO.MakeDirectory("$profile:EdenDump");
		s_iCounter++;
		string outPath = string.Format("$profile:EdenDump/ls_%1.txt", s_iCounter);
		FileHandle dst = FileIO.OpenFile(outPath, FileMode.WRITE);
		if (!dst)
			return "Cannot write " + outPath;

		dst.WriteLine(string.Format("### %1 %2", folder, ext));
		foreach (string file : lister.m_aFiles)
		{
			dst.WriteLine(file);
		}
		dst.Close();

		string msg = string.Format("[EDEN] LS %1 %2 -> %3 (%4 files)", folder, ext, outPath, lister.m_aFiles.Count());
		Print(msg, LogLevel.NORMAL);
		return msg;
	}
}

class EDN_DumpCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_dump";
	}

	override bool IsServerSide()
	{
		return false;
	}

	override int RequiredChatPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnChatServerExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnChatClientExecution(array<string> argv, int playerId)
	{
		if (argv.Count() < 2)
			return new ScrServerCmdResult("Usage: #edn_dump <path>", EServerCmdResultType.OK);

		return new ScrServerCmdResult(EDN_DumpTools.Dump(argv[1]), EServerCmdResultType.OK);
	}

	override int RequiredRCONPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnRCONExecution(array<string> argv)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnUpdate()
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}
}

class EDN_LsCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_ls";
	}

	override bool IsServerSide()
	{
		return false;
	}

	override int RequiredChatPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnChatServerExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnChatClientExecution(array<string> argv, int playerId)
	{
		if (argv.Count() < 3)
			return new ScrServerCmdResult("Usage: #edn_ls <folder> <ext>", EServerCmdResultType.OK);

		return new ScrServerCmdResult(EDN_DumpTools.List(argv[1], argv[2]), EServerCmdResultType.OK);
	}

	override int RequiredRCONPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnRCONExecution(array<string> argv)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnUpdate()
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}
}
