// Ids for what the user creates by hand.

export function NewId(): string
{
    return `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`;
}
