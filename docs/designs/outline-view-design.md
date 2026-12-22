# Outline view for large trees: design

## Requirements (from the user)

1. One implementation for every backend (Windows, GTK3, GTK4). No platform branches, no backend calls, no
   `CR_OUTLINE_VIEW_ROWS` switch. The old outline code of both backends is deleted once this is in.
2. Only public AppKit API (Apple's declarations and annotations) in the implementation: drawing, hit testing, events,
   scrolling, drag and drop, cell editing (text fields and their delegate, the field editor of the window).
3. A public API which ApeKitten lacks or has incomplete is added first, as in AppKit, with tests on all backends.
4. The row machinery stays separable from the tree model, so that `NSTableView` can sit on the same rows.

## Problem

The old `NSOutlineView` is a flat list with one native row (and its cell views) per shown item. Every `expandItem:` or
`collapseItem:` reloads all rows; finding a row or an item is a linear scan. Restoring N expanded folders is therefore
N reloads of up to all rows: quadratic (measured: 56 s for 300 folders of 10 items). That is the media library's
"delete a character / clear the search" hang.

## Parts (all in ApeKitten/AppKit, shared)

Status: all done and switched on for Windows, GTK3 and GTK4 (single code, nothing platform specific).

1. `_CROutlineModel.{h,m}`: the tree of loaded items, no view code.
2. `NSOutlineView.m` (new, replaces the old file, about 1,450 lines): `NSOutlineView : NSTableView` public API, rows from
   the model; the visible rows (plus 4) have `NSTableRowView`s with their cell views, reused through queues; drawing of
   background, stripes, selection, arrows and the drop mark in `drawRect:`; mouse, keys, drag and drop, editing through
   the cell views' own fields. The "row machinery" (visible window, queues, row views) is inside this file, not yet a
   separate base class: splitting it out is the first step of putting `NSTableView` on the same rows.

`NSOutlineView` stays a subclass of `NSTableView` for API compatibility (as in AppKit). The one internal seam: the
table creates a list peer for itself; the outline replaces it by an ordinary view peer through a private override. The
seam goes away when the table itself has no list peer. Everything the outline does to the platform goes through
public views, events, notifications and pasteboard/dragging API.

## Model (done: `_CROutlineModel`)

A node per loaded item: item, parent, index in the parent, children (only once loaded), expandable, group, height,
expanded. Over the children of a node a Fenwick tree of (rows, height) of each child's shown subtree.

| operation | cost (k: children of one node, d: depth, n: items loaded) |
|---|---|
| item to node | O(1), hash table (`hash`, `isEqual:`) |
| row of item, item of row, y of row, row at y | O(d log k) |
| next row | O(1) amortized |
| expand a loaded node, collapse | O(d log k) |
| first expansion of a node | O(k) calls of the data source |
| expand all, `reloadData` | O(shown items) |

A node which was never expanded has no children: the data source is not asked about them. A collapsed node keeps its
loaded children and their state (as AppKit), so expanding it again asks nothing. Proportional to the expanded items
because the data source API requires it: `numberOfChildrenOfItem:`, `child:ofItem:`, `isItemExpandable:`,
`isGroupItem:`, `heightOfRowByItem:` of each of them, and their memory.

## Memory (new requirement)

The old view cost about 4 GB for 35,000 tracks on Linux (about 115 KB per track: a native row and cell views per
item). Target here: the view's memory grows with the number of loaded nodes only, 100 to 200 bytes per node, and
nothing per row which is not shown.

Per loaded node: `CROutlineNode` (item pointer 8, parent 8, children 8, sums 8, counts and flags about 40, own
`below` sum 16, height 8) about 100 bytes, 16 bytes of the Fenwick sums of its parent per child, about 24 to 48 bytes of
the item hash table (load factor at most 0.7, entries 24 bytes). About 150 bytes per node plus what the data source
keeps for the item itself (not the view's). Views: rows in the visible rectangle plus 4 only, reused; views of rows which
scroll away go to a queue capped at the number of visible rows (the rest is released); no cached images or layouts for
rows which are not shown. The benchmark reports peak and steady RSS and bytes per item, old view against new, and the
real app run reports how much of the process RSS is the outline view and how much the data source, cover art and the
runtime tables.

## View

- The outline is the document view of the scroll view; its frame height is the model height (plus header margin). Views
  exist only for the rows in the visible rectangle plus a margin of 4 rows (`documentVisibleRect`); the rows are
  brought up to date on `NSViewBoundsDidChangeNotification` of the clip view, on frame changes and after structural
  changes. Row views and cell views go to reuse queues (`makeViewWithIdentifier:owner:`).
- Structural changes mark the rows stale; one update from the main loop (or at `endUpdates`, or when a row view is
  asked for). Any number of expansions costs one update of the visible rows.
- The outline draws background, stripes, selection and disclosure arrows in `drawRect:` for visible rows only; the drop
  mark is `draggingDestinationFeedbackStyle` drawn in `drawRect:`.
- Events: `mouseDown:` `mouseDragged:` `mouseUp:` `rightMouseDown:` `keyDown:` on the outline; cell controls get their
  clicks through `hitTest:`.
- Cell editing: the cell views are the delegate's `NSTextField`s; editing uses their own public editing
  (`isEditable`, first responder, the window's field editor, `controlTextDidEndEditing:`), no private path.
- Header: `NSTableHeaderView` as a subview which `reflectScrolledClipView:` keeps at the top.

## Selection

A flag on the node and an array of the selected nodes. Rows move by expanding and collapsing without the selection
being touched. `selectedRowIndexes` is O(s d log k) for s selected. Collapsing deselects what it hides (as AppKit).

## Behaviour (macOS as the baseline)

Selection (multiple, Shift range, Command toggle), arrows (up, down; left and right collapse and expand, with Option the
whole subtree), Home, End, Page Up and Down scroll only, Command-A, disclosure click (Option: whole subtree), double
click, drag source and drop target with autoscroll, context menu with `clickedRow`, expand and collapse notifications and
delegate calls, group rows of source lists, expansion state kept by item (`isEqual:`) across `reloadData`.

Not there: type select, column reordering and resizing by the header, `insertItemsAtIndexes:` and friends (use
`reloadItem:reloadChildren:`).

## Public API gaps found so far (added first, with tests, on all backends)

All added, with tests:

1. GTK: scrolling by the user posts `NSViewBoundsDidChangeNotification`.
2. `NSIndexSet` lookups by binary search.
3. `viewWillMoveToWindow:`, `viewDidMoveToWindow`, `viewDidMoveToSuperview`, `didAddSubview:`;
   `invalidateIntrinsicContentSize` re-reads the size (the outline inside a scroll view).
4. Row views place their cell views at the cells' frames (the 0x0 peers bug, see the rendering tests).
5. Label text colour on an emphasized row: a text field in a row whose `interiorBackgroundStyle` is emphasized shows the
   selection's text colour (`_crb_field_set_on_emphasized`, a CSS class on GTK, read when painting on Windows); the
   `textColor` property is unchanged. The inactive selection uses `unemphasizedSelectedContentBackgroundColor`.

Gaps seen but not closed (not needed here): `NSBezierPath closePath`, `NSMutableArray
replaceObjectsInRange:withObjectsFromArray:`, `NSNotificationCenter postNotification:`, `NSIndexSet
isEqualToIndexSet:`, `NSString stringWithCharacters:length:`.

## Measured (Wine, runtime optimisations in; ms)

| | old view 100x10 | new 100x10 | new 35,701 rows |
|---|---|---|---|
| expand everything | 45 (+375 layout) | 1.6 | 32-37 |
| restore folder by folder (clear search) | 4,975 | 5.1 | 53-58 |
| collapse one folder | 80 | 0.6 | |
| cell views asked | 64,297 | 203 | 203 |

Memory (working set under Wine): about 0.7 MB fixed; 300 bytes per item in the data source, 331 bytes per item for the
view with everything open, about 845 bytes per item after one full scroll (one-time, no growth in more passes): 35 MB
for 35,000 items, accepted.

## Tests

`tests/test_outline_view.m` (model and behaviour: 9 tests; rendering: text in plain cells, in CocoaUI-style cell views,
arrows and indentation, rows after collapse, selected rows in the three states (unselected, emphasized, inactive),
group rows, scrolled rows), `tests/render_view.h` (renders a view to pixels on Windows and GTK), the benchmark
`tests/bench/outline_bench.m` (`make -f Makefile.windows bench-outline`).

## Later

- Optimisation ideas (not needed at 35 MB for 35,000 items): drop the hash table for items which are never looked up by
  item (use the node pointer), pack the node (16-bit flags, 32-bit counts), no per-child sums while a node has one
  child, release the loaded children of collapsed nodes after a while, share the Fenwick arrays of small nodes.
- No column header is shown by the outline (CocoaUI sets `headerView = nil` for all its outlines): the header view with
  resizing and reordering comes with the table on the same rows.
- Not implemented: type select, column reordering/resizing, `insertItemsAtIndexes:` and friends, the legacy
  `outlineView:writeItems:toPasteboard:`.
- `NSTableView` on the same row machinery (split it out of `NSOutlineView.m` first), then the list peers
  (`CRTable.m`) of both backends and the private `_createPeer` seam go.
- From the maintainer's retest: ellipsis for clipped text, sidebar resizing, one font for group and item
  titles, bold selected items, Option-click on a group, inline editing only on the second click of a selected row.

# NSTableView on the same rows: design addition

## Inventory of the old tables (read before deleting `gtk/CRTable.m`, `win32/CRTable.m`, `_crb_table.h`)

Everything below must still work: columns with width/min/max/hidden/title; header display (titles, thin line between
titles, 28 pt); fitting of the columns to the visible width (`columnAutoresizingStyle`, `sizeLastColumnToFit`);
value based cells (`objectValueForTableColumn:row:`, attributed strings give the font, `dataCell` font), editable value
cells (`setObjectValue:forTableColumn:row:`, `shouldEditTableColumn:row:`, unchanged value not set); view based cells
(`viewForTableColumn:row:`, reuse by identifier); row views from the delegate; row heights (fixed, `heightOfRow:`);
alternating row colours; source list style (rounded selection, chevrons, small title, 32 pt rows); table styles and
margins (`_getMarginsLeft:...`); selection (single, multiple with Shift/Command(Control), deferred click on a
multi-selection, `selectionIndexesForProposedSelection:`, group rows not selectable, `allowsEmptySelection`,
`selectRowIndexes:`, selection kept by index and clamped across `reloadData`, selection while the reload is pending);
emphasis (accent colour with the focus, grey without); keys (Up/Down/Home/End/PageUp/PageDown move the selection,
Return edits the first editable cell of the selected row else activates; Tab between cells); double click action,
single action; secondary click selects the row (when not selected) and `clickedRow`; `rowAtPoint:`,
`frameOfCellAtColumn:row:`, `rowForView:`, `viewAtColumn:row:`, `rowViewAtRow:`, `scrollRowToVisible:`;
`insertRowsAtIndexes:`, `removeRowsAtIndexes:`, `moveRowAtIndex:toIndex:` (these three only scheduled a reload),
`beginUpdates`/`endUpdates` (no-ops), `noteHeightOfRowsWithIndexesChanged:`, `reloadDataForRowIndexes:` (all);
drag source (`pasteboardWriterForRow:` or legacy `writeRowsWithIndexes:`, session callbacks, masks, row pictures),
drop destination (proposal from the pointer: on / above / after the last, `validateDrop:`, `setDropRow:`, feedback
styles, `acceptDrop:`); `editColumn:row:withEvent:select:`.
Not supported by the old tables and therefore not required: sort descriptors, column reordering/resizing by the user,
type select, grid lines, autosave of the column state (the properties were stored only).

## Structure

- `NSTableView` is the row base: ivars and machinery in `_CRTableRows.m` (a category), the public API and the plain
  list model in `NSTableView.m`. The base only talks to a *row model* through a handful of hooks (`_modelRowCount`,
  `_modelOffsetOfRow:`, `_modelRowAtOffset:`, `_modelHeightOfRow:`, `_modelTotalHeight`, the selection hooks, the cell
  maker and the cell frame). The list model is the table's own (fixed-height fast path: no array at all; variable
  heights: one prefix sum array, binary search); the tree model is `_CROutlineModel` (NSOutlineView overrides the hooks).
- The base owns: rows with views (visible rows plus spare rows, reuse queues), emphasis, scroll observation and size,
  drawing of background, stripes, selection and the drop mark, mouse (selection with modifiers, deferred click,
  click-to-edit, double click, press to drag), keys, drag source and destination, the header view.
- Header: `NSTableHeaderView` draws the titles and separators and is a subview of the table kept at the top of the
  visible rect; the rows start below it (`_rowsTop` = header height + the style's margin). Dragging near a separator
  resizes a column (`allowsColumnResizing`), dragging a title reorders (`allowsColumnReordering`).
- Cell editing (value cells and view cells): fields are ordinary `NSTextField`s. The table's `hitTest:` hands a click
  to an editable (or selectable) text field only when its row is already selected or the field is being edited; the
  first click selects the row (the table gets it), the next click on the field of the selected row starts editing in
  the field itself, a click anywhere else makes the table the first responder, which ends editing. With a
  `doubleAction` no extra delay is needed because the click goes to the field.
- All of `_crb_table_*`, `CRTable.m` (both), `_CRWin32Table` and the GTK "cell mode" of text fields go.

## Performance

100,000 rows: nothing per row except one `CGFloat` in the prefix array when the heights vary (and none when they are
fixed); selection is an index set (ranges); only the rows which show have views. Benchmark: `tests/bench/table_bench.m`.
