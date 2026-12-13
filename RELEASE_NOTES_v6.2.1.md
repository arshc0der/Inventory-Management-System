# 📱 IMS v6.2.1 — Works on Small Screens

**Released:** 13 December 2026  |  **Previous release:** v6.2.0  |  **Type:** Patch release (layout only, no data or behaviour changes)

## ✨ What's new
- **Responsive sidebar.** It collapses to a slim icon rail on small windows (under 1100 px) and expands again on large ones.
  `Ctrl+B` or the status-bar **Sidebar** button still toggles it by hand. When the window is short, the sidebar **scrolls** so every entry stays reachable.
- **Pages reflow instead of scrolling sideways.** Button rows and filter chips wrap, KPI tiles pick their column count from the available width,
  and chart cards sit side by side on wide windows and stack on narrow ones.
  Applied to Overview, Dashboard, every module page, Data Center, Inventory, Notifications and Reports.
- **Tables** keep their own scroll bar; the page itself no longer scrolls horizontally. The record-details panel hides below 900 px.

## 🐞 Fixes
- The **Sidebar** toggle hid the labels but did not narrow the sidebar. It now resizes properly.
- Large toolbars (search + filters + buttons) no longer force the window to be wide.

## 🧱 Under the hood
- New: `ims_responsive.h/.cpp` (`FlowLayout`, `FlowRow`, `TileGrid`)
- Changed: `dashboard`, `ims_theme`, `ims_overview`, `ims_analytics`, `ims_modulepage`, `ims_datagrid`, `ims_datacenter`, `ims_explorer`, `ims_notifications`, `ims_tools`, `ims_whatsnew`, `ims_version.h`, `IMS.pro`
- No database changes.

## ⬆️ Upgrading from v6.2.0
Replace the files, run **qmake**, rebuild. Nothing else to do.
