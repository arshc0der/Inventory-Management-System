<div align="center">

<img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/store-art/super-hero-art-3840x2160.png" alt="IMS - Inventory Management System" width="100%"/>

<br/><br/>

<img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/store-art/app-tile-300x300.png" alt="IMS logo" width="110"/>

# Inventory Management System

**Modern, secure and modular inventory software for small and medium businesses.**
Built with Qt 6 and C++. Free and open source.

<br/>

<a href="https://apps.microsoft.com/detail/9p0jjx40lsk5?referrer=appbadge&mode=direct">
  <img src="https://get.microsoft.com/images/en-us%20dark.svg" width="200" alt="Get it from Microsoft Store"/>
</a>

<br/><br/>

<img src="https://img.shields.io/badge/status-Beta-yellow.svg" alt="Status"/>
<img src="https://img.shields.io/github/license/arshc0der/Inventory-Management-System?color=green" alt="License"/>
<img src="https://img.shields.io/badge/platform-Windows-blue.svg" alt="Platform"/>
<img src="https://img.shields.io/badge/language-C++-00599C.svg" alt="C++"/>
<img src="https://img.shields.io/badge/framework-Qt%206-41cd52.svg" alt="Qt 6"/>
<img src="https://img.shields.io/badge/security-SHA--256-red.svg" alt="SHA-256"/>
<img src="https://img.shields.io/badge/PRs-welcome-orange.svg" alt="PRs welcome"/>

<br/>

<img src="https://img.shields.io/github/stars/arshc0der/Inventory-Management-System?style=social" alt="Stars"/>
<img src="https://img.shields.io/github/forks/arshc0der/Inventory-Management-System?style=social" alt="Forks"/>
<img src="https://img.shields.io/github/last-commit/arshc0der/Inventory-Management-System" alt="Last commit"/>
<img src="https://img.shields.io/github/issues/arshc0der/Inventory-Management-System" alt="Issues"/>

<br/><br/>

[Download](#-download) ·
[Features](#-features) ·
[Screenshots](#-screenshots) ·
[Getting Started](#-getting-started-for-contributors) ·
[Contributing](#-how-to-contribute) ·
[Support](#-support-and-community)

</div>

---

## 📖 Table of Contents

- [About](#-about)
- [Download](#-download)
- [Features](#-features)
- [Screenshots](#-screenshots)
- [Tech Stack](#-tech-stack)
- [Getting Started for Contributors](#-getting-started-for-contributors)
- [How to Contribute](#-how-to-contribute)
- [Ideas for First Contributions](#-ideas-for-first-contributions)
- [Community](#-contributors)
- [Star History](#-star-history)
- [Known Issues](#-known-issues)
- [Support and Community](#-support-and-community)
- [License](#-license)

---

## 🏪 About

**IMS** is a desktop application that helps small and medium businesses stay on top of their stock. Track products, process sales and orders, adjust stock, manage your team and see what is happening in your business, all from one clean and fast interface.

<p align="center">
  <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/IMS.png" alt="IMS preview" width="90%"/>
</p>

**Why IMS?**

| | |
|---|---|
| 🔒 **Secure** | Passwords are hashed with SHA-256 and access is role-based. |
| ⚡ **Fast and native** | Written in C++ with Qt 6 Widgets. No browser, no lag. |
| 🧩 **Modular** | Each area (products, sales, users, promotions) is its own module. |
| 🌍 **Open source** | MIT licensed. Read it, use it, improve it. |

---

## 📥 Download

> For the safest, verified install, **use the official Microsoft Store**.

<a href="https://apps.microsoft.com/detail/9p0jjx40lsk5?referrer=appbadge&mode=direct">
  <img src="https://get.microsoft.com/images/en-us%20dark.svg" width="200" alt="Get it from Microsoft Store"/>
</a>

Prefer the manual installer? Grab `IMS_Setup.exe` from the [Releases page](https://github.com/arshc0der/Inventory-Management-System/releases), run it, then launch IMS from your desktop or Start menu.

---

## ✨ Features

| Module | What it does |
|---|---|
| 📊 **Dashboard** | One-screen overview of your inventory and key numbers. |
| 📦 **Product Management** | Add, update, delete and track products. |
| 🧾 **Sales and Orders** | Process transactions and manage customers. |
| 🔧 **Stock Adjustments** | Record damage, returns and other stock changes. |
| 👥 **User Management** | Create users with role-based permissions. |
| 🏷️ **Promotions** | Manage discounts and offers. |
| 🔔 **Activity Logs and Notifications** | See who did what, and stay updated in real time. |
| 🔐 **Secure Login** | SHA-256 password hashing. |

### 🎨 Enterprise Design Layer

Carbon-inspired light and dark themes, smooth page transitions, animated KPIs, a **Ctrl+K command palette**, an **Inventory Explorer** (search, filter, sort, CSV export) and toast notifications.
Details are in [UI_UPGRADE.md](UI_UPGRADE.md).

---

## 🖼️ Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/01-overview.png" alt="Overview"/>
      <br/><b>Overview</b>
    </td>
    <td align="center" width="50%">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/02-analytics.png" alt="Analytics"/>
      <br/><b>Analytics</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/03-products.png" alt="Products"/>
      <br/><b>Products</b>
    </td>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/04-sales.png" alt="Sales"/>
      <br/><b>Sales</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/05-data-center.png" alt="Data Center"/>
      <br/><b>Data Center</b>
    </td>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/06-team-access.png" alt="Team Access"/>
      <br/><b>Team Access</b>
    </td>
  </tr>
</table>

<details>
<summary><b>📸 See all screenshots</b></summary>
<br/>

<table>
  <tr>
    <td align="center" width="50%">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/07-orders.png" alt="Orders"/>
      <br/><b>Orders</b>
    </td>
    <td align="center" width="50%">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/08-deep-insights.png" alt="Deep Insights"/>
      <br/><b>Deep Insights</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/09-inventory.png" alt="Inventory"/>
      <br/><b>Inventory</b>
    </td>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/10-promotions.png" alt="Promotions"/>
      <br/><b>Promotions</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/11-stock-adjustments.png" alt="Stock Adjustments"/>
      <br/><b>Stock Adjustments</b>
    </td>
    <td align="center">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/12-notifications.png" alt="Notifications"/>
      <br/><b>Notifications</b>
    </td>
  </tr>
  <tr>
    <td align="center" colspan="2">
      <img src="https://raw.githubusercontent.com/arshc0der/Inventory-Management-System/refs/heads/main/store-assets/screenshots/13-activity.png" alt="Activity" width="50%"/>
      <br/><b>Activity</b>
    </td>
  </tr>
</table>

</details>

---

## 🛡️ Tech Stack

| Layer | Technology |
|---|---|
| Language | C++ |
| UI framework | Qt 6 (Widgets) |
| Database | SQLite |
| Security | SHA-256 password hashing |
| Platform | Windows |

---

## 🚀 Getting Started for Contributors

New to open source or to Qt? This section takes you from zero to a running copy of IMS.

### 1. What you need

| Tool | Why |
|---|---|
| [Git](https://git-scm.com/downloads) | To download the code and send your changes. |
| [Qt 6](https://www.qt.io/download-qt-installer) with **Qt Creator** | The framework and the editor used to build IMS. |
| A C++ compiler | **MSVC** (Visual Studio Build Tools) or **MinGW**. The Qt installer can install MinGW for you. |
| A [GitHub account](https://github.com/signup) | To fork the project and open pull requests. |

> 💡 **Tip:** In the Qt installer, choose a Qt 6 version for your compiler (for example *MinGW 64-bit* or *MSVC 2019/2022 64-bit*) and make sure **Qt Creator** is ticked.

### 2. Get the code

```bash
# 1. Fork the repo on GitHub (the Fork button, top right), then:
git clone https://github.com/<your-username>/Inventory-Management-System.git
cd Inventory-Management-System

# 2. Connect the original repo so you can stay up to date
git remote add upstream https://github.com/arshc0der/Inventory-Management-System.git
```

### 3. Build and run

1. Open **Qt Creator**.
2. Choose **File → Open File or Project…** and select the project file in the repository root (`CMakeLists.txt` or the `.pro` file).
3. When asked, pick a **Kit** that matches the Qt 6 and compiler you installed, then click **Configure Project**.
4. Press **Ctrl+R** (the green ▶ button) to build and run.

If something fails to build, [open an issue](https://github.com/arshc0der/Inventory-Management-System/issues/new) with the error message. That is a valuable contribution too.

---

## 🤝 How to Contribute

Every kind of help is welcome: code, bug reports, documentation, translations, design ideas and screenshots.

### The workflow

```text
Fork  →  Branch  →  Change  →  Commit  →  Push  →  Pull Request
```

```bash
# Start from the latest code
git checkout main
git pull upstream main

# Create a branch with a clear name
git checkout -b feature/short-description      # or fix/short-description

# ...make your changes, build and test them...

git add .
git commit -m "Add: short description of what you changed"
git push origin feature/short-description
```

Then open your fork on GitHub and click **Compare & pull request**. In the description, explain what you changed and why. Add a screenshot if you changed the UI.

### Good contributions checklist

- [ ] The app builds and runs with your change
- [ ] You tested the screen or feature you touched
- [ ] Your change is focused (one idea per pull request)
- [ ] Your commit messages say what changed
- [ ] You added screenshots for any UI change

### Commit message style

| Prefix | Use for |
|---|---|
| `Add:` | A new feature or file |
| `Fix:` | A bug fix |
| `Update:` | An improvement to something existing |
| `Docs:` | Documentation only |
| `Refactor:` | Code cleanup with no behavior change |

### Reporting bugs and requesting features

- 🐛 **Bug?** [Open an issue](https://github.com/arshc0der/Inventory-Management-System/issues/new). Tell us your Windows version, what you did, what you expected and what happened. Screenshots help a lot.
- 💡 **Idea?** [Open an issue](https://github.com/arshc0der/Inventory-Management-System/issues/new) and describe the problem you want solved.
- 🔒 **Security concern?** Please do not post it publicly. Contact [@arshc0der](https://github.com/arshc0der) directly.

### Be kind

Be respectful and patient, especially with people on their first pull request. Everyone here is learning.

---

## 🌱 Ideas for First Contributions

Not sure where to start? These are good beginner-friendly directions:

| Area | Idea |
|---|---|
| 📝 Docs | Fix typos, improve this README, add setup tips for your OS. |
| 🎨 UI | Polish spacing, icons, or the light and dark themes. |
| 🐛 Bugs | Pick an open [issue](https://github.com/arshc0der/Inventory-Management-System/issues) and try to reproduce it. |
| 📤 Data | Improve CSV export or add new export options. |
| 🌐 Reach | Add translations or suggest accessibility improvements. |
| ✅ Quality | Test the app and report anything confusing. |

Look for issues labelled **good first issue** or **help wanted**.

---

## 👥 Contributors

Thanks to everyone who helps make IMS better.

<a href="https://github.com/arshc0der/Inventory-Management-System/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=arshc0der/Inventory-Management-System" alt="Contributors"/>
</a>

---

## ⭐ Star History

If IMS helps you, please give it a star. It helps more people find the project.

<a href="https://star-history.com/#arshc0der/Inventory-Management-System&Date">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/svg?repos=arshc0der/Inventory-Management-System&type=Date&theme=dark"/>
    <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/svg?repos=arshc0der/Inventory-Management-System&type=Date"/>
    <img alt="Star History Chart" src="https://api.star-history.com/svg?repos=arshc0der/Inventory-Management-System&type=Date" width="85%"/>
  </picture>
</a>

---

## 🚧 Known Issues

- ⚠️ This is a **Beta release**, so expect occasional bugs.
- 🛠️ The project is under active development.
- 🐛 Found something? Report it on [GitHub Issues](https://github.com/arshc0der/Inventory-Management-System/issues).

---

## 💬 Support and Community

- 💻 Follow [@arshc0der](https://github.com/arshc0der) on GitHub for updates and new releases.
- 💬 Ask questions or share feedback through Issues or Discussions.
- ⭐ Star the repo to show your support.

---

## 📜 License

Licensed under the [MIT License](LICENSE).
© 2025 [Arshc0der](https://github.com/arshc0der)

<div align="center">

<br/>

**Built with ❤️ using Qt and C++**

</div>