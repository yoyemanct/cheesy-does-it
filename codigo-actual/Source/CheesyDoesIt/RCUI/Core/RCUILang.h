// Tabla de traducciones (Content/UI/Textos/textos.tsv). C++ puro, como el resto de RCUI/Core.
// Primera fila: clave, un código por idioma (es, en, pt...) y nota. Un idioma se ofrece solo cuando tiene todas sus filas.
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace rcui
{
	class Lang
	{
	public:
		bool Parse(const std::string& Tsv);          // falso si no hay ningún idioma completo
		int Count() const { return static_cast<int>(Codes.size()); }
		const std::string& Code(int Index) const { return Codes[static_cast<size_t>(Index)]; }
		int Pick(const std::string& Wanted) const;   // "en-US" sirve para "en"; sin coincidencia, inglés, y si no, el primero
		const std::string* Find(int Index, const std::string& Key) const; // nulo si no existe
		std::vector<std::string> Keys() const;

	private:
		std::vector<std::string> Codes;
		std::unordered_map<std::string, std::vector<std::string>> Rows; // clave -> texto en cada idioma completo
	};
}
