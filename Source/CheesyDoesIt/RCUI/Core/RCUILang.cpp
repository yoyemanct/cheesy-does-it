#include "RCUI/Core/RCUILang.h"

#include <algorithm>

namespace rcui
{
	static std::vector<std::string> Split(const std::string& S, char By)
	{
		std::vector<std::string> Out(1);
		for (const char C : S)
		{
			if (C == By) Out.emplace_back();
			else if (C != '\r') Out.back() += C;
		}
		return Out;
	}

	bool Lang::Parse(const std::string& Tsv)
	{
		Codes.clear();
		Rows.clear();
		const size_t Start = Tsv.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; // Excel deja una marca al guardar
		std::vector<std::vector<std::string>> Table;
		for (const std::string& Line : Split(Tsv.substr(Start), '\n'))
		{
			if (!Line.empty() && Line != "\r") Table.push_back(Split(Line, '\t'));
		}
		if (Table.size() < 2) return false;
		std::vector<size_t> Full;
		for (size_t Column = 1; Column < Table[0].size(); ++Column)
		{
			if (Table[0][Column].empty() || Table[0][Column] == "nota") continue;
			const bool bFull = std::all_of(Table.begin(), Table.end(), [Column](const std::vector<std::string>& Row) { return Column < Row.size() && !Row[Column].empty(); });
			if (!bFull) continue;
			Full.push_back(Column);
			Codes.push_back(Table[0][Column]);
		}
		for (size_t Index = 1; Index < Table.size(); ++Index)
		{
			std::vector<std::string>& Texts = Rows[Table[Index][0]];
			Texts.clear();
			for (const size_t Column : Full) Texts.push_back(Table[Index][Column]);
		}
		return !Codes.empty();
	}

	int Lang::Pick(const std::string& Wanted) const
	{
		const std::string Short = Wanted.substr(0, Wanted.find_first_of("-_"));
		for (const std::string& Try : {Wanted, Short, std::string("en")})
		{
			const auto At = std::find(Codes.begin(), Codes.end(), Try);
			if (At != Codes.end()) return static_cast<int>(At - Codes.begin());
		}
		return 0;
	}

	const std::string* Lang::Find(int Index, const std::string& Key) const
	{
		const auto At = Rows.find(Key);
		return At == Rows.end() || Index < 0 || Index >= Count() ? nullptr : &At->second[static_cast<size_t>(Index)];
	}

	std::vector<std::string> Lang::Keys() const
	{
		std::vector<std::string> Out;
		for (const auto& Row : Rows) Out.push_back(Row.first);
		return Out;
	}
}
