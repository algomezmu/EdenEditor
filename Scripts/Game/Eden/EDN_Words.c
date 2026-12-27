// Spanish names for the objects of the game and of the mods. Their names are file names ("WoodenFence 01 green"), so
// they are taken apart into words, looked up, and put together in Spanish order ("Valla de madera 01 verde").
// A word that is not in the list stays as it is.

class EDN_Words
{
	protected static ref map<string, string> s_mWords = new map<string, string>();	// first letter: kind of word
	protected static ref map<string, string> s_mPlain = new map<string, string>();	// spanish without accents, for the search
	protected static ref map<string, string> s_mShown = new map<string, string>();

	// The thing itself when they come first: "HouseVillage" is a house, but "GuardHouse" is one too.
	protected static const string FIRST = " house door sign shed gate wall fence church shop store pub barracks building window roof lamp poster painting table chair warehouse decal helmet vest rifle pistol magazine pouch character group box crate bunker hangar tent shelter tower garage pier bridge road pavement wreck trench ruin villa cabin barn hall castle hospital generator antenna clock cable sandbag barrel statue ";
	// Places: at the end they only tell where the thing belongs.
	protected static const string PLACES = " street beach village town garden forest city harbor harbour airport airfield ";
	protected static const int MOST_WORDS = 4;

	//------------------------------------------------------------------------------------------------
	static void Add(string list)
	{
		array<string> entries = {};
		list.Split("|", entries, true);
		foreach (string entry : entries)
		{
			int at = entry.IndexOf("=");
			string key = entry.Substring(0, at);
			string value = entry.Substring(at + 1, entry.Length() - at - 1);
			s_mWords.Set(key, value);
			s_mPlain.Set(key, " " + Plain(value.Substring(1, value.Length() - 1)));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string Plain(string text)
	{
		text.ToLower();
		array<string> from = {"á", "é", "í", "ó", "ú", "ü", "Á", "É", "Í", "Ó", "Ú"};
		array<string> to = {"a", "e", "i", "o", "u", "u", "a", "e", "i", "o", "u"};
		foreach (int i, string letter : from)
		{
			text.Replace(letter, to[i]);
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Start()
	{
		if (s_mWords.IsEmpty())
			EDN_WordsData.Fill();
	}

	//------------------------------------------------------------------------------------------------
	// The name as it is shown. natural: written by a person ("Light Fire Team") and not the name of a file.
	static string Name(string label, bool natural = false)
	{
		if (label.IsEmpty() || !EDN_Lang.IsSpanish())
			return label;

		string known;
		string key = label;
		if (natural)
			key = "~" + label;
		if (s_mShown.Find(key, known))
			return known;

		Start();
		string result;
		string part;
		int length = label.Length();
		for (int i = 0; i < length; i++)
		{
			string c = label.Substring(i, 1);
			if (":()[]/,-+.&".Contains(c))
			{
				result += Part(part, natural) + c;
				part = string.Empty;
			}
			else
			{
				part += c;
			}
		}
		result += Part(part, natural);
		result = Capital(result);
		s_mShown.Insert(key, result);
		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Capital(string text)
	{
		if (text.IsEmpty())
			return text;

		string head = text.Substring(0, 1);
		if (!"abcdefghijklmnopqrstuvwxyz".Contains(head))
			return text;
		head.ToUpper();
		return head + text.Substring(1, text.Length() - 1);
	}

	//------------------------------------------------------------------------------------------------
	// 0 digit or sign, 1 small letter, 2 capital
	protected static int KindOf(string c)
	{
		int code = c.ToAscii();
		if (code >= 65 && code <= 90)
			return 2;
		if ((code >= 97 && code <= 122) || code < 0 || code > 126)
			return 1;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	// "WoodenFence" -> Wooden, Fence; "HQTent" -> HQ, Tent
	protected static void Cut(string piece, notnull array<string> words)
	{
		int length = piece.Length();
		int from = 0;
		for (int i = 1; i < length; i++)
		{
			int before = KindOf(piece.Substring(i - 1, 1));
			int kind = KindOf(piece.Substring(i, 1));
			bool cut = kind == 2 && before != 2;
			if (kind == 2 && before == 2 && i + 1 < length && KindOf(piece.Substring(i + 1, 1)) == 1)
				cut = true;
			if (!cut)
				continue;

			words.Insert(piece.Substring(from, i - from));
			from = i;
		}
		words.Insert(piece.Substring(from, length - from));
	}

	//------------------------------------------------------------------------------------------------
	// Models ("M151A2") stay in one piece; "Spotter2" and "30rnd" are a word and a number.
	protected static void CutPiece(string piece, notnull array<string> words)
	{
		int length = piece.Length();
		int digit = -1;
		int letter = -1;
		for (int i = 0; i < length; i++)
		{
			if (KindOf(piece.Substring(i, 1)) == 0)
			{
				if (digit < 0)
					digit = i;
			}
			else if (letter < 0)
			{
				letter = i;
			}
		}
		if (digit < 0)
		{
			Cut(piece, words);
			return;
		}

		if (digit == 0 && letter > 0 && piece.Substring(letter, length - letter) == "rnd")
		{
			words.Insert(piece.Substring(0, letter));
			words.Insert("rnd");
			return;
		}
		if (digit >= 4)
		{
			array<string> front = {};
			Cut(piece.Substring(0, digit), front);
			bool all = true;
			foreach (string word : front)
			{
				word.ToLower();
				if (!s_mWords.Contains(word))
					all = false;
			}
			if (all)
			{
				words.InsertAll(front);
				words.Insert(piece.Substring(digit, length - digit));
				return;
			}
		}
		words.Insert(piece);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Part(string text, bool natural)
	{
		array<string> pieces = {};
		text.Split(" ", pieces, true);
		if (pieces.IsEmpty())
			return text;

		// Every word, and the piece it belongs to
		array<string> words = {};
		array<int> owner = {};
		foreach (int p, string piece : pieces)
		{
			CutPiece(piece, words);
			while (owner.Count() < words.Count())
			{
				if (natural)
					owner.Insert(0);
				else
					owner.Insert(p);
			}
		}

		// Looked up, the longest expression first
		array<string> keys = {};
		array<string> found = {};	// kind + spanish; kind "?" when it is not known
		array<int> place = {};
		int count = words.Count();
		int at = 0;
		while (at < count)
		{
			int taken = 0;
			for (int n = Math.Min(MOST_WORDS, count - at); n > 0; n--)
			{
				string key = words[at];
				for (int k = 1; k < n; k++)
				{
					key += " " + words[at + k];
				}
				key.ToLower();
				string value;
				if (!s_mWords.Find(key, value))
					continue;

				keys.Insert(key);
				found.Insert(value);
				taken = n;
				break;
			}
			if (taken == 0)
			{
				keys.Insert(words[at]);
				found.Insert("?" + words[at]);
				taken = 1;
			}
			place.Insert(owner[at + taken - 1]);
			at += taken;
		}

		// Piece by piece
		string result;
		bool female = false;
		int begin = 0;
		while (begin < found.Count())
		{
			int end = begin;
			while (end < found.Count() && place[end] == place[begin])
			{
				end++;
			}
			string shown = Order(keys, found, begin, end, female);
			if (!result.IsEmpty())
				result += " ";
			result += shown;
			begin = end;
		}

		if (text.StartsWith(" "))
			result = " " + result;
		if (text.EndsWith(" "))
			result += " ";
		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsNoun(string value)
	{
		return value.StartsWith("m") || value.StartsWith("f");
	}

	//------------------------------------------------------------------------------------------------
	// The words of one piece: the thing first, then what it is like. female: what was named last, for "verde / roja".
	protected static string Order(notnull array<string> keys, notnull array<string> found, int begin, int end, inout bool female)
	{
		// A number stays at the end.
		int last = end - 1;
		while (last > begin && KindOf(keys[last].Substring(0, 1)) == 0)
		{
			last--;
		}

		array<int> order = {};
		string low = keys[begin];
		string high = low;
		low.ToLower();
		high.ToUpper();
		bool turn = last > begin && IsNoun(found[last]) && low != high;
		if (turn && IsNoun(found[begin]) && (FIRST.Contains(" " + keys[begin] + " ") || PLACES.Contains(" " + keys[last] + " ")))
			turn = false;
		for (int i = begin; i <= last; i++)
		{
			if (turn)
				order.InsertAt(i, 0);
			else
				order.Insert(i);
		}
		for (int number = last + 1; number < end; number++)
		{
			order.Insert(number);
		}

		string result;
		string before;
		foreach (int step, int index : order)
		{
			string value = found[index];
			string kind = value.Substring(0, 1);
			string word = value.Substring(1, value.Length() - 1);
			if (IsNoun(value))
			{
				if (step == 0)
					female = kind == "f";
				else if (before != "?")
					word = "de " + word;
			}
			else if (kind == "x" && female && word.EndsWith("o"))
			{
				word = word.Substring(0, word.Length() - 1) + "a";
			}
			if (step > 0)
				result += " ";
			result += word;
			before = kind;
		}
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// Search in Spanish: for every word typed, the English words it may stand for.
	static void Meanings(notnull array<string> typed, notnull array<ref array<string>> result)
	{
		foreach (string word : typed)
		{
			array<string> english = {};
			result.Insert(english);
			if (word.Length() < 3 || !EDN_Lang.IsSpanish())
				continue;

			Start();
			string wanted = " " + Plain(word);
			foreach (string key, string spanish : s_mPlain)
			{
				if (!spanish.Contains(wanted))
					continue;
				if (key.Length() < 4)
				{
					english.Insert(" " + key + " ");
					continue;
				}
				english.Insert(key);
				if (key.Contains(" "))
				{
					string joined = key;
					joined.Replace(" ", "");
					english.Insert(joined);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Where the word or one of its meanings is in the text, or -1.
	static int Find(string hay, string word, notnull array<string> english)
	{
		int at = hay.IndexOf(word);
		foreach (string other : english)
		{
			int here = hay.IndexOf(other);
			if (here >= 0 && (at < 0 || here < at))
				at = here;
		}
		return at;
	}

	//------------------------------------------------------------------------------------------------
	// Is one of the words "de", "la"...? They are in no English name.
	static bool IsFiller(string word)
	{
		return EDN_Lang.IsSpanish() && " de del la el los las con y para ".Contains(" " + word + " ");
	}
}
