// Creates the parts of the app and connects them to each other.

import type { IMailSource } from "../include/i_mail_source.ts";
import type { Collection } from "../include/platform.ts";
import { Find, OnClick } from "./dom.ts";
import { Editor } from "./editor.ts";
import { Gmail } from "./gmail.ts";
import { RecurringForm } from "./recurring_form.ts";
import { SettingsForm } from "./settings.ts";
import { Store } from "./store.ts";
import { Sync } from "./sync.ts";
import { View } from "./view.ts";

const LOAD_TIMEOUT_MS = 10000;
const AUTO_SYNC_MS = 60000;

const store = new Store();
const view = new View(store, (entry) => editor.Open(entry),
    (expense) => recurring.Open(expense));
const editor = new Editor(store, (message) => view.ShowProblem(message));
const settings = new SettingsForm(store, () =>
{
    view.ShowMonth(null);
    void sync.Run();
});
const recurring = new RecurringForm(store, () => void sync.Run());
const sync = new Sync(store, FindMailSource,
    (status) => view.ShowSync(status));

async function FindMailSource(): Promise<IMailSource | null>
{
    const connectors = await window.claude?.use("mcp") ?? null;

    return null === connectors ? null : new Gmail(connectors);
}

function EnableEditing(isEnabled: boolean): void
{
    Find("add", HTMLButtonElement).disabled = !isEnabled;
    Find("open-settings", HTMLButtonElement).disabled = !isEnabled;
    Find("add-recurring", HTMLButtonElement).disabled = !isEnabled;
}

// Lets the user edit only while the store follows the server.
function FollowStore(collection: Collection): void
{
    const timer = setTimeout(() => view.ShowProblem(
        "הנתונים עוד לא נטענו. בדוק את החיבור."), LOAD_TIMEOUT_MS);
    let isFollowing = false;

    store.Subscribe(() =>
    {
        if (store.isReady && !isFollowing)
        {
            isFollowing = true;
            clearTimeout(timer);
            view.ShowProblem(null);
            EnableEditing(true);
            void sync.Run();
        }
    });

    store.Connect(collection, (error) =>
    {
        isFollowing = false;
        clearTimeout(timer);
        EnableEditing(false);
        Find("sync", HTMLButtonElement).disabled = true;
        view.ShowProblem(`טעינת הנתונים נכשלה (${error.code}).`);
    });
}

async function Connect(): Promise<void>
{
    const db = await window.claude?.use("db");
    const user = await window.claude?.use("user");
    const userId = await user?.id();

    if (!db || !userId)
    {
        view.ShowProblem(
            "אין גישה לאחסון. פתח את האפליקציה מ-claude.ai כשאתה מחובר.");
    }
    else
    {
        FollowStore(db.collection(`data/users/${userId}`));
    }
}

// The page cannot be notified about new mail, so it keeps asking while it is
// on screen.
function AutoSync(): void
{
    if ("visible" === document.visibilityState)
    {
        void sync.RunAuto();
    }
}

OnClick("add", () => editor.Open(null,
    "income" === view.tab ? "income" : "expense"));
OnClick("add-recurring", () => recurring.Open(null));
OnClick("open-settings", () => settings.Open());
OnClick("sync", () => void sync.Run());
document.addEventListener("visibilitychange", AutoSync);
setInterval(AutoSync, AUTO_SYNC_MS);

void Connect();
