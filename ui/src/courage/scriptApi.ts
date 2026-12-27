import fields from "../../game/actor_fields.json";
import items from "../../game/items.json";
import api from "../../game/script_api.json";
import examples from "../../game/script_examples.json";
import methods from "../../game/script_methods.json";
import looks from "../../game/shader_looks.json";
import shaderNames from "../../game/shader_names.json";
import {COLORS, type IconName} from "../controls/Icon";
import type {TreeNode} from "../controls/treeNodes";
import {INDENT} from "../luau/luau";
import type {Actor} from "../state/protocol";
import {FLAGS} from "./flagUses";
import {actorTitle} from "./names";
import {SOUND_EFFECTS, SOUND_GROUPS} from "./soundEffects";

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
const SELF = "self, in any script";
const FIELDS = "Fields of an actor";
const ITEMS = "Item numbers";
const ACTORS = "Actor names";
const SOUNDS = "Sound numbers";
const STORY = "Story flags";

const LOOKS: Record<string, {icon: IconName; color: string}> = {
  [EXAMPLES]: {icon: "project", color: COLORS.path},
  [FUNCTIONS]: {icon: "script", color: COLORS.area},
  [FIELDS]: {icon: "actor", color: COLORS.actor},
  Values: {icon: "light", color: COLORS.light},
  [ITEMS]: {icon: "item", color: "#6fd3a0"},
  [ACTORS]: {icon: "person", color: COLORS.chest},
  [SOUNDS]: {icon: "sound", color: COLORS.area},
  [STORY]: {icon: "story", color: COLORS.light},
};

export interface ApiFunction {
  name: string;
  args: string;
  note: string;
  on?: string;
}

const LIBRARY = /^stagekit_(\w)/;
export const shortName = (module: string) =>
  module.slice(module.lastIndexOf(".") + 1).replace(LIBRARY, (_, first: string) => first.toUpperCase());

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
  ...Object.entries(api as Record<string, ApiFunction[]>).flatMap(([module, functions]) =>
    functions.map(({name, args, note, on = ""}) => {
      const call = `${on === "" ? `${shortName(module)}.` : `${on}:`}${name}(${args.replace(/: [^,]+/g, "").replace(/\w+\?(, )?/g, "").replace(/, $/, "")})`;
      return {
        key: `${module} ${on} ${name}`,
        section: FUNCTIONS,
        group: module,
        title: `${name}(${args})`,
        note,
        code: call,
        inside: "",
        needs: on === "" ? [module] : [],
      };
    }),
  ),
  ...methods.map(({name, args, note}) => {
    const call = `self:${name}(${args.replace(/\??: [^,]+/g, "")})`;
    return {...plain(FUNCTIONS)({title: `${name}(${args})`, note, code: call}), group: SELF};
  }),
  ...fields.map(({name, note}) => plain(FIELDS)({title: `view.${name}`, note, code: `view.${name}`})),
  ...Object.entries(items).map(([id, title]) => ({...plain(ITEMS)({title, note: id, code: id}), key: `item ${id}`})),
  ...SOUND_EFFECTS.map(({number, title, code, kind}) => ({
    ...plain(SOUNDS)({title, note: code, code: String(number)}),
    key: `sound ${number}`,
    group: SOUND_GROUPS[kind] ?? "",
  })),
  ...FLAGS.map(({flag, place, title}) => ({
    ...plain(STORY)({title, note: String(flag), code: String(flag)}),
    key: `story ${flag}`,
    group: place,
  })),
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

export function missingModules(text: string, needs: string[]) {
  const missing = needs.filter((module) => !text.includes(`require("${module}")`));
  return missing.map((module) => `local ${shortName(module)} = require("${module}")\n`).join("");
}

const OF_THE_SCRIPT = /^(function |\w+\.\w+ = \{)/;

function insertAtEnd(text: string, code: string) {
  const last = text.lastIndexOf("\nreturn ");
  const at = last < 0 ? text.trimEnd().length : last;
  const added = `${text[at - 1] === "\n" ? "" : "\n"}\n${code}\n`;
  return {text: text.slice(0, at) + added + text.slice(at), caret: at + added.length - 1};
}

export function insertEntry(text: string, caret: number, {section, inside, code, needs}: Entry): {text: string; caret: number} {
  const head = missingModules(text, needs);
  if (section === EXAMPLES && OF_THE_SCRIPT.test(code)) {
    const next = insertAtEnd(text, code);
    return {text: head + next.text, caret: head.length + next.caret};
  }
  const at = section === EXAMPLES ? placeOf(text, caret, inside) : caret;
  const added = section === EXAMPLES ? linesOf(text, at, code) : code;
  return {text: head + text.slice(0, at) + added + text.slice(at), caret: head.length + at + added.length};
}
