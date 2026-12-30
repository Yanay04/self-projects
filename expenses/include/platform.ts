// The parts of claude.ai's artifact runtime that this app uses.

export interface DocumentRef
{
    set(data: object): Promise<void>;
    delete(): Promise<void>;
}

export interface Snapshot
{
    docs: { id: string; data(): unknown }[];
    metadata: { fromCache: boolean };
}

export interface PlatformError
{
    code?: string;
    retryable?: boolean;
}

export interface Collection
{
    doc(id: string): DocumentRef;
    onSnapshot(onData: (snapshot: Snapshot) => void,
        onError: (error: PlatformError) => void): void;
}

export interface Database
{
    collection(path: string): Collection;
}

export interface User
{
    id(): Promise<string | null>;
}

export interface Connectors
{
    callTool(server: string, tool: string, input: object,
        options: { cache: boolean; signal?: AbortSignal }):
        Promise<{ payload?: unknown }>;
}

export interface Capabilities
{
    db: Database;
    user: User;
    mcp: Connectors;
}

declare global
{
    interface Window
    {
        claude?: {
            // Null when this view cannot use the capability.
            use<Name extends keyof Capabilities>(name: Name):
                Promise<Capabilities[Name] | null>;
        };
    }
}
