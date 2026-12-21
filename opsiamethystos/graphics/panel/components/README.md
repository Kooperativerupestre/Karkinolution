# Components

## Component invariants

A component's underlying geometric form is fixed after construction. Any
mutable component state must be separate from that form and changed through
its own interface.

Construct components in a valid state by initializing all required values at
construction. Do not rely on default construction followed by later assignment
of required state.

Components exposed through the type-erased component interface derive from
`BaseComponent`. The type-erased interface preserves the component identity
while exposing its stored alternative read-only. Layout-participating
components receive slot updates through the panel; the panel is the only owner
allowed to change their indexed bound.

Text has a slot for spatial indexing and hit-testing and a measured current
bound for drawing. The current bound is centered on the slot and may be larger
than it: text never rejects a slot, and changing the text never fails for lack
of space, so overflow is drawn as is. This keeps what a text can do independent
of the slot of an earlier layout pass. The slot changes only through the panel.

A `TextInput` is a single-line editor. When its text is wider than the box, it
scrolls horizontally to keep the cursor visible. Cursor placement, selection
geometry and drawing use the same scroll offset; the text, selection and cursor
are clipped to the box. The text does not change the box's bounds.

An optional placeholder belongs to the `TextInput` because it presents the
field's empty state rather than being a second text component. It is drawn only
when the real text is empty and the input is unfocused. It is never stored as
the input text, so `get_text()`, cursor offsets, selection and clipboard
operations always refer only to user-entered text.

`clear()` removes the text and resets its cursor, selection, horizontal scroll
and active drag, while preserving focus so the user can continue typing.
`extract_input()` transfers the text to its caller without copying, applies the
same reset and removes focus. This separates clearing a field during editing
from consuming its value as a completed input.

A `ListBox` is a permanently visible, fixed-size list of text labels. It is not
a dropdown: opening, closing and overlap belong to a higher-level component
that may compose a list box. The list owns exactly one selected label and
reports it as text so application domains do not enter the graphics component.
Labels must be unique because the selected text is the mapping key; an empty
label is valid but should normally be replaced with explicit text so a null
option remains clear to users. Selection state is separate from the fixed box
geometry, and labels that do not fit are clipped rather than resizing the box.
The clipping boundary is the full box when there is no scrollbar and the
content viewport when there is overflow, so an invisible scrollbar never steals
space. Labels remain well-formed UTF-8, including multibyte characters, and
their byte representation is never used to resize the component.
The background fill is optional: `nullopt` leaves the panel behind the list
visible, while a supplied color fills the fixed list bounds. This affects only
rendering; the list keeps the same clipping, hit-testing and scrollbar regions
in both modes.

A `DropBox` composes a `ListBox` below a selected field. Its bounds represent
the complete expanded footprint, so opening changes only presentation and
input routing while the panel continues to reserve the list space. It starts
closed, opens when its field is clicked, and closes when a click occurs outside
the scrollable list while preserving the current selection. `extract_input()`
moves out the selected label and closes the component, but deliberately
preserves that selection for the next opening.

When a label is wider than the content viewport, the list reserves a horizontal
scrollbar at the bottom. Dragging its thumb changes only the horizontal text
offset, so the fixed box and row selection remain unchanged. When both
scrollbars are present, each track stops before the other one to keep the
controls usable and the text viewport free of scrollbar overlap.
When the content is taller than the box, the list keeps its vertical scroll
offset separate from selection: wheel input moves one row per wheel unit and
clamps at both content ends, while the selected label remains selected even
when it scrolls out of view. Clicking a visible row accounts for the current
offset, so the row under the pointer remains the one selected.
Clicking inside gives the list keyboard focus and clicking outside removes it.
While focused, `Up` and `Down` move a separate highlighted row without changing
the selected label; `Enter` confirms the highlighted row. This matches editor
style keyboard navigation while keeping selection independent from scrolling.
Keyboard movement keeps the highlighted row visible: moving below the viewport
scrolls down just enough to show its bottom edge, and moving above it scrolls up
to its top edge. Mouse-wheel scrolling remains independent, so scrolling by
itself never changes or follows the highlighted row.
Overflow also reserves a named scrollbar region inside the fixed box. Its thumb
represents the visible fraction of the content and its position represents the
scroll offset. Clicking the track pages by one viewport. Dragging the thumb
continues while `Mouse::Source::is_down` reports the left button held, even
outside the box, and ends when that state becomes false so a missed release
cannot leave the component dragging.

## Console

`MediumLevel::Console` stores the logical lines supplied by application code and derives visual rows for drawing. The
logical text stays unchanged when wrapping changes, so callers can keep event formatting outside the graphics library
and later operations can refer to the original lines. Character wrapping measures complete UTF-8 prefixes and never
splits a code point; a single glyph wider than the viewport remains intact and is clipped by the Console's scissor.
When content is taller than the fixed box, the mouse wheel scrolls visual rows only while the pointer is inside the
Console. One wheel unit moves one row, fractional movement is preserved for high-resolution wheels, and the offset is
clamped at both ends. Removing logical lines from the front also removes their corresponding visual-row distance from
the offset, so the same retained content stays anchored in the viewport. New rows keep the viewport at the end only
while it was already following the end; scrolling up to read older rows pauses that behavior until the user returns
to the end. `Up` and `Down` also move one visual row, but only while a click inside the Console has given it keyboard
focus; clicking outside removes that focus. Held keys use the repeat events supplied by `Keyboard::Source`.
The visual-row cache is rebuilt when the viewport width changes, while appending to a valid cache lays out only the new
line. A `Style` selects a font owned by the supplied `FontsManager`, text size, letter spacing, extra line spacing and
default line color. `append_line(text, color)` assigns a color to one logical line, and every wrapped visual row keeps
that color. A one-argument append captures the current style's color, so changing the default affects only later lines.
The manager and selected font must outlive the Console because it retains only non-owning references; using the same
manager for measurement and drawing keeps wrapping aligned with the selected font. The default style uses size 20, black
text, Raylib's size-derived letter spacing and no extra line spacing. Text measurement is supplied by that manager, so
tests can inject a deterministic font backend without a Raylib window. The Console is read-only to users and stays on
the main thread because drawing uses Raylib.

The Console keeps at most 5,000 logical lines by default and drops the oldest lines when new input exceeds its capacity.
Applications may set a positive per-instance limit; lowering it immediately removes oldest lines, while a zero limit is
rejected without changing the current capacity or text. Explicit front/back removal counts logical lines added by the
application, so reflowing text does not change what a removal count means. `clear()` removes all text while preserving
the configured capacity and style.

## Table

`MediumLevel::Table` displays application-owned rows under named columns. It
is read-only to the UI user: changing data remains an application operation,
which keeps presentation from silently becoming a second source of truth.
Every row must have exactly one value per header. The table validates a full
replacement before changing its rows so malformed input cannot leave columns
misaligned or expose a partial update. Rows use a fixed height and columns use
fixed widths; stable cell rectangles give scrolling, hit testing and selection
a common coordinate system.
Long cell text is clipped to its own cell so it cannot obscure an adjacent
value. Columns use a fixed 180-pixel width by default; the application may pass
one positive width per column when constructing the table. The application may
also change one width at runtime with `set_column_width`; rejected widths leave
the table unchanged, while accepted changes recompute later column positions
and clamp both scroll offsets. This API keeps width updates atomic so pointer
resizing can use it without bypassing the table's geometry rules. Dragging a
header divider follows Qt's `QHeaderView::Interactive` behavior: only the
section to the left of the grip changes width, while later sections retain
their widths and move with the new offset. The last section's right edge can
also resize it. Keeping each other width fixed preserves the widths configured
by the application; unlike Qt's optional cascading resize, reaching the
one-pixel minimum does not shrink another section. The 8-pixel grip and active
drag make the divider usable without changing the selected cell, even when
the pointer leaves the table. See [Qt's header resize behavior](https://doc.qt.io/qt-6/qheaderview.html#QHeaderView::ResizeMode-enum)
and [QTableView's default section sizing](https://doc.qt.io/qt-6/qtableview.html#visual-appearance).

When rows overflow the body, the header stays fixed while the body scrolls by
wheel or by its proportional scrollbar thumb. When columns overflow, the header and body move
together horizontally by Shift plus wheel or by the horizontal scrollbar.
Each bar's thumb represents the visible fraction of its content, dragging is
clamped to both ends, and clicking a track pages by one viewport. If both bars
are needed, their tracks meet at the bottom-right corner without covering one
another. Both offsets are clamped after scrolling, data replacement and slot
resizing so neither axis can point beyond its content.

Dragging selects an inclusive rectangle using an anchor cell and an active
cell. The fixed column-title row is selectable and uses row index `-1`; data
rows use zero-based indices. Arrow keys move the active cell and collapse the
selection to that cell without Shift. Shift plus an arrow extends the rectangle
from its anchor. Keyboard navigation scrolls the active data row into view, but
does not move or edit any cell value. Keeping selection state separate from
the read-only row data lets later clipboard support serialize exactly the
visible selection without turning the table into an editor.

Ctrl+C copies the entire inclusive selection to the system clipboard as tab-separated columns and newline-separated rows. This rectangular text format keeps row and column boundaries when pasted into a spreadsheet or another table. A selection that includes row `-1` copies the corresponding column titles as its first line; with no selection, copying leaves the clipboard unchanged. Clipboard access stays behind `Keyboard::Source`, so table copy can be tested without a window. The table remains read-only: paste is not handled and cannot replace application-owned values.

## Board ownership

A `Board` is a free-positioning drawing surface, not a layout container. Its
primitive drawing methods retain caller-selected positions and render in call
order, so later primitives can overlap earlier ones. A primitive is rejected
when its complete geometric bound is outside the board rectangle; touching the
boundary is valid. This gives the board a strict drawing boundary without
introducing layout policy.
