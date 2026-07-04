# Sprint 1 — Validation Checklist

Run these tests on a system with **g++ (≥11)** and **Qt6 (≥6.5)**.

## Build

```bash
cd røhdinn
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64
cmake --build build
```

## Tests (all manual, visual)

### 1. Layout & Structure
1. [ ] App window opens with three zones: sidebar (left), top bar (top), document (remaining space).
2. [ ] Sidebar has 44px header ("Notas" + "+" button), search box, page list.
3. [ ] Top bar shows breadcrumb `>` and theme dropdown.
4. [ ] Document area has a centered white/light page rectangle with rounded corners.
5. [ ] Window resize re-centers the page (up to `pageMaxWidth` = 960px).

### 2. Page CRUD
1. [ ] Click **+** → new page appears in sidebar, document shows empty paragraph block.
2. [ ] Click another sidebar page → document switches to that page.
3. [ ] Type text in one page, switch away and back → text persists.

### 3. Block Editing
1. [ ] Type into a paragraph block → text appears correctly.
2. [ ] **Enter** at any point → new block created below; focus moves to new block.
3. [ ] **Shift+Enter** → new line inside same block (no new block).
4. [ ] **Backspace** on empty block (not first) → block removed; focus moves to previous block.
5. [ ] **Backspace** on empty first block → nothing happens (block preserved).

### 4. Block Navigation (↑↓)
1. [ ] **↑** at cursor position 0 → focus moves to previous block.
2. [ ] **↓** at cursor end → focus moves to next block.
3. [ ] **↑** on first block → cursor stays at position 0 (no wrap).
4. [ ] **↓** on last block → cursor stays at end (no wrap).

### 5. Theme Switch
1. [ ] Click theme dropdown → lists 4 themes: BlackBook, Dark, Dracula, Light.
2. [ ] Select any theme → all colors (bg, fg, accent, scrollbar) switch **instantly** (no crossfade).
3. [ ] Select another theme → switches again instantly.
4. [ ] Sidebar accent text is readable on all themes.

### 6. Sidebar Keyboard Navigation
1. [ ] Click a page in sidebar → page loads; click another → loads.
2. [ ] Tab into sidebar page list → **↑/↓** navigates pages.
3. [ ] **Enter** on a highlighted page → loads that page.
4. [ ] Search box filters page list as you type.

### 7. Scalability / Stress
1. [ ] Create 100+ blocks via repeated **Enter** → no lag, smooth scrolling.
2. [ ] Scroll through 100+ blocks → ListView only creates visible delegates (verify with debug output or performance tools).
3. [ ] Rapid typing in a block → no cursor jumps, no text corruption.

### 8. Edge Cases
1. [ ] Delete all but one block → last block cannot be deleted.
2. [ ] Very long text in one block → word wrap and scrollbar work.
3. [ ] Window narrows to < 400px → page fills width (no overflow).
4. [ ] Sidebar resize handle works (if implemented).

---

**Date tested:** _
**System:** _
**Result:** [   ] PASS / [   ] FAIL

**Notes:**
