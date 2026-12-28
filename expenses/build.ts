// Joins the page, its style and all the code into dist/expenses.html, one
// file that needs nothing else.

import { buildSync } from "esbuild";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";

const SOURCE = join(import.meta.dirname, "src");

export const OUTPUT = join(import.meta.dirname, "dist", "expenses.html");

export function Build(): string
{
    const page = readFileSync(join(SOURCE, "index.html"), "utf8");
    const style = readFileSync(join(SOURCE, "style.css"), "utf8");
    const { outputFiles } = buildSync({
        entryPoints: [join(SOURCE, "main.ts")], bundle: true, write: false,
        format: "iife", target: "es2022", charset: "utf8"
    });
    const code = outputFiles[0]!.text;

    return page
        .replace('<link rel="stylesheet" href="style.css">',
            () => `<style>\n${style}</style>`)
        .replace('<script type="module" src="main.ts"></script>',
            () => `<script>\n${code}</script>`);
}

if (import.meta.main)
{
    mkdirSync(dirname(OUTPUT), { recursive: true });
    writeFileSync(OUTPUT, Build());
}
