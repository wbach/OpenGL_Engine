#pragma once
#include <Types.h>

#include "GameEngine/Renderers/GUI/RenderAble.h"

namespace GameEngine
{
class Texture;

namespace GUI
{
class ENGINE_API Sprite : public RenderAble
{
public:
    Sprite(IResourceManager&, Renderer&, GeneralTexture&);
    Sprite(IResourceManager&, Renderer&);
    Sprite(const Sprite&);

    void Flip();
    void SetTexture(const FileHandle&);
    std::unique_ptr<Element> clone() const override;

private:
    void accept(IElementVisitor&) const override;
};
}  // namespace GUI
}  // namespace GameEngine
