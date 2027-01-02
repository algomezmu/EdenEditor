// Soldiers configured by the mission maker: a character of the game or of a mod, with other clothes, weapons and
// things in his pockets. They can be placed like any unit and offered to the players in a box (EDN_Boxes).

class EDN_Soldier
{
	int m_iId;
	string m_sName;
	int m_iSide;
	string m_sBase;							// character prefab
	ref array<string> m_aSlots = {};		// one per slot of EDN_Gear: empty = as the character, "-" = nothing
	ref array<string> m_aExtra = {};		// added to what he carries
	ref array<int> m_aExtraQty = {};

	//------------------------------------------------------------------------------------------------
	void EDN_Soldier()
	{
		for (int i = 0; i < EDN_Gear.SLOT_COUNT; i++)
		{
			m_aSlots.Insert(string.Empty);
		}
	}
}

class EDN_Soldiers
{
	static const string NOTHING = "-";
	static const int MAX = 22;		// as many as the window can list

	protected static ref array<ref EDN_Soldier> s_aList = {};
	protected static int s_iNextId = 1;

	//------------------------------------------------------------------------------------------------
	static void Clear()
	{
		s_aList.Clear();
		EDN_Squads.Clear();
		s_iNextId = EDN_Team.FirstNumber();
	}

	//------------------------------------------------------------------------------------------------
	static int NewId()
	{
		return s_iNextId++;
	}

	//------------------------------------------------------------------------------------------------
	// This number is taken.
	static void UseId(int id)
	{
		s_iNextId = EDN_Team.NextNumber(s_iNextId, id);
	}

	//------------------------------------------------------------------------------------------------
	static int Count()
	{
		return s_aList.Count();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Soldier Get(int index)
	{
		return s_aList[index];
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Soldier Find(int id)
	{
		foreach (EDN_Soldier soldier : s_aList)
		{
			if (soldier.m_iId == id)
				return soldier;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static string NameOf(int id)
	{
		EDN_Soldier soldier = Find(id);
		if (!soldier)
			return "NO";
		return soldier.m_sName;
	}

	//------------------------------------------------------------------------------------------------
	static string CleanName(string name)
	{
		name.Replace(";", ",");
		name.Replace("|", "/");
		name.Replace("\n", " ");
		name = name.Trim();
		if (name.Length() > 40)
			name = name.Substring(0, 40);
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static bool HasName(string name)
	{
		string clean = CleanName(name);
		foreach (EDN_Soldier soldier : s_aList)
		{
			if (soldier.m_sName == clean)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Soldier Add(string prefab, int side, string name)
	{
		if (s_aList.Count() >= MAX)
			return null;

		EDN_Soldier soldier = new EDN_Soldier();
		soldier.m_iId = s_iNextId++;
		soldier.m_sBase = prefab;
		soldier.m_iSide = side;
		soldier.m_sName = CleanName(name);
		s_aList.Insert(soldier);
		return soldier;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Soldier Duplicate(EDN_Soldier other)
	{
		EDN_Soldier copy = Add(other.m_sBase, other.m_iSide, other.m_sName + " 2");
		if (!copy)
			return null;

		copy.m_aSlots.Copy(other.m_aSlots);
		copy.m_aExtra.Copy(other.m_aExtra);
		copy.m_aExtraQty.Copy(other.m_aExtraQty);
		return copy;
	}

	//------------------------------------------------------------------------------------------------
	// Units of this kind stay as plain characters, boxes stop offering it.
	static void Remove(int id)
	{
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			item.m_aOffer.RemoveItem(id);
			if (item.m_iClass == id)
			{
				Assign(item, null);
			}
		}
		EDN_Soldier soldier = Find(id);
		if (soldier)
			EDN_Squads.ForgetSoldier(soldier);
		s_aList.RemoveItem(soldier);
	}

	//------------------------------------------------------------------------------------------------
	static void ChangeExtra(EDN_Soldier soldier, string prefab, int delta)
	{
		int at = soldier.m_aExtra.Find(prefab);
		if (at < 0)
		{
			if (delta <= 0)
				return;
			at = soldier.m_aExtra.Insert(prefab);
			soldier.m_aExtraQty.Insert(0);
		}

		int count = Math.Min(soldier.m_aExtraQty[at] + delta, 30);
		if (count > 0)
		{
			soldier.m_aExtraQty[at] = count;
			return;
		}
		soldier.m_aExtra.RemoveOrdered(at);
		soldier.m_aExtraQty.RemoveOrdered(at);
	}

	//------------------------------------------------------------------------------------------------
	// The placed units of this kind show the change.
	static void Refresh(int id)
	{
		EDN_Soldier soldier = Find(id);
		if (!soldier)
			return;

		// In a running mission the soldiers who are out there keep what they have.
		if (EDN_Scenario.IsPlaying())
			return;

		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iClass == id)
				Assign(item, soldier);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Turns a placed unit into this soldier.
	static void Assign(EDN_Item item, EDN_Soldier soldier)
	{
		if (!item || item.m_iCat != EDN_ECat.UNIT)
			return;

		if (!soldier)
		{
			if (item.m_iClass != 0)
				item.m_sLabel = EDN_Palette.LabelOf(EDN_Palette.PathOf(item.m_sPrefab));
			item.m_iClass = 0;
			EDN_Scenario.Respawn(item);
			return;
		}

		item.m_iClass = soldier.m_iId;
		item.m_sPrefab = EDN_Scenario.Resolve(soldier.m_sBase);
		item.m_sLabel = soldier.m_sName;
		item.m_iSide = soldier.m_iSide;
		EDN_Scenario.Respawn(item);
	}

	//------------------------------------------------------------------------------------------------
	// Text of the scenario
	//   SOLDIER;id;name;side;character;slot,slot,...;prefab:count,...
	//------------------------------------------------------------------------------------------------
	// onlyId: one soldier, or one group with its soldiers. 0 = everything.
	static void Save(notnull array<string> lines, int onlyId = 0)
	{
		EDN_Squad squad = EDN_Squads.Find(onlyId);
		foreach (EDN_Soldier soldier : s_aList)
		{
			if (onlyId != 0 && soldier.m_iId != onlyId && (!squad || squad.m_aMembers.Find(soldier.m_iId.ToString()) < 0))
				continue;

			string slots;
			foreach (int i, string prefab : soldier.m_aSlots)
			{
				if (i > 0)
					slots += ",";
				slots += prefab;
			}

			string extra;
			foreach (int e, string carried : soldier.m_aExtra)
			{
				if (e > 0)
					extra += ",";
				extra += carried + ":" + soldier.m_aExtraQty[e].ToString();
			}
			lines.Insert(string.Format("SOLDIER;%1;%2;%3;%4;%5;%6", soldier.m_iId, soldier.m_sName, soldier.m_iSide, soldier.m_sBase, slots, extra));
		}

		if (onlyId == 0)
			EDN_Squads.Save(lines);
		else if (squad)
			lines.Insert(EDN_Squads.LineOf(squad));
	}

	//------------------------------------------------------------------------------------------------
	// True when the line was one of ours.
	static bool Load(notnull array<string> parts)
	{
		if (EDN_Squads.Load(parts))
			return true;
		if (parts.IsEmpty() || parts[0] != "SOLDIER")
			return false;
		EDN_Soldier soldier = Parse(parts);
		if (!soldier)
			return true;

		s_aList.Insert(soldier);
		s_iNextId = EDN_Team.NextNumber(s_iNextId, soldier.m_iId);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The editor changed a soldier while the mission runs: he takes the place of the old one.
	static bool Replace(notnull array<string> parts)
	{
		if (EDN_Squads.Load(parts))
			return true;
		if (parts.IsEmpty() || parts[0] != "SOLDIER")
			return false;

		EDN_Soldier soldier = Parse(parts);
		if (!soldier)
			return true;

		// The same object stays in the list: the window of the soldiers may show it.
		EDN_Soldier known = Find(soldier.m_iId);
		if (!known)
			return Load(parts);
		known.m_sName = soldier.m_sName;
		known.m_iSide = soldier.m_iSide;
		known.m_sBase = soldier.m_sBase;
		known.m_aSlots.Copy(soldier.m_aSlots);
		known.m_aExtra.Copy(soldier.m_aExtra);
		known.m_aExtraQty.Copy(soldier.m_aExtraQty);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void UseNumbers()
	{
		s_iNextId = Math.Max(s_iNextId, EDN_Team.FirstNumber());
	}

	//------------------------------------------------------------------------------------------------
	static void Drop(int id)
	{
		EDN_Squads.Drop(id);
		s_aList.RemoveItem(Find(id));
	}

	//------------------------------------------------------------------------------------------------
	// The soldier of a line, not in the list yet.
	protected static EDN_Soldier Parse(notnull array<string> parts)
	{
		if (parts.Count() < 7 || parts[0] != "SOLDIER")
			return null;

		EDN_Soldier soldier = new EDN_Soldier();
		soldier.m_iId = parts[1].ToInt();
		soldier.m_sName = parts[2];
		soldier.m_iSide = parts[3].ToInt();
		soldier.m_sBase = parts[4];

		array<string> slots = {};
		parts[5].Split(",", slots, false);
		for (int i = 0; i < slots.Count() && i < soldier.m_aSlots.Count(); i++)
		{
			soldier.m_aSlots[i] = slots[i];
		}

		array<string> extra = {};
		parts[6].Split(",", extra, true);
		foreach (string piece : extra)
		{
			array<string> halves = {};
			piece.Split(":", halves, true);
			if (halves.Count() == 2)
				ChangeExtra(soldier, halves[0], halves[1].ToInt());
		}
		return soldier;
	}

	//------------------------------------------------------------------------------------------------
	// Files of soldiers, apart from the missions: "$profile:EdenSoldiers/<name>.txt", on the PC of the one who edits.
	// They hold the same lines as a mission, so the text can also be sent to somebody and pasted.
	//------------------------------------------------------------------------------------------------
	static const string FILE_DIR = "$profile:EdenSoldiers";
	protected static const string FILE_HEAD = "EDEN SOLDIERS 1";

	//------------------------------------------------------------------------------------------------
	static void FileNames(notnull array<string> names)
	{
		EDN_FileNames lister = new EDN_FileNames();
		FileIO.FindFiles(lister.OnFile, FILE_DIR, ".txt");
		names.Copy(lister.m_aNames);
		names.Sort();
	}

	//------------------------------------------------------------------------------------------------
	static string FilePathOf(string name)
	{
		return FILE_DIR + "/" + name + ".txt";
	}

	//------------------------------------------------------------------------------------------------
	// id 0 = all of them
	static string ExportText(int id)
	{
		array<string> lines = {};
		Save(lines, id);
		string text = FILE_HEAD;
		foreach (string line : lines)
		{
			text += "\n" + line;
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	static bool ExportFile(string name, int id)
	{
		FileIO.MakeDirectory(FILE_DIR);
		FileHandle file = FileIO.OpenFile(FilePathOf(name), FileMode.WRITE);
		if (!file)
			return false;

		array<string> lines = {};
		Save(lines, id);
		file.WriteLine(FILE_HEAD);
		foreach (string line : lines)
		{
			file.WriteLine(line);
		}
		file.Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string ImportFile(string name)
	{
		array<string> lines = {};
		if (!EDN_Scenario.ReadFileLines(FilePathOf(name), lines))
			return "The file cannot be read.";
		return ImportLines(lines);
	}

	//------------------------------------------------------------------------------------------------
	static string ImportText(string text)
	{
		text.Replace("\r", "");
		array<string> lines = {};
		text.Split("\n", lines, true);
		return ImportLines(lines);
	}

	//------------------------------------------------------------------------------------------------
	// Adds them to the ones there are. A soldier that is already there, with the same name and equipment, is not repeated.
	// Lines of a mission file work too: what is not a soldier is skipped.
	protected static string ImportLines(notnull array<string> lines)
	{
		int added;
		int repeated;
		int full;
		int missing;
		map<string, string> numbers = new map<string, string>();	// for the groups of the file
		foreach (string line : lines)
		{
			line = line.Trim();
			array<string> parts = {};
			line.Split(";", parts, false);
			EDN_Soldier soldier = Parse(parts);
			if (!soldier || soldier.m_sBase.IsEmpty())
				continue;

			soldier.m_sName = CleanName(soldier.m_sName);
			soldier.m_iSide = Math.ClampInt(soldier.m_iSide, 0, 4);
			if (soldier.m_sName.IsEmpty())
				soldier.m_sName = "Soldier";
			string number = soldier.m_iId.ToString();
			EDN_Soldier twin = FindTwin(soldier);
			if (twin)
			{
				numbers.Set(number, twin.m_iId.ToString());
				repeated++;
				continue;
			}
			if (s_aList.Count() >= MAX)
			{
				numbers.Set(number, soldier.m_sBase);
				full++;
				continue;
			}

			soldier.m_sName = FreeName(soldier.m_sName);
			soldier.m_iId = s_iNextId++;
			numbers.Set(number, soldier.m_iId.ToString());
			s_aList.Insert(soldier);
			added++;
			missing += CountMissing(soldier);
		}

		int groups;
		int oldGroups;
		int fullGroups;
		EDN_Squads.Import(lines, numbers, groups, oldGroups, fullGroups);
		repeated += oldGroups;
		full += fullGroups;
		if (added + repeated + full + groups == 0)
			return "There are no soldiers in it.";

		string result = string.Format(EDN_Lang.Tr("%1 soldiers added."), added);
		if (groups > 0)
			result += " " + string.Format(EDN_Lang.Tr("%1 of your groups added."), groups);
		if (repeated > 0)
			result += " " + string.Format(EDN_Lang.Tr("%1 were already here."), repeated);
		if (full > 0)
			result += " " + string.Format(EDN_Lang.Tr("%1 left out: the list is full."), full);
		if (missing > 0)
			result += " " + string.Format(EDN_Lang.Tr("%1 things belong to mods that are not loaded."), missing);
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// The same soldier, when he is in the list already.
	protected static EDN_Soldier FindTwin(EDN_Soldier soldier)
	{
		foreach (EDN_Soldier other : s_aList)
		{
			if (other.m_sName != soldier.m_sName || other.m_sBase != soldier.m_sBase || other.m_aExtra.Count() != soldier.m_aExtra.Count())
				continue;

			bool same = true;
			foreach (int i, string slot : soldier.m_aSlots)
			{
				if (other.m_aSlots[i] != slot)
					same = false;
			}
			foreach (int e, string extra : soldier.m_aExtra)
			{
				if (other.m_aExtra[e] != extra || other.m_aExtraQty[e] != soldier.m_aExtraQty[e])
					same = false;
			}
			if (same)
				return other;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static string FreeName(string name)
	{
		string free = name;
		int number = 2;
		bool taken = true;
		while (taken)
		{
			taken = false;
			foreach (EDN_Soldier other : s_aList)
			{
				if (other.m_sName == free)
					taken = true;
			}
			if (taken)
				free = name + " " + (number++).ToString();
		}
		return free;
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountMissing(EDN_Soldier soldier)
	{
		if (EDN_Gear.IsBusy())
			return 0;

		int missing;
		foreach (string slot : soldier.m_aSlots)
		{
			if (!slot.IsEmpty() && slot != NOTHING && !EDN_Gear.Find(slot))
				missing++;
		}
		foreach (string extra : soldier.m_aExtra)
		{
			if (!EDN_Gear.Find(extra))
				missing++;
		}
		return missing;
	}

	//------------------------------------------------------------------------------------------------
	static string JoinIds(notnull array<int> ids)
	{
		string text;
		foreach (int id : ids)
		{
			if (!text.IsEmpty())
				text += ",";
			text += id.ToString();
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Dressing
	//------------------------------------------------------------------------------------------------
	// A new character needs a moment until he wears and carries what his prefab says.
	static void QueueDress(EDN_Item item)
	{
		GetGame().GetCallqueue().CallLater(DressItem, 250, false, item, item.m_Entity);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DressItem(EDN_Item item, IEntity entity)
	{
		if (!item || !entity || item.m_Entity != entity)
			return;

		EDN_Soldier soldier = Find(item.m_iClass);
		if (soldier)
			Dress(entity, soldier);
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_InventoryStorageManagerComponent ManagerOf(IEntity unit)
	{
		return SCR_InventoryStorageManagerComponent.Cast(unit.FindComponent(SCR_InventoryStorageManagerComponent));
	}

	//------------------------------------------------------------------------------------------------
	static string PrefabOf(IEntity entity)
	{
		if (!entity || !entity.GetPrefabData())
			return string.Empty;
		return SCR_ResourceNameUtils.GetPrefabName(entity);
	}

	//------------------------------------------------------------------------------------------------
	// What a piece of clothing holds, and what its pouches hold; the pouches themselves are part of it.
	static void Contents(IEntity cloth, notnull array<string> prefabs)
	{
		set<BaseInventoryStorageComponent> storages = new set<BaseInventoryStorageComponent>();
		SCR_PlayerArsenalLoadout.FindStorageComponents(cloth, storages);
		foreach (BaseInventoryStorageComponent storage : storages)
		{
			array<InventoryItemComponent> items = {};
			storage.GetOwnedItems(items, false);
			foreach (InventoryItemComponent item : items)
			{
				IEntity held = item.GetOwner();
				if (!held || held == cloth)
					continue;

				if (held.FindComponent(BaseLoadoutClothComponent) || ClothNodeStorageComponent.Cast(storage))
				{
					Contents(held, prefabs);
					continue;
				}

				string prefab = PrefabOf(held);
				if (!prefab.IsEmpty())
					prefabs.Insert(prefab);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	static IEntity WornIn(IEntity unit, int slot)
	{
		if (slot < EDN_Gear.WEAPON1)
		{
			EquipedLoadoutStorageComponent worn = EquipedLoadoutStorageComponent.Cast(unit.FindComponent(EquipedLoadoutStorageComponent));
			if (!worn)
				return null;
			return worn.GetClothFromArea(EDN_Gear.AreaOf(slot));
		}

		WeaponSlotComponent weapon = WeaponSlot(unit, slot);
		if (!weapon)
			return null;
		return weapon.GetWeaponEntity();
	}

	//------------------------------------------------------------------------------------------------
	static WeaponSlotComponent WeaponSlot(IEntity unit, int slot)
	{
		BaseWeaponManagerComponent weapons = BaseWeaponManagerComponent.Cast(unit.FindComponent(BaseWeaponManagerComponent));
		if (!weapons)
			return null;

		array<WeaponSlotComponent> all = {};
		weapons.GetWeaponsSlots(all);
		int skip = 0;
		if (slot == EDN_Gear.WEAPON2)
			skip = 1;
		string wanted = "primary";
		if (slot == EDN_Gear.HANDGUN)
			wanted = "secondary";

		// The slots on the back and on the chest; the one of the hands is not a place to store a weapon.
		foreach (WeaponSlotComponent candidate : all)
		{
			if (CharacterHandWeaponSlotComponent.Cast(candidate) || candidate.GetWeaponSlotType() != wanted || !candidate.GetSlotInfo())
				continue;
			if (skip == 0)
				return candidate;
			skip--;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Returns how many things did not fit.
	static int Dress(IEntity unit, EDN_Soldier soldier)
	{
		SCR_InventoryStorageManagerComponent manager = ManagerOf(unit);
		if (!manager)
			return 0;

		array<string> loose = {};
		array<string> oldAmmo = {};
		array<string> newAmmo = {};
		EquipedLoadoutStorageComponent worn = EquipedLoadoutStorageComponent.Cast(unit.FindComponent(EquipedLoadoutStorageComponent));
		for (int slot = 0; slot < EDN_Gear.WEAPON1; slot++)
		{
			string cloth = soldier.m_aSlots[slot];
			if (cloth.IsEmpty() || !worn)
				continue;

			LoadoutSlotInfo place = worn.GetSlotFromArea(EDN_Gear.AreaOf(slot));
			if (!place)
				continue;

			IEntity old = worn.GetClothFromArea(EDN_Gear.AreaOf(slot));
			if (old)
			{
				Contents(old, loose);
				Take(manager, old);
			}
			if (cloth != NOTHING && !Put(manager, cloth, worn, place.GetID()))
				Print("[EDEN] Soldier " + soldier.m_sName + ": cannot wear " + cloth, LogLevel.WARNING);
		}

		for (int gun = EDN_Gear.WEAPON1; gun < EDN_Gear.SLOT_COUNT; gun++)
		{
			string weapon = soldier.m_aSlots[gun];
			WeaponSlotComponent holder = WeaponSlot(unit, gun);
			if (weapon.IsEmpty() || !holder)
				continue;

			IEntity carried = holder.GetWeaponEntity();
			if (carried)
			{
				AmmoOf(carried, oldAmmo);
				if (!Take(manager, carried))
					ForceWeapon(unit, holder, string.Empty);
			}
			if (weapon == NOTHING)
				continue;

			InventoryStorageSlot mount = holder.GetSlotInfo();
			if ((!mount.GetStorage() || !Put(manager, weapon, mount.GetStorage(), mount.GetID())) && !ForceWeapon(unit, holder, weapon))
			{
				Print("[EDEN] Soldier " + soldier.m_sName + ": cannot carry " + weapon, LogLevel.WARNING);
				continue;
			}
			AmmoOf(holder.GetWeaponEntity(), newAmmo);
		}

		// A weapon he no longer has leaves its magazines behind, and the new one brings its own.
		int freed = 0;
		if (!oldAmmo.IsEmpty())
			freed = DropAmmo(unit, manager, oldAmmo, loose);

		int refused = 0;
		foreach (string thing : loose)
		{
			if (!Carry(manager, thing))
				refused++;
		}
		foreach (string ammo : newAmmo)
		{
			int wanted = 6;
			if (freed > 0)
				wanted = Math.ClampInt(freed, 3, 10);
			for (int m = 0; m < wanted; m++)
			{
				if (!Carry(manager, ammo))
					break;
			}
		}
		foreach (int e, string extra : soldier.m_aExtra)
		{
			for (int n = 0; n < soldier.m_aExtraQty[e]; n++)
			{
				if (!Mount(unit, manager, extra) && !Carry(manager, extra))
					refused++;
			}
		}
		if (refused > 0)
			Print(string.Format("[EDEN] Soldier %1: %2 things did not fit", soldier.m_sName, refused), LogLevel.NORMAL);
		return refused;
	}

	//------------------------------------------------------------------------------------------------
	// The inventory refuses to touch a weapon in some states of the character, for example in the water, where the
	// models wait. The weapon manager does it directly.
	protected static bool ForceWeapon(IEntity unit, WeaponSlotComponent holder, string prefab)
	{
		BaseWeaponManagerComponent weapons = BaseWeaponManagerComponent.Cast(unit.FindComponent(BaseWeaponManagerComponent));
		if (!weapons)
			return false;

		IEntity fresh;
		if (!prefab.IsEmpty())
		{
			Resource res = EDN_Names.Load(prefab);
			if (!res || !res.IsValid())
				return false;
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			unit.GetWorldTransform(params.Transform);
			if (Replication.IsServer())
				fresh = GetGame().SpawnEntityPrefab(res, unit.GetWorld(), params);
			else
				fresh = GetGame().SpawnEntityPrefabLocal(res, unit.GetWorld(), params);
			if (!fresh)
				return false;
		}

		IEntity old = weapons.SetSlotWeapon(holder, fresh);
		if (old && old != fresh)
			SCR_EntityHelper.DeleteEntityAndChildren(old);
		bool done = holder.GetWeaponEntity() == fresh;
		if (!done && fresh)
			SCR_EntityHelper.DeleteEntityAndChildren(fresh);
		return done;
	}

	//------------------------------------------------------------------------------------------------
	// Night vision goes on the helmet when the helmet has a place for it, ready to be used.
	protected static bool Mount(IEntity unit, SCR_InventoryStorageManagerComponent manager, string prefab)
	{
		if (!prefab.Contains("Nightvision") && !prefab.Contains("NVG"))
			return false;

		IEntity hat = WornIn(unit, 0);
		if (!hat)
			return false;

		array<Managed> found = {};
		hat.FindComponents(BaseInventoryStorageComponent, found);
		foreach (Managed one : found)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(one);
			if (storage && Put(manager, prefab, storage, -1))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Carry(SCR_InventoryStorageManagerComponent manager, string prefab)
	{
		BaseInventoryStorageComponent storage = manager.FindStorageForResource(prefab, EStoragePurpose.PURPOSE_DEPOSIT);
		if (!storage)
			return false;
		return Put(manager, prefab, storage, -1);
	}

	//------------------------------------------------------------------------------------------------
	// The inventory only works on the server. An editor on a client of a dedicated server looks at characters of its
	// own, and there the things are put into the slots directly.
	protected static bool Put(SCR_InventoryStorageManagerComponent manager, string prefab, BaseInventoryStorageComponent storage, int slot)
	{
		if (Replication.IsServer())
			return manager.TrySpawnPrefabToStorage(prefab, storage, slot);

		Resource res = EDN_Names.Load(prefab);
		if (!res || !res.IsValid())
			return false;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		storage.GetOwner().GetWorldTransform(params.Transform);
		IEntity thing = GetGame().SpawnEntityPrefabLocal(res, storage.GetOwner().GetWorld(), params);
		if (!thing)
			return false;

		InventoryStorageSlot place;
		if (slot >= 0)
			place = storage.GetSlot(slot);
		else
			place = storage.FindSuitableSlotForItem(thing);
		if (!place || place.GetAttachedEntity())
		{
			SCR_EntityHelper.DeleteEntityAndChildren(thing);
			return false;
		}
		place.AttachEntity(thing);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Take(SCR_InventoryStorageManagerComponent manager, IEntity thing)
	{
		if (Replication.IsServer())
			return manager.TryDeleteItem(thing);

		InventoryItemComponent item = InventoryItemComponent.Cast(thing.FindComponent(InventoryItemComponent));
		if (!item || !item.GetParentSlot())
			return false;

		item.GetParentSlot().DetachEntity(false);
		SCR_EntityHelper.DeleteEntityAndChildren(thing);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Client: what a character of the game wears, holds and carries, to give it back to him later.
	static void Note(IEntity unit, notnull array<string> slots, notnull array<string> things)
	{
		slots.Clear();
		things.Clear();
		for (int slot = 0; slot < EDN_Gear.SLOT_COUNT; slot++)
		{
			IEntity worn = WornIn(unit, slot);
			slots.Insert(PrefabOf(worn));
			if (worn && slot < EDN_Gear.WEAPON1)
				Contents(worn, things);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void GiveBack(IEntity unit, notnull array<string> slots, notnull array<string> things)
	{
		SCR_InventoryStorageManagerComponent manager = ManagerOf(unit);
		EquipedLoadoutStorageComponent worn = EquipedLoadoutStorageComponent.Cast(unit.FindComponent(EquipedLoadoutStorageComponent));
		if (!manager || !worn)
			return;

		for (int slot = 0; slot < EDN_Gear.WEAPON1; slot++)
		{
			LoadoutSlotInfo place = worn.GetSlotFromArea(EDN_Gear.AreaOf(slot));
			if (!place)
				continue;

			IEntity old = worn.GetClothFromArea(EDN_Gear.AreaOf(slot));
			if (old)
				Take(manager, old);
			if (!slots[slot].IsEmpty())
				Put(manager, slots[slot], worn, place.GetID());
		}

		for (int gun = EDN_Gear.WEAPON1; gun < EDN_Gear.SLOT_COUNT; gun++)
		{
			WeaponSlotComponent holder = WeaponSlot(unit, gun);
			if (holder && PrefabOf(holder.GetWeaponEntity()) != slots[gun])
				ForceWeapon(unit, holder, slots[gun]);
		}

		// Some clothes come with something in them already.
		array<string> now = {};
		for (int c = 0; c < EDN_Gear.WEAPON1; c++)
		{
			IEntity cloth = WornIn(unit, c);
			if (cloth)
				Contents(cloth, now);
		}
		foreach (string thing : things)
		{
			int at = now.Find(thing);
			if (at >= 0)
				now.Remove(at);
			else
				Carry(manager, thing);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Magazines the weapon is loaded with (rifle and grenade launcher have one each).
	protected static void AmmoOf(IEntity weapon, notnull array<string> prefabs)
	{
		if (!weapon)
			return;

		BaseWeaponComponent component = BaseWeaponComponent.Cast(weapon.FindComponent(BaseWeaponComponent));
		if (!component)
			return;

		array<BaseMuzzleComponent> muzzles = {};
		component.GetMuzzlesList(muzzles);
		foreach (BaseMuzzleComponent muzzle : muzzles)
		{
			string prefab = muzzle.GetDefaultMagazineOrProjectileName();
			if (!prefab.IsEmpty() && prefabs.Find(prefab) < 0)
				prefabs.Insert(prefab);

			if (!muzzle.GetMagazine())
				continue;
			string loaded = PrefabOf(muzzle.GetMagazine().GetOwner());
			if (!loaded.IsEmpty() && prefabs.Find(loaded) < 0)
				prefabs.Insert(loaded);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int DropAmmo(IEntity unit, SCR_InventoryStorageManagerComponent manager, notnull array<string> ammo, notnull array<string> loose)
	{
		int count = 0;
		for (int i = loose.Count() - 1; i >= 0; i--)
		{
			if (ammo.Find(loose[i]) >= 0)
			{
				loose.RemoveOrdered(i);
				count++;
			}
		}

		array<IEntity> items = {};
		manager.GetItems(items, EStoragePurpose.PURPOSE_DEPOSIT);
		foreach (IEntity item : items)
		{
			if (item && ammo.Find(PrefabOf(item)) >= 0 && Take(manager, item))
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	// Everything the character wears and carries, as text that can be put on another one.
	static string Pack(IEntity unit)
	{
		JsonSaveContext context = new JsonSaveContext();
		if (!SCR_PlayerArsenalLoadout.ReadLoadoutString(unit, context))
			return string.Empty;
		return context.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	static bool Unpack(IEntity unit, string kit)
	{
		JsonLoadContext context = new JsonLoadContext();
		if (kit.IsEmpty() || !context.LoadFromString(kit))
			return false;
		return SCR_PlayerArsenalLoadout.ApplyLoadoutString(unit, context);
	}

	//------------------------------------------------------------------------------------------------
	// What he has, for a list on the screen: "prefab:count,prefab:count" (weapons first, then clothes, then the rest).
	static string Describe(IEntity unit)
	{
		array<string> prefabs = {};
		array<int> counts = {};
		array<int> order = {8, 9, 10, 0, 1, 2, 3, 4, 5, 6, 7};
		foreach (int slot : order)
		{
			string worn = PrefabOf(WornIn(unit, slot));
			if (!worn.IsEmpty())
			{
				prefabs.Insert(worn);
				counts.Insert(1);
			}
		}

		array<string> held = {};
		for (int cloth = 0; cloth < EDN_Gear.WEAPON1; cloth++)
		{
			IEntity garment = WornIn(unit, cloth);
			if (garment)
				Contents(garment, held);
		}
		foreach (string thing : held)
		{
			int at = prefabs.Find(thing);
			if (at >= 0)
			{
				counts[at] = counts[at] + 1;
				continue;
			}
			prefabs.Insert(thing);
			counts.Insert(1);
		}

		string text;
		foreach (int i, string prefab : prefabs)
		{
			if (i > 0)
				text += ",";
			text += prefab + ":" + counts[i].ToString();
		}
		return text;
	}
}

//------------------------------------------------------------------------------------------------
// The soldier shown in the SOLDIERS window: a real character that waits far away from the map, so what is seen and
// listed is what he will really have.
class EDN_Model
{
	protected static IEntity s_Entity;
	protected static string s_sKey;
	protected static bool s_bReady;
	protected static string s_sItems;
	protected static int s_iRefused;
	protected static float s_fYaw;
	protected static float s_fPitch;

	// One model per character, used again for every change: the game closes when a dressed character is deleted.
	protected static ref map<string, IEntity> s_mModels = new map<string, IEntity>();
	protected static ref map<string, string> s_mKits = new map<string, string>();	// what each one had at first
	protected static ref map<string, ref array<string>> s_mSlots = new map<string, ref array<string>>();	// the same on a client
	protected static ref map<string, ref array<string>> s_mThings = new map<string, ref array<string>>();

	//------------------------------------------------------------------------------------------------
	protected static string KeyOf(EDN_Soldier soldier)
	{
		string key = soldier.m_sBase;
		foreach (string slot : soldier.m_aSlots)
		{
			key += "," + slot;
		}
		foreach (int i, string extra : soldier.m_aExtra)
		{
			key += "," + extra + soldier.m_aExtraQty[i].ToString();
		}
		return key;
	}

	//------------------------------------------------------------------------------------------------
	// Makes the model when it is not the right one yet. It is ready a moment later.
	static void Want(EDN_Soldier soldier)
	{
		string key = KeyOf(soldier);
		if (key == s_sKey)
			return;

		Free();
		s_sKey = key;
		IEntity known;
		string kit;
		if (s_mModels.Find(soldier.m_sBase, known) && known && s_mKits.Find(soldier.m_sBase, kit))
		{
			s_Entity = known;
			// The game refuses to put the kit back on a model that was dressed after an earlier time.
			if (!Replication.IsServer() || !EDN_Soldiers.Unpack(s_Entity, kit))
				EDN_Soldiers.GiveBack(s_Entity, s_mSlots.Get(soldier.m_sBase), s_mThings.Get(soldier.m_sBase));
			GetGame().GetCallqueue().CallLater(Dress, 150, false, soldier, s_Entity, key);
			GetGame().GetCallqueue().CallLater(Ready, 400, false, s_Entity, key);
			return;
		}

		Resource res = Resource.Load(EDN_Scenario.Resolve(soldier.m_sBase));
		if (!res || !res.IsValid())
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = EDN_Scenario.ParkPosition() + Vector(6, 0, 0);
		if (Replication.IsServer())
			s_Entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		else
			s_Entity = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);
		if (!s_Entity)
			return;

		EDN_Scenario.SetDamage(s_Entity, false);
		GetGame().GetCallqueue().CallLater(Dress, 250, false, soldier, s_Entity, key);
		GetGame().GetCallqueue().CallLater(Ready, 550, false, s_Entity, key);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Dress(EDN_Soldier soldier, IEntity entity, string key)
	{
		if (!entity || entity != s_Entity || !soldier || key != s_sKey)
			return;

		EDN_Scenario.SetAI(entity, false);
		if (!s_mKits.Contains(soldier.m_sBase) || s_mModels.Get(soldier.m_sBase) != entity)
		{
			s_mModels.Set(soldier.m_sBase, entity);
			s_mKits.Set(soldier.m_sBase, EDN_Soldiers.Pack(entity));
			array<string> slots = {};
			array<string> things = {};
			EDN_Soldiers.Note(entity, slots, things);
			s_mSlots.Set(soldier.m_sBase, slots);
			s_mThings.Set(soldier.m_sBase, things);
		}
		s_iRefused = EDN_Soldiers.Dress(entity, soldier);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Ready(IEntity entity, string key)
	{
		if (!entity || entity != s_Entity || key != s_sKey)
			return;

		s_bReady = true;
		s_sItems = EDN_Soldiers.Describe(entity);
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsReady()
	{
		return s_bReady && s_Entity;
	}

	//------------------------------------------------------------------------------------------------
	static string GetItems()
	{
		return s_sItems;
	}

	//------------------------------------------------------------------------------------------------
	static int GetRefused()
	{
		return s_iRefused;
	}

	//------------------------------------------------------------------------------------------------
	static string WornPrefab(int slot)
	{
		if (!IsReady())
			return string.Empty;
		return EDN_Soldiers.PrefabOf(EDN_Soldiers.WornIn(s_Entity, slot));
	}

	//------------------------------------------------------------------------------------------------
	static void Draw(ItemPreviewWidget widget)
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world || !widget || !IsReady())
			return;

		ItemPreviewManagerEntity manager = world.GetItemPreviewManager();
		if (manager)
			manager.SetPreviewItem(widget, s_Entity, TurnedLook(), true);
	}

	//------------------------------------------------------------------------------------------------
	// The camera of the inventory of the game, turned like the user wants it.
	protected static PreviewRenderAttributes TurnedLook()
	{
		if (s_fYaw == 0 && s_fPitch == 0)
			return null;

		SCR_CharacterInventoryStorageComponent storage = SCR_CharacterInventoryStorageComponent.Cast(s_Entity.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!storage || !storage.GetAttributes())
			return null;

		PreviewRenderAttributes look = PreviewRenderAttributes.Cast(storage.GetAttributes().FindAttribute(SCR_CharacterInventoryPreviewAttributes));
		if (!look)
			return null;

		look.ResetDeltaRotation();
		look.RotateItemCamera(Vector(s_fPitch, s_fYaw, 0), "-60 -180 0", "60 180 0");
		return look;
	}

	//------------------------------------------------------------------------------------------------
	static void Turn(float yaw, float pitch)
	{
		s_fYaw += yaw;
		if (s_fYaw > 180)
			s_fYaw -= 360;
		else if (s_fYaw < -180)
			s_fYaw += 360;
		s_fPitch = Math.Clamp(s_fPitch + pitch, -30, 30);
	}

	//------------------------------------------------------------------------------------------------
	static void FaceFront()
	{
		s_fYaw = 0;
		s_fPitch = 0;
	}

	//------------------------------------------------------------------------------------------------
	static void Free()
	{
		// One that is changed again before it was ready is not known yet: it is put away like any other object.
		if (s_Entity && s_mModels.GetKeyByValue(s_Entity).IsEmpty())
			EDN_Scenario.DeleteEntity(s_Entity);
		s_Entity = null;
		s_sKey = string.Empty;
		s_sItems = string.Empty;
		s_bReady = false;
		s_iRefused = 0;
	}
}

//------------------------------------------------------------------------------------------------
class EDN_FileNames
{
	ref array<string> m_aNames = {};

	//------------------------------------------------------------------------------------------------
	void OnFile(string fileName, FileAttribute attributes = 0, string fileSystem = string.Empty)
	{
		m_aNames.Insert(FilePath.StripExtension(FilePath.StripPath(fileName)));
	}
}
