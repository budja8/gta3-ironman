#pragma once

enum class Skin { None, Ironman, Mark42, Patriot };

// Busca un código recién tecleado. `buf` guarda las teclas con la última primero.
Skin MatchCode(const char* buf, int len);

// Repetir el código de la armadura puesta la quita; otro código cambia de skin.
Skin ToggleSkin(Skin current, Skin typed);

// Nombre del .bmp en skins/ (sin extensión); "" para None.
const char* SkinFile(Skin s);
