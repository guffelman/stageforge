import api from "../../game/script_api.json";
import methods from "../../game/script_methods.json";
import type {ScriptHint} from "../state/protocol";
import {shortName, type ApiFunction} from "./scriptApi";

export interface Word {
  start: number;
  text: string;
  owner: string;
}

export interface Choice extends ScriptHint {
  note: string;
  needs: string | null;
}

const MOST = 200;

const MODULES: Choice[] = Object.keys(api).map((module) => ({name: shortName(module), detail: module, note: "", needs: module}));
const FUNCTIONS = Map.groupBy(
  [
    ...methods.map((about) => ({...about, owner: "self", needs: null})),
    ...Object.entries(api as Record<string, ApiFunction[]>).flatMap(([module, functions]) =>
      functions.map(({on = "", ...about}) => ({...about, owner: on || shortName(module), needs: on === "" ? module : null})),
    ),
  ],
  ({owner}) => owner,
);

export function wordAt(text: string, at: number): Word | null {
  const line = text.slice(text.lastIndexOf("\n", at - 1) + 1, at);
  if (line.includes("--")) return null;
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
  const functions = FUNCTIONS.get(owner) ?? [];
  const modules = owner === "" && hints.length > 0 ? MODULES.filter(({name}) => !known.has(name)) : [];
  const unchecked = hints.length === 0 ? functions.map(({name, args, note, needs}) => ({name, detail: args, note, needs})) : [];
  const typed = text.toLowerCase();
  const rank = ({name}: Choice) => (name.toLowerCase().startsWith(typed) ? 0 : 1);
  return [
    ...hints.map(({name, detail}) => {
      const about = functions.find((each) => each.name === name);
      return {name, detail: about?.args ?? detail, note: about?.note ?? "", needs: null};
    }),
    ...modules,
    ...unchecked.filter(({name}) => name !== text),
  ]
    .filter(({name}) => name.toLowerCase().includes(typed))
    .sort((one, other) => rank(one) - rank(other))
    .slice(0, MOST);
}
