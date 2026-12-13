# IMS UI Upgrade - Enterprise Design Layer

This release restyles IMS with an IBM Carbon-inspired design system and adds
animation plus several productivity features. All existing screens, database
code and business logic are unchanged; the new layer sits on top.

## What is new

### Design system (`ims_theme.*`)
* Carbon-style **Light** ("White") and **Dark** ("Gray 100") themes, IBM Blue `#0F62FE`.
* One application-wide stylesheet built from design tokens (colours, borders, states).
* Flat cards with hairline borders, bottom-border form fields, square-ish buttons,
  slim scrollbars, styled tables / tabs / menus / tooltips.
* Theme choice is remembered between launches (QSettings, does not touch the DB path).
* The old inline styles in the `.ui` files are removed at runtime the first time each
  window opens, and widgets are tagged with semantic roles (card, nav, primary,
  danger, field, hero ...) that the stylesheet targets. The `.ui` files themselves
  are untouched, so you can still edit them in Qt Designer.
* Charts follow the theme (IBM Blue series, themed axes/grid) and animate on load.

### Animation (`ims_fx.*`)
* Every window fades in; dashboard pages fade + slide up when you switch sections.
* KPI numbers ("Total Products : 1,234") count up from zero.
* KPI cards lift with a soft blue shadow on hover and get a coloured accent stripe.
* Sidebar icons swap to blue on hover / active.
* Failed login shakes the button.
* The splash screen no longer freezes the UI (`QThread::sleep` replaced by an event-loop wait).

### New features
| Feature | How to use |
| --- | --- |
| **Command palette** | `Ctrl+K`, type "prod", Enter. Jump to any page or start Add Product / Sale / Order / Promotion / Stock adjustment. |
| **Inventory Explorer** | New sidebar entry "Inventory". Live search, category filter, low-stock toggle, click-to-sort columns, colour-coded status, suggested reorder quantity, KPI strip. |
| **CSV export** | "Export CSV" in the Explorer exports exactly the rows on screen (UTF-8 with BOM for Excel) and writes an audit-log entry. |
| **Dark mode** | `Ctrl+T`, the status-bar button, or the palette. |
| **Toast notifications** | Non-blocking messages bottom-right (`Toast::notify(this, "Saved", Toast::Success)`). |
| **Status bar** | Signed-in user and role, live clock, theme switch, shortcut hint. |
| **Smoother login** | No blocking "Login Success" dialog; errors shown as toasts. |

## New files
```
ims_theme.h/.cpp     ThemeManager: tokens, QSS, role tagging, chart styling
ims_fx.h/.cpp        Fx: fade, page transition, count-up, hover lift, shake
ims_toast.h/.cpp     Toast notifications
ims_palette.h/.cpp   Ctrl+K command palette
ims_explorer.h/.cpp  Inventory Explorer page
```
`IMS.pro` already lists them. Re-run qmake (or "Run qmake" in Qt Creator) before building.

## Modified files
`main.cpp` (installs the theme, non-blocking splash), `mainwindow.cpp` (toasts, shake),
`dashboard.h/.cpp` (nav highlighting via properties instead of per-click inline styles,
status bar, shortcuts, Explorer page, palette), the three chart widgets (one extra line
each), `IMS.pro`.

## Build
Qt 6 (Widgets, Sql, Charts) and a C++17 compiler, same as before:
```
qmake IMS.pro && make      # or open IMS.pro in Qt Creator and press Run
```

## Customising
* Brand colour / surfaces: edit `ThemeManager::tokens()` in `ims_theme.cpp`.
* A new button style: set `button->setProperty("role", "primary" | "danger" | "ghost")`.
* A new card: `frame->setProperty("role", "card")`.
* Keep a widget out of the automatic styling: set `setProperty("ims_managed", true)` on it.

## Note
This layer was written without access to a Qt toolchain in the authoring environment,
so it has not been compiled or run there. Expect to do a first build and fix any small
compile or visual issues; see the list in the project hand-off notes.

---

# Round 2 - Advanced views, Appearance controls, demo database

## New pages (sidebar)
| Page | What it is |
| --- | --- |
| **Overview** (new landing page) | KPI cards (30-day revenue and sales, pending orders, stock needing attention, active promotions, stock value), 14-day revenue bars with hover tooltips, top products, stock alerts, recent activity, and quick-action buttons. |
| **Inventory** | Products grid: search, category filter, low-stock toggle, status chips, suggested reorder quantity, CSV export. |
| **Data Center** | The "advanced view" for every module. Ten data sets: Sales, Orders, Order lines, Suppliers, Customers, Employees, Promotions, Stock adjustments, Notifications, Audit log. |

Every Data Center grid has: KPI strip, search across all columns, status filter, column chooser,
click-to-sort, a **record-details panel** showing every field of the selected row, footer totals, and CSV export.
Views are hidden behind the existing `advance_view_*` / dashboard permissions (a locked item shows a padlock).
Employee pay columns are only shown to admins; passwords, bank and ID numbers are never queried.

## Appearance & preferences (Ctrl+,)
* Theme: Light / Dark
* Accent colour: IBM Blue, Purple, Teal, Magenta, Orange, Green, Slate (buttons, links, charts, selection all follow)
* Density: Comfortable / Compact (buttons, fields, tables, sidebar)
* Text size: 9-15 pt
* Motion: switch all animations and transitions off
* Everything applies live and is remembered. "Reset to defaults" is one click.

## Other controls
* `Ctrl+B` or the status-bar button collapses the sidebar to an icon rail (tooltips show names).
* The Ctrl+K palette now also opens any Data Center view ("Open Orders (advanced view)"), Appearance and the sidebar toggle.
* The status bar has quick buttons for theme, sidebar and Appearance.

## Demo / test database
`docs/Tester/Testing_Database_File/i_m_s_demo.db` - 56 products across 7 categories (5 out of stock, 7 low),
150 sales, 60 orders (31 completed / 20 pending / 9 cancelled), 129 order lines, 25 stock adjustments,
8 suppliers, 15 customers, 12 employees with differing permissions, 6 promotions (active / upcoming / expired),
21 notifications and 70 audit entries spread over the last 60 days.

Install: close IMS, then copy the file to `%APPDATA%\IMS\i_m_s.db` (rename it to `i_m_s.db`, replacing the old one).

| Role | Login | Password |
| --- | --- | --- |
| Admin | username `admin`, PIN `1234` | `Admin@123` |
| Employee (manager, all permissions) | `priya@northwind.test` | `Emp@12345` |
| Employee (inventory only) | `rahul@northwind.test` | `Emp@12345` |
| Employee (sales/orders only) | `sneha@northwind.test` | `Emp@12345` |

Regenerate it any time (fresh dates, same schema as the app) with:
```
python3 tools/generate_test_db.py [output.db]
```

## Fixes
* `Qt::PointingHand` -> `Qt::PointingHandCursor` (compile error reported after round 1).

## New files in round 2
```
ims_datagrid.h/.cpp     generic SQL-driven advanced grid + detail panel
ims_datacenter.h/.cpp   Data Center hub, ten data sets, permission gating
ims_overview.h/.cpp     Overview page + MiniBars chart
ims_appearance.h/.cpp   Appearance & preferences dialog
tools/generate_test_db.py   demo database generator
```

---

# Round 3 - Analytics dashboard, dark-mode charts, cleaner windows

## Fixed from your screenshots
* **Charts unreadable in dark mode** (light plot area, white text): chart views and plot areas are now transparent and themed (grid, axes, legend, accent-coloured series).
* **Cut-off axis labels** ("Produ...", "20..."): category/date labels are angled and smaller so they fit.
* **"Advance View" buttons removed** from every card and page. The Data Center page replaces them.

## Overview = main analytics dashboard
* KPI cards with **period-over-period change** (revenue and sales vs the previous 30 days)
* **Revenue trend** (smooth area chart, hover tooltips, total / best day / daily average)
* **Sales by category** (donut + legend)
* **Order pipeline** (donut by status)
* **Top products** and **Top customers** (bar lists)
* **Stock health** (in stock / low / out of stock bar)
* Stock alerts, recent activity and quick-action buttons
All charts are drawn by IMS itself, follow the theme and accent colour, and animate in.

## Whole-UI polish
* Login: split-screen with a large brand panel, form centred with a maximum width, responsive when maximised.
* Sign-up, forgot / reset password and other single-panel windows: content is shown as a centred sheet when the window is maximised instead of stretching edge to edge.
* All dialogs use the same Carbon-style fields, buttons and spacing.

## More controls (Ctrl+,)
Corner style (Sharp / Soft / Round) and font family were added to theme, accent, density, text size and motion.

---

# Round 4 - New layouts for login and every form window

The original `.ui` layouts for the screens below were replaced with new responsive designs.
Every widget name the C++ code uses was kept, so behaviour is unchanged (a script verified
that no referenced widget or auto-connected slot was lost).

| Window | New design |
| --- | --- |
| **Login** | Split screen: brand panel (headline, three feature lines) + sign-in card (max 460 px, centred). Role switch is a clear "Switch to Admin / Employee login" button. Enter submits. Below 860 px wide the brand panel hides and the form fills the window. |
| **Sign up (Register)** | Scrollable page with one centred card, logo picker + live business-name preview, two-column field grid (one column on narrow windows is handled by the scroll area), recovery PIN, show-passwords toggle. |
| **Forgot / Reset password** | Clean single-card dialogs with role chip, short instructions and a full-width action button. |
| **Add product / Add order** | Form card on the left, product/customer picker table on the right; both resize with the window. |
| **Add promotion / adjustment / supplier / customer** | Centred form card, two columns when there are many fields. |
| **Update / Delete (products, orders, sales, promotions, employees, permissions, admin)** | Title, a large picker area that fills the window, and the action button(s) at the bottom. |

Not redesigned (kept as they were, but they get the global theme): Add sales (tabbed), Add employee (long permission form),
discount checker, notification and activity windows.

The original `.ui` files are kept in `docs/original_ui/` if you ever want to compare.

---

# Round 5 - Module dashboards, Reports & Tools, SVG branding

## Every module page redesigned
Products, Sales, Orders, Employees, Promotions, Stock adjustments and Activity now share one layout:
**title + action buttons -> compact KPI tiles -> charts -> searchable records table with a details panel.**
The old big cards are gone (the duplicated "Total Inventory Count..." text too). The Add / Update / Delete
buttons call the same original code, so permission checks and dialogs are unchanged.
The original pages still exist underneath; "Manage log entries" on the Activity page opens the original log manager.

| Module | KPI tiles | Charts |
| --- | --- | --- |
| Products | products, units, stock value, out of stock, low stock, categories | stock value by category, top sellers, lowest stock |
| Sales | sales, revenue, today, units, average sale, customers | revenue trend, revenue by category, top customers |
| Orders | orders, pending, completed, cancelled, value, average | orders per day, pipeline, most ordered products |
| Employees | total, active, inactive, departments, average salary, payroll (admin) | by department, by type, salary / headcount |
| Promotions | total, active, upcoming, expired, average and best discount | campaign status, discount by promotion |
| Adjustments | count, added, removed, net, products touched, today | per day, adds vs removals, top reasons |
| Activity | events, users, today, sign-ins, exports | events per day, by action, by user |

Numbers refresh when the window regains focus (after closing a dialog) and every 20 seconds.

## Reports & Tools (new sidebar entry, F1)
* **PDF and CSV reports:** inventory valuation, low stock and reorder list, sales (30 days), orders register, customer value.
  PDFs are branded, paginated and include totals; every export is written to the audit log.
* **Backup and restore (admin):** one-click consistent database backup; restore with a safety copy and validation.
* **Keyboard shortcut reference** and **About**.

## More
* **Ctrl+K live search:** type 2+ letters to find products and customers and jump straight to them.
* **Getting-started checklist** on the Overview for new workspaces (supplier, product, customer, sale, team member).
* **SVG everywhere new:** logo (`resources/logo/logo.svg`), splash screen (`splash.svg`), and a grey/blue sidebar icon set.
  The login brand mark and window icons are vectors; the old PNGs remain only as a splash fallback.

---

# Round 6 - Company-once sign-up, notification centre, analytics dashboard, avatars, team editor

## 1. Register a company only once
* No company yet: the login shows a "No company registered yet" note and the **Register your company** button.
* Company exists: the button disappears; a **Workspace: <name>** badge and an **About this workspace** button
  (company, address, administrator contact, and how to get an account) take its place.
* After registering, returning to the login screen updates it immediately.

## 2. Notification centre (modern)
Cards with colour-coded risk / info, relative time ("5 min ago"), **Dismiss** and **Restore** per item,
**Dismiss all**, filter chips with live counts (Unread / All / Risk / Info), empty state, and an unread tooltip on the sidebar.
Dismissing marks as read, so history is kept and automatic alerts are not re-created.

## 3. Team editor (Add employee / Update employee / Update permissions)
One modern window replaces the old raw tables:
* Searchable team list with avatars, status and role.
* Personal, Job, Pay (administrators only) and Account cards; **Reset password** (temporary password with Copy button)
  and **Unlock account**.
* **Permissions:** six groups of switches with All / None per group and presets (No access, Viewer, Staff, Manager, Full access).
* New employees get a generated temporary password and must change it at first sign-in.
Only administrators can edit permissions.

## 4. Dashboard = analytics
New period selector (7 / 30 / 90 days) and:
sparkline KPI tiles with change vs the previous period, **7-day revenue forecast** (linear trend), three **gauges**
(stock health, orders completed, repeat customers), **sales calendar heatmap** (20 weeks), **ABC / Pareto analysis**,
**weekly revenue by category** (stacked), **weekday x hour heatmap**, order volume, running-low list, revenue by weekday
and customer mix. Every chart has hover tooltips and animates in.

## 5. Settings: profile and avatars
* New profile card at the top of Settings with a generated **human avatar** (SVG): 8 hair styles, 8 hair colours,
  6 skin tones, 8 outfits, 10 backgrounds, 5 accessories, plus **Shuffle**, **Customize** and **Upload photo**.
* The avatar also appears in the status bar and on the Overview. Choices are remembered per user.
* Quick buttons: Appearance, Dark / light, Shortcuts & backup.

---

# Round 7 - Account recovery (v6.1.0)

* **Recover your account** on the login screen: prove identity with a **recovery key** or **security questions**, see the
  username and email, set a new password and PIN, unlock the account.
* **Reports > Account recovery** (administrators): create the recovery key, set security questions, open the recovery centre.
  A reminder appears at first sign-in until a key exists.
* **Recovery centre** (Users page, palette, Reports): look up employee login emails, reset passwords, unlock accounts.
* **`tools/ims_recovery.py`**: separate last-resort tool for when nothing else is available.
* Two tables (`recovery_keys`, `recovery_questions`) are created automatically the first time they are needed; no existing table is changed.
See `docs/Account_Recovery.md`.

---

# Round 8 - Self-updating database, onboarding, auto-lock, daily backups (v6.2.0)

* **Migration (`ims_migrate.*`)**: at start-up and on every sign-in IMS checks that each table added after the original schema
  exists and creates the missing ones (`ims_meta`, `recovery_keys`, `recovery_questions`). Safe to run repeatedly; logged in the audit trail.
* **Recovery reminders**: shown on every administrator sign-in until a recovery key and security questions both exist; a
  "Needs your attention" card on the Overview; onboarding right after company registration.
* **Auto-lock (`ims_autolock.*`)**: locks after inactivity (Appearance > Security, default 30 min) or with Ctrl+L; needs the password to unlock; 5 wrong tries close IMS.
* **Daily backups (`ims_backup.*`)**: automatic, once a day, newest 7 kept in a `backups` folder beside the database; on by default, switch in Reports.
* **Check my recovery key**, **What's new** dialog, version shown in the status bar and About.

---

# Round 9 - Responsive layout (v6.2.1)

* **Sidebar:** collapses to a 72 px icon rail automatically when the window is narrower than 1100 px and expands again on wide
  windows; `Ctrl+B` / the status-bar button still toggle it by hand. It now **scrolls vertically** when the window is short.
  (Root cause of the old "Sidebar" button doing nothing visible: the width is owned by the outer frame, which the .ui fixed at 200 px.)
* **Pages reflow instead of scrolling sideways** (`ims_responsive.*`): `FlowLayout` wraps button rows and filter chips,
  `FlowRow` places cards side by side on wide windows and stacks them on narrow ones, `TileGrid` chooses the number of KPI-tile
  columns from the available width. Applied to Overview, Dashboard, every module page, Data Center, Inventory, Notifications and Reports.
* Page-level horizontal scroll bars are switched off; wide tables keep their own scroll bar.
* The record-details panel hides itself below 900 px, and the Data Center list narrows on small windows.
