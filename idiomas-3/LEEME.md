# Portugués de Brasil, japonés y chino simplificado

**Sin compilar ni ver en Unreal.** Va después de main `b4361f8`, `revision-1`, `demo` y `pulido-1`.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < idiomas-3.patch` (tres líneas de código).
2. Copiar `archivos/*` a la raíz: 6 letras, 3 licencias y las etiquetas de cada lugar. Son 19 MB.
3. `python unir.py <proyecto>`. Se puede repetir. Avisa si a un idioma le falta un texto; en ese caso el juego no lo ofrece.

Sin archivos nuevos de código. El juego elige el idioma según Windows y se cambia en Ajustes.

## Traducción
- Está toda la tabla, menos el aviso legal de Unreal, que va en inglés.
- **La hice yo y no la ha leído nadie nativo.** Antes de anunciar un idioma en Steam conviene que lo lea una persona, sobre todo japonés y chino.
- Ratones: Migalha, Canela, Fumaça, Cacau; クラム, シナモン, スモーキー, ココア; 碎碎, 肉桂, 小灰, 可可. «Cheesy Does It» no se traduce.
- Quien tenga Windows en chino tradicional verá el simplificado.

## Letras
Todas OFL, permiten vender el juego. Japonés: Dela Gothic One en títulos y M PLUS Rounded en texto. Chino: Noto Sans SC. Para los títulos chinos probé también ZCOOL KuaiLe, más juguetona, pero muy delgada al lado del logo.
- Recortadas a los caracteres comunes (JIS X 0208 y GB 2312): 14 MB en vez de 41. **Un texto nuevo con un carácter raro puede no verse:** `ui_test` lo detecta.
- Llevan la misma altura de línea que Chango y Rubik, así todo cae en el mismo sitio.
- Se rehacen con `herramientas/fuentes.py` desde `../letras-futuras/`.

## Texto o lugar nuevo
Fila en la tabla con los cinco idiomas; después `herramientas/letras.py` y la prueba. Lugar nuevo: `herramientas/etiquetas.cjs`, una vez por idioma.

## Probado, fuera de Unreal
`pruebas/ui_test.cpp` (ahora recibe la carpeta `pruebas/letras`): 5.789 comprobaciones, 0 fallas, con el ancho real de cada letra, todas las pantallas en los cinco idiomas y dos formas de pantalla. Miré unas 40 pantallas dibujadas; muestra en `fotos/resumen.jpg`.

## Qué mirar en Unreal
- Que se vean los caracteres japoneses y chinos, y que cambiar de idioma no dé un tirón la primera vez.
- Que el paquete lleve las carpetas `UI/pt`, `UI/ja` y `UI/zh`.
