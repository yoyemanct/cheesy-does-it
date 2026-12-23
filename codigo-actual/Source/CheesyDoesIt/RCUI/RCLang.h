#pragma once

#include "CoreMinimal.h"
#include <string>

// Idioma del juego. Los textos viven en Content/UI/Textos/textos.tsv; RCUI/Core/RCUILang.h dice cómo se lee.
// Se eligió una tabla propia y no la localización de Unreal: se cambia de idioma en marcha, se prueba fuera del motor y no hay que compilar textos.
namespace RCLang
{
	int32 Count();                      // idiomas completos; 0 si falta la tabla
	void Choose(const FString& Code);   // vacío = el del sistema
	FString Step(int32 Dir);            // pasa al siguiente y devuelve su código
	FString Code();
	std::string Find(const std::string& Key, const std::string& Spare); // en UTF-8; Spare si no está en la tabla
	FText Text(const TCHAR* Key, const TCHAR* Spare);
	int32 Version();                    // cambia con el idioma: sirve para vaciar lo guardado
}

// Texto traducible del juego: clave de la tabla y español de reserva
#define RCTEXT(Key, Spare) RCLang::Text(TEXT(Key), TEXT(Spare))
