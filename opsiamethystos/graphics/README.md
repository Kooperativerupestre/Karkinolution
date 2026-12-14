# Graphics architecture

## Rendering dependencies

Raylib may be used by Graphics implementation files, but public headers must not
include Raylib headers or expose Raylib types. Keep the rendering dependency
behind implementation boundaries to avoid leaking Raylib into includers.

Text measurement is provided by the font driver. It uses the same default-font
size clamp and character spacing rules as `DrawText`, so measured bounds match
the rendered text.

## Font ownership

`Drivers::Font::FontsManager` owns loaded fonts through opaque `FontId` values.
Its public header does not expose Raylib's `Font` type: loading, measuring and
drawing cross the backend boundary through the manager, and the manager
unloads every remaining handle in its destructor. This ownership boundary keeps
font lifetime explicit and prevents components from retaining a raw rendering
resource after its owner is gone.

The manager accepts any filesystem path. The application may load project fonts
from `assets/fonts/` and pass the resulting identifier to components that need
that font. Tests can inject a backend with deterministic callbacks, so lifecycle
and invalid-use behavior do not require a window or a graphics context.

Use `Drivers::Font::DefaultFont` around the application drawing loop to select
one managed font for the shared `measure_text` and `draw_simple_text` paths. The
scope is non-owning; the `FontsManager` must outlive it. Without an active scope,
these APIs retain their Raylib default-font behavior.

The repository bundles Noto Sans SC for broad Latin and Chinese coverage. Its
license and attribution are recorded in `NOTICE.md` and the complete license is
kept beside the font in `assets/fonts/OFL.txt`.

`FontsManager::load` accepts an optional codepoint list and rasterization size
(32 pixels by default). Choose a size close to the displayed text to avoid
unnecessary scaling, which can soften glyph edges. Raylib's default font loader
requests only ASCII glyphs, so applications must provide every non-ASCII
character their managed font will render. Keeping this list at the application
boundary avoids generating a large CJK atlas when only a small set of labels is
needed.

Clipped drawing uses the scoped `Render::Scissor` boundary. Its implementation
owns Raylib's scissor calls, so callers can clip content without exposing
Raylib types through public headers.

Filled rectangles and outlines use the geometry rectangle's center-position
convention. The render implementation converts that center to Raylib's
top-left origin so each shape aligns with the component bounds.

## Layout and geometric shapes

Layout is rectangular. Every component receives a rectangular slot from its
parent, while the component remains responsible for rendering and exact input
testing inside that slot. A circle uses the largest centered inscribed circle:
its diameter is the smaller slot extent.

This separation follows the layout model used by large UI systems such as
Unreal Slate and Godot Control: containers arrange rectangular widget geometry,
and widgets interpret that geometry for their own content and shape. It avoids
special cases in the layout engine and keeps future shapes local to their
components. The spatial index stores the conservative rectangular AABB;
collision queries still apply the component's exact geometry afterward.

References:

- [Unreal Slate layout](https://dev.epicgames.com/documentation/unreal-engine/understanding-the-slate-ui-architecture-in-unreal-engine?lang=en-US)
- [Godot Control layout](https://docs.godotengine.org/en/stable/classes/class_control.html)

## Rendering panel-local geometry

Components keep their geometry in panel-local coordinates. Drawing receives the
accumulated parent origin at the rendering boundary, while mouse queries apply
the inverse translation before consulting the local index. This keeps dragging
as a transform of the rendered and interactive result instead of a mutation of
every component bound.
