#include "osauth.h"

#include <QByteArray>
#include <QProcess>
#include <QWidget>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#include <objbase.h>
#include <shellapi.h>

// Some MinGW headers do not define this.
#ifndef CRED_PACK_PROTECTED_CREDENTIALS
#define CRED_PACK_PROTECTED_CREDENTIALS 0x1
#endif

static QByteArray userSid(HANDLE token)
{
    DWORD size = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &size);
    QByteArray buffer(int(size), 0);
    if (!size || !GetTokenInformation(token, TokenUser, buffer.data(), size, &size))
        return QByteArray();
    const auto *user = reinterpret_cast<const TOKEN_USER *>(buffer.constData());
    return QByteArray(reinterpret_cast<const char *>(user->User.Sid),
                      int(GetLengthSid(user->User.Sid)));
}

static bool isElevated()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return false;
    TOKEN_ELEVATION elevation = {};
    DWORD size = 0;
    const BOOL ok = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
    CloseHandle(token);
    return ok && elevation.TokenIsElevated;
}

OsAuth requestAdminPermission(QWidget *parent)
{
    // Windows does not prompt again inside a process that is already elevated.
    if (isElevated())
        return OsAuth::Unavailable;

    wchar_t program[32768] = {};
    if (!GetModuleFileNameW(nullptr, program, 32768))
        return OsAuth::Failed;

    // Start this program again as administrator. That copy exits at once (see main.cpp).
    SHELLEXECUTEINFOW run = {};
    run.cbSize = sizeof(run);
    run.fMask = SEE_MASK_NOCLOSEPROCESS;
    run.hwnd = reinterpret_cast<HWND>(parent->window()->winId());
    run.lpVerb = L"runas";
    run.lpFile = program;
    run.lpParameters = L"--admin-check";
    run.nShow = SW_HIDE;
    if (!ShellExecuteExW(&run) || !run.hProcess)
        return GetLastError() == ERROR_CANCELLED ? OsAuth::Cancelled : OsAuth::Failed;

    DWORD code = 1;
    if (WaitForSingleObject(run.hProcess, 30000) == WAIT_OBJECT_0)
        GetExitCodeProcess(run.hProcess, &code);
    CloseHandle(run.hProcess);
    return code == 0 ? OsAuth::Passed : OsAuth::Failed;
}

// Windows Hello accepts the PIN, fingerprint or face the person signs in with. It is a
// Windows Runtime API, so it is called through the PowerShell that ships with Windows.
static OsAuth checkWindowsHello(const QString &purpose)
{
    static const char *script = R"PS(
try {
    $ErrorActionPreference = 'Stop'
    Add-Type -AssemblyName System.Runtime.WindowsRuntime
    $null = [Windows.Security.Credentials.UI.UserConsentVerifier,Windows.Security.Credentials.UI,ContentType=WindowsRuntime]
    $asTask = ([System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
        $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
        $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' })[0]
    function Await($operation, [Type]$type) {
        $task = $asTask.MakeGenericMethod($type).Invoke($null, @($operation))
        $null = $task.Wait(-1)
        $task.Result
    }
    $available = Await ([Windows.Security.Credentials.UI.UserConsentVerifier]::CheckAvailabilityAsync()) ([Windows.Security.Credentials.UI.UserConsentVerifierAvailability])
    if ($available.ToString() -ne 'Available') { exit 2 }
    $result = Await ([Windows.Security.Credentials.UI.UserConsentVerifier]::RequestVerificationAsync($env:IMS_PURPOSE)) ([Windows.Security.Credentials.UI.UserConsentVerificationResult])
    if ($result.ToString() -eq 'Verified') { exit 0 }
    if ($result.ToString() -eq 'Canceled') { exit 3 }
    exit 1
} catch { exit 2 }
)PS";

    QProcess process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("IMS_PURPOSE", "IMS Recovery: confirm it is you to " + purpose);
    process.setProcessEnvironment(environment);
    process.start(qEnvironmentVariable("SystemRoot")
                      + "/System32/WindowsPowerShell/v1.0/powershell.exe",
                  {"-NoProfile", "-NonInteractive", "-Command", QString::fromLatin1(script)});
    if (!process.waitForFinished(120000) || process.exitStatus() != QProcess::NormalExit) {
        process.kill();
        return OsAuth::Unavailable;
    }
    switch (process.exitCode()) {
    case 0: return OsAuth::Passed;
    case 1: return OsAuth::Failed;
    case 3: return OsAuth::Cancelled;
    default: return OsAuth::Unavailable;
    }
}

OsAuth checkWindowsPassword(QWidget *parent, const QString &purpose)
{
    const OsAuth hello = checkWindowsHello(purpose);
    if (hello != OsAuth::Unavailable)
        return hello;

    // No Windows Hello on this computer: ask for the account password instead.
    const std::wstring message =
        QString("Enter the password of your Windows account to %1.").arg(purpose).toStdWString();
    CREDUI_INFOW ui = {};
    ui.cbSize = sizeof(ui);
    ui.hwndParent = reinterpret_cast<HWND>(parent->window()->winId());
    ui.pszCaptionText = L"IMS Recovery - confirm it is you";
    ui.pszMessageText = message.c_str();

    ULONG package = 0, size = 0;
    LPVOID packed = nullptr;
    if (CredUIPromptForWindowsCredentialsW(&ui, 0, &package, nullptr, 0, &packed, &size, nullptr,
                                           CREDUIWIN_ENUMERATE_CURRENT_USER) != ERROR_SUCCESS)
        return OsAuth::Cancelled;

    wchar_t user[CREDUI_MAX_USERNAME_LENGTH + 1] = {};
    wchar_t domain[CREDUI_MAX_DOMAIN_TARGET_LENGTH + 1] = {};
    wchar_t password[CREDUI_MAX_PASSWORD_LENGTH + 1] = {};
    DWORD userLength = CREDUI_MAX_USERNAME_LENGTH + 1;
    DWORD domainLength = CREDUI_MAX_DOMAIN_TARGET_LENGTH + 1;
    DWORD passwordLength = CREDUI_MAX_PASSWORD_LENGTH + 1;
    const BOOL unpacked = CredUnPackAuthenticationBufferW(
        CRED_PACK_PROTECTED_CREDENTIALS, packed, size, user, &userLength,
        domain, &domainLength, password, &passwordLength);
    SecureZeroMemory(packed, size);
    CoTaskMemFree(packed);

    OsAuth result = OsAuth::Failed;
    if (unpacked) {
        QString name = QString::fromWCharArray(user);
        QString realm = QString::fromWCharArray(domain);
        const int slash = name.indexOf('\\');
        if (slash >= 0) {
            realm = name.left(slash);
            name = name.mid(slash + 1);
        }
        const std::wstring wideName = name.toStdWString();
        const std::wstring wideRealm = realm.toStdWString();
        HANDLE entered = nullptr, current = nullptr;
        if (LogonUserW(wideName.c_str(), realm.isEmpty() ? nullptr : wideRealm.c_str(), password,
                       LOGON32_LOGON_INTERACTIVE, LOGON32_PROVIDER_DEFAULT, &entered)
            && OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &current)) {
            const QByteArray a = userSid(entered), b = userSid(current);
            if (!a.isEmpty() && a == b)
                result = OsAuth::Passed;
        }
        if (entered)
            CloseHandle(entered);
        if (current)
            CloseHandle(current);
    }
    SecureZeroMemory(password, sizeof(password));
    return result;
}
#else
#include <QProcess>
#include <QStandardPaths>

OsAuth requestAdminPermission(QWidget *)
{
#ifdef Q_OS_LINUX
    const QString pkexec = QStandardPaths::findExecutable("pkexec");
    if (!pkexec.isEmpty())
        return QProcess::execute(pkexec, {"/bin/true"}) == 0 ? OsAuth::Passed : OsAuth::Cancelled;
#endif
    return OsAuth::Unavailable;
}

OsAuth checkWindowsPassword(QWidget *, const QString &)
{
    return OsAuth::Unavailable;
}
#endif
