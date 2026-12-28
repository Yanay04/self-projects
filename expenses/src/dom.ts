// Small helpers over the page's elements.

type ElementType<T> = new () => T;

// Fails early when the page and the code disagree on an id or a type.
export function Find<T extends HTMLElement>(id: string,
    type: ElementType<T>): T
{
    const element = document.getElementById(id);

    if (!(element instanceof type))
    {
        throw new Error(`#${id} is missing or has another type`);
    }

    return element;
}

export function SetText(id: string, text: string): void
{
    Find(id, HTMLElement).textContent = text;
}

export function SetHidden(id: string, isHidden: boolean): void
{
    Find(id, HTMLElement).hidden = isHidden;
}

export function OnClick(id: string, action: () => void): void
{
    Find(id, HTMLButtonElement).addEventListener("click", action);
}

export function Create<Tag extends keyof HTMLElementTagNameMap>(tag: Tag,
    text = "", className = ""): HTMLElementTagNameMap[Tag]
{
    const element = document.createElement(tag);

    element.textContent = text;
    element.className = className;

    return element;
}

export function SaveError(error: unknown): string
{
    const { code } = error as { code?: string };

    return `השמירה נכשלה (${code ?? "שגיאה"}). נסה שוב.`;
}
