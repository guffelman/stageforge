import api from "../../game/script_api.json";
import type {ScriptHint} from "../state/protocol";
import {shortName} from "./scriptApi";

export interface Word {
  start: number;
  text: string;
  owner: string;
}

export interface Choice extends ScriptHint {
  needs: string | null;
}

const MOST = 200;

const MODULES: Choice[] = Object.keys(api).map((module) => ({name: shortName(module), detail: module, needs: module}));
const ARGUMENTS = new Map(
  Object.entries(api).flatMap(([module, functions]) =>
    functions.map(({name, args}) => [`${shortName(module)}.${name}`, args] as const),
  ),
);

export function wordAt(text: string, at: number): Word | null {
  const line = text.slice(text.lastIndexOf("\n", at - 1) + 1, at);
  const [found, owner = "", word = ""] = /(?:([\w.]+)[.:])?([A-Za-z_]\w*)?$/.exec(line) ?? [];
  if (found === undefined || found === "" || /^\d/.test(owner)) return null;
  return {start: at - word.length, text: word, owner};
}

export function endOf(text: string) {
  const lines = text.split("\n");
  return {line: lines.length - 1, column: lines[lines.length - 1]?.length ?? 0};
}

export function choicesOf(hints: ScriptHint[], {text, owner}: Word): Choice[] {
  const known = new Set(hints.map(({name}) => name));
  if (known.has(text)) return [];
  const modules = owner === "" && hints.length > 0 ? MODULES.filter(({name}) => !known.has(name)) : [];
  const typed = text.toLowerCase();
  const rank = ({name}: Choice) => (name.toLowerCase().startsWith(typed) ? 0 : 1);
  return [
    ...hints.map(({name, detail}) => ({name, detail: ARGUMENTS.get(`${owner}.${name}`) ?? detail, needs: null})),
    ...modules,
  ]
    .filter(({name}) => name.toLowerCase().includes(typed))
    .sort((one, other) => rank(one) - rank(other))
    .slice(0, MOST);
}
