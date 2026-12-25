// The arrays the controls and the scripts share: MFC's SetSize of bytes and
// of textures, a texture's holder copied, and other parts the compiler has
// out of line.
#include <windows.h>
#include "widgets.h"
#include "script.h"
#include "array.h"

static __forceinline void destruct_elements(Texture **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->release_reference();
}

void ScriptByteArray::set_size(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void TextureArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

HeldTexture *HeldTexture::copy(const HeldTexture *other)
{
    texture = other->texture;
    if (texture)
        ++texture->references;
    return this;
}

HeldTexture::HeldTexture(const HeldTexture &other)
{
    copy(&other);
}

WideText *WideText::construct_from_text(const WCHAR *text)
{
    make(text);
    return this;
}

Window *ScrollControlBar::own_parent()
{
    return scroll_control;
}
