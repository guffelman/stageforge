import fields from "../game/actor_fields.json";
import items from "../game/items.json";
import looks from "../game/shader_looks.json";
import shaderNames from "../game/shader_names.json";
import api from "../game/script_api.json";
import examples from "../game/script_examples.json";
import {COLORS, type IconName} from "./Icon";
import {INDENT} from "./luau";
import {actorTitle} from "./names";
import type {Actor} from "./protocol";
import type {TreeNode} from "./treeNodes";

export interface Entry {
  key: string;
  section: string;
  group: string;
  title: string;
  note: string;
  code: string;
  inside: string;
  needs: string[];
}

const EXAMPLES = "Examples";
const FUNCTIONS = "Functions";
const FIELDS = "Fields of an actor";
const ITEMS = "Item numbers";
const ACTORS = "Actor names";

const LOOKS: Record<string, {icon: IconName; color: string}> = {
  [EXAMPLES]: {icon: "project", color: COLORS.path},
  [FUNCTIONS]: {icon: "script", color: COLORS.area},
  [FIELDS]: {icon: "actor", color: COLORS.actor},
  Values: {icon: "light", color: COLORS.light},
  [ITEMS]: {icon: "item", color: "#6fd3a0"},
  [ACTORS]: {icon: "person", color: COLORS.chest},
};

const shortName = (module: string) => module.slice(module.lastIndexOf(".") + 1);

const VALUES = "Values";
const plain = (section: string) => ({title, note, code}: {title: string; note: string; code: string}): Entry => ({
  key: `${section} ${title}`,
  section,
  group: "",
  title,
  note,
  code,
  inside: "",
  needs: [],
});

const FIXED: Entry[] = [
  ...examples.map(({place, ...example}) => ({...example, key: `example ${example.title}`, section: EXAMPLES, group: place})),
  ...Object.entries(api).flatMap(([module, functions]) =>
    functions.map(({name, args, gives}) => {
      const call = `${shortName(module)}.${name}(${args.replace(/: [^,]+/g, "").replace(/\w+\?(, )?/g, "").replace(/, $/, "")})`;
      return {
        key: `${module}.${name}`,
        section: FUNCTIONS,
        group: module,
        title: `${name}(${args})`,
        note: gives === "" ? "" : `gives ${gives}`,
        code: call,
        inside: "",
        needs: [module],
      };
    }),
  ),
  ...fields.map(({name, note}) => plain(FIELDS)({title: `view.${name}`, note, code: `view.${name}`})),
  ...Object.entries(items).map(([id, title]) => ({...plain(ITEMS)({title, note: id, code: id}), key: `item ${id}`})),
];

export const referenceOf = (actors: Actor[]): Entry[] => [
  ...FIXED,
  ...actors.map(({name}) => ({
    ...plain(ACTORS)({title: actorTitle(name), note: name, code: `"${name}"`}),
    key: `actor ${name}`,
  })),
];

export const SHADER_REFERENCE: Entry[] = [
  ...shaderNames.names.map(plain(VALUES)),
  ...shaderNames.functions.map(plain(FUNCTIONS)),
  ...looks.filter(({text}) => !text.startsWith("//")).map(({title, note, text}) => plain(EXAMPLES)({title, note, code: text.trimEnd()})),
];

export const referenceText = ({title, note, group, code}: Entry) => `${title} ${note} ${group} ${code}`;

export function referenceNodes(entries: Entry[]): TreeNode<Entry>[] {
  const look = (section: string) => LOOKS[section] ?? {icon: "script", color: COLORS.text};
  const leaf = (entry: Entry): TreeNode<Entry> => ({
    ...look(entry.section),
    key: entry.key,
    title: entry.title,
    code: entry.note,
    value: entry,
  });
  return [...Map.groupBy(entries, ({section}) => section)].map(([section, own]) => {
    const startsOpen = section === EXAMPLES;
    const folder = (group: string, inside: Entry[]): TreeNode<Entry> => ({
      key: `${section} ${group}`,
      title: group,
      icon: "folder",
      color: COLORS.quiet,
      count: inside.length,
      startsOpen,
      children: inside.map(leaf),
    });
    return {
      ...look(section),
      key: section,
      title: section,
      count: own.length,
      startsOpen,
      children: [...Map.groupBy(own, ({group}) => group)].flatMap(([group, inside]) =>
        group === "" ? inside.map(leaf) : [folder(group, inside)],
      ),
    };
  });
}

function endOfLine(text: string, at: number) {
  const end = text.indexOf("\n", at);
  return end < 0 ? text.length : end;
}

function bodyOf(text: string, name: string) {
  const start = text.indexOf(`function ${name}(`);
  const end = start < 0 ? -1 : text.indexOf("\nend", start);
  return end < 0 ? null : {start: endOfLine(text, start), end};
}

export function firstBodyEnd(text: string) {
  const end = text.indexOf("\nend");
  return end < 0 ? text.length : end;
}

function placeOf(text: string, caret: number, inside: string) {
  const body = inside === "" ? null : bodyOf(text, inside);
  return body === null || (caret >= body.start && caret <= body.end) ? endOfLine(text, caret) : body.end;
}

function linesOf(text: string, at: number, code: string) {
  const line = text.slice(text.lastIndexOf("\n", at - 1) + 1, at);
  const indent = /^\s*/.exec(line)?.[0] || (text.includes("\nend") ? INDENT : "");
  return code.split("\n").map((each) => `\n${indent}${each}`).join("");
}

export function insertEntry(text: string, caret: number, {section, inside, code, needs}: Entry): {text: string; caret: number} {
  const missing = needs.filter((module) => !text.includes(`require("${module}")`));
  const head = missing.map((module) => `local ${shortName(module)} = require("${module}")\n`).join("");
  const at = section === EXAMPLES ? placeOf(text, caret, inside) : caret;
  const added = section === EXAMPLES ? linesOf(text, at, code) : code;
  return {text: head + text.slice(0, at) + added + text.slice(at), caret: head.length + at + added.length};
}
