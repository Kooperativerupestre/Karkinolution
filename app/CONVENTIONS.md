# View Conventions & Architecture

## Namespace Prefixes

- `K-` -> `KarkinolutionView`
- `KG-` -> `Opsiamethystos::Gui`

## Architectural Boundaries

### Opsiaméthystos vs View

- `opsiamethystos` is a domain-agnostic, generic UI toolkit responsible strictly for rectangular layouts, quadtree spatial indexing, input hit-testing, and generic component rendering. It has no knowledge of simulation concepts, biology, or networking protocols.
- `app` is a presentation consumer that composes `opsiamethystos` UI components, Raylib window lifecycle, and client-side networking.

### Simulation Runner Migration

The simulation core lives in `karkinolution/`, while the executable application lives in the repository-root `app/` directory.
The application does not own or simulate a parallel world state; it only visualizes received client data and issues client requests.

### Creature creation name

The creature-name field is app-level state; the generic `TextInput` does not
submit or clear itself on Enter. Activating **Make creature** extracts the
field's value, clearing its editing state and focus, then passes a non-empty
value as the optional creature name. An empty field is passed as
`std::nullopt`. Keeping this behavior in the app avoids coupling the reusable
input to the creature domain.

### Font coverage

KApp loads the bundled `NotoSansCJKsc-Bold.otf` through Opsiamethystos'
`FontsManager` at 24 pixels and makes it the default font for its UI loop. The
controls and Creatures table use that same size so the glyphs are not scaled down from a larger
atlas, keeping their edges clearer. The atlas requests printable ASCII and the
accented Latin glyphs available in this bundled font, including combining
diacritics. KApp deliberately omits the font's CJK glyphs to keep the atlas
limited to the application's Latin UI text and accented names. Add codepoints
here when KApp introduces text outside this set so measurement and drawing
continue to use the same managed font.

The Creatures tab also requests the bundled font's supported ID and field symbols
so its detail labels can pair compact icons with readable text.

## Threading & Synchronization

- **Main Thread Invariant**: The UI rendering loop executes on the main thread (targeting 60 FPS) and must **never block** on network I/O or pending request waits.
- **Background I/O**: Network transport runs on a background worker thread managed by `RuntimeClient` via `asio::io_context`.
- **Synchronizer Boundary**: `KarkinolutionView::Synchronizer` coordinates connection state and thread boundaries, ensuring that UI draws query local state without stalling the window loop.

### World tick scheduling

The app starts ticking its selected world every 700 milliseconds on the UI thread and exposes a pause/play control in the
Main tab. Keeping tick execution in the existing UI loop preserves the client's single-threaded world access. The
schedule continues while another tab is selected, and resuming starts a fresh interval instead of replaying ticks missed
while paused.

### Tab execution ownership

`Synchronizer` owns the `TabsManager` and coordinates tab selection, panel updates, and drawing. App features that update
tab-specific view state declare their fixed tab index and run only when it matches the manager's selected panel index.
The `Main` tab is index `0` and owns the existing connection controls, world map, and actions. The `Creatures` tab is
index `1` and displays a read-only table of the selected world's creatures. Keeping the active index at the dispatch
boundary prevents hidden tabs from refreshing or drawing their view state.

The Creatures tab's ID lookup searches only the creature models exposed by the selected `CurrentWorld`. The app is a
presentation client: it must not query the server to fill in missing creature data for this view. This keeps lookup
behavior bounded by the world snapshot already available to the app and prevents a text edit from starting network
requests.

