export type SyncStatus =
    { state: "running" } |
    { state: "done"; changed: number } |
    { state: "unavailable" } |
    { state: "failed"; code: string | undefined };

// Brings new mails into the store. Only one run at a time.
export interface ISync
{
    // Never rejects: failures are reported as a status.
    Run(): Promise<void>;

    // Like Run, but does nothing after an error that needs the user.
    RunAuto(): Promise<void>;
}
